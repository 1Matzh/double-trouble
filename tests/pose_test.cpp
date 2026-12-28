#define NOMINMAX
#include "../native/pose.hpp"
#include "../native/wheel_footer.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <iterator>
using namespace dt;
static Scratch s;
static void swingTests(){
    static Scratch rig{};
    constexpr int chest=1,count=2+2*pairs;
    Map map{};
    Record records[count]{};
    float frame[count*12]{};
    for(int i=0;i<count;i++){
        rig.slot[i]=i;
        rig.bones[i]={{{0,0,0,1},{},{1,1,1,1}},i-1};
        records[i]={uint16_t(i*12+4),uint16_t(i*12),uint16_t(i*12+8),{}};
    }
    rig.bones[chest].rest.p.z=.12f;
    for(int j=0;j<pairs;j++){
        const int right=j+2,left=right+pairs;
        map.right[j]=right;
        map.left[j]=left;
        if(!j){
            rig.bones[left].parent=chest;
            rig.bones[right].rest.p.x=.10f;
            rig.bones[left].rest.p.x=-.10f;
        }else if(j==1){
            rig.bones[right].rest.p.x=.08f;
            rig.bones[left].rest.p.x=-.08f;
        }else if(j==2 || j==3){
            rig.bones[right].rest.p.z=rig.bones[left].rest.p.z=-.26f;
        }
    }
    for(int i=0;i<count;i++)std::memcpy(frame+i*12,&rig.bones[i].rest,sizeof(Tr));
    const int right=map.right[1],left=map.left[1];
    auto put=[&](int bone,V q){std::memcpy(frame+records[bone].rot,&q,sizeof q);};
    auto rotation=[&](int bone){return channel(frame,records[bone].rot,{});};
    const auto pitch=[](V q){return 2*std::atan2(q.x,q.w);};
    constexpr V elbowPose{0,.38f,0,.9249865f},grip{0,0,.16f,.9871170f};
    put(map.right[2],elbowPose);
    put(map.right[3],grip);

    for(int fps:{30,60,144}){
        ArmSwing swing;
        float phase=0,lastLeft=0,lastRight=0;
        float directionProduct=0,rightEnergy=0,leftEnergy=0;
        for(int i=0;i<9*fps;i++){
            const float t=float(i)/fps;
            const bool moving=t>=.5f && t<8.f;
            // Continuous motion with walk -> run -> walk frequency changes.
            const float run=std::clamp(t-2.5f,0.f,1.f)*std::clamp(6.f-t,0.f,1.f);
            const float amplitude=(.20f+run*.15f)*std::clamp((t-.5f)*5,0.f,1.f)
                                  *std::clamp((8.f-t)*5,0.f,1.f);
            const float rightPitch=.24f+amplitude*std::sin(phase);
            if(moving)phase+=(7.5f+run*5)/fps;
            const V rightPose{std::sin(rightPitch*.5f),0,0,std::cos(rightPitch*.5f)};
            put(right,rightPose);
            assert(!mirrorStagePose(rig,map,count,frame,records,count,std::size(frame)));
            const Gait gait=moving?Gait::stride:Gait::rest;
            const uint64_t now=1000+uint64_t(1000*i/fps);
            const V leftElbow=rig.local[map.left[2]].q,leftGrip=rig.local[map.left[3]].q;
            applyOppositeSwing(rig,map,swing,gait,now,true,records);
            writeStagePose(rig,count,frame,records,count,std::size(frame));
            const V nativeRight=rotation(right),mirroredElbow=rotation(map.left[2]),mirroredGrip=rotation(map.left[3]);
            assert(!std::memcmp(&nativeRight,&rightPose,sizeof(V)));
            assert(!std::memcmp(&leftElbow,&mirroredElbow,sizeof(V)));
            assert(!std::memcmp(&leftGrip,&mirroredGrip,sizeof(V)));
            const float leftPitch=pitch(rotation(left));
            if(t>.85f && t<7.7f){
                const float dr=rightPitch-lastRight,dl=leftPitch-lastLeft;
                directionProduct+=dr*dl;
                rightEnergy+=dr*dr;
                leftEnergy+=dl*dl;
                assert(std::abs(dl)*fps<8.f);
            }
            if(t>.8f && t<7.7f){
                // Later jobs receive the same swing without advancing it.
                assert(!mirrorStagePose(rig,map,count,frame,records,count,std::size(frame)));
                applyOppositeSwing(rig,map,swing,gait,now,false,records);
                assert(std::abs(pitch(rig.local[left].q)-leftPitch)<1e-5f);
            }
            lastLeft=leftPitch;
            lastRight=rightPitch;
        }
        assert(directionProduct/std::sqrt(rightEnergy*leftEnergy)<-.93f);
        assert(std::abs(lastLeft-lastRight)<1e-5f);
        assert(!applyOppositeSwing(rig,map,swing,Gait::off,12000,false,records) && !swing.time);
    }
    puts("Walk and run use opposing live arm swing with stable transitions and an unchanged right arm and grip");
}

