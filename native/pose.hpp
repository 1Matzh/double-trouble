#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace dt {
// The game stores local TRS in 3 float4s. Quaternions are xyzw.
struct V { float x,y,z,w; };
struct Tr { V q,p,s; };
struct Record { uint16_t pos,rot,scale,extra[3]; };
static_assert(sizeof(Tr)==48 && sizeof(Record)==12);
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
// First column of Rz * Rx * Ry for the ES9 attachment in the right hand.
// Measured in hand space, so camera, world heading and character scale cancel.
inline V barrelAxis(){
    constexpr float x=-1.1166f,y=.7183f,z=.7204f;
    return {std::cos(z)*std::cos(y)-std::sin(z)*std::sin(x)*std::sin(y),
            std::sin(z)*std::cos(y)+std::cos(z)*std::sin(x)*std::sin(y),
            -std::cos(x)*std::sin(y),0};
}
// The torso yaws during aim. Reflecting across its sagittal plane alone
// would send the second barrel across the chest. Compose that reflection
// with one whose plane contains the firing direction. The result is a
// proper rotation about the left shoulder, preserving all joint lengths.
inline V aimCorrection(V normal,V direction,float blend){
    constexpr V identity{0,0,0,1};
    if(!(blend>0 && blend<=1) || !unit(direction))return identity;
    V plane=sub(normal,mul(direction,dot(normal,direction)));
    float d=dot(plane,plane);
    if(!(d>.04f))return identity;
    plane=mul(plane,1/std::sqrt(d));
    V q=mul(cross(normal,plane),blend);
    q.w=1-blend+blend*dot(normal,plane);
    float f=1/std::sqrt(dot(q,q)+q.w*q.w);
    return {q.x*f,q.y*f,q.z*f,q.w*f};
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
constexpr const char* ribs[]={"mh_ribupper","mh_ribmid","mh_riblo"};
struct Pair { int right=-1,left=-1; };
struct Map {
    int right[pairs],left[pairs];
    Pair branch[branchCount]{};
    int anchor[3]={-1,-1,-1};
    int rib[3]={-1,-1,-1};
};
struct Bone { Tr rest; int parent; };
// Blend complete rotations, never Euler angles or last frame's wrist.
inline V mixRotation(V a,V b,float t){
    if(t<=0)return a;
    if(t>=1)return b;
    float k=dot(a,b)+a.w*b.w<0?-t:t;
    V v=add(mul(a,1-t),mul(b,k));
    v.w=a.w*(1-t)+b.w*k;
    float f=1/std::sqrt(dot(v,v)+v.w*v.w);
    return {v.x*f,v.y*f,v.z*f,v.w*f};
}
struct Motion {
    float aim{},body{};
    void advance(bool aiming,bool walking,bool releasing,float ms){
        auto ramp=[ms](float value,bool on,float duration){
            float next=value+(on?ms:-ms)/duration;
            return next<0?0.f:(next>1?1.f:next);
        };
        // Start following the body as the gun drops, even at zero foot speed.
        body=ramp(body,walking || releasing || aiming,releasing?60.f:160.f);
        aim=ramp(aim,aiming,aiming?120.f:75.f);
    }
};
struct Scratch {
    alignas(32) V frame[maxBones*3];
    Record records[maxBones];
    int slot[maxBones];
    Bone bones[maxBones];
    Tr local[maxBones];
    V restQ[maxBones],poseQ[maxBones],restP[maxBones];
    bool target[maxBones];
    int peer[maxBones];
    unsigned helpers,unpaired;
    float wristError,shoulderError,bodyAngle;
    bool limited;
    unsigned branchMask,ribMask;
    float branchDegrees[3],ribDegrees[3],sideMm[3];
};
// Express the neutral lateral axis in the live chest frame. Cancel the
// common world/root rotation, without editing the spine or the clavicle.
inline V bodyNormal(const Scratch& s,int common,V n){
    V rest{0,0,0,1},live=rest;
    for(int i=common;i>=0;){
        const int parent=s.bones[i].parent;
        if(parent==-1)break;
        if(parent<0 || parent>=i || s.slot[i]<0)return n;
        V a=s.bones[i].rest.q,b=s.local[i].q;
        if(!unit(a) || !unit(b))return n;
        rest=product(a,rest);
        live=product(b,live);
        i=parent;
    }
    V axis=turn(inv(live),turn(rest,n));
    return unit(axis)?axis:n;
}
// Apply a second reflection about the body plane instead of doubling
// the chest's yaw and roll on the free arm during a stride.
inline V mirrorPlane(V n,V axis){
    V q=cross(n,axis);
    q.w=dot(n,axis);
    if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};
    return q;
}
// Restrict only the inward component of the shoulder swing. Preserve
// elbow flexion, segment lengths, and the grip relative to the wrist.
inline V limitInward(V rotation,V original,V axis,float allowed,bool& limited){
    limited=false;
    V v=turn(rotation,original);
    float lateral=dot(v,axis);
    if(!(lateral>allowed) || !(dot(v,v)>allowed*allowed))return rotation;
    V tangent=sub(v,mul(axis,lateral));
    float sq=dot(tangent,tangent);
    if(sq<1e-8f){
        // A wrist directly across the body has no preferred tangent.
        // Recover the direction before correction, then a stable orthogonal axis.
        tangent=sub(original,mul(axis,dot(original,axis)));
        sq=dot(tangent,tangent);
        if(sq<1e-8f){
            tangent=cross(axis,std::abs(axis.z)<.8f?V{0,0,1,0}:V{0,1,0,0});
            sq=dot(tangent,tangent);
        }
    }
    V goal=add(mul(axis,allowed),mul(tangent,std::sqrt((dot(v,v)-allowed*allowed)/sq)));
    V delta=cross(v,goal);
    delta.w=dot(v,v)+dot(v,goal);
    float invLen=1/std::sqrt(dot(delta,delta)+delta.w*delta.w);
    limited=true;
    return product({delta.x*invLen,delta.y*invLen,delta.z*invLen,delta.w*invLen},rotation);
}
inline float angleDegrees(V a,V b){
    float cosine=std::fabs(dot(a,b)+a.w*b.w);
    return 114.59156f*std::acos(std::fmin(1.f,cosine));
}
// The central rib bones are shared. Only observe their local excursion.
// For shoulder branches transform each local delta through both parent
// bind frames. This leaves the arm chain, torso and weapon frames intact.
inline void mirrorShoulder(Scratch& s,const Map& m,int count,V n){
    auto valid=[&](int i){return i>=0 && i<count && s.slot[i]>=0;};
    s.branchMask=s.ribMask=0;
    for(int j=0;j<3;j++){
        s.sideMm[j]=s.branchDegrees[j]=s.ribDegrees[j]=0;
        int i=m.rib[j];
        if(!valid(i))continue;
        V rest=s.bones[i].rest.q,live=s.local[i].q;
        if(!unit(rest) || !unit(live))continue;
        s.ribMask|=1u<<j;
        s.ribDegrees[j]=angleDegrees(rest,live);
    }
    V normals[branchCount]{};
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
            axis=normals[k];
        }
        if(s.bones[a].parent!=ap || s.bones[b].parent!=bp || a<=ap || b<=bp)continue;
        V ar=s.bones[a].rest.q,br=s.bones[b].rest.q,q=s.local[a].q,prev=s.local[b].q;
        if(!unit(ar)||!unit(br)||!unit(q)||!unit(prev))continue;
        V identity{0,0,0,1};
        const V ra=central?identity:s.restQ[ap],rb=central?identity:s.restQ[bp];
        V delta=product(product(ra,product(q,inv(ar))),inv(ra));
        V reflected=product(product(inv(rb),reflectRotation(delta,axis)),rb);
        V goal=product(reflected,br);
        V shift=sub(s.local[a].p,s.bones[a].rest.p);
        if(!unit(goal) || !(dot(shift,shift)<.04f))continue;
        V pos=add(s.bones[b].rest.p,turn(inv(rb),reflect(turn(ra,shift),axis)));
        if(!(dot(pos,pos)<4))continue;
        pos.w=s.bones[b].rest.p.w;
        s.restQ[a]=product(ra,ar);
        s.restQ[b]=product(rb,br);
        normals[j]=axis;
        if(j==19 || j==20 || j==23){
            V diff=sub(pos,s.local[b].p);
            s.sideMm[j==19?0:j==20?1:2]=1000*std::sqrt(dot(diff,diff));
        }
        if(j<3)s.branchDegrees[j]=angleDegrees(prev,goal);
        s.local[b].q=goal;
        s.local[b].p=pos;
        // Keep the receiving side's scale (body shape and clothing fit).
        s.target[b]=true;
        s.branchMask|=1u<<j;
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
inline int prepare(Scratch& s,const Map& m,int count,const float* src,const Record* rec,float aim=0,float body=0,int primary=maxBones){
    if(count<2*pairs || count>maxBones)return 1;
    std::memset(s.target,0,sizeof(s.target));
    int source[maxBones]{};
    for(int i=0;i<pairs;i++){
        int a=m.right[i],b=m.left[i];
        if(a<0 || b<0 || a>=count || b>=count || a==b || source[a] || source[b] || s.target[a] || s.target[b])return 2;
        if(s.slot[a]<0 || s.slot[b]<0)return 3;
        s.target[b]=true;
        source[a]=1;
        s.peer[b]=a;
    }
    const int common=s.bones[m.right[0]].parent;
    if(common<0 || common>=count || common!=s.bones[m.left[0]].parent)return 4;
    for(int i=0;i<count;i++){
        if(s.slot[i]<0)continue;
        const auto& r=rec[i];
        auto& l=s.local[i];
        l.q=channel(src,r.rot,s.bones[i].rest.q);
        l.p=channel(src,r.pos,s.bones[i].rest.p);
        l.s=channel(src,r.scale,s.bones[i].rest.s);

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
    // Pair only paths between the same two known landmarks. Never infer
    // auxiliary joints from adjacent indices or touch a prop/cloth branch.
    s.helpers=s.unpaired=0;
    for(int j=1;j<pairs;j++){
        int a=s.bones[m.right[j]].parent,b=s.bones[m.left[j]].parent;
        int depth=0;
        while(a!=common && b!=common && !source[a] && !s.target[b]
              && !source[b] && !s.target[a] && a!=b){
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
            source[a]=1;
            ++s.helpers;
            a=s.bones[a].parent;
            b=s.bones[b].parent;
        }
    }
    s.restQ[common]=s.poseQ[common]={0,0,0,1};
    s.restP[common]={};
    for(int i=0;i<count;i++){
        if(!needed[i])continue;
        auto& b=s.bones[i];
        if(!unit(b.rest.q) || !unit(s.local[i].q))return 6;
        s.restQ[i]=product(s.restQ[b.parent],b.rest.q);
        s.poseQ[i]=product(s.poseQ[b.parent],s.local[i].q);
        s.restP[i]=add(s.restP[b.parent],turn(s.restQ[b.parent],b.rest.p));
    }
    V n=sub(s.restP[m.right[1]],s.restP[m.left[1]]);
    float length=std::sqrt(dot(n,n));
    if(!(length>0.12f && length<0.9f))return 7;
    n=mul(n,1/length);
    auto wristVector=[&](int i){
        V p{};
        while(i!=common){
            auto parent=s.bones[i].parent;
            p=add(p,turn(s.poseQ[parent],s.local[i].p));
            i=parent;
        }
        return p;
    };
    V axis=bodyNormal(s,common,n);
    s.bodyAngle=std::acos(std::fmin(1.f,std::fmax(-1.f,dot(n,axis))))*57.29578f;
    V stride=mixRotation({0,0,0,1},mirrorPlane(n,axis),body);
    V barrel=turn(s.poseQ[m.right[3]],barrelAxis());
    V correction=mixRotation(stride,aimCorrection(n,barrel,1),aim);
    s.limited=false;
    if(body>0){
        V arm=reflect(sub(wristVector(m.right[3]),wristVector(m.right[1])),n);
        // Fade the boundary out on return to the original idle pose.
        // Keep a wider envelope for sustained aim. Even if both input
        // flags lag, never permit a full sweep across the opposite shoulder.
        float reach=std::sqrt(dot(arm,arm));
        float margin=(.07f+.055f*aim)*body+(1-body)*reach;
        correction=limitInward(correction,arm,axis,margin,s.limited);
    }
    // Replace the free arm's rotations, including idle and walk layers.
    // Rotations are relative to bind frames so unequal left/right axes work.
    bool belowShoulder[maxBones]{};
    for(int i=0;i<count;i++){
        if(!needed[i] || source[i])continue;
        const int parent=s.bones[i].parent;
        belowShoulder[i]=i==m.left[1] || belowShoulder[parent];
        if(!s.target[i]){
            ++s.unpaired;
            s.poseQ[i]=product(s.poseQ[parent],s.local[i].q);
            continue;
        }
        const int a=s.peer[i],ap=s.bones[a].parent;
        V delta=product(s.poseQ[a],inv(s.restQ[a]));
        s.poseQ[i]=product(reflectRotation(delta,n),s.restQ[i]);
        // Leave the clavicle anchor intact. Each target is in common space,
        // so the correction cancels between successive child/parent frames.
        if(belowShoulder[i] && (aim>0 || body>0))s.poseQ[i]=product(correction,s.poseQ[i]);
        auto& l=s.local[i];
        l.q=product(inv(s.poseQ[parent]),s.poseQ[i]);
        if(!unit(l.q))return 8;
        V offset=turn(s.restQ[ap],sub(s.local[a].p,s.bones[a].rest.p));
        if(!(dot(offset,offset)<0.04f))return 9;
        V p=add(s.bones[i].rest.p,turn(inv(s.restQ[parent]),reflect(offset,n)));
        l.p={p.x,p.y,p.z,s.bones[i].rest.p.w};
        l.s=s.bones[i].rest.s;
    }
    // Measure symmetry before downstream IK, relative to the shoulders.
    // Use the common frame so motion of the entire torso cancels.
    V rs=wristVector(m.right[1]),ls=wristVector(m.left[1]);
    V shoulderDelta=sub(sub(ls,s.restP[m.left[1]]),reflect(sub(rs,s.restP[m.right[1]]),n));
    s.shoulderError=std::sqrt(dot(shoulderDelta,shoulderDelta))*1000;
    V right=sub(wristVector(m.right[3]),rs);
    V left=sub(wristVector(m.left[3]),ls);
    V error=sub(left,turn(correction,reflect(right,n)));
    s.wristError=std::sqrt(dot(error,error))*1000;
    mirrorShoulder(s,m,primary<count?primary:count,n);
    // All posed channels now have distinct aligned storage. Preserve other
    // bones bit-for-bit, including the right arm, by using the original data.
    for(int i=0;i<count;i++){
        if(s.slot[i]<0)continue;
        auto& r=s.records[i];
        r=rec[i];
        const auto base=uint16_t(i*12);
        r.rot=base; r.pos=base+4; r.scale=base+8;
        if(s.target[i]){
            std::memcpy(s.frame+i*3,&s.local[i],sizeof(Tr));
        }else{
            std::memcpy(s.frame+i*3,src+(rec[i].rot&0x7fff),16);
            std::memcpy(s.frame+i*3+1,src+(rec[i].pos&0x7fff),16);
            std::memcpy(s.frame+i*3+2,src+(rec[i].scale&0x7fff),16);
        }
    }
    return 0;
}
}
