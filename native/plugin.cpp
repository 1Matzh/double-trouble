#define NOMINMAX
#include <windows.h>
#include <vise.hpp>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <mutex>
#include "pose.hpp"
#include "item_probe.hpp"

namespace {
using namespace dt;
using Pass = uintptr_t(void*,float*,const Record*,uintptr_t);
using Job = uint8_t(void*);
using Resolve = void*(vise::NativeHandle*);
using Skeleton = void*(void*);
vise::Host host{nullptr};
enum class Stage { pose, fast, expression, clothBefore, clothAfter, count };
struct StageStats {
    std::atomic<unsigned> seen{},applied{},skipped{},invalid{},rotations{},rejected{};
};
StageStats stages[static_cast<unsigned>(Stage::count)];
struct PoseFrame {
    void* state{};
    float* channels{};
    const Record* records{};
    int recordCount{};
    size_t frameFloats=nativeFrameFloats;
};
vise_handle_t hooks[4]{},listener{},heartbeat{};
Pass* original;
Job *fastOriginal,*expressionOriginal,*clothOriginal;
Resolve* resolve;
Skeleton* skeleton;
const uint8_t* image;
Scratch work;
Map mapping;
std::mutex poseMutex;
std::atomic<void*> target{};
std::atomic<ULONGLONG> deadline{};
std::atomic<unsigned> helpers{},unpaired{};
std::atomic<unsigned> skinPaired{},skinMirrored{},branchMask{},failure{};
vise::NativeHandle lastPed{};
void* lastState;
bool enabled;

template<class T> T read(const void* p,size_t off){
    T value;
    std::memcpy(&value,static_cast<const uint8_t*>(p)+off,sizeof(T));
    return value;
}

bool readable(const void* p){
    const auto address=reinterpret_cast<uintptr_t>(p);
    return address>=0x10000u && address<0x0000800000000000ull;
}

// Job layouts and descriptor-key validation adapted from VI Emotes (MIT).
// https://github.com/skicarver522/VI-Emotes/blob/main/poseplug/src/plugin.cpp
// See LICENSE-VI-Emotes.txt.
uint64_t descriptorKey(uint64_t frameKey,uint64_t skeletonKey){
    constexpr uint64_t multiplier=0x9DDFEA08EB382D69ull;
    const auto first=((frameKey+0x651E95C4D06FBFB1ull)^skeletonKey)*multiplier;
    const auto second=((first>>47)^skeletonKey^first)*multiplier;
    return ((second>>47)^second)*multiplier;
}

bool readJobFrame(const void* job,Stage stage,PoseFrame& frame){
    __try {
        if(!readable(job))return false;
        const auto active=target.load();
        if(!active)return false;
        frame.channels=read<float*>(job,0x28);
        if(stage==Stage::fast){
            frame.state=read<void*>(job,0x30);
            if(frame.state!=active)return false;
            frame.records=read<const Record*>(job,0x38);
            frame.recordCount=read<int>(frame.state,0x1d4);
        }else{
            const bool cloth=stage==Stage::clothBefore || stage==Stage::clothAfter;
            const auto owner=read<const uint8_t*>(job,cloth?0x38:0x30);
            if(!readable(owner))return false;
            const auto components=read<const uint8_t*>(owner,0x98);
            if(!readable(components))return false;
            const auto componentIndex=read<uint8_t>(image,0x0ab7f600);
            const auto slot=read<uint8_t>(components,0xc0+componentIndex);
            if(slot==0xff)return false;
            const auto component=read<const uint8_t*>(components,0x10+size_t(slot)*8);
            if(!readable(component))return false;
            frame.state=read<void*>(component,0x60);
            if(frame.state!=active)return false;

            const auto descriptor=cloth?read<const uint8_t*>(job,0x30):owner+8;
            const auto holder=read<const uint8_t*>(owner,0x88);
            if(!readable(descriptor) || !readable(holder))return false;
            const auto bytes=cloth?read<uint32_t>(descriptor,0x34):read<uint16_t>(descriptor,0x34);
            if(bytes<sizeof(V) || bytes>0x100000)return false;
            frame.frameFloats=(std::min)(nativeFrameFloats,size_t(bytes)/sizeof(float));
            const auto key=descriptorKey(read<uint64_t>(descriptor,0x28),read<uint64_t>(frame.state,0x1b8));
            if(read<uint64_t>(holder,0)!=key)return false;
            const auto recordBytes=read<uint32_t>(holder,0x18);
            if(recordBytes%sizeof(Record) || recordBytes/sizeof(Record)>maxBones)return false;
            frame.recordCount=int(recordBytes/sizeof(Record));
            frame.records=reinterpret_cast<const Record*>(holder+0x20);
        }
        return frame.recordCount>0 && frame.recordCount<=maxBones && readable(frame.records) &&
               readable(frame.channels) && reinterpret_cast<uintptr_t>(frame.channels)%16==0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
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
    for(int j=0;j<skinParentCount;j++)out.skinParent[j].index=indexOf(ped,skinParents[j]);
}
int mirrorFrame(const PoseFrame& frame,Stage stage,StageWrites& writes){
    const bool fast=stage==Stage::fast;
    const unsigned groups=read<unsigned>(frame.state,0x14);
    const unsigned posed=read<unsigned>(frame.state,0x1d8);
    const auto data=read<const uint8_t*>(frame.state,0);
    if(!groups || groups>32 || (!fast && (!data || !posed || posed>maxBones)))return 10;
    unsigned total=0,used=0,primary=0;
    for(unsigned g=0;g<groups;g++){
        const auto group=read<const uint8_t*>(frame.state,0x18+8*g);
        if(!group)return 11;
        unsigned count=read<uint16_t>(group,0x6c);
        if(count>maxBones-total)return 12;
        auto rest=read<const uint8_t*>(group,0x28);
        auto parents=read<const int16_t*>(group,0x40);
        if(!g && (!parents || !rest))return 13;
        for(unsigned i=0;i<count;i++,total++){
            const int slot=fast?int(total):read<int16_t>(data,posed*0x60+0x30+total*2);
            if(!fast && slot!=-1 && slot!=int(used++))return 14;
            const bool hasRecord=!frame.recordCount || total<unsigned(frame.recordCount);
            work.slot[total]=hasRecord?slot:-1;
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
    if(!fast && used!=posed)return 16;
    const int result=mirrorStagePose(work,mapping,int(total),frame.channels,frame.records,int(primary),frame.frameFloats);
    if(result)return result;
    const int nativeRecords=frame.recordCount?frame.recordCount:int(total);
    writes=writeStagePose(work,int(total),frame.channels,frame.records,nativeRecords,frame.frameFloats);
    return 0;
}
int checkedMirror(const PoseFrame& frame,Stage stage,StageWrites& writes){
    __try {return mirrorFrame(frame,stage,writes);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 17;}
}
bool activeFor(const void* state){
    return state && state==target.load() && GetTickCount64()<deadline.load();
}
void applyStage(const PoseFrame& frame,Stage stage,bool valid){
    if(!activeFor(frame.state))return;
    auto& stats=stages[static_cast<unsigned>(stage)];
    ++stats.seen;
    if(!valid){
        ++stats.invalid;
        return;
    }
    // Serialize writes to the active skeleton, then release before the engine's job runs.
    const std::lock_guard lock(poseMutex);
    if(!activeFor(frame.state))return;
    StageWrites writes;
    const int result=checkedMirror(frame,stage,writes);
    if(result==0){
        if(writes.rotations || writes.positions || writes.scales)++stats.applied;
        stats.rotations+=writes.rotations;
        stats.skipped+=writes.skipped;
        helpers=work.helpers;
        unpaired=work.unpaired;
        skinPaired=work.skinPaired;
        skinMirrored=work.skinMirrored;
        branchMask=work.branchMask;
    }else{
        ++stats.rejected;
        failure=result;
        if(result==17)deadline=0;
    }
}
void applyJob(void* job,Stage stage){
    if(!target.load() || GetTickCount64()>=deadline.load())return;
    PoseFrame frame;
    const bool valid=readJobFrame(job,stage,frame);
    applyStage(frame,stage,valid);
}
uintptr_t pose(void* state,float* frame,const Record* records,uintptr_t defaults){
    item_probe::capture(state,frame,records);
    const bool valid=readable(frame) && readable(records) && reinterpret_cast<uintptr_t>(frame)%16==0;
    applyStage({state,frame,records},Stage::pose,valid);
    return original(state,frame,records,defaults);
}
uint8_t fastPose(void* job){
    applyJob(job,Stage::fast);
    return fastOriginal(job);
}
uint8_t expression(void* job){
    const uint8_t result=expressionOriginal(job);
    // The motion tree rebuilds the frame before the next job consumes it.
    applyJob(job,Stage::expression);
    return result;
}
uint8_t cloth(void* job){
    applyJob(job,Stage::clothBefore);
    const uint8_t result=clothOriginal(job);
    // The expression/cloth job can overwrite the muscle and roll channels.
    applyJob(job,Stage::clothAfter);
    return result;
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
        {
            const std::lock_guard lock(poseMutex);
            mapping=fresh;
            lastState=state;
            lastPed=id;
            target=state;
        }
        enabled=true;
        host.log(VISE_LOG_INFO,"[DTpose] ES9 right -> left, mapped 19 pairs");
    }
    deadline=GetTickCount64()+200;
}
void VISE_CALL tick(void*,double dt){
    item_probe::tick(host,dt,resolve,skeleton,&indexOf);
    static double elapsed=0;
    elapsed+=dt;
    if(elapsed<1)return;
    elapsed=0;
    if(enabled && GetTickCount64()>=deadline.load()){
        target=nullptr;
        enabled=false;
        host.log(VISE_LOG_INFO,"[DTpose] native animation restored");
    }
    constexpr const char* names[]={"pose","fast","expression","clothBefore","clothAfter"};
    bool sampled=false;
    char line[256];
    for(unsigned i=0;i<std::size(stages);i++){
        auto& stage=stages[i];
        const auto count=stage.seen.exchange(0);
        const auto done=stage.applied.exchange(0);
        const auto invalid=stage.invalid.exchange(0);
        const auto rejected=stage.rejected.exchange(0);
        const auto rotations=stage.rotations.exchange(0);
        const auto skipped=stage.skipped.exchange(0);
        if(!(count || done || invalid || rejected))continue;
        sampled=true;
        std::snprintf(line,sizeof line,"[DTpasses] stage=%s seen=%u applied=%u rotations=%u skippedTracks=%u invalidFrame=%u rejected=%u",
                      names[i],count,done,rotations,skipped,invalid,rejected);
        host.log(VISE_LOG_INFO,line);
    }
    const auto error=failure.load();
    if(sampled || (error && error!=17)){
        std::snprintf(line,sizeof line,"[DTskin] mode=live_stages mirrored=%u paired=%u branches=%04X armHelpers=%u unpaired=%u lastError=%u",
                      skinMirrored.load(),skinPaired.load(),branchMask.load(),helpers.load(),unpaired.load(),error);
        host.log(VISE_LOG_INFO,line);
    }
    if(error!=17){
        auto expected=error;
        failure.compare_exchange_strong(expected,0);
    }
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
    const uint8_t enqueueStart[]={0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x20};
    if(std::memcmp(base+0x526e340,resolverStart,sizeof resolverStart) ||
       std::memcmp(base+0x4e258a0,skeletonStart,sizeof skeletonStart) ||
       std::memcmp(base+0x48aa630,enqueueStart,sizeof enqueueStart))return VISE_ERR_NOT_SUPPORTED;
    image=base;
    resolve=reinterpret_cast<Resolve*>(img.base_address+0x526e340);
    skeleton=reinterpret_cast<Skeleton*>(img.base_address+0x4e258a0);
    const uint8_t poseStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x28};
    const uint8_t jobStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53};
    const uint8_t expressionStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xec};
    auto result=host.register_hook(0x4da5740,&pose,&original,&hooks[0],poseStart);
    if(result==VISE_OK)result=host.register_hook(0x48ab040,&fastPose,&fastOriginal,&hooks[1],jobStart);
    if(result==VISE_OK)result=host.register_hook(0x435ec20,&expression,&expressionOriginal,&hooks[2],expressionStart);
    if(result==VISE_OK)result=host.register_hook(0x48b0590,&cloth,&clothOriginal,&hooks[3],jobStart);
    if(result!=VISE_OK){
        for(auto handle:hooks)if(handle.id)host.unregister_hook(handle);
        return result;
    }
    if(auto st=host.subscribe_event("double_trouble:es9",&event,nullptr,&listener);st!=VISE_OK)return st;
    if(auto st=host.register_tick(&tick,nullptr,&heartbeat);st!=VISE_OK)return st;
    if(item_probe::initialize(img.base_address))
        host.log(VISE_LOG_INFO,"[DTitemCPP] read-only task and FK probe active");
    else
        host.log(VISE_LOG_WARN,"[DTitemCPP] probe unavailable for this task layout");
    host.log(VISE_LOG_INFO,"[DTpose] live pose, fast pose, expression and cloth hooks ready, waiting for ES9");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*){
    deadline=0;
    target=nullptr;
    item_probe::poseTarget=nullptr;
}
