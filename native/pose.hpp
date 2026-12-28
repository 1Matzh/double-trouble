#pragma once
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace dt {
// The game stores local TRS in 3 float4s. Quaternions are xyzw.
struct V { float x,y,z,w; };
struct Tr { V q,p,s; };
struct Record { uint16_t pos,rot,scale,extra[3]; };
static_assert(sizeof(Tr)==48 && sizeof(Record)==12);
constexpr size_t nativeFrameFloats=0x8000;
constexpr unsigned channelOffset(uint16_t id){return id&0x7fff;}
inline bool fitsChannel(uint16_t id,size_t frameFloats){
    const auto offset=channelOffset(id);
    return offset%4==0 && offset+4<=frameFloats;
}
inline V add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z,0};}
inline V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z,0};}
inline V mul(V a,float b){return {a.x*b,a.y*b,a.z*b,0};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x,0};}
inline V inv(V q){return {-q.x,-q.y,-q.z,q.w};}
inline V product(V a,V b){
    V v=add(add(mul(b,a.w),mul(a,b.w)),cross(a,b));
    v.w=a.w*b.w-dot(a,b);
    return v;
}
inline bool unit(V& q){
    float d=dot(q,q)+q.w*q.w;
    if(!(d>0.90f && d<1.10f))return false;
    float f=1/std::sqrt(d);
    q={q.x*f,q.y*f,q.z*f,q.w*f};
    return true;
}
inline V turn(V q,V v){
    const auto t=mul(cross(q,v),2);
    return add(v,add(mul(t,q.w),cross(q,t)));
}
inline V reflect(V v,V n){return sub(v,mul(n,2*dot(v,n)));}
// Rotation axes are pseudovectors. Reflecting only one side of a matrix
// would produce a negative scale; conjugate the rotation by the reflection.
inline V reflectRotation(V q,V n){
    auto v=mul(reflect(q,n),-1);
    v.w=q.w;
    return v;
}
constexpr int pairs=19, maxBones=2048;
// Optional side branches on the human rig. Order is parent first.
// Parent -1 is SKEL_*_Clavicle. Sibling order differs across shoulders.
constexpr int upperArm=-2,spine4=-3,spine3=-4,spine2=-5;
constexpr const char* anchors[]={"bm_spine4","bm_spine3","bm_spine2"};
struct Branch { const char* name; int parent; };
inline constexpr Branch shoulder[]={
    {"bm_%c_clavicle",-1}, {"bm_%c_scapula",0}, {"skel_%c_scapula",0},
    {"skel_%c_acromion",0}, {"bm_%c_deltoid",3}, {"bm_%c_deltoidback",0},
    {"bm_%c_deltoidfront",0}, {"bm_%c_deltoidmid",0}, {"mh_%c_humerushead",7},
    {"bm_%c_trapezius",0}, {"mh_%c_trapeziuslo",0}, {"mh_%c_collarbone",0},
    {"mh_%c_teres",0}, {"bm_%c_armpit",0}, {"mh_%c_armpit",13},
    {"mh_%c_tricep",2},
    {"rb_%c_shoulder01",upperArm}, {"bm_%c_upperarm",16},
    {"rb_%c_shoulder02",upperArm}, {"bm_%c_deltoiddefinition",18},
    {"bm_%c_spine4",spine4}, {"bm_%c_spine3",spine3},
    {"bm_%c_spine2",spine2}, {"mh_%c_latissimus",22}
};
constexpr int branchCount=sizeof(shoulder)/sizeof(shoulder[0]);
// Skinning branches on the human rig, in parent-first order. Attachment,
// accessory and IK joints are owned by the game.
inline constexpr const char* deformation[]={
    "uv_%c_scapular",
    "rb_%c_shoulder03","bm_%c_upperarmlo","mh_%c_forearmupper","mh_%c_triceplower",
    "bm_%c_bicepdefinition","mh_%c_bicep","mh_%c_bicepbulge","bm_%c_bicep","bm_%c_tricep",
    "mh_%c_elbowcrease","mh_%c_elbowupper","mh_%c_elbowlower",
    "bm_%c_forearm","bm_%c_brachioradialis","mh_%c_outerelbow","mh_%c_innerelbow",
    "rb_%c_wrist01","rb_%c_wrist02","rb_%c_wrist03","mh_%c_wrist",
    "mh_%c_wristvolumetop","mh_%c_wristvolumeside","mh_%c_wristvolumelow",
    "mh_%c_wristvolumein","mh_%c_wristvolumeout",
    "mh_%c_finger00","mh_%c_finger01","mh_%c_finger01bulge","mh_%c_finger01top",
    "mh_%c_finger11","mh_%c_finger10bulge","mh_%c_finger10stretch","mh_%c_finger10top",
    "mh_%c_finger21","mh_%c_finger20top","mh_%c_finger20bulge",
    "mh_%c_finger31","mh_%c_finger30bulge","mh_%c_finger30top",
    "mh_%c_finger41","mh_%c_finger40top","mh_%c_finger40bulge","mh_%c_handside",
    "skel_%c_finger13","skel_%c_finger23","skel_%c_finger33","skel_%c_finger43",
    "bm_%c_pectoralis","bm_%c_pectoralislo","mh_%c_pecupper",
    "skel_%c_collarbone","mh_%c_pec","mh_%c_sterno","bm_%c_spine3pinch",
    "bm_%c_mastoid0","bm_%c_neckback0","mh_%c_scm",
    "mh_%c_trap","bm_%c_trap","bm_%c_mastoid1","bm_%c_neckback1",
    "bm_%c_mastoid2","bm_%c_neckback2","mh_%c_scm_target",
    "bm_%c_breast","sec_%c_full_breast","sec_%c_mid_breast","bm_%c_bot_breast","bm_%c_top_breast",
    "bm_%c_spine1","bm_%c_spine0","bm_%c_rearspine0"
};
constexpr int deformationCount=sizeof(deformation)/sizeof(deformation[0]);
constexpr const char* skinParents[]={
    "mh_sternum","skel_spine6","bm_neck2","skel_neck1","bm_head","skel_head","mh_ribmid","bm_spine1","bm_spine0"
};
constexpr int skinParentCount=sizeof(skinParents)/sizeof(skinParents[0]);
struct Pair { int right=-1,left=-1; };
struct SharedBone { int index=-1; };
struct Map {
    int right[pairs],left[pairs];
    Pair branch[branchCount]{};
    Pair skin[deformationCount]{};
    SharedBone skinParent[skinParentCount]{};
    int anchor[3]={-1,-1,-1};
};
struct Bone { Tr rest; int parent; };
struct Scratch {
    int slot[maxBones];
    Bone bones[maxBones];
    Tr local[maxBones];
    V restQ[maxBones],poseQ[maxBones],restP[maxBones],plane[maxBones];
    bool target[maxBones];
    uint8_t geometry[maxBones];
    int peer[maxBones];
    unsigned helpers,unpaired;
    unsigned branchMask;
    unsigned skinPaired,skinMirrored;
};
inline bool finiteAxes(V v){return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);}
// For shoulder branches transform each local delta through both parent
// bind frames. This leaves the arm chain, torso and weapon frames intact.
inline bool reflectedLocalRotation(V rightRest,V leftRest,V rotation,
                                   V rightParent,V leftParent,V normal,V& goal){
    if(!unit(rotation))return false;
    V delta=product(product(rightParent,product(rotation,inv(rightRest))),inv(rightParent));
    V reflected=product(product(inv(leftParent),reflectRotation(delta,normal)),leftParent);
    goal=product(reflected,leftRest);
    return unit(goal);
}
constexpr uint8_t mirrorPosition=1,mirrorScale=2;
inline V reflectedAxes(V v,V from,V to,V normal){
    return turn(inv(to),reflect(turn(from,v),normal));
}
inline void mirrorGeometry(Scratch& s,int a,int b,V ra,V rb,V normal){
    const Tr& right=s.local[a];
    const Tr& rightRest=s.bones[a].rest;
    const Tr& leftRest=s.bones[b].rest;
    Tr& left=s.local[b];
    const V displacement=sub(right.p,rightRest.p);
    V position=add(leftRest.p,reflectedAxes(displacement,ra,rb,normal));
    if(finiteAxes(position)){
        position.w=left.p.w;
        left.p=position;
        s.geometry[b]|=mirrorPosition;
    }

    constexpr float epsilon=1e-6f;
    if(!(std::fabs(rightRest.s.x)>epsilon && std::fabs(rightRest.s.y)>epsilon &&
         std::fabs(rightRest.s.z)>epsilon))return;
    const V stretch{right.s.x/rightRest.s.x,right.s.y/rightRest.s.y,right.s.z/rightRest.s.z,0};
    if(!finiteAxes(stretch))return;
    const V from=s.restQ[b],to=s.restQ[a];
    // The game stores three scale axes. Take the diagonal of the reflected
    // stretch in the receiving bone's bind frame, where shear can't be stored.
    auto along=[&](V axis){
        V v=reflectedAxes(axis,from,to,normal);
        return v.x*v.x*stretch.x+v.y*v.y*stretch.y+v.z*v.z*stretch.z;
    };
    const V scale{leftRest.s.x*along({1,0,0,0}),leftRest.s.y*along({0,1,0,0}),
                  leftRest.s.z*along({0,0,1,0}),left.s.w};
    if(!finiteAxes(scale))return;
    left.s=scale;
    s.geometry[b]|=mirrorScale;
}
inline void mirrorShoulder(Scratch& s,const Map& m,int count,V n){
    auto valid=[&](int i){return i>=0 && i<count && s.slot[i]>=0;};
    s.branchMask=0;
    for(int j=0;j<branchCount;j++){
        int a=m.branch[j].right,b=m.branch[j].left,k=shoulder[j].parent;
        if(!valid(a) || !valid(b) || a==b || s.target[a] || s.target[b])continue;
        if(k>=0 && !(s.branchMask&(1u<<k)))continue;
        int ap,bp;
        V axis=n;
        bool central=k<=spine4;
        if(central){
            // Use the local symmetry plane of each rib level. Keep each
            // shared spine joint untouched, including breathing and turns.
            ap=bp=m.anchor[spine4-k];
            if(!valid(ap))continue;
            axis=sub(s.bones[a].rest.p,s.bones[b].rest.p);
            float width=std::sqrt(dot(axis,axis));
            if(!(width>.04f && width<.6f))continue;
            axis=mul(axis,1/width);
        }else if(k<0){
            int root=k==upperArm?1:0;
            ap=m.right[root];
            bp=m.left[root];
        }else{
            ap=m.branch[k].right;
            bp=m.branch[k].left;
            axis=s.plane[bp];
        }
        if(s.bones[a].parent!=ap || s.bones[b].parent!=bp || a<=ap || b<=bp)continue;
        V ar=s.bones[a].rest.q,br=s.bones[b].rest.q;
        if(!unit(ar)||!unit(br))continue;
        constexpr V identity{0,0,0,1};
        const V ra=central?identity:s.restQ[ap],rb=central?identity:s.restQ[bp];
        V goal;
        if(!reflectedLocalRotation(ar,br,s.local[a].q,ra,rb,axis,goal))continue;
        s.restQ[a]=product(ra,ar);
        s.restQ[b]=product(rb,br);
        mirrorGeometry(s,a,b,ra,rb,axis);
        s.plane[b]=axis;
        s.local[b].q=goal;
        s.target[b]=true;
        s.peer[b]=a;
        s.branchMask|=1u<<j;
    }
}
inline void mirrorDeformation(Scratch& s,const Map& m,int count){
    auto valid=[&](int i){return i>=0 && i<count && s.slot[i]>=0;};
    constexpr V identity{0,0,0,1};
    // Siblings attached to a shared bone use one bind plane for that parent.
    // Some start at the same origin, so use the most separated paired children.
    struct BindPlane { V normal{}; float widthSquared{}; };
    BindPlane planes[skinParentCount]{};
    auto parentSlot=[&](int index){
        for(int i=0;i<skinParentCount;i++)if(m.skinParent[i].index==index)return i;
        return -1;
    };
    for(auto pair:m.skin){
        if(!valid(pair.right) || !valid(pair.left))continue;
        const auto& a=s.bones[pair.right];
        const auto& b=s.bones[pair.left];
        if(a.parent!=b.parent || !valid(a.parent))continue;
        const int j=parentSlot(a.parent);
        if(j<0)continue;
        const V span=sub(a.rest.p,b.rest.p);
        const float width=dot(span,span);
        if(width>planes[j].widthSquared && width<.36f){
            planes[j]={span,width};
        }
    }
    constexpr float minWidthSquared=1e-6f;
    for(auto& plane:planes)if(plane.widthSquared>minWidthSquared)
        plane.normal=mul(plane.normal,1/std::sqrt(plane.widthSquared));
    s.skinPaired=s.skinMirrored=0;
    for(auto pair:m.skin){
        const int a=pair.right,b=pair.left;
        if(!valid(a) || !valid(b) || a==b || s.target[a] || s.target[b])continue;
        ++s.skinPaired;
        const int ap=s.bones[a].parent,bp=s.bones[b].parent;
        if(!valid(ap) || !valid(bp) || ap>=a || bp>=b)continue;
        V ra,rb,normal;
        if(ap==bp){
            const int j=parentSlot(ap);
            if(j<0 || !(planes[j].widthSquared>minWidthSquared))continue;
            ra=rb=identity;
            normal=planes[j].normal;
        }else{
            if(!s.target[bp] || s.peer[bp]!=ap)continue;
            ra=s.restQ[ap];
            rb=s.restQ[bp];
            normal=s.plane[bp];
        }
        V ar=s.bones[a].rest.q,br=s.bones[b].rest.q,goal;
        if(!unit(ar) || !unit(br) || !reflectedLocalRotation(ar,br,s.local[a].q,ra,rb,normal,goal))continue;
        s.restQ[a]=product(ra,ar);
        s.restQ[b]=product(rb,br);
        mirrorGeometry(s,a,b,ra,rb,normal);
        s.plane[b]=normal;
        s.local[b].q=goal;
        s.target[b]=true;
        s.peer[b]=a;
        ++s.skinMirrored;
    }
}
inline V channel(const float* frame,uint16_t id,V fallback){
    uint32_t bits[4];
    std::memcpy(bits,frame+(id&0x7fff),sizeof(bits));
    uint32_t base[4];
    std::memcpy(base,&fallback,sizeof(base));
    for(int i=0;i<4;i++)if(bits[i]==UINT32_MAX)bits[i]=base[i];
    V result;
    std::memcpy(&result,bits,sizeof(result));
    return result;
}
// Prepare a private input to the game's own FK pass. A missing channel
// can point at a shared sentinel. Never change that channel in place.
// Reflect only the right side of the current native frame. The job writes
// the result to exclusive left channels after every source transform is read.
inline int mirrorStagePose(Scratch& s,const Map& m,int count,const float* frame,
                           const Record* records,int primary,size_t frameFloats){
    if(count<2*pairs || count>maxBones)return 1;
    const auto valid=[frameFloats](uint16_t id){return (id&0x8000) || fitsChannel(id,frameFloats);};
    std::memset(s.target,0,sizeof(s.target));
    std::memset(s.geometry,0,sizeof(s.geometry));
    bool source[maxBones]{};
    for(int i=0;i<pairs;i++){
        const int a=m.right[i],b=m.left[i];
        if(a<0 || b<0 || a>=count || b>=count || a==b || source[a] || source[b] || s.target[a] || s.target[b])return 2;
        if(s.slot[a]<0 || s.slot[b]<0)return 3;
        source[a]=s.target[b]=true;
        s.peer[b]=a;
    }
    const int common=s.bones[m.right[0]].parent;
    if(common<0 || common>=count || common!=s.bones[m.left[0]].parent)return 4;
    for(int i=0;i<count;i++){
        if(s.slot[i]<0)continue;
        const auto& r=records[i];
        if(!valid(r.rot) || !valid(r.pos) || !valid(r.scale))return 24;
        const auto& bind=s.bones[i].rest;
        const auto readChannel=[&](uint16_t id,V fallback){
            return (id&0x8000)?fallback:channel(frame,id,fallback);
        };
        s.local[i]={readChannel(r.rot,bind.q),readChannel(r.pos,bind.p),readChannel(r.scale,bind.s)};
    }

    bool needed[maxBones]{};
    for(int i=0;i<count;i++){
        if(!s.target[i] && !source[i])continue;
        for(int j=i;j!=common;){
            if(j<0 || j>=count || s.slot[j]<0 || s.bones[j].parent>=j)return 5;
            needed[j]=true;
            j=s.bones[j].parent;
        }
    }
    // Pair only paths between the same two anatomical landmarks.
    s.helpers=s.unpaired=0;
    for(int j=1;j<pairs;j++){
        int a=s.bones[m.right[j]].parent,b=s.bones[m.left[j]].parent;
        int depth=0;
        while(a!=common && b!=common && !source[a] && !s.target[b] &&
              !source[b] && !s.target[a] && a!=b){
            a=s.bones[a].parent;
            b=s.bones[b].parent;
            ++depth;
        }
        if(!s.target[b] || s.peer[b]!=a)continue;
        a=s.bones[m.right[j]].parent;
        b=s.bones[m.left[j]].parent;
        for(int k=0;k<depth;k++){
            s.target[b]=true;
            s.peer[b]=a;
            source[a]=true;
            ++s.helpers;
            a=s.bones[a].parent;
            b=s.bones[b].parent;
        }
    }

    s.restQ[common]=s.poseQ[common]={0,0,0,1};
    s.restP[common]={};
    for(int i=0;i<count;i++){
        if(!needed[i])continue;
        const auto& bone=s.bones[i];
        V bindRotation=bone.rest.q;
        if(!unit(bindRotation))return 6;
        s.restQ[i]=product(s.restQ[bone.parent],bindRotation);
        s.restP[i]=add(s.restP[bone.parent],turn(s.restQ[bone.parent],bone.rest.p));
        if(s.target[i])continue;
        if(!unit(s.local[i].q))return 6;
        s.poseQ[i]=product(s.poseQ[bone.parent],s.local[i].q);
    }

    V normal=sub(s.restP[m.right[1]],s.restP[m.left[1]]);
    const float width=std::sqrt(dot(normal,normal));
    if(!(width>0.12f && width<0.9f))return 7;
    normal=mul(normal,1/width);
    for(int i=0;i<count;i++){
        if(!needed[i] || source[i])continue;
        const int parent=s.bones[i].parent;
        if(!s.target[i]){
            ++s.unpaired;
            s.poseQ[i]=product(s.poseQ[parent],s.local[i].q);
            continue;
        }
        const int right=s.peer[i],rightParent=s.bones[right].parent;
        s.plane[i]=normal;
        const V delta=product(s.poseQ[right],inv(s.restQ[right]));
        s.poseQ[i]=product(reflectRotation(delta,normal),s.restQ[i]);
        auto& rotation=s.local[i].q;
        rotation=product(inv(s.poseQ[parent]),s.poseQ[i]);
        if(!unit(rotation))return 8;
        mirrorGeometry(s,right,i,s.restQ[rightParent],s.restQ[parent],normal);
    }

    const int primaryBones=primary<count?primary:count;
    mirrorShoulder(s,m,primaryBones,normal);
    mirrorDeformation(s,m,primaryBones);
    return 0;
}

