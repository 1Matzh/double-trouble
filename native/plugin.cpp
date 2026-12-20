#define NOMINMAX
#include <windows.h>
#include <vise.hpp>
#include <atomic>
#include <cstdio>
#include <iterator>
#include "pose.hpp"
#include "item_probe.hpp"

namespace {
using namespace dt;
using Pass = void(void*,const float*,const Record*);
using Resolve = void*(vise::NativeHandle*);
using Skeleton = void*(void*);
vise::Host host{nullptr};
vise_handle_t hook{},listener{},heartbeat{};
Pass* original;
Resolve* resolve;
Skeleton* skeleton;
Scratch work;
Map mapping;
std::atomic_flag busy=ATOMIC_FLAG_INIT;
std::atomic<void*> target{};
std::atomic<unsigned> branchMask{},ribMask{};
std::atomic<float> branchPeak[3]{},ribPeak[3]{},sidePeak[3]{};
std::atomic<ULONGLONG> deadline{};
std::atomic<unsigned> helpers{},unpaired{};
std::atomic<unsigned> bodyAxisFallback{};
std::atomic<float> maxBodyAngle{};
std::atomic<unsigned> skinPaired{},skinMirrored{},fkSamples{},fkMismatch{};
std::atomic<unsigned> positionsMirrored{},scalesMirrored{},fkPositionMismatch{},fkScaleMismatch{};
std::atomic<float> skinPeak{},positionPeakMm{},scalePeak{};
std::atomic<float> maxWristError{},maxShoulderError{};
std::atomic<unsigned> seen{},applied{},failure{},boneCount{},posedCount{};
vise::NativeHandle lastPed{};
void* lastState;
bool enabled;

template<class T> T read(const void* p,size_t off){
    T value;
    std::memcpy(&value,static_cast<const uint8_t*>(p)+off,sizeof(T));
    return value;
}
uint32_t tag(const char* text){
    uint32_t h=0;
    for(;*text;++text){
        h+=uint8_t(*text);
        h+=h<<10;
        h^=h>>6;
    }
    h+=h<<3; h^=h>>11; h+=h<<15;
    return h;
}
int indexOf(vise::NativeHandle ped,const char* name){
    vise::NativeCall c;
    c.push_handle(ped);
    c.push_u32(tag(name));
    if(host.invoke_native(0x41A551CEC0BD72F7ull,c)!=VISE_OK || !c.ctx.return_count)return -1;
    return c.return_i32();
}
bool findArm(vise::NativeHandle ped,char side,int* out){
    const char* parts[]={"clavicle","upperarm","forearm","hand"};
    for(int i=0;i<pairs;i++){
        char name[48];
        if(i<4)std::snprintf(name,sizeof name,"skel_%c_%s",side,parts[i]);
        else std::snprintf(name,sizeof name,"skel_%c_finger%d%d",side,(i-4)/3,(i-4)%3);
        out[i]=indexOf(ped,name);
        if(out[i]<0 || out[i]>=maxBones){
            char msg[120];
            std::snprintf(msg,sizeof msg,"[DTpose] bone unavailable %s index=%d",name,out[i]);
            host.log(VISE_LOG_WARN,msg);
            return false;
        }
    }
    return true;
}
void findShoulder(vise::NativeHandle ped,Map& out){
    for(int j=0;j<branchCount;j++){
        char name[64];
        std::snprintf(name,sizeof name,shoulder[j].name,'r');
        int r=indexOf(ped,name);
        std::snprintf(name,sizeof name,shoulder[j].name,'l');
        int l=indexOf(ped,name);
        out.branch[j]={r,l};
    }
    for(int j=0;j<3;j++){
        out.rib[j]=indexOf(ped,ribs[j]);
        out.anchor[j]=indexOf(ped,anchors[j]);
    }
    for(int j=0;j<deformationCount;j++){
        char name[64];
        std::snprintf(name,sizeof name,deformation[j],'r');
        const int right=indexOf(ped,name);
        std::snprintf(name,sizeof name,deformation[j],'l');
        out.skin[j]={right,indexOf(ped,name)};
    }
    out.sternum=indexOf(ped,"mh_sternum");
}
// Direct reads are limited to the skeleton supplied by the matched 1.0.2.1
// pose pass. Do not walk a cached pointer to a skeleton from another tick.
int gather(void* state,const float* frame,const Record* records){
    const unsigned groups=read<unsigned>(state,0x14);
    const unsigned posed=read<unsigned>(state,0x1d8);
    auto data=read<const uint8_t*>(state,0);
    if(!data || !frame || !records || !groups || groups>32 || !posed || posed>maxBones)return 10;
    unsigned total=0,used=0,primary=0;
    for(unsigned g=0;g<groups;g++){
        auto group=read<const uint8_t*>(state,0x18+8*g);
        if(!group)return 11;
        unsigned count=read<uint16_t>(group,0x6c);
        if(count>maxBones-total)return 12;
        auto rest=read<const uint8_t*>(group,0x28);
        auto parents=read<const int16_t*>(group,0x40);
        if(!g && (!parents || !rest))return 13;
        for(unsigned i=0;i<count;i++,total++){
            int slot=read<int16_t>(data,posed*0x60+0x30+total*2);
            if(slot!=-1 && slot!=int(used++))return 14;
            work.slot[total]=slot;
            if(!g){
                work.bones[i].parent=parents[i];
                work.bones[i].rest=read<Tr>(rest,i*0x50);
            }else work.bones[total].rest={};
        }
        if(!g){
            primary=count;
            for(int i=0;i<pairs;i++)
                if(unsigned(mapping.left[i])>=count || unsigned(mapping.right[i])>=count)return 15;
        }
    }
    if(used!=posed)return 16;
    boneCount=total;
    posedCount=posed;
    // Use the game's input for this FK pass as the only right-arm source.
    return mirrorCurrentPose(work,mapping,int(total),frame,records,int(primary));
}
int checkedGather(void* s,const float* f,const Record* r){
    __try {return gather(s,f,r);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 17;}
}
void checkEvaluatedPose(void* state,unsigned count){
    __try {
        const auto data=read<const uint8_t*>(state,0);
        if(!data)return;
        unsigned checked=0,different=0,positionDifferent=0,scaleDifferent=0;
        for(unsigned i=0;i<count;i++){
            if(!work.target[i])continue;
            const auto actual=read<Tr>(data,size_t(work.slot[i])*sizeof(Tr));
            const auto& expected=work.local[i];
            const float agreement=std::fabs(dot(actual.q,expected.q)+actual.q.w*expected.q.w);
            if(!(std::fabs(agreement-1)<0.00001f))++different;
            if(work.geometry[i]&mirrorPosition){
                const V diff=sub(actual.p,expected.p);
                if(!(dot(diff,diff)<1e-10f))++positionDifferent;
            }
            if(work.geometry[i]&mirrorScale){
                const V diff=sub(actual.s,expected.s);
                if(!(dot(diff,diff)<1e-10f))++scaleDifferent;
            }
            ++checked;
        }
        fkSamples+=checked;
        fkMismatch+=different;
        fkPositionMismatch+=positionDifferent;
        fkScaleMismatch+=scaleDifferent;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
void pose(void* state,const float* frame,const Record* records){
    item_probe::capture(state,frame,records);
    if(state!=target.load() || !state || GetTickCount64()>=deadline.load() || busy.test_and_set()){
        original(state,frame,records);
        return;
    }
    ++seen;
    int result=state==target.load()?checkedGather(state,frame,records):18;
    if(result==0){
        original(state,reinterpret_cast<const float*>(work.frame),work.records);
        checkEvaluatedPose(state,boneCount.load());
        helpers=work.helpers;
        unpaired=work.unpaired;
        if(!work.bodyAxisResolved)++bodyAxisFallback;
        if(work.bodyAngle>maxBodyAngle.load())maxBodyAngle=work.bodyAngle;
        skinPaired=work.skinPaired;
        skinMirrored=work.skinMirrored;
        positionsMirrored=work.positionsMirrored;
        scalesMirrored=work.scalesMirrored;
        if(work.skinDegrees>skinPeak.load())skinPeak=work.skinDegrees;
        if(work.positionChangeMm>positionPeakMm.load())positionPeakMm=work.positionChangeMm;
        if(work.scaleChange>scalePeak.load())scalePeak=work.scaleChange;
        if(work.wristError>maxWristError.load())maxWristError=work.wristError;
        if(work.shoulderError>maxShoulderError.load())maxShoulderError=work.shoulderError;
        branchMask=work.branchMask;
        ribMask=work.ribMask;
        for(int j=0;j<3;j++){
            if(work.branchDegrees[j]>branchPeak[j].load())branchPeak[j]=work.branchDegrees[j];
            if(work.sideMm[j]>sidePeak[j].load())sidePeak[j]=work.sideMm[j];
            if(work.ribDegrees[j]>ribPeak[j].load())ribPeak[j]=work.ribDegrees[j];
        }
        ++applied;
    }else{
        failure=result;
        if(result==17)deadline=0;
        original(state,frame,records);
    }
    busy.clear();
}
void* resolveState(vise::NativeHandle id){
    __try {
        void* p=resolve(&id);
        return p?skeleton(p):nullptr;
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
void VISE_CALL event(void*,vise_str_view_t,vise_str_view_t payload){
    std::string_view mode(payload.data?payload.data:"",payload.len);
    if(mode!="true"){
        deadline=0;
        return;
    }
    if(failure==17)return;
    vise::NativeCall c;
    if(host.invoke_native(0x6471F11FF69D8A77ull,c)!=VISE_OK){failure=22;return;}
    auto id=c.return_handle();
    if(!id.valid()){failure=21;return;}
    c.reset();
    c.push_handle(id);
    if(host.invoke_native(0xA8FED2547BDA3A0Full,c)!=VISE_OK || c.return_u32()!=0x893068AE){deadline=0;failure=23;return;}
    void* state=resolveState(id);
    if(!state){deadline=0;failure=19;return;}
    if(state!=lastState || id!=lastPed || !enabled){
        deadline=0;
        Map fresh{};
        if(!findArm(id,'r',fresh.right) || !findArm(id,'l',fresh.left)){failure=20;return;}
        findShoulder(id,fresh);
        if(busy.test_and_set())return;
        mapping=fresh;
        lastState=state;
        lastPed=id;
        target=state;
        busy.clear();
        enabled=true;
        host.log(VISE_LOG_INFO,"[DTpose] ES9 right -> left, mapped 19 pairs");
    }
    deadline=GetTickCount64()+200;
}
void VISE_CALL tick(void*,double dt){
    item_probe::tick(host,dt,resolve,skeleton,&indexOf);
    static double elapsed=0;
    static unsigned lastSeen=0;
    elapsed+=dt;
    if(elapsed<1)return;
    elapsed=0;
    if(enabled && GetTickCount64()>=deadline.load()){
        target=nullptr;
        enabled=false;
        host.log(VISE_LOG_INFO,"[DTpose] native animation restored");
    }
    if(!enabled && seen==lastSeen && !failure)return;
    char line[320];
    std::snprintf(line,sizeof line,"[DTpose] passes=%u mirrored=%u bones=%u posed=%u lastError=%u helpers=%u unpaired=%u maxArmMm=%.2f maxShoulderMm=%.2f bodyPlaneDeg=%.2f bodyAxisFallback=%u",
        seen.load(),applied.load(),boneCount.load(),posedCount.load(),failure.load(),
        helpers.load(),unpaired.load(),double(maxWristError.exchange(0)),double(maxShoulderError.exchange(0)),
        double(maxBodyAngle.exchange(0)),bodyAxisFallback.load());
    host.log(VISE_LOG_INFO,line);
    if(seen!=lastSeen){
        std::snprintf(line,sizeof line,"[DTshoulder] mask=%04X clavicleDeg=%.2f scapulaDeg=%.2f skelScapulaDeg=%.2f ribs=%X upperMidLowDeg=%.2f/%.2f/%.2f deltoidSideLatMm=%.2f/%.2f/%.2f",
            branchMask.load(),branchPeak[0].exchange(0),branchPeak[1].exchange(0),branchPeak[2].exchange(0),
            ribMask.load(),ribPeak[0].exchange(0),ribPeak[1].exchange(0),ribPeak[2].exchange(0),
            sidePeak[0].exchange(0),sidePeak[1].exchange(0),sidePeak[2].exchange(0));
        host.log(VISE_LOG_INFO,line);
        std::snprintf(line,sizeof line,"[DTskin] mirrored=%u paired=%u rigPairs=%d peakChangeDeg=%.2f fkSamples=%u fkMismatch=%u positions=%u scales=%u peakPositionMm=%.2f peakScale=%.3f fkPosMismatch=%u fkScaleMismatch=%u",
            skinMirrored.load(),skinPaired.load(),deformationCount,skinPeak.exchange(0),
            fkSamples.exchange(0),fkMismatch.exchange(0),positionsMirrored.load(),scalesMirrored.load(),
            positionPeakMm.exchange(0),scalePeak.exchange(0),fkPositionMismatch.exchange(0),fkScaleMismatch.exchange(0));
        host.log(VISE_LOG_INFO,line);
    }
    lastSeen=seen.load();
    if(failure!=17)failure=0;
}
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1* api,vise_plugin_info_v1* info){
    host=vise::Host(api);
    if(auto st=host.check();st!=VISE_OK)return st;
    if(auto st=vise::fill_info(info,"double-trouble-pose","0.6.0","Double Trouble");st!=VISE_OK)return st;
    vise_target_image_info_v1 img{};
    if(!host.has_hooks() || !host.has_events() || host.target_image(&img)!=VISE_OK ||
       !img.base_address || img.image_size!=184995840 || img.coff_timestamp!=0x6AF783D4 ||
       std::string_view(img.build.data,img.build.len)!="1.0.2.1")return VISE_ERR_NOT_SUPPORTED;
    auto base=reinterpret_cast<const uint8_t*>(img.base_address);
    const uint8_t resolverStart[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x86,0x8f,0x1c,0xfb};
    const uint8_t skeletonStart[]={0x56,0x48,0x83,0xec,0x20,0x48,0x89,0xce,0xe8,0x43,0,0,0};
    if(std::memcmp(base+0x526e340,resolverStart,sizeof resolverStart) ||
       std::memcmp(base+0x4e258a0,skeletonStart,sizeof skeletonStart))return VISE_ERR_NOT_SUPPORTED;
    resolve=reinterpret_cast<Resolve*>(img.base_address+0x526e340);
    skeleton=reinterpret_cast<Skeleton*>(img.base_address+0x4e258a0);
    const uint8_t start[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x28};
    auto result=host.register_hook(0x4da5740,&pose,&original,&hook,start);
    if(result!=VISE_OK)return result;
    if(auto st=host.subscribe_event("double_trouble:es9",&event,nullptr,&listener);st!=VISE_OK)return st;
    if(auto st=host.register_tick(&tick,nullptr,&heartbeat);st!=VISE_OK)return st;
    if(item_probe::initialize(img.base_address))
        host.log(VISE_LOG_INFO,"[DTitemCPP] read-only task and FK probe active");
    else
        host.log(VISE_LOG_WARN,"[DTitemCPP] probe unavailable for this task layout");
    host.log(VISE_LOG_INFO,"[DTpose] FK body-axis mirror and auxiliary transforms ready, waiting for ES9");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*){
    deadline=0;
    target=nullptr;
    item_probe::poseTarget=nullptr;
}
