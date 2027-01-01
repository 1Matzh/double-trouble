// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <vise.hpp>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <mutex>
#include "aim.hpp"
#include "grip.hpp"
#include "shot.hpp"
#include "wheel_footer.hpp"

namespace {
using namespace dt;
using Pass = uintptr_t(void*,float*,const Record*,uintptr_t);
using Job = uint8_t(void*);
using Resolve = void*(vise::NativeHandle*);
using Skeleton = void*(void*);
using FrameKey = uint64_t(uint64_t,uint64_t);
using SocketOccupied = uint8_t(uint32_t,uint32_t);
using UpdateWeaponHands = void(void*,const void*,void*);
using SetWeaponHandTimer = void(void*,int,float,int);
using CarryForWeaponStance = uint8_t(uint32_t,int);
using ReadWeaponHandControls = void(uint32_t,float*,float*);
using GetWeaponState = void*(uint32_t);
using RefreshWeaponStance = uint8_t(void* const*);
using GetPedMotion = const void*(uint32_t);
using HandTimerActive = uint8_t(const void*,int);
using HasSpecialCarry = uint8_t(uint32_t);
using SetVisibilityReason = void(void*,int,bool,bool);
using FinishWeapon = void(const void*,int,void*);
using HudScreenVisible = bool(const void*,uint16_t,uint32_t);
struct WeaponCreation;
struct WeaponCreationCallback;
struct WeaponCreationPredicate;
using MakeWeapon = int(const WeaponCreation*,int,WeaponCreationCallback*,WeaponCreationPredicate*);
using GetScriptOwner = void(int*);
using ExportEntity = void(void*,vise::NativeHandle*,int);
using DeleteWeaponObject = void(void*,bool);
using UiFieldChanged = void(void*);
using DispatchShot = uint8_t(void*,const ShotArgs*,void**,uint32_t);
using WeaponComponent = const void*(uint32_t);
using ReadChildAnchor = bool(GripFrame*,const void*,bool);
using TransformPoint = void(V*,const vise::NativeHandle*,const V*);
using SetWeaponClip = void(void*,int,int);
using AdvanceWeaponAction = void(void*,const void*,uint32_t);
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
vise_handle_t hooks[5]{},listener{},replicaListener{},replicaHook{},wheelHook{},footerHook{},footerListener{},barrelListener{},heartbeat{};
vise_handle_t shotHook{};
vise_handle_t oneHandHook{};
vise_handle_t carryStanceHook{};
vise_handle_t loweredControlsHook{};
Pass* original;
Job *fastOriginal,*expressionOriginal,*clothOriginal;
SocketOccupied* socketOriginal;
UpdateWeaponHands* updateWeaponHandsOriginal;
SetWeaponHandTimer* setWeaponHandTimer;
CarryForWeaponStance* carryForWeaponStanceOriginal;
ReadWeaponHandControls* readWeaponHandControlsOriginal;
GetWeaponState* getWeaponState;
RefreshWeaponStance* refreshWeaponStance;
GetPedMotion* getPedMotion;
HandTimerActive* handTimerActive;
HasSpecialCarry* hasSpecialCarry;
Resolve *resolve,*resolvePhysical,*resolveDrawable;
Skeleton* skeleton;
FrameKey* frameKey;
SetVisibilityReason* setVisibilityReason;
SetVisibilityReason* setEntityVisibilityReason;
FinishWeapon* finishWeaponOriginal;
MakeWeapon* makeWeapon;
GetScriptOwner* getScriptOwner;
ExportEntity* exportEntity;
DeleteWeaponObject* deleteWeaponObject;
HudScreenVisible* hudScreenVisible;
UiFieldChanged* uiFieldChangedOriginal;
DispatchShot* dispatchShotOriginal;
WeaponComponent* weaponComponent;
WeaponComponent* physicalAttachment;
ReadChildAnchor* readChildAnchor;
TransformPoint *toWeaponLocal,*fromWeaponLocal;
SetWeaponClip* setWeaponClip;
AdvanceWeaponAction* advanceWeaponAction;
const uint32_t* weaponClock;
std::atomic<int> observedWheelState{-1};
WheelFooter wheelFooter;
WheelFooter::Refresh* refreshFooterOriginal;
const uint8_t* image;
Scratch work;
Map mapping;
AimBlend aimBlend;
AimPose aimPose;
V leftBarrel;
std::mutex poseMutex;
std::atomic<void*> target{};
std::atomic<ULONGLONG> deadline{};
std::atomic<bool> activeAim{};
std::atomic<uint32_t> activePedId{};
std::atomic<uint32_t> oneHandPedId{};
std::atomic<uint32_t> pendingStanceRestore{};
std::atomic<unsigned> socketQueries{},socketReserved{};
std::atomic<unsigned> oneHandQueries{},oneHandOverrides{};
std::atomic<unsigned> carryStanceOverrides{};
std::atomic<uint32_t> oneHandProbePedId{};
std::atomic<unsigned> loweredControlReads{},loweredControlUnbound{},loweredControlOverrides{};
std::atomic<unsigned> helpers{},unpaired{};
std::atomic<unsigned> skinPaired{},skinMirrored{},branchMask{},failure{};
std::atomic<unsigned> aimSamples{},aimReleaseSamples{},aimClearanceSamples{};
enum class LeftShot { projectile, accepted, request, source, replica, geometry, magazine, refused, fault, count };
std::atomic<unsigned> leftShotCounts[static_cast<unsigned>(LeftShot::count)]{};
std::atomic<unsigned> replicaClipSyncs{},replicaReady{};
std::atomic<int> lastStockClip{-1},lastReplicaClip{-1},lastReplicaAction{-1};
std::atomic<bool> stockAnimationController{},replicaAnimationController{};
std::atomic<bool> leftFireDisabled{};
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

constexpr unsigned maxWeaponBones=128;
constexpr unsigned maxWeaponGroups=8;
struct WeaponPose {
    Tr transforms[maxWeaponBones*2+1];
    int16_t slots[maxWeaponBones];
    const void* groups[maxWeaponGroups];
    unsigned bones{},posed{},groupCount{};
    ULONGLONG time{};
};
std::mutex weaponPoseMutex;
std::atomic<void*> rightWeaponPose{},leftWeaponPose{};
std::atomic<ULONGLONG> weaponPoseUntil{};
std::atomic<unsigned> weaponPoseShots{},weaponPoseBound{},weaponPoseReads{},weaponPosePasses{},weaponPoseCopies{},weaponPoseRejected{};
std::atomic<unsigned> weaponPoseBones{};
WeaponPose weaponPose;

void* drawableSkeleton(vise::NativeHandle handle){
    __try {
        if(!resolveDrawable)return nullptr;
        const auto object=resolveDrawable(&handle);
        if(!object)return nullptr;
        const auto* table=read<const void*>(object,0);
        // This virtual is also used by GET_LAST_DRAWN_POSITION_OF_ENTITY_BONE.
        const auto get=read<Skeleton*>(table,0xa8);
        return get?get(object):nullptr;
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}

void armWeaponPose(vise::NativeHandle right,vise::NativeHandle left){
    ++weaponPoseShots;
    auto* rightState=drawableSkeleton(right);
    auto* leftState=drawableSkeleton(left);
    const std::scoped_lock lock(weaponPoseMutex);
    if(rightWeaponPose!=rightState || leftWeaponPose!=leftState)weaponPose.time=0;
    if(!rightState || !leftState || rightState==leftState){
        weaponPoseUntil=0;
        return;
    }
    rightWeaponPose=rightState;
    leftWeaponPose=leftState;
    weaponPoseUntil=GetTickCount64()+300;
    ++weaponPoseBound;
}

int transferWeaponPose(void* state,ULONGLONG now,bool source){
    __try {
        const auto posed=read<unsigned>(state,0x1d8),bones=read<unsigned>(state,0x1d4);
        const auto groupCount=read<unsigned>(state,0x14);
        auto* transforms=read<Tr*>(state,0);
        if(!transforms || posed<2 || posed>bones || bones>maxWeaponBones ||
           !groupCount || groupCount>maxWeaponGroups)return -1;
        const unsigned transformCount=2*posed+1;
        const auto* slots=reinterpret_cast<const int16_t*>(transforms+transformCount);
        const auto* groups=static_cast<const uint8_t*>(state)+0x18;
        if(source){
            std::memcpy(weaponPose.transforms,transforms,transformCount*sizeof(Tr));
            std::memcpy(weaponPose.slots,slots,bones*sizeof(*slots));
            std::memcpy(weaponPose.groups,groups,groupCount*sizeof(void*));
            weaponPose.bones=bones;
            weaponPose.posed=posed;
            weaponPose.groupCount=groupCount;
            weaponPose.time=now;
            return 0;
        }
        if(!weaponPose.time || now-weaponPose.time>50 || weaponPose.bones!=bones ||
           weaponPose.posed!=posed || weaponPose.groupCount!=groupCount ||
           std::memcmp(groups,weaponPose.groups,groupCount*sizeof(void*)) ||
           std::memcmp(slots,weaponPose.slots,bones*sizeof(*slots)) || slots[0]!=0)return -1;
        return copyWeaponMechanism(weaponPose.transforms,transforms,posed);
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}

void updateWeaponPose(void* state){
    if(!state || (state!=rightWeaponPose.load() && state!=leftWeaponPose.load()))return;
    const auto now=GetTickCount64();
    if(now>=weaponPoseUntil.load() || now>=deadline.load())return;
    const std::scoped_lock lock(weaponPoseMutex);
    if(now>=weaponPoseUntil.load())return;
    if(state==rightWeaponPose.load()){
        if(transferWeaponPose(state,GetTickCount64(),true)>=0)++weaponPoseReads;
        else weaponPose.time=0;
    }else if(state==leftWeaponPose.load()){
        ++weaponPosePasses;
        const int bones=transferWeaponPose(state,GetTickCount64(),false);
        if(bones<0)++weaponPoseRejected;
        if(bones>0){
            ++weaponPoseCopies;
            weaponPoseBones+=bones;
        }
    }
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
    const auto now=GetTickCount64();
    const bool aiming=activeAim.load(),evaluate=stage==Stage::pose || fast;
    if(evaluate){
        aimBlend.update(aiming,now);
        aimPose=solveLeftAim(work,mapping,leftBarrel,aimBlend.weight(),aimBlend.clearanceWeight(now));
    }
    // Reuse the full-pose correction during jobs that evaluate sparse tracks.
    if(now-aimBlend.lastPose<=100 && aimPose.active() && rotateArm(work,mapping.left[1],aimPose.rotation) && evaluate){
        if(aiming)++aimSamples;
        else ++aimReleaseSamples;
        if(aimPose.limited)++aimClearanceSamples;
    }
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
    const auto result=original(state,frame,records,defaults);
    updateWeaponPose(state);
    return result;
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

void updateWeaponHands(void* weaponState,const void* ped,void* context){
    updateWeaponHandsOriginal(weaponState,ped,context);
    const auto player=oneHandPedId.load();
    if(!player || !ped || !weaponState || GetTickCount64()>=deadline.load()
        || read<uint32_t>(ped,0x9c)!=player)return;
    ++oneHandQueries;
    // Match the native carry check's action gate and left-hand timer arguments.
    const auto weaponAction=read<uint8_t>(weaponState,0x1626);
    if((weaponAction&0x60) && !(weaponAction&0x80))return;
    setWeaponHandTimer(weaponState,1,.1f,1);
    ++oneHandOverrides;
}

uint8_t carryForWeaponStance(uint32_t entityId,int query){
    const auto* resume=static_cast<const uint8_t*>(_ReturnAddress());
    const auto occupied=carryForWeaponStanceOriginal(entityId,query);
    // These callers select the weapon stance. Other calls query actual carried items.
    if(occupied || query!=0 || (resume!=image+0xf4088b && resume!=image+0x2dc6508)
        || !entityId || entityId!=oneHandPedId.load() || GetTickCount64()>=deadline.load())return occupied;
    ++carryStanceOverrides;
    return 1;
}

void readWeaponHandControls(uint32_t entityId,float* control,float* otherControl){
    const auto* resume=static_cast<const uint8_t*>(_ReturnAddress());
    readWeaponHandControlsOriginal(entityId,control,otherControl);
    if(resume!=image+0xbceafe || !control || !entityId)return;
    const bool dual=entityId==oneHandPedId.load() && GetTickCount64()<deadline.load();
    if(!dual && entityId!=oneHandProbePedId.load())return;
    const auto* motion=getPedMotion(entityId);
    if(!motion)return;
    const auto* task=read<const void*>(motion,0x1eb0);
    constexpr uint32_t loweredWeaponMotion=0x981f195b;
    if(!task || read<uint32_t>(task,0xe8)!=loweredWeaponMotion)return;
    ++loweredControlReads;
    if(*control<0.f){
        ++loweredControlUnbound;
        return;
    }
    // The native controller leaves this control unbound with an item in
    // the left hand. Use the same sentinel before it builds the lowered pose.
    if(dual){
        *control=-1.f;
        ++loweredControlOverrides;
    }
}

void refreshStance(uint32_t entityId){
    if(!entityId || !carryStanceHook.id || !getWeaponState || !refreshWeaponStance)return;
    __try {
        auto* state=getWeaponState(entityId);
        if(!state)return;
        const auto* ped=reinterpret_cast<const void*>(read<uintptr_t>(state,8)&~uintptr_t{15});
        if(ped && read<uint32_t>(ped,0x9c)==entityId)refreshWeaponStance(&state);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

void stopOneHandStance(){
    if(const auto previous=oneHandPedId.exchange(0);previous && carryStanceHook.id)
        pendingStanceRestore=previous;
}

vise::NativeHandle weaponAt(vise::NativeHandle ped,int point){
    vise::NativeCall call;
    call.push_handle(ped);
    call.push_i32(point);
    if(host.invoke_native(0x650F4A03C4C6F56Cull,call)!=VISE_OK)return {};
    return call.return_handle();
}

uint32_t selectedWeapon(vise::NativeHandle ped){
    vise::NativeCall call;
    call.push_handle(ped);
    return host.invoke_native(0xA8FED2547BDA3A0Full,call)==VISE_OK?call.return_u32():0;
}

uint32_t weaponType(vise::NativeHandle weapon){
    vise::NativeCall call;
    call.push_handle(weapon);
    return host.invoke_native(0xCBF8B37FBB89EB79ull,call)==VISE_OK?call.return_u32():0;
}

bool weaponGuid(vise::NativeHandle ped,int point,vise::NativeHandle& guid){
    vise::NativeCall call;
    call.push_handle(ped);
    call.push_u64(reinterpret_cast<uintptr_t>(&guid));
    call.push_i32(point);
    call.push_u32(0);
    return host.invoke_native(0xA71ADD9A96D61DDEull,call)==VISE_OK && call.return_u32() && guid.lo && guid.hi;
}

uint64_t weaponModel(vise::NativeHandle weapon){
    vise::NativeCall call;
    call.push_handle(weapon);
    return host.invoke_native(0x6DEF2C9A2589560Cull,call)==VISE_OK?call.return_u64():0;
}

struct ReplicaRequest {
    vise::NativeHandle ped,source,guid;
    uint32_t type{},generation{};
};

bool bonePoint(vise::NativeHandle ped,uint32_t bone,vise::Vec3 offset,V& point){
    vise::NativeCall call;
    call.push_handle(ped);
    call.push_u32(bone);
    call.push_vec3(offset);
    if(host.invoke_native(0xBF1794B1E83F8039ull,call)!=VISE_OK || call.ctx.return_count<2)return false;
    const auto result=call.return_vec3();
    point={result.x,result.y,result.z,0};
    return true;
}

bool boneGripFrame(vise::NativeHandle ped,uint32_t bone,GripFrame& frame){
    if(!bonePoint(ped,bone,{},frame.origin))return false;
    constexpr vise::Vec3 axes[]={{1,0,0},{0,1,0},{0,0,1}};
    for(int i=0;i<3;i++){
        V point{};
        if(!bonePoint(ped,bone,axes[i],point))return false;
        frame.axis[i]=sub(point,frame.origin);
    }
    return true;
}

bool stockGripMount(const ReplicaRequest& request,GripMount& mount){
    if(!physicalAttachment || !readChildAnchor)return false;
    __try {
        auto ped=request.ped,weapon=request.source;
        const auto parent=resolve(&ped);
        const auto source=resolvePhysical(&weapon);
        if(!parent || !source)return false;
        const auto record=physicalAttachment(read<uint32_t>(source,0x9c));
        if(!record || read<const void*>(record,0x10)!=parent)return false;
        const int parentBone=read<int16_t>(record,0x148);
        const int childBone=read<int16_t>(record,0x14a);
        if(parentBone<0 || childBone<0 || parentBone!=indexOf(ped,"wh_r_hand"))return false;

        // The observed stock sidearm linkage aligns the two bones directly.
        // An extra parent offset needs a different composition.
        const auto offset=read<V>(record,0x50), rotation=read<V>(record,0x60);
        if(!(dot(offset,offset)<1e-8f && dot(rotation,rotation)<1e-8f &&
             std::abs(std::abs(rotation.w)-1.f)<1e-4f))return false;

        GripFrame wrist{},socket{},child{};
        return readChildAnchor(&child,source,false) &&
               boneGripFrame(ped,tag("skel_r_hand"),wrist) &&
               boneGripFrame(ped,tag("wh_r_hand"),socket) && mirroredGripMount(wrist,socket,child,mount);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

struct alignas(16) WeaponCreation {
    vise::NativeHandle ped;
    uint64_t directWeapon{},variant{};
    const void* components{};
    vise::NativeHandle guid;
    uint64_t padding{};
    float position[4]{},rotation[4]{};
    int rotationOrder=2;
    uint8_t options[0x2c]{};
};
static_assert(offsetof(WeaponCreation,guid)==0x28 && offsetof(WeaponCreation,position)==0x40 &&
              offsetof(WeaponCreation,rotationOrder)==0x60 && sizeof(WeaponCreation)==0x90);

struct alignas(16) WeaponCreationCallback {
    ReplicaRequest context;
    uint8_t padding[0x50-sizeof(ReplicaRequest)]{};
    void (*complete)(const ReplicaRequest*,int,void*);
    void (*copy)(ReplicaRequest*,const ReplicaRequest*);
    void (*destroy)(ReplicaRequest*){};
    uint8_t trailingPadding[8]{};
};
static_assert(offsetof(WeaponCreationCallback,complete)==0x50 &&
              offsetof(WeaponCreationCallback,copy)==0x58 && offsetof(WeaponCreationCallback,destroy)==0x60 &&
              sizeof(WeaponCreationCallback)==0x70);

struct alignas(16) WeaponCreationPredicate {
    uint8_t storage[0x70]{};
};

constexpr int holsterVisibilityReason=4;
// Keep the temporary carry override separate from the game's holster visibility.
constexpr int dualWieldCarryVisibilityReason=31;
std::mutex replicaMutex;
ReplicaRequest desired,completed;
vise::NativeHandle replica,completedObject;
bool streaming{},completionPending{},longarmDraw{};
GripCapture gripCapture;
ULONGLONG retryAfter{};
vise::NativeHandle concealedCarry,carryPed;
int carryHandBones[3]{-1,-1,-1};
ULONGLONG nextCarryCheck{};

bool carryVisibility(vise::NativeHandle handle,bool visible){
    if(!handle.valid() || !setEntityVisibilityReason)return false;
    __try {
        if(auto object=resolvePhysical(&handle)){
            setEntityVisibilityReason(object,dualWieldCarryVisibilityReason,visible,true);
            return true;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return false;
}

void restoreStockCarry(){
    if(carryVisibility(concealedCarry,true))
        host.log(VISE_LOG_INFO,"[DTcarry] stock longarm visibility restored");
    concealedCarry={};
    nextCarryCheck=0;
}

bool carriesLongarm(uint32_t spec){
    if(!spec)return false;
    const auto matches=[spec](uint64_t native){
        vise::NativeCall call;
        call.push_u32(spec);
        return host.invoke_native(native,call)==VISE_OK && call.return_bool();
    };
    return matches(0xDCA728E5A6798C28ull) && !matches(0x0F57373710CB6546ull)
        && matches(0x114246A28FA41D68ull);
}

bool attachedToCarryHand(const void* ped,vise::NativeHandle weapon){
    if(!physicalAttachment || !ped)return false;
    __try {
        const auto* object=resolvePhysical(&weapon);
        if(!object)return false;
        const auto* record=physicalAttachment(read<uint32_t>(object,0x9c));
        if(!record || read<const void*>(record,0x10)!=ped)return false;
        const int bone=read<int16_t>(record,0x148);
        return bone>=0 && std::find(std::begin(carryHandBones),std::end(carryHandBones),bone)!=std::end(carryHandBones);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

void refreshStockCarry(vise::NativeHandle ped,ULONGLONG now){
    if(!setEntityVisibilityReason || now<nextCarryCheck)return;
    if(carryPed!=ped){
        carryPed=ped;
        carryHandBones[0]=indexOf(ped,"wh_l_hand");
        carryHandBones[1]=indexOf(ped,"skel_l_hand");
        carryHandBones[2]=indexOf(ped,"ik_l_hand");
    }
    vise::NativeCall leftHand;
    leftHand.push_handle(ped);
    const auto left=host.invoke_native(0xECDA45FE2912BC38ull,leftHand)==VISE_OK
        ?leftHand.return_handle():vise::NativeHandle{};
    const auto* parent=resolve(&ped);
    vise::NativeHandle held;
    uint32_t spec{};
    for(const auto point:{1,9,10}){
        const auto candidate=weaponAt(ped,point);
        if(!candidate.valid() || candidate==desired.source || candidate==replica)continue;
        if(candidate!=left && !attachedToCarryHand(parent,candidate))continue;
        spec=weaponType(candidate);
        if(carriesLongarm(spec)){
            held=candidate;
            break;
        }
    }
    if(held!=concealedCarry){
        restoreStockCarry();
        if(carryVisibility(held,false)){
            concealedCarry=held;
            char line[112];
            std::snprintf(line,sizeof line,"[DTcarry] stock longarm %08X hidden while Dual Wield uses the left hand",spec);
            host.log(VISE_LOG_INFO,line);
        }
    }
    nextCarryCheck=now+80;
}

struct ShotBinding {
    vise::NativeHandle right,left;
    const void* owner{};
};
std::mutex shotMutex;
ShotBinding shotBinding;
std::atomic<const void*> shotOwner{};
thread_local bool emittingLeftShot=false;

void bindShots(const ReplicaRequest& request,vise::NativeHandle left){
    if(!shotHook.id)return;
    auto ped=request.ped;
    const std::scoped_lock lock(shotMutex);
    shotBinding={request.source,left,resolve(&ped)};
    shotOwner=shotBinding.owner;
}

void armBoundWeaponPose(const ShotBinding& binding){
    const std::scoped_lock lock(shotMutex);
    if(binding.owner==shotBinding.owner && binding.right==shotBinding.right && binding.left==shotBinding.left)
        armWeaponPose(binding.right,binding.left);
}

void* weaponRuntime(void* physical){
    if(!physical)return nullptr;
    const auto* component=weaponComponent(read<uint32_t>(physical,0x9c));
    return component?read<void*>(component,0x1f08):nullptr;
}

const uint8_t* activeClip(const void* weapon){
    if(!(read<uint8_t>(weapon,0x11cb)&2))return nullptr;
    const auto selected=read<uint32_t>(weapon,0x338);
    if(selected>=read<uint16_t>(weapon,0x330))return nullptr;
    const auto* slots=read<const uint8_t*>(weapon,0x328);
    return slots?slots+selected*0x14:nullptr;
}

LeftShot dispatchLeft(const ShotBinding& binding,void* weapon,const ShotArgs& right,uint32_t projectileType){
    __try {
        if(!canCopyShot(right,binding.owner))return LeftShot::request;
        if(!usableShotPoint(*right.muzzle) || !usableShotPoint(*right.destination))return LeftShot::geometry;
        auto rightHandle=binding.right,leftHandle=binding.left;
        void* const rightPhysical=resolvePhysical(&rightHandle);
        if(!rightPhysical || weaponRuntime(rightPhysical)!=weapon)return LeftShot::source;
        void* const leftPhysical=resolvePhysical(&leftHandle);
        if(!leftPhysical || leftPhysical==rightPhysical)return LeftShot::replica;
        void* const leftWeapon=weaponRuntime(leftPhysical);
        if(!leftWeapon || leftWeapon==weapon || read<uint32_t>(leftWeapon,0x10)!=read<uint32_t>(weapon,0x10) ||
           read<uint32_t>(leftWeapon,0x14)!=read<uint32_t>(weapon,0x14))return LeftShot::replica;
        // Transfer the engine's muzzle point through the two identical model
        // spaces and retain the stock direction from the replica's muzzle.
        alignas(16) V local{},muzzle{},destination{};
        toWeaponLocal(&local,&rightHandle,right.muzzle);
        fromWeaponLocal(&muzzle,&leftHandle,&local);
        if(!parallelLeftDestination(*right.muzzle,muzzle,*right.destination,local,destination))return LeftShot::geometry;
        ShotArgs left=right;
        left.launchTransform=nullptr;
        left.targetEntity=nullptr;
        left.muzzle=&muzzle;
        left.destination=&destination;

        const auto* rightClip=activeClip(weapon);
        const int stockRounds=rightClip?read<int>(rightClip,0xc):-1;
        lastStockClip=stockRounds;
        const auto* leftClip=activeClip(leftWeapon);
        const auto leftAmmoOwner=read<const void*>(leftWeapon,0x348);
        if(stockRounds<0 || !leftClip || read<const void*>(leftWeapon,0x340)!=leftPhysical ||
           read<const void*>(leftWeapon,0x328)==read<const void*>(weapon,0x328) ||
           (leftAmmoOwner && leftAmmoOwner==read<const void*>(weapon,0x348)))return LeftShot::magazine;

        // The stock trigger authorizes exactly one replay, including a last
        // round that the right weapon may already have removed from its clip.
        const int replicaCapacity=read<int>(leftWeapon,0x11a0);
        if(replicaCapacity<=0)return LeftShot::magazine;
        const int replayRounds=std::clamp(stockRounds,1,replicaCapacity);
        if(read<int>(leftClip,0xc)!=replayRounds){
            setWeaponClip(leftWeapon,replayRounds,-1);
            const auto* syncedClip=activeClip(leftWeapon);
            if(!syncedClip || read<int>(syncedClip,0xc)!=replayRounds)return LeftShot::magazine;
            ++replicaClipSyncs;
        }

        // Like the equipped weapon, the replica must run its action clock
        // before the dispatcher checks whether it can fire again.
        const auto previousAction=read<uint8_t>(leftWeapon,0x1058);
        advanceWeaponAction(leftWeapon,nullptr,*weaponClock);
        if(previousAction && !read<uint8_t>(leftWeapon,0x1058))++replicaReady;

        // Replay the shot downstream of the stock trigger and clip accounting.
        emittingLeftShot=true;
        void* spawned{};
        const auto accepted=dispatchShotOriginal(leftWeapon,&left,&spawned,projectileType);
        emittingLeftShot=false;
        const auto* currentClip=activeClip(leftWeapon);
        lastReplicaClip=currentClip?read<int>(currentClip,0xc):-1;
        lastReplicaAction=read<uint8_t>(leftWeapon,0x1058);
        stockAnimationController=read<const void*>(weapon,0x780)!=nullptr;
        replicaAnimationController=read<const void*>(leftWeapon,0x780)!=nullptr;
        if(!accepted)return LeftShot::refused;
        // Pair the two rendered mechanism poses only after a confirmed left shot.
        armBoundWeaponPose(binding);
        return spawned?LeftShot::projectile:LeftShot::accepted;
    }__except(EXCEPTION_EXECUTE_HANDLER){
        emittingLeftShot=false;
        leftFireDisabled=true;
        return LeftShot::fault;
    }
}

uint8_t dispatchShot(void* weapon,const ShotArgs* args,void** projectile,uint32_t projectileType){
    const auto accepted=dispatchShotOriginal(weapon,args,projectile,projectileType);
    const auto* owner=shotOwner.load();
    if(!accepted || !args || !owner || args->owner!=owner || emittingLeftShot || leftFireDisabled.load() ||
       GetTickCount64()>=deadline.load())return accepted;
    ShotBinding binding;
    {
        const std::scoped_lock lock(shotMutex);
        binding=shotBinding;
    }
    if(binding.owner!=owner)return accepted;
    const auto outcome=dispatchLeft(binding,weapon,*args,projectileType);
    ++leftShotCounts[static_cast<unsigned>(outcome)];
    return accepted;
}

void weaponCreated(const ReplicaRequest* request,int,void* object){
    vise::NativeHandle handle{};
    if(object){
        setVisibilityReason(object,holsterVisibilityReason,false,true);
        exportEntity(object,&handle,2);
        if(!handle.valid())deleteWeaponObject(object,true);
    }
    const std::scoped_lock lock(replicaMutex);
    completed=*request;
    completedObject=handle;
    completionPending=true;
    streaming=false;
}

void finishWeapon(const void* state,int job,void* object){
    if(read<decltype(WeaponCreationCallback::complete)>(state,0xf0)!=&weaponCreated){
        finishWeaponOriginal(state,job,object);
        return;
    }
    // The factory has already read the stock record. Clear its ped handle in
    // this completion only, so the spawned prop never takes the stock GUID.
    alignas(16) uint8_t visualState[0x108];
    std::memcpy(visualState,state,sizeof visualState);
    std::memset(visualState,0,sizeof(vise::NativeHandle));
    finishWeaponOriginal(visualState,job,object);
}

int enqueueReplica(const WeaponCreation& params,const ReplicaRequest& request){
    WeaponCreationCallback callback{request,{},&weaponCreated,
        [](ReplicaRequest* out,const ReplicaRequest* in){*out=*in;}};
    WeaponCreationPredicate predicate;
    int owner{};
    __try {
        getScriptOwner(&owner);
        return makeWeapon(&params,owner,&callback,&predicate);
    }__except(EXCEPTION_EXECUTE_HANDLER){
        host.log(VISE_LOG_WARN,"[DTreplica] weapon factory failed");
        return -1;
    }
}

void deleteReplica(vise::NativeHandle handle){
    if(handle.valid()){
        if(auto object=resolvePhysical(&handle))deleteWeaponObject(object,true);
    }
}

void clearReplica(){
    stopOneHandStance();
    restoreStockCarry();
    shotOwner=nullptr;
    {
        const std::scoped_lock lock(shotMutex);
        shotBinding={};
    }
    {
        const std::scoped_lock lock(weaponPoseMutex);
        weaponPoseUntil=0;
        rightWeaponPose=nullptr;
        leftWeaponPose=nullptr;
        weaponPose.time=0;
    }
    const auto old=replica;
    replica={};
    gripCapture={};
    ++desired.generation;
    desired.ped={};
    desired.source={};
    desired.guid={};
    desired.type=0;
    longarmDraw=false;
    deleteReplica(old);
}

void encodeHandle(vise::NativeHandle handle,char (&out)[33]){
    const auto bytes=reinterpret_cast<const uint8_t*>(&handle);
    constexpr char hex[]="0123456789abcdef";
    for(size_t i=0;i<sizeof handle;++i){
        out[2*i]=hex[bytes[i]>>4];
        out[2*i+1]=hex[bytes[i]&15];
    }
    out[32]='\0';
}

void publishReplica(const ReplicaRequest& request,vise::NativeHandle object,const GripMount& mount){
    bindShots(request,object);
    char instance[33],handle[33],payload[192];
    encodeHandle(request.guid,instance);
    encodeHandle(object,handle);
    const auto p=mount.position,r=mount.euler;
    std::snprintf(payload,sizeof payload,"[\"%s\",\"%s\",%.6f,%.6f,%.6f,%.6f,%.6f,%.6f]",
                  instance,handle,p.x,p.y,p.z,r.x,r.y,r.z);
    host.emit_event("double_trouble:replica:ready",payload);
    host.log(VISE_LOG_INFO,"[DTreplica] temporary copy ready");
}

void rejectMount(){
    char instance[33],payload[40];
    encodeHandle(desired.guid,instance);
    clearReplica();
    std::snprintf(payload,sizeof payload,"[\"%s\"]",instance);
    host.emit_event("double_trouble:replica:ready",payload);
}

bool matchesStockDraw(const ReplicaRequest& request){
    vise::NativeHandle guid{};
    return selectedWeapon(request.ped)==request.type && weaponAt(request.ped,0)==request.source &&
           weaponGuid(request.ped,0,guid) && guid==request.guid;
}

void logGripCapture(const char* result,uint64_t now){
    vise::NativeCall character;
    character.push_i32(0);
    const auto protagonist=host.invoke_native(0x6BB683FC651CCE47ull,character)==VISE_OK?character.return_u32():0;
    char line[160];
    std::snprintf(line,sizeof line,"[DTgrip] capture weapon=%08X result=%s elapsedMs=%llu samples=%u character=%08X",
                  desired.type,result,static_cast<unsigned long long>(now-gripCapture.started),gripCapture.samples,protagonist);
    host.log(VISE_LOG_INFO,line);
}

void finishReplica(uint64_t now){
    ReplicaRequest request;
    vise::NativeHandle object;
    {
        const std::scoped_lock lock(replicaMutex);
        if(!completionPending)return;
        request=completed;
        object=completedObject;
        completionPending=false;
    }
    if(!object.valid() || request.generation!=desired.generation || !matchesStockDraw(request) ||
       object==request.source || weaponType(object)!=request.type){
        deleteReplica(object);
        return;
    }
    const auto model=weaponModel(request.source);
    if(!model || weaponModel(object)!=model){deleteReplica(object);return;}
    replica=object;
    gripCapture.start(now);
}

void finishGripCapture(uint64_t now,bool wheelOpen){
    if(!gripCapture.active)return;
    if(wheelOpen){gripCapture.pause();return;}
    if(!gripCapture.due(now))return;
    if(!replica.valid() || !resolvePhysical(&replica) || !matchesStockDraw(desired)){
        clearReplica();
        return;
    }

    GripMount mount{};
    vise::NativeCall ready;
    ready.push_handle(desired.ped);
    const bool canSample=host.invoke_native(0x0D0D98B647F35D6Bull,ready)==VISE_OK && ready.return_bool();
    if(!gripCapture.observe(now,canSample && stockGripMount(desired,mount)?&mount:nullptr)){
        if(now-gripCapture.started>=GripCapture::retryAfter && !gripCapture.waitingLogged){
            logGripCapture("waiting",now);
            gripCapture.waitingLogged=true;
        }
        return;
    }
    logGripCapture("settled",now);
    gripCapture={};
    publishReplica(desired,replica,mount);
}

void VISE_CALL replicaEvent(void*,vise_str_view_t,vise_str_view_t payload){
    if(!payload.data || payload.len!=1)return;
    if(payload.data[0]=='0'){clearReplica();return;}
    if(payload.data[0]=='2' || payload.data[0]=='3'){
        if(payload.data[0]=='3')weaponPoseUntil=0;
        if(!replica.valid())return;
        if(auto object=resolvePhysical(&replica))
            setVisibilityReason(object,holsterVisibilityReason,payload.data[0]=='2',true);
        return;
    }
    if(payload.data[0]!='1')return;
    vise::NativeCall call;
    if(host.invoke_native(0x6471F11FF69D8A77ull,call)!=VISE_OK)return;
    const auto ped=call.return_handle();
    if(!ped.valid())return;
    const auto source=weaponAt(ped,0);
    const auto type=selectedWeapon(ped);
    if(!source.valid() || !type || weaponType(source)!=type)return;
    vise::NativeHandle guid{};
    if(!weaponGuid(ped,0,guid))return;
    const bool unchanged=desired.ped==ped && desired.source==source && desired.type==type && desired.guid==guid;
    if(unchanged && replica.valid()){
        if(resolvePhysical(&replica))return;
        replica={};
        gripCapture={};
    }
    if(!unchanged){
        clearReplica();
        desired={ped,source,guid,type,desired.generation};
        longarmDraw=carriesLongarm(type);
    }
    if(!physicalAttachment || !readChildAnchor){
        host.log(VISE_LOG_WARN,"[DTgrip] native mount unavailable for this game image");
        rejectMount();
        return;
    }
    const auto now=GetTickCount64();
    if(now<retryAfter)return;
    WeaponCreation params;
    params.ped=ped;
    params.guid=guid;
    call.reset();
    call.push_handle(ped);
    call.push_u32(1);
    if(host.invoke_native(0x6C660BB25792A0F9ull,call)!=VISE_OK)return;
    const auto pos=call.return_vec3();
    if(!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z))return;
    params.position[0]=pos.x;
    params.position[1]=pos.y;
    params.position[2]=pos.z;
    params.position[3]=1.f;
    {
        const std::scoped_lock lock(replicaMutex);
        if(streaming || completionPending)return;
        streaming=true;
    }
    retryAfter=now+1200;
    if(enqueueReplica(params,desired)==-1){
        const std::scoped_lock lock(replicaMutex);
        streaming=false;
    }
}

bool wheelOpen(){
    __try {
        const auto manager=read<const void*>(image,0x999abd8);
        if(!manager)return false;
        const auto entries=read<const void*>(manager,0x20);
        const auto count=read<uint16_t>(manager,0x28);
        return entries && count && hudScreenVisible(entries,count,0x2c790e9c);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

void observeWheelField(void* context){
    __try {
        if(read<int32_t>(context,0x10)<2)return;
        const auto args=read<const void*>(context,0);
        if(!args || read<uint32_t>(args,0)!=0xaae9639c)return;
        const auto field=read<const void*>(args,8);
        if(!readable(field))return;
        // QuickSelect's VM object occupies a 512 byte cell on a small-object page.
        // Resolve the containing cell while the field is live and keep only the scalars.
        const auto address=reinterpret_cast<uintptr_t>(field);
        const auto page=address&~uintptr_t{0x3fff};
        const auto pageData=reinterpret_cast<const void*>(page);
        if(address-page<0x130 || read<uint32_t>(pageData,0)!=0x200)return;
        const auto offset=(address-page-0x130)%0x200;
        const auto model=reinterpret_cast<const void*>(address-offset);
        const auto descriptor=read<const void*>(model,0);
        if(!readable(descriptor) || read<uint32_t>(descriptor,0x18)!=0x9010666b)return;
        const auto focus=read<int32_t>(model,0xfc);
        const auto customizing=read<uint8_t>(model,0x18c);
        if(focus>=0 && focus<=10 && customizing<=1)
            observedWheelState.store(focus+(customizing?16:0),std::memory_order_relaxed);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

void uiFieldChanged(void* context){
    observeWheelField(context);
    uiFieldChangedOriginal(context);
}

bool reportWheel(){
    static bool last{};
    static int lastWheelState=-1;
    static POINT lastCursor{-1,-1};
    const bool open=wheelOpen();
    if(open!=last){
        last=open;
        lastCursor={-1,-1};
        lastWheelState=-1;
        if(!open)observedWheelState.store(-1,std::memory_order_relaxed);
        host.emit_event("double_trouble:wheel",open?"true":"false");
    }
    if(!open)return false;
    const int state=observedWheelState.load(std::memory_order_relaxed);
    if(state!=lastWheelState){
        lastWheelState=state;
        char payload[16];
        std::snprintf(payload,sizeof payload,"%d",state);
        host.emit_event("double_trouble:wheel:state",payload);
    }
    if(state>=0)return true;
    const auto window=GetForegroundWindow();
    DWORD pid{};
    GetWindowThreadProcessId(window,&pid);
    POINT p{};
    RECT box{};
    if(pid!=GetCurrentProcessId() || !GetCursorPos(&p) || !ScreenToClient(window,&p) ||
       !GetClientRect(window,&box) || box.right<=0 || box.bottom<=0)return true;
    if(p.x==lastCursor.x && p.y==lastCursor.y)return true;
    lastCursor=p;
    char payload[72];
    const double x=double(p.x)/box.right,y=double(p.y)/box.bottom;
    std::snprintf(payload,sizeof payload,"[%.5f,%.5f]",x,y);
    host.emit_event("double_trouble:wheel:cursor",payload);
    return true;
}

void VISE_CALL wheelFooterEvent(void*,vise_str_view_t,vise_str_view_t payload){
    static bool invalidLogged{};
    if(!wheelFooter.setCommand({payload.data?payload.data:"",payload.len}) && !invalidLogged){
        invalidLogged=true;
        host.log(VISE_LOG_WARN,"[DTfooter] invalid command state from VISE");
    }
}

void refreshFooter(void* collection){
    wheelFooter.beforeRefresh(collection);
    refreshFooterOriginal(collection);
}

void reportFooter(){
    using Update=WheelFooter::Update;
    static Update lastReport=Update::idle;
    static bool anchorLogged{};
    static bool meterLogged{};
    if(!anchorLogged && wheelFooter.dropAnchorFound()){
        anchorLogged=true;
        host.log(VISE_LOG_INFO,"[DTfooter] stock Drop action found in the native prompt strip");
    }
    if(!meterLogged && wheelFooter.holdMeterFound()){
        meterLogged=true;
        host.log(VISE_LOG_INFO,"[DTfooter] native hold meter received Dual Wield progress");
    }
    const auto result=wheelFooter.status();
    if(result==lastReport)return;
    lastReport=result;
    switch(result){
    case Update::equip:
        host.log(VISE_LOG_INFO,"[DTfooter] native prompt registered: Equip Dual Wield");
        break;
    case Update::unequip:
        host.log(VISE_LOG_INFO,"[DTfooter] native prompt registered: Unequip Dual Wield");
        break;
    case Update::full:
        host.log(VISE_LOG_INFO,"[DTfooter] native prompt strip is full");
        break;
    case Update::fault:
        host.log(VISE_LOG_WARN,"[DTfooter] native prompt collection could not be updated");
        break;
    case Update::idle:
        break;
    }
}

void* resolveState(vise::NativeHandle id,uint32_t& entityId){
    __try {
        void* p=resolve(&id);
        if(!p)return nullptr;
        entityId=read<uint32_t>(p,0x9c);
        return skeleton(p);
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}

void VISE_CALL oneHandProbeEvent(void*,vise_str_view_t,vise_str_view_t payload){
    if(!getWeaponState || !getPedMotion || !handTimerActive || !hasSpecialCarry
        || !carryForWeaponStanceOriginal || !payload.data || !payload.len || payload.len>32)return;
    vise::NativeCall call;
    if(host.invoke_native(0x6471F11FF69D8A77ull,call)!=VISE_OK)return;
    auto handle=call.return_handle();
    if(!handle.valid())return;
    __try {
        const auto* ped=resolve(&handle);
        if(!ped)return;
        const auto entityId=read<uint32_t>(ped,0x9c);
        const auto* weapon=getWeaponState(entityId);
        const auto* motion=getPedMotion(entityId);
        if(!weapon || !motion || (read<uintptr_t>(weapon,8)&~uintptr_t{15})!=reinterpret_cast<uintptr_t>(ped))
            return;
        oneHandProbePedId=entityId;
        const auto* task=read<const void*>(motion,0x1eb0);
        const bool dual=oneHandPedId.load()==entityId && GetTickCount64()<deadline.load();
        char sample[300];
        std::snprintf(sample,sizeof sample,
            "[DTonehandProbe] phase=%.*s dual=%u base=%08X override=%08X source=%d action=%04X "
            "timerL=%u:%u timerR=%u:%u carry=%u/%u/%u motion=%08X/%08X/%08X handMode=%08X taskOffset=%u",
            int(payload.len),payload.data,unsigned(dual),read<uint32_t>(weapon,0x17f8),
            read<uint32_t>(weapon,0x17fc),read<int>(weapon,0x1808),unsigned(read<uint16_t>(weapon,0x1626)),
            unsigned(handTimerActive(weapon,1)),read<uint32_t>(weapon,0x8b4),
            unsigned(handTimerActive(weapon,0)),read<uint32_t>(weapon,0x8b0),
            unsigned(carryForWeaponStanceOriginal(entityId,0)),unsigned(carryForWeaponStanceOriginal(entityId,1)),
            unsigned(hasSpecialCarry(entityId)),task?read<uint32_t>(task,0xdc):0,task?read<uint32_t>(task,0xe0):0,
            task?read<uint32_t>(task,0xe8):0,read<uint32_t>(weapon,0x17e8),
            task?unsigned(read<uint8_t>(task,0x4a9)):0u);
        static char last[sizeof sample]{};
        if(std::strcmp(last,sample)!=0){
            std::memcpy(last,sample,std::strlen(sample)+1);
            host.log(VISE_LOG_INFO,sample);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

void VISE_CALL barrelEvent(void*,vise_str_view_t,vise_str_view_t payload){
    const V barrel=barrelFromMount({payload.data?payload.data:"",payload.len});
    const std::lock_guard lock(poseMutex);
    leftBarrel=barrel;
    aimPose={};
}

bool playerAiming(vise::NativeHandle ped){
    vise::NativeCall call;
    call.push_handle(ped);
    if(host.invoke_native(0x4A3021953243129Dull,call)==VISE_OK && call.return_bool())return true;
    call.reset();
    call.push_i32(0);
    return host.invoke_native(0xB41E31626C906982ull,call)==VISE_OK && call.return_bool();
}

void VISE_CALL event(void*,vise_str_view_t,vise_str_view_t payload){
    std::string_view mode(payload.data?payload.data:"",payload.len);
    if(mode!="true"){
        deadline=0;
        stopOneHandStance();
        restoreStockCarry();
        return;
    }
    if(failure==17)return;
    vise::NativeCall c;
    if(host.invoke_native(0x6471F11FF69D8A77ull,c)!=VISE_OK){failure=22;return;}
    auto id=c.return_handle();
    if(!id.valid()){failure=21;return;}
    if(!replica.valid() || id!=desired.ped || selectedWeapon(id)!=desired.type ||
       weaponAt(id,0)!=desired.source){deadline=0;restoreStockCarry();failure=23;return;}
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
            aimBlend={};
            aimPose={};
            lastState=state;
            lastPed=id;
            target=state;
        }
        enabled=true;
        host.log(VISE_LOG_INFO,"[DTpose] right -> left, mapped 19 pairs");
    }else if(GetTickCount64()>=deadline.load()){
        const std::lock_guard lock(poseMutex);
        aimBlend={};
        aimPose={};
    }
    activeAim=playerAiming(id);
    activePedId=longarmDraw?0:entityId;
    const auto now=GetTickCount64();
    refreshStockCarry(id,now);
    deadline=now+200;
    if(longarmDraw && (oneHandHook.id || carryStanceHook.id)){
        if(oneHandPedId.exchange(entityId)!=entityId)refreshStance(entityId);
    }else{
        stopOneHandStance();
    }
}
void VISE_CALL tick(void*,double dt){
    const bool wheelOpen=reportWheel();
    wheelFooter.setOpen(wheelOpen);
    reportFooter();
    if(makeWeapon){
        const auto now=GetTickCount64();
        finishReplica(now);
        finishGripCapture(now,wheelOpen);
    }
    if(oneHandPedId.load() && GetTickCount64()>=deadline.load())stopOneHandStance();
    if(const auto previous=pendingStanceRestore.exchange(0);previous && previous!=oneHandPedId.load())
        refreshStance(previous);
    static double elapsed=0;
    elapsed+=dt;
    if(elapsed<1)return;
    elapsed=0;
    if(enabled && GetTickCount64()>=deadline.load()){
        restoreStockCarry();
        target=nullptr;
        activePedId=0;
        enabled=false;
        host.log(VISE_LOG_INFO,"[DTpose] native animation restored");
    }
    constexpr const char* names[]={"pose","fast","expression","clothBefore","clothAfter"};
    bool sampled=false;
    char line[256];
    const auto aimed=aimSamples.exchange(0),released=aimReleaseSamples.exchange(0),clearance=aimClearanceSamples.exchange(0);
    if(aimed || released || clearance){
        std::snprintf(line,sizeof line,"[DTaim] aimed=%u releasing=%u wristClearance=%u",aimed,released,clearance);
        host.log(VISE_LOG_INFO,line);
    }
    const auto fireCount=[](LeftShot outcome){return leftShotCounts[static_cast<unsigned>(outcome)].exchange(0);};
    const auto projectiles=fireCount(LeftShot::projectile),accepted=fireCount(LeftShot::accepted),
               requests=fireCount(LeftShot::request),sources=fireCount(LeftShot::source),replicas=fireCount(LeftShot::replica),
               geometry=fireCount(LeftShot::geometry),magazine=fireCount(LeftShot::magazine),
               refused=fireCount(LeftShot::refused),faults=fireCount(LeftShot::fault);
    const auto extra=projectiles+accepted,missed=requests+sources+replicas+geometry+magazine+refused+faults;
    const auto syncs=replicaClipSyncs.exchange(0),ready=replicaReady.exchange(0);
    if(extra || missed){
        std::snprintf(line,sizeof line,
                      "[DTfire] confirmed=%u left=%u skipped=%u faults=%u projectile=%u refused=%u request=%u source=%u replica=%u geometry=%u magazine=%u clipSync=%u ready=%u rightClip=%d leftClip=%d leftState=%d animRight=%d animLeft=%d",
                      extra+missed,extra,missed,faults,projectiles,refused,requests,sources,replicas,geometry,
                      magazine,syncs,ready,lastStockClip.load(),lastReplicaClip.load(),lastReplicaAction.load(),
                      stockAnimationController.load(),replicaAnimationController.load());
        host.log(faults?VISE_LOG_WARN:VISE_LOG_INFO,line);
    }
    const auto poseShots=weaponPoseShots.exchange(0),bound=weaponPoseBound.exchange(0),reads=weaponPoseReads.exchange(0),
               passes=weaponPosePasses.exchange(0),copies=weaponPoseCopies.exchange(0),
               bones=weaponPoseBones.exchange(0),poseRejections=weaponPoseRejected.exchange(0);
    if(poseShots || reads || passes){
        std::snprintf(line,sizeof line,"[DTweaponAnim] shots=%u rigs=%u rightPoses=%u leftPoses=%u copied=%u bones=%u rejected=%u",
                      poseShots,bound,reads,passes,copies,bones,poseRejections);
        host.log(VISE_LOG_INFO,line);
    }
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
    const auto stanceQueries=oneHandQueries.exchange(0);
    const auto stanceOverrides=oneHandOverrides.exchange(0);
    const auto carryOverrides=carryStanceOverrides.exchange(0);
    const auto controlReads=loweredControlReads.exchange(0);
    const auto controlUnbound=loweredControlUnbound.exchange(0);
    const auto controlOverrides=loweredControlOverrides.exchange(0);
    if(stanceQueries || carryOverrides || controlReads){
        std::snprintf(line,sizeof line,"[DTonehand] weapon hand updates=%u left-hand timer requests=%u "
                      "native stance requests=%u lowered control reads=%u native unbound=%u dual unbound=%u",
                      stanceQueries,stanceOverrides,carryOverrides,controlReads,controlUnbound,controlOverrides);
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
    if(auto st=vise::fill_info(info,"double-trouble-pose","0.1.1","Double Trouble");st!=VISE_OK)return st;
    vise_target_image_info_v1 img{};
    if(!host.has_hooks() || !host.has_events() || host.target_image(&img)!=VISE_OK)
        return VISE_ERR_NOT_SUPPORTED;
    constexpr uint64_t minimumImageSize=184995840;
    // A runner may append PE sections. Check the build and the signatures at the original game RVAs.
    if(!img.base_address || img.image_size<minimumImageSize ||
       img.coff_timestamp!=0x6AF783D4 || std::string_view(img.build.data,img.build.len)!="1.0.2.1"){
        char line[112];
        std::snprintf(line,sizeof line,"[DTpose] unsupported target image: size=%llu timestamp=%08X",
                      static_cast<unsigned long long>(img.image_size),static_cast<unsigned>(img.coff_timestamp));
        host.log(VISE_LOG_WARN,line);
        return VISE_ERR_NOT_SUPPORTED;
    }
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
    // Apply the bag's animation timer between the native hand update and motion selection.
    const uint8_t handUpdateStart[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x48};
    const uint8_t handTimerStart[]={0x83,0xfa,0x01,0x7f,0x4e,0xc5,0xf8,0x57,0xc0,0xc5,0xf8,0x2e,0xd0};
    if(!std::memcmp(base+0x11b35b0,handTimerStart,sizeof handTimerStart)){
        setWeaponHandTimer=reinterpret_cast<SetWeaponHandTimer*>(base+0x11b35b0);
        if(host.register_hook(0x2dc82a0,&updateWeaponHands,&updateWeaponHandsOriginal,&oneHandHook,handUpdateStart)!=VISE_OK)
            oneHandHook={};
    }
    host.log(oneHandHook.id?VISE_LOG_INFO:VISE_LOG_WARN,oneHandHook.id
        ?"[DTonehand] native weapon hand timer ready"
        :"[DTonehand] native weapon hand timer unavailable");
    const uint8_t carryStanceStart[]={0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x85,0xd2};
    const uint8_t playerStanceCall[]={0xe8,0x75,0x5f,0xfb,0x03,0xb9,0x50,0xb8,0x1c,0x62};
    const uint8_t defaultStanceCall[]={0xe8,0xf8,0x02,0x13,0x02,0x40,0x84,0xed};
    const uint8_t refreshStanceStart[]={0x48,0x8b,0x09,0x48,0x8b,0x51,0x08,0xc6,0x81,0x0c,0x18,0x00,0x00,0x01};
    const uint8_t weaponStateStart[]={0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x06,0,0x75,0x23};
    if(!std::memcmp(base+0xf40886,playerStanceCall,sizeof playerStanceCall) &&
       !std::memcmp(base+0x2dc6503,defaultStanceCall,sizeof defaultStanceCall) &&
       !std::memcmp(base+0x2dc6090,refreshStanceStart,sizeof refreshStanceStart) &&
       !std::memcmp(base+0x51cada0,weaponStateStart,sizeof weaponStateStart)){
        getWeaponState=reinterpret_cast<GetWeaponState*>(base+0x51cada0);
        refreshWeaponStance=reinterpret_cast<RefreshWeaponStance*>(base+0x2dc6090);
        if(host.register_hook(0x4ef6800,&carryForWeaponStance,&carryForWeaponStanceOriginal,
                              &carryStanceHook,carryStanceStart)!=VISE_OK)carryStanceHook={};
    }
    host.log(carryStanceHook.id?VISE_LOG_INFO:VISE_LOG_WARN,carryStanceHook.id
        ?"[DTonehand] native lowered weapon stance ready"
        :"[DTonehand] native lowered weapon stance unavailable");
    const uint8_t pedMotionStart[]={0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x06,0,0x75,0x3a};
    const uint8_t handControlStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xec,0x38};
    const uint8_t handControlCall[]={0xe8,0x92,0x09,0x00,0x00,0x8b,0x6e,0x20};
    if(!std::memcmp(base+0x4d9f7c0,pedMotionStart,sizeof pedMotionStart)){
        getPedMotion=reinterpret_cast<GetPedMotion*>(base+0x4d9f7c0);
        if(oneHandHook.id && !std::memcmp(base+0xbceaf9,handControlCall,sizeof handControlCall) &&
           host.register_hook(0xbcf490,&readWeaponHandControls,&readWeaponHandControlsOriginal,
                              &loweredControlsHook,handControlStart)!=VISE_OK)loweredControlsHook={};
    }
    host.log(loweredControlsHook.id?VISE_LOG_INFO:VISE_LOG_WARN,loweredControlsHook.id
        ?"[DTonehand] native lowered hand controls ready"
        :"[DTonehand] native lowered hand controls unavailable");
    const uint8_t timerActiveStart[]={0x89,0xd0,0x8b,0x84,0x81,0xa8,0x08,0,0};
    const uint8_t specialCarryStart[]={0x48,0x83,0xec,0x28,0xe8,0x87,0x95,0xfa,0xff};
    if(carryStanceHook.id && getPedMotion &&
       !std::memcmp(base+0x52da600,timerActiveStart,sizeof timerActiveStart) &&
       !std::memcmp(base+0x4e2dfb0,specialCarryStart,sizeof specialCarryStart)){
        handTimerActive=reinterpret_cast<HandTimerActive*>(base+0x52da600);
        hasSpecialCarry=reinterpret_cast<HasSpecialCarry*>(base+0x4e2dfb0);
        vise_handle_t probeListener{};
        if(host.subscribe_event("double_trouble:onehand:probe",&oneHandProbeEvent,nullptr,&probeListener)==VISE_OK)
            host.log(VISE_LOG_INFO,"[DTonehandProbe] native stance capture ready");
    }
    const uint8_t hudStart[]={0x56,0x66,0x85,0xd2,0x74};
    const uint8_t hudLookup[]={0x48,0x8b,0x05,0xb1,0xff,0x86,0x09};
    const uint8_t physicalStart[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x56,0x71,0x0e,0x00};
    const uint8_t reasonStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x20};
    const uint8_t factoryStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xa8,0x03,0,0};
    const uint8_t finishStart[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xf8,0x01,0,0};
    const uint8_t ownerStart[]={0x56,0x57,0x53,0x48,0x83,0xec,0x30,0x48,0x8d,0x7c,0x24,0x2c};
    const uint8_t exportStart[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x38};
    const uint8_t deleteStart[]={0x56,0x57,0x53,0x48,0x83,0xec,0x30,0x48,0x89,0x4c,0x24,0x28};
    if(std::memcmp(base+0xe87b0,hudStart,sizeof hudStart) ||
       std::memcmp(base+0x12ac20,hudLookup,sizeof hudLookup) ||
       std::memcmp(base+0x350170,physicalStart,sizeof physicalStart) ||
       std::memcmp(base+0xba2f00,reasonStart,sizeof reasonStart) ||
       std::memcmp(base+0x4ab7600,factoryStart,sizeof factoryStart) ||
       std::memcmp(base+0x4f61e80,ownerStart,sizeof ownerStart) ||
       std::memcmp(base+0x2a6520,exportStart,sizeof exportStart) ||
       std::memcmp(base+0x1363ea0,deleteStart,sizeof deleteStart))return VISE_ERR_NOT_SUPPORTED;
    if(auto st=host.register_hook(0x4ab7d70,&finishWeapon,&finishWeaponOriginal,&replicaHook,finishStart);st!=VISE_OK)return st;
    const uint8_t uiFieldStart[]={0x56,0x57,0x48,0x83,0xec,0x28,0x83,0x79,0x10,0x00,0x48,0x89,0xce};
    if(host.register_hook(0x44cc950,&uiFieldChanged,&uiFieldChangedOriginal,&wheelHook,uiFieldStart)==VISE_OK)
        host.log(VISE_LOG_INFO,"[DTquick] native focus and Customize observer ready");
    else
        host.log(VISE_LOG_WARN,"[DTquick] native wheel observer unavailable");
    if(wheelFooter.initialize(base) &&
       host.register_hook(WheelFooter::refreshRva,&refreshFooter,&refreshFooterOriginal,&footerHook,
                          WheelFooter::refreshStart)==VISE_OK){
        if(host.subscribe_event("double_trouble:wheel:footer",&wheelFooterEvent,nullptr,&footerListener)==VISE_OK)
            host.log(VISE_LOG_INFO,"[DTfooter] native PromptRegistry command hook ready");
        else{
            host.unregister_hook(footerHook);
            host.log(VISE_LOG_WARN,"[DTfooter] native command event subscription failed");
        }
    }else{
        host.log(VISE_LOG_WARN,"[DTfooter] native prompt registration is unavailable");
    }
    hudScreenVisible=reinterpret_cast<HudScreenVisible*>(img.base_address+0xe87b0);
    resolvePhysical=reinterpret_cast<Resolve*>(img.base_address+0x350170);
    const uint8_t attachmentStart[]={0xb8,0x11,0x05,0,0,0x48,0x8d,0x15,0xe4,0x1c,0xad,0x05};
    const uint8_t childAnchorStart[]={0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x70,0x48,0x89,0xce,0x8b,0x8a,0x9c,0,0,0};
    if(!std::memcmp(base+0x50ed6c0,attachmentStart,sizeof attachmentStart) &&
       !std::memcmp(base+0x4faa640,childAnchorStart,sizeof childAnchorStart)){
        physicalAttachment=reinterpret_cast<WeaponComponent*>(img.base_address+0x50ed6c0);
        readChildAnchor=reinterpret_cast<ReadChildAnchor*>(img.base_address+0x4faa640);
        host.log(VISE_LOG_INFO,"[DTgrip] native socket and weapon anchor ready");
    }
    const uint8_t drawableStart[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x46,0x5c,0x7e,0xff,
                                   0x48,0x85,0xc0,0x74,0x1e};
    if(!std::memcmp(base+0xc51680,drawableStart,sizeof drawableStart))
        resolveDrawable=reinterpret_cast<Resolve*>(img.base_address+0xc51680);
    setVisibilityReason=reinterpret_cast<SetVisibilityReason*>(img.base_address+0xba2f00);
    const uint8_t entityReasonStart[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x50};
    if(!std::memcmp(base+0xb19cc0,entityReasonStart,sizeof entityReasonStart))
        setEntityVisibilityReason=reinterpret_cast<SetVisibilityReason*>(img.base_address+0xb19cc0);
    getScriptOwner=reinterpret_cast<GetScriptOwner*>(img.base_address+0x4f61e80);
    exportEntity=reinterpret_cast<ExportEntity*>(img.base_address+0x2a6520);
    deleteWeaponObject=reinterpret_cast<DeleteWeaponObject*>(img.base_address+0x1363ea0);
    makeWeapon=reinterpret_cast<MakeWeapon*>(img.base_address+0x4ab7600);
    const uint8_t shotStart[]={0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0x38,0x02,0,0};
    const uint8_t weaponComponentStart[]={0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x08,0};
    const uint8_t toLocalStart[]={0x56,0x48,0x83,0xec,0x50,0xc5,0xf8,0x29};
    const uint8_t fromLocalStart[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x48};
    const uint8_t clipSetterStart[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28,
                                     0xf6,0x81,0xcb,0x11,0,0,0x02};
    const uint8_t actionStart[]={0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28,0x44,0x89,0x81,0x0c,0x03,0,0};
    const uint8_t clockLoad[]={0x44,0x8b,0x05,0xef,0x9f,0x69,0x08};
    if(!std::memcmp(base+0x4eaa5c0,weaponComponentStart,sizeof weaponComponentStart) &&
       !std::memcmp(base+0x5b8f700,toLocalStart,sizeof toLocalStart) &&
       !std::memcmp(base+0x1b4f130,fromLocalStart,sizeof fromLocalStart) &&
       !std::memcmp(base+0xdfa360,clipSetterStart,sizeof clipSetterStart) &&
       !std::memcmp(base+0x52f46d0,actionStart,sizeof actionStart) &&
       !std::memcmp(base+0x2524f4a,clockLoad,sizeof clockLoad)){
        weaponComponent=reinterpret_cast<WeaponComponent*>(img.base_address+0x4eaa5c0);
        toWeaponLocal=reinterpret_cast<TransformPoint*>(img.base_address+0x5b8f700);
        fromWeaponLocal=reinterpret_cast<TransformPoint*>(img.base_address+0x1b4f130);
        setWeaponClip=reinterpret_cast<SetWeaponClip*>(img.base_address+0xdfa360);
        advanceWeaponAction=reinterpret_cast<AdvanceWeaponAction*>(img.base_address+0x52f46d0);
        weaponClock=reinterpret_cast<const uint32_t*>(base+0xabbef40);
        if(host.register_hook(0xe0a0a0,&dispatchShot,&dispatchShotOriginal,&shotHook,shotStart)==VISE_OK)
            host.log(VISE_LOG_INFO,"[DTfire] native projectile dispatcher ready");
    }
    if(!shotHook.id)host.log(VISE_LOG_WARN,"[DTfire] native projectile dispatcher unavailable");
    if(auto st=host.subscribe_event("double_trouble:replica",&replicaEvent,nullptr,&replicaListener);st!=VISE_OK)return st;
    if(auto st=host.subscribe_event("double_trouble:pose",&event,nullptr,&listener);st!=VISE_OK)return st;
    if(auto st=host.subscribe_event("double_trouble:aim:barrel",&barrelEvent,nullptr,&barrelListener);st!=VISE_OK)return st;
    if(auto st=host.register_tick(&tick,nullptr,&heartbeat);st!=VISE_OK)return st;
    host.log(VISE_LOG_INFO,"[DTpose] live pose, fast pose, expression and cloth hooks ready");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*){
    deadline=0;
    target=nullptr;
    activePedId=0;
    clearReplica();
}