enum class Gait { off, rest, stride };

struct ArmSwing {
    uint64_t time{};
    float center{},weight{},correction{};

    void update(float pitch,Gait gait,uint64_t now){
        if(!time || now<time || now-time>200){
            *this={now,pitch,0,0};
            return;
        }
        const float dt=float(now-time)*.001f;
        time=now;
        constexpr float fullTurn=6.2831853f;
        const float offset=std::remainder(pitch-center,fullTurn);
        const bool walking=gait==Gait::stride;
        // Follow the center of the swing more slowly than a stride. Keep the
        // same reference as the native graph blends walking into running.
        const float follow=-std::expm1(-dt/(walking?.75f:.08f));
        center=std::remainder(center+offset*follow,fullTurn);
        weight=std::clamp(weight+(walking?1:-1)*dt/.12f,0.f,1.f);
        // At full weight the reflected angle is center - (pitch - center).
        // Bound the excursion while the reference catches up to a new stance.
        correction=-2*weight*std::clamp(offset*(1-follow),-.70f,.70f);
    }
};

inline bool applyOppositeSwing(Scratch& s,const Map& m,ArmSwing& swing,Gait gait,
                               uint64_t now,bool evaluate,const Record* records){
    if(gait==Gait::off){
        swing={};
        return false;
    }
    const int left=m.left[1],right=m.right[1],elbow=m.right[2],hand=m.right[3];
    const int chest=s.bones[m.right[0]].parent;
    const V axis=s.plane[left];
    if(evaluate){
        V chestBind=s.bones[chest].rest.q;
        auto offsetFrom=[&](int joint,int ancestor,V& offset){
            while(joint>ancestor && s.bones[joint].parent>=ancestor){
                const int parent=s.bones[joint].parent;
                offset=add(offset,turn(s.poseQ[parent],s.local[joint].p));
                joint=parent;
            }
            return joint==ancestor;
        };
        V upper{},lower{};
        if((records[right].rot&0x8000) || !unit(chestBind) ||
           !offsetFrom(elbow,right,upper) || !offsetFrom(hand,elbow,lower)){
            swing={};
            return false;
        }
        const V down=turn(inv(chestBind),mul(s.bones[chest].rest.p,-1));
        const V inPlane=sub(down,mul(axis,dot(down,axis)));
        // Measure between the elbow and wrist so the swing accounts for the
        // gun hand even when the native right elbow bends during a stride.
        const V arm=add(upper,mul(lower,.5f));
        const float forward=dot(axis,cross(inPlane,arm)),vertical=dot(inPlane,arm);
        // A nearly lateral upper arm or a missing chest reference has no
        // reliable forward/back angle.
        if(!(forward*forward+vertical*vertical>1e-6f) ||
           !std::isfinite(forward) || !std::isfinite(vertical)){
            swing={};
            return false;
        }
        swing.update(std::atan2(forward,vertical),gait,now);
    }
    if(!swing.time || now<swing.time || now-swing.time>100 || std::fabs(swing.correction)<1e-4f)return false;

    // Rotate the left humerus about its own joint. Its descendants inherit the
    // swing with their native mirrored bend, twist, grip and offsets intact.
    const V parent=s.poseQ[s.bones[left].parent];
    const V localAxis=turn(inv(parent),axis);
    const float half=.5f*swing.correction;
    V delta=mul(localAxis,std::sin(half));
    delta.w=std::cos(half);
    V rotation=product(delta,s.local[left].q);
    if(!unit(rotation))return false;
    s.local[left].q=rotation;
    return true;
}

