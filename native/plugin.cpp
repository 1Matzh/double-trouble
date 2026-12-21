#define NOMINMAX
#include <windows.h>
#include <vise.hpp>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <mutex>
#include "pose.hpp"

namespace {
using namespace dt;
using Pass = uintptr_t(void*,float*,const Record*,uintptr_t);
using Job = uint8_t(void*);
using Resolve = void*(vise::NativeHandle*);
using Skeleton = void*(void*);
using FrameKey = uint64_t(uint64_t,uint64_t);
using SocketOccupied = uint8_t(uint32_t,uint32_t);
using FindEntityExtension = const void*(const void*,uint32_t);
using SetVisibilityReason = void(void*,int,bool,bool);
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
vise_handle_t hooks[5]{},listener{},displayListener{},heartbeat{};
Pass* original;
Job *fastOriginal,*expressionOriginal,*clothOriginal;
SocketOccupied* socketOriginal;
Resolve* resolve;
Skeleton* skeleton;
FrameKey* frameKey;
Resolve* resolvePhysical;
FindEntityExtension* findEntityExtension;
SetVisibilityReason* setVisibilityReason;
const uint8_t* image;
Scratch work;
Map mapping;
std::mutex poseMutex;
std::atomic<void*> target{};
std::atomic<ULONGLONG> deadline{};
std::atomic<uint32_t> activePedId{};
std::atomic<unsigned> socketQueries{},socketReserved{};
std::atomic<unsigned> helpers{},unpaired{};
std::atomic<unsigned> skinPaired{},skinMirrored{},branchMask{},failure{};
vise::NativeHandle lastPed{};
void* lastState;
bool enabled;
struct OffhandDisplay {
    vise::NativeHandle ped,weapon;
    int point{};
};
OffhandDisplay offhandDisplay;
constexpr int holsterVisibilityReason=4;
constexpr uint32_t holsterHiddenMask=~(1u<<holsterVisibilityReason);

template<class T> T read(const void* p,size_t off){
    T value;
    std::memcpy(&value,static_cast<const uint8_t*>(p)+off,sizeof(T));
    return value;
}

bool readable(const void* p){
    const auto address=reinterpret_cast<uintptr_t>(p);
    return address>=0x10000u && address<0x0000800000000000ull;
}

void* ownerSkeleton(const void* owner){
    if(!readable(owner))return nullptr;
    const auto components=read<const void*>(owner,0x98);
    if(!readable(components))return nullptr;
    const auto skeletonType=read<uint8_t>(image,0x0ab7f600);
    const auto index=read<uint8_t>(components,0xc0+skeletonType);
    if(index==0xff)return nullptr;
    const auto component=read<const void*>(components,0x10+sizeof(void*)*index);
    return readable(component)?read<void*>(component,0x60):nullptr;
}

bool bindChannels(PoseFrame& frame,const void* table,const void* layout,size_t bytes){
    if(bytes<sizeof(V) || bytes>0x100000 || !readable(table))return false;
    // Ask the same game function that validates the table in the native
    // binding path at 0x04E2ABB0. Reject a table from another outfit or LOD.
    if(read<uint64_t>(table,0)!=frameKey(read<uint64_t>(layout,0x28),read<uint64_t>(frame.state,0x1b8)))
        return false;
    const auto tableBytes=read<uint32_t>(table,0x18);
    if(tableBytes%sizeof(Record) || tableBytes/sizeof(Record)>maxBones)return false;
    frame.records=reinterpret_cast<const Record*>(static_cast<const uint8_t*>(table)+0x20);
    frame.recordCount=int(tableBytes/sizeof(Record));
    frame.frameFloats=std::min(nativeFrameFloats,bytes/sizeof(float));
    return frame.recordCount>0;
}

bool decodeJob(const void* job,Stage stage,PoseFrame& frame){
    __try {
        if(!readable(job))return false;
        const auto active=target.load();
        if(!active)return false;
        const auto channels=read<float*>(job,0x28);
        if(stage==Stage::fast){
            // The fast job takes the skeleton and records directly.
            frame.state=read<void*>(job,0x30);
            if(frame.state!=active)return false;
            frame.records=read<const Record*>(job,0x38);
            frame.recordCount=read<int>(frame.state,0x1d4);
        }else{
            // 0x048B05CC receives an explicit layout. At 0x0435EC6D
            // the motion tree instead gets its embedded layout at owner+8.
            const bool expression=stage==Stage::expression;
            const auto owner=read<const uint8_t*>(job,expression?0x30:0x38);
            frame.state=ownerSkeleton(owner);
            if(frame.state!=active)return false;
            const auto layout=expression?owner+8:read<const uint8_t*>(job,0x30);
            if(!readable(layout))return false;
            const size_t bytes=expression?read<uint16_t>(layout,0x34):read<uint32_t>(layout,0x34);
            if(!bindChannels(frame,read<const void*>(owner,0x88),layout,bytes))return false;
        }
        frame.channels=channels;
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
    for(int j=0;j<3;j++)out.anchor[j]=indexOf(ped,anchors[j]);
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
    const bool valid=decodeJob(job,stage,frame);
    applyStage(frame,stage,valid);
}
uintptr_t pose(void* state,float* frame,const Record* records,uintptr_t defaults){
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
uint8_t socketOccupied(uint32_t entityId,uint32_t socket){
    const uint8_t occupied=socketOriginal(entityId,socket);
    constexpr uint32_t leftHandSocket=0xC9843C43;
    if(socket!=leftHandSocket || !entityId || entityId!=activePedId.load() ||
       GetTickCount64()>=deadline.load())return occupied;
    ++socketQueries;
    // Report a temporary reservation without publishing a carriable handle.
    // The game's real occupant always takes precedence.
    if(occupied)return occupied;
    ++socketReserved;
    return 1;
}

vise::NativeHandle weaponAt(vise::NativeHandle ped,int point){
    vise::NativeCall call;
    call.push_handle(ped);
    call.push_i32(point);
    if(host.invoke_native(0x650F4A03C4C6F56Cull,call)!=VISE_OK)return {};
    return call.return_handle();
}

bool storedAt(const OffhandDisplay& display){
    return display.weapon.valid() && weaponAt(display.ped,display.point)==display.weapon &&
        weaponAt(display.ped,0)!=display.weapon && weaponAt(display.ped,1)!=display.weapon;
}

bool applyOffhandVisibility(vise::NativeHandle weapon,bool show){
    __try {
        auto object=resolvePhysical(&weapon);
        if(!object || read<uint8_t>(object,0x30)!=4)return false;
        if(!show){
            setVisibilityReason(object,holsterVisibilityReason,false,true);
            return true;
        }
        const auto extensionId=read<uint32_t>(image,0x92ab4d4);
        if(extensionId>0x3d)return false;
        auto extension=findEntityExtension(static_cast<uint8_t*>(object)+0x10,extensionId);
        const auto mask=extension?read<uint32_t>(extension,8):~0u;
        // The game combines several independent visibility conditions. Only
        // lift the holster condition when it is the sole reason for hiding.
        if(mask!=holsterHiddenMask){
            char line[112];
            std::snprintf(line,sizeof line,"[DTdisplay] left ES9 visibility mask=%08X, visible=%u",mask,
                          unsigned(read<uint8_t>(object,0x34)&1));
            host.log(VISE_LOG_INFO,line);
            return false;
        }
        setVisibilityReason(object,holsterVisibilityReason,true,true);
        const bool visible=(read<uint8_t>(object,0x34)&1)!=0;
        host.log(VISE_LOG_INFO,visible?"[DTdisplay] left ES9 holster visibility enabled":
                                       "[DTdisplay] left ES9 is still hidden after enabling holster visibility");
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){
        host.log(VISE_LOG_WARN,"[DTdisplay] visibility query unavailable");
        return false;
    }
}

void restoreOffhandVisibility(){
    const auto previous=offhandDisplay;
    offhandDisplay={};
    if(previous.ped.valid() && storedAt(previous))applyOffhandVisibility(previous.weapon,false);
}

void VISE_CALL displayEvent(void*,vise_str_view_t,vise_str_view_t payload){
    if(!setVisibilityReason || payload.len!=1 || !payload.data || (payload.data[0]!='2' && payload.data[0]!='3'))return;
    if(!enabled || GetTickCount64()>=deadline.load())return;
    const int point=payload.data[0]-'0';
    const OffhandDisplay display{lastPed,weaponAt(lastPed,point),point};
    if(!storedAt(display))return;
    vise::NativeCall call;
    call.push_handle(display.weapon);
    if(host.invoke_native(0xCBF8B37FBB89EB79ull,call)!=VISE_OK || call.return_u32()!=0x362C337E)return;
    if(offhandDisplay.ped!=display.ped || offhandDisplay.weapon!=display.weapon || offhandDisplay.point!=point)
        restoreOffhandVisibility();
    if(applyOffhandVisibility(display.weapon,true))offhandDisplay=display;
}

void* resolveState(vise::NativeHandle id,uint32_t& entityId){
    __try {
        void* p=resolve(&id);
        if(!p)return nullptr;
        entityId=read<uint32_t>(p,0x9c);
        return skeleton(p);
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
void VISE_CALL event(void*,vise_str_view_t,vise_str_view_t payload){
    std::string_view mode(payload.data?payload.data:"",payload.len);
    if(mode!="true"){
        deadline=0;
        restoreOffhandVisibility();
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
    uint32_t entityId=0;
    void* state=resolveState(id,entityId);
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
    activePedId=entityId;
    deadline=GetTickCount64()+200;
}
void VISE_CALL tick(void*,double dt){
    static double elapsed=0;
    elapsed+=dt;
    if(elapsed<1)return;
    elapsed=0;
    if(enabled && GetTickCount64()>=deadline.load()){
        restoreOffhandVisibility();
        target=nullptr;
        activePedId=0;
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
    const auto queries=socketQueries.exchange(0);
    const auto reserved=socketReserved.exchange(0);
    if(queries || sampled){
        std::snprintf(line,sizeof line,"[DThand] leftSocketQueries=%u modReservation=%u",queries,reserved);
        host.log(VISE_LOG_INFO,line);
    }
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
    const uint8_t frameKeyStart[]={0x49,0xB8,0xB1,0xBF,0x6F,0xD0,0xC4,0x95,0x1E,0x65,0x49,0x01,0xC8};
    if(std::memcmp(base+0x526e340,resolverStart,sizeof resolverStart) ||
       std::memcmp(base+0x4e258a0,skeletonStart,sizeof skeletonStart) ||
       std::memcmp(base+0x48aa630,enqueueStart,sizeof enqueueStart)){
        host.log(VISE_LOG_WARN,"[DTpose] skeleton layout signature mismatch");
        return VISE_ERR_NOT_SUPPORTED;
    }
    if(std::memcmp(base+0x4e2ac50,frameKeyStart,sizeof frameKeyStart)){
        host.log(VISE_LOG_WARN,"[DTpose] frame-binding signature mismatch");
        return VISE_ERR_NOT_SUPPORTED;
    }
    image=base;
    resolve=reinterpret_cast<Resolve*>(img.base_address+0x526e340);
    skeleton=reinterpret_cast<Skeleton*>(img.base_address+0x4e258a0);
    frameKey=reinterpret_cast<FrameKey*>(img.base_address+0x4e2ac50);
    const uint8_t poseStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x28};
    const uint8_t jobStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53};
    const uint8_t expressionStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xec};
    const uint8_t socketStart[]={0x56,0x48,0x83,0xEC,0x20,0x89,0xD6};
    auto result=host.register_hook(0x4da5740,&pose,&original,&hooks[0],poseStart);
    if(result==VISE_OK)result=host.register_hook(0x48ab040,&fastPose,&fastOriginal,&hooks[1],jobStart);
    if(result==VISE_OK)result=host.register_hook(0x435ec20,&expression,&expressionOriginal,&hooks[2],expressionStart);
    if(result==VISE_OK)result=host.register_hook(0x48b0590,&cloth,&clothOriginal,&hooks[3],jobStart);
    if(result!=VISE_OK){
        for(auto handle:hooks)if(handle.id)host.unregister_hook(handle);
        return result;
    }
    // The left socket experiment is independent of the established pose path.
    const auto socketStatus=host.register_hook(0x180ee80,&socketOccupied,&socketOriginal,&hooks[4],socketStart);
    if(socketStatus!=VISE_OK){
        char line[112];
        std::snprintf(line,sizeof line,"[DThand] left socket hook unavailable (%d)",int(socketStatus));
        host.log(VISE_LOG_WARN,line);
    }else{
        host.log(VISE_LOG_INFO,"[DThand] left socket hook ready");
    }
    const uint8_t physicalStart[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x56,0x71,0x0e,0x00};
    const uint8_t extensionStart[]={0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x89,0xd6};
    const uint8_t reasonStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x20};
    const uint8_t extensionIdLoad[]={0x8b,0x15,0xf0,0x17,0x79,0x08};
    if(!std::memcmp(base+0x350170,physicalStart,sizeof physicalStart) &&
       !std::memcmp(base+0x4e8f440,extensionStart,sizeof extensionStart) &&
       !std::memcmp(base+0xba2f00,reasonStart,sizeof reasonStart) &&
       !std::memcmp(base+0xb19cde,extensionIdLoad,sizeof extensionIdLoad) &&
       host.subscribe_event("double_trouble:es9:display",&displayEvent,nullptr,&displayListener)==VISE_OK){
        resolvePhysical=reinterpret_cast<Resolve*>(img.base_address+0x350170);
        findEntityExtension=reinterpret_cast<FindEntityExtension*>(img.base_address+0x4e8f440);
        setVisibilityReason=reinterpret_cast<SetVisibilityReason*>(img.base_address+0xba2f00);
        host.log(VISE_LOG_INFO,"[DTdisplay] left ES9 visibility ready");
    }
    if(auto st=host.subscribe_event("double_trouble:es9",&event,nullptr,&listener);st!=VISE_OK)return st;
    if(auto st=host.register_tick(&tick,nullptr,&heartbeat);st!=VISE_OK)return st;
    host.log(VISE_LOG_INFO,"[DTpose] live pose, fast pose, expression and cloth hooks ready, waiting for ES9");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*){
    deadline=0;
    target=nullptr;
    activePedId=0;
}