static void shoulderTests(){
    static Scratch rig{};
    Map map{};
    constexpr int skin=39+2*branchCount;
    constexpr int count=skin+10+3;
    Record channels[count]{};
    float raw[4*count]{};
    std::memset(raw,0xff,16);
    for(int i=0;i<count;i++){
        rig.slot[i]=i;
        rig.bones[i] = {{{0,0,0,1},{},{1,1,1,1}},i==0?-1:0};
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
        const int i=count-3+j;
        raw[i*4+2]=.6f;
        raw[i*4+3]=.8f;
    }
    map.skinParent[0].index=0;
    map.skin[0]={skin,skin+1};
    map.skin[1]={skin+2,skin+3};
    map.skin[2]={skin+4,skin+5};
    map.skin[3]={skin+6,skin+7};
    map.skin[4]={skin+8,skin+9};
    rig.bones[skin].parent=map.branch[0].right;
    rig.bones[skin+1].parent=map.branch[0].left;
    rig.bones[skin+2].parent=skin;
    rig.bones[skin+3].parent=skin+1;
    rig.bones[skin+4].rest.p.x=.15f;
    rig.bones[skin+5].rest.p.x=-.15f;
    rig.bones[skin+6].parent=map.right[2];
    rig.bones[skin+7].parent=map.left[3];
    for(auto pair:map.skin){
        if(pair.right<0)continue;
        raw[pair.right*4+1]=.6f;
        raw[pair.right*4+3]=.8f;
    }
    // Main and auxiliary channels transfer animated geometry relative to bind pose.
    float geometry[4*count+16]{};
    std::memcpy(geometry,raw,sizeof raw);
    const V positionRight{.09f,.02f,.03f,0},positionLeft{-.10f,.01f,.02f,0};
    const V scaleRight{.96f,.96f,1.1f,1},scaleLeft{1,.97f,1,1};
    std::memcpy(geometry+4*count,&positionRight,16);
    std::memcpy(geometry+4*count+4,&positionLeft,16);
    std::memcpy(geometry+4*count+8,&scaleRight,16);
    std::memcpy(geometry+4*count+12,&scaleLeft,16);
    Record binding[count];
    std::memcpy(binding,channels,sizeof channels);
    binding[map.right[3]].pos=4*count;
    binding[map.left[3]].pos=4*count+4;
    binding[map.right[3]].scale=4*count+8;
    binding[map.left[3]].scale=4*count+12;
    binding[map.branch[0].right].pos=4*count;
    binding[map.branch[0].left].pos=4*count+4;
    binding[map.branch[0].right].scale=4*count+8;
    binding[map.branch[0].left].scale=4*count+12;
    binding[skin].pos=4*count;
    binding[skin+1].pos=4*count+4;
    binding[skin].scale=4*count+8;
    binding[skin+1].scale=4*count+12;
    for(int a:{map.branch[0].right,skin}){
        rig.bones[a].rest.s={1.2f,.8f,1.1f,1};
        rig.bones[a+1].rest.p={-.01f,.04f,.05f,0};
        rig.bones[a+1].rest.s={.9f,1.1f,1.25f,1};
    }
    assert(!mirrorStagePose(rig,map,count,geometry,binding,count,std::size(geometry)));
    assert(rig.branchMask==0xffffff);
    assert(rig.skinPaired==5 && rig.skinMirrored==4);
    assert(std::abs(rig.local[map.skin[4].left].q.y+.6f)<.0001f);
    for(int i=count-3;i<count;i++)assert(!rig.target[i] && !rig.geometry[i]);
    assert(rig.geometry[map.left[3]]==(mirrorPosition|mirrorScale) && !rig.geometry[map.right[3]]);
    auto checkGeometry=[&](){
        const V wrist=rig.local[map.left[3]].p,wristScale=rig.local[map.left[3]].s;
        assert(std::abs(wrist.x+.09f)<.0001f && std::abs(wrist.y-.02f)<.0001f && std::abs(wrist.z-.03f)<.0001f);
        assert(std::abs(wristScale.x-.96f)<.0001f && std::abs(wristScale.y-.96f)<.0001f && std::abs(wristScale.z-1.1f)<.0001f);
        for(int b:{map.branch[0].left,skin+1}){
            const V p=rig.local[b].p,scale=rig.local[b].s;
            assert(std::abs(p.x+.10f)<.0001f && std::abs(p.y-.06f)<.0001f && std::abs(p.z-.08f)<.0001f);
            assert(std::abs(scale.x-.72f)<.0001f && std::abs(scale.y-1.32f)<.0001f && std::abs(scale.z-1.25f)<.0001f);
        }
    };
    checkGeometry();
    assert(std::abs(rig.local[map.branch[0].left].q.y+.6f)<.0001f);
    for(int j=0;j<3;j++){
        const auto pair=map.skin[j];
        assert(rig.target[pair.left] && !rig.target[pair.right]);
        assert(!rig.geometry[pair.right] && rig.geometry[pair.left]==(mirrorPosition|mirrorScale));
        assert(std::abs(rig.local[pair.left].q.y+.6f)<.0001f);
        // A second input with a different animation on the left.
        geometry[pair.left*4]=.8f;
        geometry[pair.left*4+3]=.6f;
    }
    assert(!rig.target[map.skinParent[0].index] && !rig.target[skin+7]);
    geometry[4*count+4]=-.16f;
    geometry[4*count+12]=1.2f;
    assert(!mirrorStagePose(rig,map,count,geometry,binding,count,std::size(geometry)));
    checkGeometry();
    for(int j=0;j<3;j++)
        assert(std::abs(rig.local[map.skin[j].left].q.y+.6f)<.0001f);

    // A swapped bind axis moves the right X stretch onto the left Y axis.
    constexpr V identity{0,0,0,1},quarterTurn{0,0,.70710678f,.70710678f};
    rig.geometry[skin+1]=0;
    rig.restQ[skin]=identity;
    rig.restQ[skin+1]=quarterTurn;
    mirrorGeometry(rig,skin,skin+1,identity,quarterTurn,{1,0,0,0});
    const Tr swapped=rig.local[skin+1];
    assert(std::abs(swapped.p.x-.01f)<.0001f && std::abs(swapped.p.y-.13f)<.0001f);
    assert(std::abs(swapped.s.x-1.08f)<.0001f && std::abs(swapped.s.y-.88f)<.0001f);
    rig.bones[skin].rest.s.x=0;
    assert(!mirrorStagePose(rig,map,count,geometry,binding,count,std::size(geometry)));
    assert(rig.geometry[skin+1]==mirrorPosition);
    assert(!std::memcmp(&rig.local[skin+1].s,geometry+binding[skin+1].scale,16));
    puts("Auxiliary poses mirror rotation, displacement and scale in bind axes");
    rig.slot[map.branch[2].left]=-1;
    rig.bones[map.branch[1].left].parent=0;
    assert(!mirrorStagePose(rig,map,count,raw,channels,count,std::size(raw)));
    assert(rig.branchMask==(0xffffffu ^ 6u ^ (1u<<15)));
    assert(!mirrorStagePose(rig,map,count,raw,channels,39,std::size(raw)));
    assert(!rig.branchMask && !rig.skinMirrored);
}
int main(){
    WheelFooter footer;
    assert(footer.setCommand("1000"));
    assert(footer.setCommand("1050"));
    assert(footer.setCommand("2100"));
    assert(footer.setCommand("0"));
    assert(!footer.setCommand("\"2000\""));
    assert(!footer.setCommand("3000"));
    assert(!footer.setCommand("2101"));
    assert(!footer.setCommand("50"));
    assert(!footer.setCommand("4294967296"));
    puts("Native footer JSON command states OK");
    shoulderTests();
    swingTests();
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
    const int rightHand=m.right[3],leftHand=m.left[3];
    float nextPose[4*count];
    // Each stage replaces the live left pose. The result must not depend on a
    // preceding evaluation or on the native left animation already in the buffer.
    Record stageRecords[count];
    std::memcpy(stageRecords,r,sizeof r);
    stageRecords[m.left[4]].rot|=0x8000;
    stageRecords[0].scale=r[m.left[5]].rot;
    V previousGrip{};
    for(float y:{.6f,-.8f,.6f}){
        std::memcpy(nextPose,backup,sizeof backup);
        const V source{0,y,0,std::sqrt(1-y*y)};
        std::memcpy(nextPose+r[rightHand].rot,&source,sizeof source);
        assert(!mirrorStagePose(s,m,count,nextPose,stageRecords,count,std::size(nextPose)));
        const auto writes=writeStagePose(s,count,nextPose,stageRecords,count,std::size(nextPose));
        assert(writes.rotations==17 && writes.positions==0 && writes.scales==0 && writes.skipped==40);
        const V grip=channel(nextPose,r[leftHand].rot,{});
        assert(std::abs(grip.y+y)<.0001f);
        if(y==-.8f)assert(std::abs(dot(grip,previousGrip)+grip.w*previousGrip.w)<.99f);
        previousGrip=grip;
        assert(!std::memcmp(nextPose+r[rightHand].rot,&source,sizeof source));
        for(int j=0;j<pairs;j++){
            if(j==3)continue;
            assert(!std::memcmp(nextPose+r[m.right[j]].rot,backup+r[m.right[j]].rot,sizeof(V)));
        }
        for(int j:{4,5})
            assert(!std::memcmp(nextPose+r[m.left[j]].rot,backup+r[m.left[j]].rot,sizeof(V)));
        assert(!mirrorStagePose(s,m,count,nextPose,stageRecords,count,std::size(nextPose)));
        writeStagePose(s,count,nextPose,stageRecords,count,std::size(nextPose));
        const V repeated=channel(nextPose,r[leftHand].rot,{});
        assert(std::abs(dot(repeated,grip)+repeated.w*grip.w)>.9999f);
        assert(!std::memcmp(nextPose,backup,sizeof(V)));
    }
    stageRecords[leftHand].rot=uint16_t(std::size(nextPose));
    assert(mirrorStagePose(s,m,count,nextPose,stageRecords,count,std::size(nextPose))==24);
    puts("Live stages preserve native and shared channels and replace the current left pose");
    s.bones[19].rest.q={0,0,.6f,.8f};
    r[38].rot=0;
    assert(!mirrorStagePose(s,m,count,frame,r,count,std::size(frame)));
    assert(std::abs(s.local[19].q.z-.6f)<.0001f);
    s.slot[19]=-1;
    assert(mirrorStagePose(s,m,count,frame,r,count,std::size(frame))==3);
    m.left[18]=20;
    assert(mirrorStagePose(s,m,count,frame,r,count,std::size(frame))==2);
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
    assert(!mirrorStagePose(s,m,43,data,aux,43,std::size(data)));
    assert(s.helpers==2 && !s.unpaired);
    assert(s.peer[2]==23 && s.peer[4]==25);
    V initial=s.poseQ[6];
    data[8]=-.6f;
    data[16]=-.6f;
    assert(!mirrorStagePose(s,m,43,data,aux,43,std::size(data)));
    assert(!std::memcmp(&initial,&s.poseQ[6],sizeof initial));
    s.bones[24].parent=22; // unmatched intermediate stays native
    assert(!mirrorStagePose(s,m,43,data,aux,43,std::size(data)));
    assert(s.helpers==1 && s.unpaired==1 && !s.target[2]);
    writeStagePose(s,43,data,aux,43,std::size(data));
    assert(data[8]==-.6f && data[11]==.8f);
    puts("19 pose pairs and intermediate joints OK");
}