struct StageWrites { unsigned rotations{},positions{},scales{},skipped{}; };

inline StageWrites writeStagePose(const Scratch& s,int count,float* frame,
                                  const Record* records,int recordCount,size_t frameFloats){
    // A channel may be shared across bones or even across transform components.
    // Count every record that the job could read, including bones outside the left mask.
    uint8_t readers[nativeFrameFloats/4]{};
    auto countReader=[&](uint16_t id){
        if(!fitsChannel(id,frameFloats))return;
        auto& readersOfChannel=readers[channelOffset(id)/4];
        if(readersOfChannel<2)++readersOfChannel;
    };
    for(int i=0;i<recordCount;i++){
        const auto& r=records[i];
        countReader(r.rot);
        countReader(r.pos);
        countReader(r.scale);
    }
    StageWrites result;
    auto write=[&](uint16_t id,const V& value,unsigned& done){
        if((id&0x8000) || !fitsChannel(id,frameFloats) || readers[channelOffset(id)/4]!=1){
            ++result.skipped;
            return;
        }
        std::memcpy(frame+channelOffset(id),&value,sizeof value);
        ++done;
    };
    for(int i=0;i<count;i++){
        if(!s.target[i])continue;
        const auto& r=records[i];
        const auto& pose=s.local[i];
        write(r.rot,pose.q,result.rotations);
        if(s.geometry[i]&mirrorPosition)write(r.pos,pose.p,result.positions);
        if(s.geometry[i]&mirrorScale)write(r.scale,pose.s,result.scales);
    }
    return result;
}
}
