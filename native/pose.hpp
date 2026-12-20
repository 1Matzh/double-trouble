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
    "skel_%c_collarbone","mh_%c_pec","mh_%c_sterno","bm_%c_spine3pinch"
};
constexpr int deformationCount=sizeof(deformation)/sizeof(deformation[0]);
struct Pair { int right=-1,left=-1; };
struct Map {
    int right[pairs],left[pairs];
    Pair thigh{},knee{},foot{};
    Pair branch[branchCount]{};
    Pair skin[deformationCount]{};
    int sternum=-1;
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
// Time-stamped samples in chest space. The elbow tracks cadence even
// when the forearm folds up and the wrist barely moves while running.
struct ArmSample { double time; V q[3]; };
struct Swing {
    static constexpr int capacity=256;
    ArmSample history[capacity]{};
    int head{},size{};
    float halfCycle{},delay{};
    bool moving{},fast{};
    double start{};
    float initial{};
    double anchor{};
    void reset(){
        moving=fast=initialized=locked=false;
        size=head=direction=0;
        angle=peak=weight=halfCycle=delay=prevDt=0;
        previousTime=0;
    }
    double last{},peakTime{},previousTime{},lastMotion{},vertex{};
    float prevDelta{},prevDt{};
    V prior{};
    float angle{},peak{},previous{},center{},radius{},weight{};
    int direction{};
    bool initialized{},locked{};
    void update(V arm,V axis,double now,bool walking,ArmSample& out,bool reverse,bool running){
        V v=sub(arm,mul(axis,dot(arm,axis)));
        float d=dot(v,v);
        if(!(d>.0064f && d<1.44f)){reset();return;}
        v=mul(v,1/std::sqrt(d));
        float dt=float(now-last);
        if(!initialized || dt>.20f || dt<0){
            reset();initialized=true;last=peakTime=lastMotion=now;prior=v;
            dt=0;
        }
        float estimate=running?.26f:.45f;
        if(walking && (!moving || running!=fast)){
            if(!moving){
                start=now;initial=angle;delay=estimate;size=0;
            }
            previousTime=0;direction=0;locked=false;peak=angle;
            peakTime=lastMotion=now;
        }
        moving=walking;fast=running;
        if(!size || now-history[head].time>=.007){
            head=(head+1)%capacity;
            history[head]=out;
            if(size<capacity)++size;
        }
        bool repeated=dt<.001f;
        if(!repeated)last=now;
        float delta=std::atan2(dot(axis,cross(prior,v)),dot(prior,v));
        if(!repeated){
            prior=v;
            angle+=delta;
            if(std::abs(delta)>.10f*dt)lastMotion=now;
            // A pose change, a held gesture or stopping breaks the cycle.
            if(!walking || std::abs(delta)>.55f || now-peakTime>.90 || now-lastMotion>.16 ||
               (locked && std::abs(angle-center)>radius*1.9f+.17f)){
                direction=0;locked=false;previousTime=0;peak=angle;peakTime=now;
            }
            if(!direction && std::abs(angle-peak)>.018f)
                direction=angle>peak?1:-1;
            if(direction && direction*(angle-peak)>0){
                peak=angle;peakTime=now;
                vertex=now;
            }else if(direction && prevDt>0 && direction*prevDelta>0 && direction*delta<=0){
                // Interpolate the zero of angular velocity between sample midpoints.
                float u=prevDelta/prevDt,w=delta/dt;
                vertex=now-.5*dt+.5*(prevDt+dt)*w/(u-w);
            }
            prevDt=dt;
            prevDelta=delta;
            if(direction && direction*(peak-angle)>.018f){
                double half=vertex-previousTime;
                float span=std::abs(peak-previous);
                if(previousTime>0 && half>.15 && half<.86 && span>.055f && span<2.3f){
                    halfCycle=locked?.65f*halfCycle+.35f*float(half):float(half);
                    anchor=vertex;
                    float mid=(previous+peak)*.5f;
                    center=locked ? center+.35f*(mid-center) : mid;
                    radius=span*.5f;
                    locked=true;
                }else locked=false;
                previous=peak;previousTime=vertex;
                peak=angle;peakTime=now;direction=-direction;
                vertex=now;
            }
            // A missed extremum should not send both hands back to the same frame.
            bool active=walking && now-lastMotion<.16 && now-peakTime<.90;
            weight=std::fmin(1.f,std::fmax(0.f,weight+(active?30.f:-8.f)*dt));
            float goal=locked?halfCycle:estimate;
            if(walking)delay+=std::fmax(-.55f*dt,std::fmin(.55f*dt,goal-delay));
        }
        if(weight<=0 || delay<=0)return;
        // Before there is a previous step, oppose the first shoulder excursion.
        // Fade to the first recorded pose as the history fills.
        if(now-start<delay){
            const auto& first=history[(head+capacity-size+1)%capacity];
            float fade=float(1-(now-start)/delay);
            float a=std::fmax(-.32f,std::fmin(.32f,initial-angle))*fade;
            V q=mul(axis,std::sin(.5f*a));
            q.w=std::cos(.5f*a);
            for(int j=0;j<3;j++)out.q[j]=mixRotation(out.q[j],product(q,first.q[j]),weight);
            return;
        }
        // At each extremum the other arm is at the opposite extremum.
        // In reverse mode the sample time decreases between cycle wraps.
        double lag=delay;
        if(reverse && locked && now-start>=2*delay)lag=std::fmod(lag+2*(now-anchor),2*lag);
        double at=now-lag;
        if(at>=history[head].time){
            double span=now-history[head].time;
            if(span>0)for(int j=0;j<3;j++)
                out.q[j]=mixRotation(out.q[j],history[head].q[j],weight*float(lag/span));
            return;
        }
        int i=head;
        for(int k=1;k<size;k++){
            int prev=(i+capacity-1)%capacity;
            if(history[prev].time<=at){
                const auto& a=history[prev];
                const auto& b=history[i];
                float t=float((at-a.time)/(b.time-a.time));
                for(int j=0;j<3;j++)
                    out.q[j]=mixRotation(out.q[j],mixRotation(a.q[j],b.q[j],t),weight);
                return;
            }
            i=prev;
        }
    }
};
struct Scratch {
    alignas(32) V frame[maxBones*3];
    Record records[maxBones];
    int slot[maxBones];
    Bone bones[maxBones];
    Tr local[maxBones];
    V restQ[maxBones],poseQ[maxBones],restP[maxBones],plane[maxBones];
    bool target[maxBones];
    uint8_t geometry[maxBones];
    int peer[maxBones];
    unsigned helpers,unpaired;
    float wristError,shoulderError,bodyAngle;
    bool limited,bodyAxisResolved;
    unsigned branchMask,ribMask;
    unsigned skinPaired,skinMirrored;
    unsigned positionsMirrored,scalesMirrored;
    float positionChangeMm,scaleChange;
    float skinDegrees;
    float branchDegrees[3],ribDegrees[3],sideMm[3];
};
// Compare the game's evaluated legs in pelvis space. Swapping the two
// legs and reflecting them negates this signature exactly.
struct Step {
    V foot,knee;
    float inner(Step b)const{return dot(foot,b.foot)+dot(knee,b.knee);}
};
struct LegPhase {
    static constexpr int capacity=192;
    struct Sample {
        double time;
        Step step;
        Tr pose[pairs+branchCount];
    };
    Sample frames[capacity];
    int size{},head{};
    // advance: -2 first lock, -1 no new sample, 0 hold, 1 next, 2 skip one.
    int offset{},drift{},advance=-1;
    float lag{};
    void reset(){head=size=offset=drift=0;lag=0;advance=-1;}
    const Sample* capture(Step step,double now){
        lag=0;
        advance=-1;
        if(size && (now<frames[head].time || now-frames[head].time>.20))reset();
        bool fresh=!size || now-frames[head].time>.004;
        if(fresh){
            head=(head+1)%capacity;
            if(size<capacity)++size;
        }
        frames[head].time=now;
        frames[head].step=step;
        // The matcher estimates the step length. Playback has its own cursor:
        // ambiguous feet near a crossing must not randomly seek the arm.
        int best=0;
        float cost=1e6f;
        for(int j=1;j<size;j++){
            const Sample& old=frames[(head+capacity-j)%capacity];
            if(now-old.time>1.)break;
            float d=step.inner(old.step);
            if(d>=0){
                if(best)break;
                continue;
            }
            float error=step.inner(step)+old.step.inner(old.step)+2*d;
            if(error<cost){cost=error;best=j;}
        }
        bool reliable=best>0 && cost<.35f*step.inner(step);
        if(!offset){
            // Require a bracketed minimum, not the oldest available frame.
            if(!reliable || best+1>=size)return nullptr;
            offset=best;
            advance=-2;
        }else if(fresh){
            int change=0;
            int diff=best-offset;
            int sign=diff>0?1:-1;
            if(!reliable || !diff)drift=0;
            else{
                drift=drift*sign>0?drift+sign:sign;
                // Demand consistent evidence before changing the cursor.
                // At most one extra or missing sample per correction.
                int confirmations=std::abs(diff)>2?2:std::abs(diff)>1?4:8;
                if(std::abs(drift)>=confirmations){
                    change=sign;
                    drift=0;
                }
            }
            offset+=change;
            advance=1-change;
        }
        const auto& match=frames[(head+capacity-offset)%capacity];
        lag=float(now-match.time);
        return &match;
    }
    void apply(Scratch& s,const Map& m,int count,double now){
        auto valid=[&](int i){return i>=0 && i<count && s.slot[i]>=0;};
        V feet[2],knees[2];
        for(int side=0;side<2;side++){
            auto index=[side](Pair p){return side?p.right:p.left;};
            int t=index(m.thigh),k=index(m.knee),f=index(m.foot);
            if(!valid(t)||!valid(k)||!valid(f)||s.bones[k].parent!=t||s.bones[f].parent!=k){
                reset();return;
            }
            V thigh=s.local[t].q,calf=s.local[k].q;
            if(!unit(thigh)||!unit(calf)){reset();return;}
            knees[side]=add(s.local[t].p,turn(thigh,s.local[k].p));
            feet[side]=add(knees[side],turn(product(thigh,calf),s.local[f].p));
        }
        if(s.bones[m.thigh.left].parent!=s.bones[m.thigh.right].parent){reset();return;}
        V n=sub(s.bones[m.thigh.right].rest.p,s.bones[m.thigh.left].rest.p);
        float width=std::sqrt(dot(n,n));
        if(!(width>.04f && width<.6f)){reset();return;}
        n=mul(n,1/width);
        Step step{sub(feet[0],reflect(feet[1],n)),sub(knees[0],reflect(knees[1],n))};
        const Sample* sample=capture(step,now);
        for(int j=0;j<pairs+branchCount;j++){
            int i=j<pairs?m.right[j]:m.branch[j-pairs].right;
            if(!valid(i))continue;
            frames[head].pose[j]=s.local[i];
            // Only the reflection source changes. prepare() copies original
            // right channels from the raw frame to the game's output.
            if(sample)s.local[i]=sample->pose[j];
        }
    }
};
// Express the body's bind lateral axis in the evaluated chest frame. The
// full chain gives model coordinates, before the entity is placed in world space.
inline bool resolveBodyNormal(const Scratch& s,int common,V n,bool includeRoot,V& axis){
    V rest{0,0,0,1},live=rest;
    for(int i=common;i>=0;){
        const int parent=s.bones[i].parent;
        if(parent==-1 && !includeRoot)break;
        if(parent < -1 || parent>=i || s.slot[i]<0)return false;
        V a=s.bones[i].rest.q,b=s.local[i].q;
        if(!unit(a) || !unit(b))return false;
        rest=product(a,rest);
        live=product(b,live);
        i=parent;
    }
    V result=turn(inv(live),turn(rest,n));
    if(!unit(result))return false;
    axis=result;
    return true;
}
// Change the reflection plane with a proper rotation: S(axis) * S(n).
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
inline bool reflectedLocalRotation(V rightRest,V leftRest,V rotation,
                                   V rightParent,V leftParent,V normal,V& goal){
    if(!unit(rotation))return false;
    V delta=product(product(rightParent,product(rotation,inv(rightRest))),inv(rightParent));
    V reflected=product(product(inv(leftParent),reflectRotation(delta,normal)),leftParent);
    goal=product(reflected,leftRest);
    return unit(goal);
}
constexpr uint8_t mirrorPosition=1,mirrorScale=2;
inline bool finiteAxes(V v){return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);}
inline V reflectedAxes(V v,V from,V to,V normal){
    return turn(inv(to),reflect(turn(from,v),normal));
}
inline void mirrorAuxiliaryGeometry(Scratch& s,int a,int b,V ra,V rb,V ar,V br,V normal){
    const Tr& right=s.local[a];
    const Tr& rightRest=s.bones[a].rest;
    const Tr& leftRest=s.bones[b].rest;
    Tr& left=s.local[b];
    const V displacement=sub(right.p,rightRest.p);
    V position=add(leftRest.p,reflectedAxes(displacement,ra,rb,normal));
    if(finiteAxes(position)){
        const V diff=sub(position,left.p);
        s.positionChangeMm=std::fmax(s.positionChangeMm,1000*std::sqrt(dot(diff,diff)));
        position.w=left.p.w;
        left.p=position;
        s.geometry[b]|=mirrorPosition;
        ++s.positionsMirrored;
    }

    constexpr float epsilon=1e-6f;
    if(!(std::fabs(rightRest.s.x)>epsilon && std::fabs(rightRest.s.y)>epsilon &&
         std::fabs(rightRest.s.z)>epsilon))return;
    const V stretch{right.s.x/rightRest.s.x,right.s.y/rightRest.s.y,right.s.z/rightRest.s.z,0};
    if(!finiteAxes(stretch))return;
    const V from=product(rb,br),to=product(ra,ar);
    // The game stores three scale axes. Take the diagonal of the reflected
    // stretch in the receiving bone's bind frame, where shear can't be stored.
    auto along=[&](V axis){
        V v=reflectedAxes(axis,from,to,normal);
        return v.x*v.x*stretch.x+v.y*v.y*stretch.y+v.z*v.z*stretch.z;
    };
    const V scale{leftRest.s.x*along({1,0,0,0}),leftRest.s.y*along({0,1,0,0}),
                  leftRest.s.z*along({0,0,1,0}),left.s.w};
    if(!finiteAxes(scale))return;
    const V diff=sub(scale,left.s);
    s.scaleChange=std::fmax(s.scaleChange,std::fmax(std::fabs(diff.x),std::fmax(std::fabs(diff.y),std::fabs(diff.z))));
    left.s=scale;
    s.geometry[b]|=mirrorScale;
    ++s.scalesMirrored;
}
inline void mirrorShoulder(Scratch& s,const Map& m,int count,V n,bool currentPose=false){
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
        V ar=s.bones[a].rest.q,br=s.bones[b].rest.q,prev=s.local[b].q;
        if(!unit(ar)||!unit(br)||!unit(prev))continue;
        constexpr V identity{0,0,0,1};
        const V ra=central?identity:s.restQ[ap],rb=central?identity:s.restQ[bp];
        V goal;
        if(!reflectedLocalRotation(ar,br,s.local[a].q,ra,rb,axis,goal))continue;
        const V previousPosition=s.local[b].p;
        if(currentPose){
            mirrorAuxiliaryGeometry(s,a,b,ra,rb,ar,br,axis);
        }else{
            V shift=sub(s.local[a].p,s.bones[a].rest.p);
            if(!(dot(shift,shift)<.04f))continue;
            V pos=add(s.bones[b].rest.p,turn(inv(rb),reflect(turn(ra,shift),axis)));
            if(!(dot(pos,pos)<4))continue;
            pos.w=s.bones[b].rest.p.w;
            s.local[b].p=pos;
        }
        if(j==19 || j==20 || j==23){
            const V diff=sub(s.local[b].p,previousPosition);
            s.sideMm[j==19?0:j==20?1:2]=1000*std::sqrt(dot(diff,diff));
        }
        s.restQ[a]=product(ra,ar);
        s.restQ[b]=product(rb,br);
        s.plane[b]=axis;
        if(j<3)s.branchDegrees[j]=angleDegrees(prev,goal);
        s.local[b].q=goal;
        s.target[b]=true;
        s.peer[b]=a;
        s.branchMask|=1u<<j;
    }
}
inline void mirrorDeformation(Scratch& s,const Map& m,int count){
    auto valid=[&](int i){return i>=0 && i<count && s.slot[i]>=0;};
    constexpr V identity{0,0,0,1};
    // Some mirrored children of the sternum share an origin. Use one
    // plane for that parent, defined by its most separated paired branches.
    V chestNormal{};
    float chestWidth=0;
    if(valid(m.sternum)){
        for(auto pair:m.skin){
            if(!valid(pair.right) || !valid(pair.left))continue;
            const auto& a=s.bones[pair.right];
            const auto& b=s.bones[pair.left];
            if(a.parent!=m.sternum || b.parent!=m.sternum)continue;
            const V span=sub(a.rest.p,b.rest.p);
            const float width=dot(span,span);
            if(width>chestWidth && width<.36f){
                chestNormal=span;
                chestWidth=width;
            }
        }
        if(chestWidth>.0016f)chestNormal=mul(chestNormal,1/std::sqrt(chestWidth));
    }
    s.skinPaired=s.skinMirrored=0;
    s.skinDegrees=0;
    for(auto pair:m.skin){
        const int a=pair.right,b=pair.left;
        if(!valid(a) || !valid(b) || a==b || s.target[a] || s.target[b])continue;
        ++s.skinPaired;
        const int ap=s.bones[a].parent,bp=s.bones[b].parent;
        if(!valid(ap) || !valid(bp) || ap>=a || bp>=b)continue;
        V ra,rb,normal;
        if(ap==bp && ap==m.sternum){
            if(!(chestWidth>.0016f))continue;
            ra=rb=identity;
            normal=chestNormal;
        }else{
            if(!s.target[bp] || s.peer[bp]!=ap)continue;
            ra=s.restQ[ap];
            rb=s.restQ[bp];
            normal=s.plane[bp];
        }
        V ar=s.bones[a].rest.q,br=s.bones[b].rest.q,goal;
        if(!unit(ar) || !unit(br) || !reflectedLocalRotation(ar,br,s.local[a].q,ra,rb,normal,goal))continue;
        V prev=s.local[b].q;
        if(unit(prev))s.skinDegrees=std::fmax(s.skinDegrees,angleDegrees(prev,goal));
        mirrorAuxiliaryGeometry(s,a,b,ra,rb,ar,br,normal);
        s.restQ[a]=product(ra,ar);
        s.restQ[b]=product(rb,br);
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
inline int prepare(Scratch& s,const Map& m,int count,const float* src,const Record* rec,float aim=0,float body=0,int primary=maxBones,
                   Swing* swing=nullptr,double now=0,bool walking=false,bool reverse=false,bool running=false,
                   LegPhase* legs=nullptr,bool currentPose=false){
    if(count<2*pairs || count>maxBones)return 1;
    std::memset(s.target,0,sizeof(s.target));
    std::memset(s.geometry,0,sizeof(s.geometry));
    s.positionsMirrored=s.scalesMirrored=0;
    s.positionChangeMm=s.scaleChange=0;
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
    if(legs){
        if(walking && !reverse && aim==0 && body==0)
            legs->apply(s,m,primary<count?primary:count,now);
        else legs->reset();
        if(!reverse)swing=nullptr;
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
    V axis=n;
    s.bodyAxisResolved=resolveBodyNormal(s,common,n,currentPose,axis);
    s.bodyAngle=std::acos(std::fmin(1.f,std::fabs(dot(n,axis))))*57.29578f;
    V correction=mirrorPlane(n,axis);
    if(!currentPose){
        const V stride=mixRotation({0,0,0,1},correction,body);
        const V barrel=turn(s.poseQ[m.right[3]],barrelAxis());
        correction=mixRotation(stride,aimCorrection(n,barrel,1),aim);
    }
    V original[pairs];
    for(int j=0;j<pairs;j++)original[j]=s.poseQ[m.right[j]];
    if(swing && aim==0 && body==0){
        ArmSample sample{now,{original[1],original[2],original[3]}};
        swing->update(sub(wristVector(m.right[2]),wristVector(m.right[1])),n,now,walking,sample,reverse,running);
        // The sample is already chest-relative. Let the parent carry torso motion once.
        // Change only the temporary reflection source. Keep the current grip.
        V grip=product(sample.q[2],inv(original[3]));
        for(int j=1;j<pairs;j++)
            s.poseQ[m.right[j]]=j<=3?sample.q[j-1]:product(grip,original[j]);
    }else if(swing)swing->reset();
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
        s.plane[i]=n;
        V delta=product(s.poseQ[a],inv(s.restQ[a]));
        s.poseQ[i]=product(reflectRotation(delta,n),s.restQ[i]);
        // Rotate the left chain around the clavicle's existing origin.
        // For paired children the common rotation cancels out in local space.
        if(currentPose || (belowShoulder[i] && (aim>0 || body>0)))
            s.poseQ[i]=product(correction,s.poseQ[i]);
        auto& l=s.local[i];
        l.q=product(inv(s.poseQ[parent]),s.poseQ[i]);
        if(!unit(l.q))return 8;
        if(!currentPose){
            V offset=turn(s.restQ[ap],sub(s.local[a].p,s.bones[a].rest.p));
            if(!(dot(offset,offset)<0.04f))return 9;
            V p=add(s.bones[i].rest.p,turn(inv(s.restQ[parent]),reflect(offset,n)));
            l.p={p.x,p.y,p.z,s.bones[i].rest.p.w};
            l.s=s.bones[i].rest.s;
        }
    }
    // Verify the reflected vectors with each arm's own clavicle origin.
    V rs=wristVector(m.right[1]),ls=wristVector(m.left[1]);
    V rightOrigin=currentPose?wristVector(m.right[0]):rs;
    V leftOrigin=currentPose?wristVector(m.left[0]):ls;
    V shoulderDelta;
    if(currentPose)
        shoulderDelta=sub(sub(ls,leftOrigin),reflect(sub(rs,rightOrigin),axis));
    else
        shoulderDelta=sub(sub(ls,s.restP[m.left[1]]),reflect(sub(rs,s.restP[m.right[1]]),n));
    s.shoulderError=std::sqrt(dot(shoulderDelta,shoulderDelta))*1000;
    V right=sub(wristVector(m.right[3]),rightOrigin);
    V left=sub(wristVector(m.left[3]),leftOrigin);
    V error=sub(left,currentPose?reflect(right,axis):turn(correction,reflect(right,n)));
    s.wristError=std::sqrt(dot(error,error))*1000;
    for(int j=1;j<pairs;j++)s.poseQ[m.right[j]]=original[j];
    mirrorShoulder(s,m,primary<count?primary:count,n,currentPose);
    if(currentPose)mirrorDeformation(s,m,primary<count?primary:count);
    // All posed channels now have distinct aligned storage. Preserve other
    // bones bit-for-bit, including the right arm, by using the original data.
    for(int i=0;i<count;i++){
        if(s.slot[i]<0)continue;
        auto& r=s.records[i];
        r=rec[i];
        const auto base=uint16_t(i*12);
        r.rot=base; r.pos=base+4; r.scale=base+8;
        if(s.target[i])
            std::memcpy(s.frame+i*3,&s.local[i].q,sizeof(V));
        else
            std::memcpy(s.frame+i*3,src+(rec[i].rot&0x7fff),16);
        if((s.target[i] && !currentPose) || (s.geometry[i]&mirrorPosition))
            std::memcpy(s.frame+i*3+1,&s.local[i].p,sizeof(V));
        else
            std::memcpy(s.frame+i*3+1,src+(rec[i].pos&0x7fff),16);
        if((s.target[i] && !currentPose) || (s.geometry[i]&mirrorScale))
            std::memcpy(s.frame+i*3+2,&s.local[i].s,sizeof(V));
        else
            std::memcpy(s.frame+i*3+2,src+(rec[i].scale&0x7fff),16);
    }
    return 0;
}

inline int mirrorCurrentPose(Scratch& s,const Map& m,int count,const float* frame,
                             const Record* records,int primary){
    return prepare(s,m,count,frame,records,0,0,primary,nullptr,0,false,false,false,nullptr,true);
}
}
