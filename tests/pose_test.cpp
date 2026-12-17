#include "../native/pose.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
using namespace dt;
static Scratch s;
static void motionTests(){
    constexpr V identity{0,0,0,1}, n{1,0,0,0};
    for(float step:{8.f,16.f,33.f,50.f}){
        Motion m{};
        m.advance(true,false,false,200);
        assert(m.aim==1 && m.body==1);
        for(float ms=0;ms<80;ms+=step){
            float before=m.aim;
            m.advance(false,false,true,step);
            assert(m.aim<=before && m.body==1);
        }
        assert(m.aim==0);
        m.advance(false,false,false,200);
        assert(!m.aim && !m.body);
    }
    // With task-only aim the trigger edge can be absent. Bound a delayed
    // aim pose, then progressively narrow the envelope as the trigger lifts.
    Motion delayed{1,1};
    for(int i=0;i<7;i++){
        bool hit=false;
        V inward{.37f,-.1f,-.2f,0};
        V q=limitInward(identity,inward,n,.07f+.055f*delayed.aim,hit);
        assert(hit && turn(q,inward).x<=.12501f);
        delayed.advance(false,false,true,16);
    }
    // Two intermediate positions near the recorded release crossing,
    // a collinear arm and an already safe arm. No change in reach.
    for(V arm:{V{.375f,-.099f,.023f,0},V{.25f,.35f,.34f,0},V{.4f,0,0,0},V{-.3f,.1f,-.2f,0}}){
        bool limited=false;
        V q=limitInward(identity,arm,n,.07f,limited);
        V out=turn(q,arm);
        assert(unit(q) && limited==(arm.x>.07f));
        assert(out.x<=.07001f && std::abs(dot(out,out)-dot(arm,arm))<1e-5f);
    }
    // Realistic topology: root -> torso -> symmetric arm chains. Keep the
    // right arm steady in body space while the chest swings through a stride.
    static Scratch rig{};
    Map map{};
    Record channels[40]{};
    float raw[160]{};
    std::memset(raw,0xff,16);
    for(int i=0;i<40;i++){
        rig.slot[i]=i;
        rig.bones[i].parent=i-1;
        rig.bones[i].rest={identity,{},{1,1,1,1}};
        channels[i].rot=uint16_t(i*4);
        if(i==0)continue;
        raw[4*i+3]=1;
        if(i==1)continue;
        bool left=i<21;
        int j=(i-2)%pairs;
        (left?map.left:map.right)[j]=i;
        if(j==0)rig.bones[i].parent=1;
        if(j>=4 && (j-4)%3==0)rig.bones[i].parent=i-j+3;
        float x=j==0?.04f:j==1?.12f:j<=3?.26f:.01f;
        rig.bones[i].rest.p.x=left?-x:x;
    }
    float oldPeak=0,newPeak=0;
    for(int k=0;k<120;k++){
        float phase=k*.105f;
        float yaw=.13f*std::sin(phase),roll=.045f*std::cos(phase);
        V chest=product({0,0,std::sin(yaw/2),std::cos(yaw/2)},
                        {0,std::sin(roll/2),0,std::cos(roll/2)});
        V right=product(inv(chest),V{0,.6051864f,0,.7960838f});
        assert(unit(right));
        std::memcpy(raw+4,&chest,16);
        std::memcpy(raw+4*map.right[1],&right,16);
        for(int walking=0;walking<=1;walking++){
            assert(!prepare(rig,map,40,raw,channels,0,float(walking)));
            V r=turn(product(chest,rig.poseQ[map.right[3]]),n);
            V l=turn(product(chest,rig.poseQ[map.left[3]]),mul(n,-1));
            V error=sub(reflect(r,n),l);
            float mm=520*std::sqrt(dot(error,error));
            auto& peak=walking?newPeak:oldPeak;
            peak=std::fmax(peak,mm);
            assert(!std::memcmp(rig.frame+3*map.right[1],&right,16));
            assert(!std::memcmp(rig.frame+3,&chest,16));
        }
    }
    assert(oldPeak>10 && newPeak<.01f);
    std::printf("Synthetic stride peak error %.3f -> %.3f mm\n",oldPeak,newPeak);
}
static void shoulderTests(){
    static Scratch rig{};
    Map map{};
    constexpr int count=39+2*branchCount+3;
    Record channels[count]{};
    float raw[4*count]{};
    std::memset(raw,0xff,16);
    for(int i=0;i<count;i++){
        rig.slot[i]=i;
        rig.bones[i] = {{{0,0,0,1},{},{1,1,1,1}},0};
        if(!i)continue;
        raw[4*i+3]=1;
        channels[i].rot=uint16_t(4*i);
        if(i>38)continue;
        bool left=i<=19;
        int j=(i-1)%19;
        (left?map.left:map.right)[j]=i;
        rig.bones[i].parent=j==0?0:i-1;
        rig.bones[i].rest.p.x=left?-.08f:.08f;
    }
    for(int j=0;j<branchCount;j++){
        int a=39+j*2,b=a+1,k=shoulder[j].parent;
        map.branch[j]={a,b};
        rig.bones[a].parent=k<0?map.right[k==upperArm?1:0]:map.branch[k].right;
        rig.bones[b].parent=k<0?map.left[k==upperArm?1:0]:map.branch[k].left;
        if(k<=spine4){
            map.anchor[spine4-k]=0;
            rig.bones[a].parent=rig.bones[b].parent=0;
            rig.bones[a].rest.p.x=.1f;
            rig.bones[b].rest.p.x=-.1f;
        }
        raw[a*4+1]=.6f;
        raw[a*4+3]=.8f;
        raw[b*4]=.6f;
        raw[b*4+3]=.8f;
    }
    for(int j=0;j<3;j++){
        int i=map.rib[j]=count-3+j;
        raw[i*4+2]=.6f;
        raw[i*4+3]=.8f;
    }
    assert(!prepare(rig,map,count,raw,channels));
    assert(rig.branchMask==0xffffff && rig.ribMask==7);
    for(auto pair:map.branch){
        assert(!std::memcmp(rig.frame+3*pair.right,raw+4*pair.right,16));
        assert(std::abs(rig.local[pair.left].q.y+.6f)<.0001f);
    }
    for(int i:map.rib)assert(!std::memcmp(rig.frame+3*i,raw+4*i,16));
    assert(rig.ribDegrees[0]>70 && rig.branchDegrees[1]>0);
    rig.slot[map.branch[2].left]=-1;
    rig.bones[map.branch[1].left].parent=0;
    assert(!prepare(rig,map,count,raw,channels));
    assert(rig.branchMask==(0xffffffu ^ 6u ^ (1u<<15)));
    assert(!prepare(rig,map,count,raw,channels,0,0,39));
    assert(!rig.branchMask && !rig.ribMask);
}
int main(){
    shoulderTests();
    motionTests();
    constexpr int count=39;
    Map m{};
    Record r[count]{};
    float frame[4*count]{};
    std::memset(frame,0xff,16); // shared default position, scale and root rotation
    for(int i=0;i<count;i++){
        s.slot[i]=i;
        s.bones[i].rest={{0,0,0,1},{},{1,1,1,1}};
        if(!i)continue;
        bool left=i<=pairs;
        int j=(i-1)%pairs;
        (left?m.left:m.right)[j]=i;
        s.bones[i].parent=j==0?0:j>=4 && (j-4)%3==0?i-j+3:i-1;
        s.bones[i].rest.p.x=(left?-1.f:1.f)*(j==1?.15f:.02f);
        r[i].rot=uint16_t(i*4);
        frame[i*4+(left?0:1)]=.6f;
        frame[i*4+3]=.8f;
    }
    float backup[4*count];
    std::memcpy(backup,frame,sizeof frame);
    assert(!prepare(s,m,count,frame,r));
    assert(!std::memcmp(frame,backup,sizeof frame));
    for(int i=0;i<pairs;i++){
        int a=m.right[i],b=m.left[i];
        auto q=s.frame[3*b];
        assert(std::abs(q.x)<.0001f && std::abs(q.y+.6f)<.0001f && std::abs(q.w-.8f)<.0001f);
        assert(!std::memcmp(&s.frame[a*3],frame+4*a,16));
        assert(s.frame[b*3+1].x==s.bones[b].rest.p.x);
        assert(!std::memcmp(&s.frame[a*3+1],frame,16));
    }
    // Yaw/tilt of the chest changes the barrel direction in shoulder space.
    const V n{1,0,0,0};
    V expected=turn(s.poseQ[m.right[3]],barrelAxis());
    auto leftAxis=reflect(barrelAxis(),n);
    assert(dot(expected,turn(s.poseQ[m.left[3]],leftAxis))<.95f);
    auto oldFinger=s.local[m.left[8]].q;
    assert(!prepare(s,m,count,frame,r,1,1));
    assert(dot(expected,turn(s.poseQ[m.left[3]],leftAxis))>.9999f);
    auto finger=s.local[m.left[8]].q;
    assert(dot(oldFinger,finger)+oldFinger.w*finger.w>.9999f);
    assert(!std::memcmp(frame,backup,sizeof frame));
    for(int j=0;j<pairs;j++){
        int a=m.right[j];
        assert(!std::memcmp(&s.frame[a*3],frame+4*a,16));
    }
    for(float yaw : {-1.f,-.7f,0.f,.5f,1.f}){
        V direction{std::sin(yaw)*.8f,std::cos(yaw)*.8f,.6f,0};
        auto q=aimCorrection(n,direction,1);
        assert(dot(turn(q,reflect(direction,n)),direction)>.9999f);
        auto half=aimCorrection(n,direction,.5f);
        assert(unit(half));
    }
    assert(aimCorrection(n,n,1).w==1.f);
    assert(!prepare(s,m,count,frame,r,0));
    assert(dot(expected,turn(s.poseQ[m.left[3]],leftAxis))<.95f);
    s.bones[19].rest.q={0,0,.6f,.8f};
    r[38].rot=0;
    assert(!prepare(s,m,count,frame,r));
    assert(std::abs(s.local[19].q.z-.6f)<.0001f);
    s.slot[19]=-1;
    assert(prepare(s,m,count,frame,r)==3);
    m.left[18]=20;
    assert(prepare(s,m,count,frame,r)==2);
    // Extra joints between clavicle/upper arm and upper arm/elbow.
    Record aux[43]{};
    float data[43*4]{};
    std::memset(data,0xff,16);
    for(int i=1;i<43;i++){
        bool left=i<=21;
        int j=(i-1)%21;
        if(j!=1 && j!=3)(left?m.left:m.right)[j-(j>1)-(j>3)]=i;
        s.slot[i]=i;
        s.bones[i].parent=j==0?0:j>=6 && (j-6)%3==0?i-j+5:i-1;
        s.bones[i].rest={{0,0,0,1},{left?-.05f:.05f,0,0,0},{1,1,1,1}};
        aux[i].rot=uint16_t(4*i);
        data[4*i+(left?0:2)]=.6f;
        data[4*i+3]=.8f;
    }
    assert(!prepare(s,m,43,data,aux));
    assert(s.helpers==2 && !s.unpaired && s.wristError<.01f && s.shoulderError<.01f);
    assert(s.peer[2]==23 && s.peer[4]==25);
    V initial=s.poseQ[6];
    data[8]=-.6f;
    data[16]=-.6f;
    assert(!prepare(s,m,43,data,aux));
    assert(!std::memcmp(&initial,&s.poseQ[6],sizeof initial));
    s.bones[24].parent=22; // unmatched intermediate stays native
    assert(!prepare(s,m,43,data,aux));
    assert(s.helpers==1 && s.unpaired==1 && !s.target[2]);
    assert(!std::memcmp(&s.frame[6],data+8,16));
    puts("19 pose pairs, aim and intermediate joints OK");
}
