// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#define NOMINMAX
#include "../native/aim.hpp"
#include "../native/grip.hpp"
#include "../native/shot.hpp"
#include "../native/wheel_footer.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <iterator>
using namespace dt;
static Scratch s;
static void gripTests(){
    const GripFrame wrist{{{1,0,0,0},{0,1,0,0},{0,0,1,0}}, {}};
    GripFrame socket{{{.9934090f,-.0117508f,-.1140199f,0},
                      {.0592901f,.9039985f,.4234045f,0},
                      {.0980984f,-.4273741f,.8987369f,0}},
                     {.0716f,.0227f,-.0189f,0}};
    GripFrame child{{{1,0,0,0},{0,0,1,0},{0,-1,0,0}}, {-.0481f,0,-.0425f,0}};
    GripMount mount{};
    const auto close=[](V got,V expected){
        const auto difference=sub(got,expected);
        assert(dot(difference,difference)<.0005f*.0005f);
    };
    assert(mirroredGripMount(wrist,socket,child,mount));
    close(mount.position,{.1219f,.0606f,.0064f,0});
    close(mount.euler,{-1.1169f,-2.8785f,-2.9160f,0});

    socket={{{.9490577f,.0241174f,-.3141780f,0},
             {.0810674f,.9448159f,.3174128f,0},
             {.3044956f,-.3267127f,.8947297f,0}},
            {.0816f,.0257f,-.0291f,0}};
    child.origin={-.0719f,0,-.0329f,0};
    assert(mirroredGripMount(wrist,socket,child,mount));
    close(mount.position,{.1525f,.0585f,.0412f,0});
    close(mount.euler,{-1.1078f,-2.3613f,-2.3914f,0});

    // Moving and turning the character together leaves the hand-local mount unchanged.
    auto movingWrist=wrist,movingSocket=socket;
    const V heading{0,0,.70710678f,.70710678f}, location{950,240,20,0};
    for(auto* frame:{&movingWrist,&movingSocket}){
        for(auto& axis:frame->axis)axis=turn(heading,axis);
        frame->origin=add(location,turn(heading,frame->origin));
    }
    GripMount moving{};
    assert(mirroredGripMount(movingWrist,movingSocket,child,moving));
    close(moving.position,mount.position);
    close(moving.euler,mount.euler);
    child.axis[2]=child.axis[1];
    assert(!mirroredGripMount(movingWrist,movingSocket,child,moving));
    puts("Native socket mount reproduces the Mustang and Kalinga samples across poses");
}

static void gripCaptureTests(){
    GripCapture capture;
    assert(!capture.due(1000));
    capture.start(1000);
    assert(!capture.due(1099));

    const GripMount draw{{.1295f,.0654f,.0268f,0},{-1.1239f,-2.4309f,-2.4616f,0}};
    const GripMount settled{{.1222f,.0562f,.0056f,0},{-1.1167f,-2.8787f,-2.9162f,0}};
    assert(capture.due(1100) && !capture.observe(1100,nullptr));
    assert(capture.due(1150) && !capture.observe(1150,&draw));
    assert(capture.due(1200) && !capture.observe(1200,&draw));
    assert(capture.due(1250) && !capture.observe(1250,&settled));
    assert(capture.due(1300) && !capture.observe(1300,&settled));
    assert(capture.due(1350) && !capture.observe(1350,&settled));
    assert(capture.due(1400) && capture.observe(1400,&settled));

    capture.start(2000);
    auto drifting=settled;
    for(uint64_t now=2100;now<=2250;now+=50){
        assert(capture.due(now) && !capture.observe(now,&drifting));
        drifting.position.x+=.002f;
    }
    for(uint64_t now=2850;now<=3650;now+=100){
        assert(capture.due(now) && !capture.observe(now,nullptr));
        assert(!capture.due(now+50));
    }
    assert(capture.due(3750) && !capture.observe(3750,&settled));
    assert(capture.due(3850) && !capture.observe(3850,&settled));
    assert(capture.due(3950) && !capture.observe(3950,&settled));
    assert(capture.due(4050) && capture.observe(4050,&settled));
    capture={};
    assert(!capture.due(4150));

    capture.start(5000);
    auto acrossWrap=settled;
    acrossWrap.euler.z=3.14f;
    assert(capture.due(5100) && !capture.observe(5100,&acrossWrap));
    capture.pause();
    assert(!capture.due(6000));
    assert(capture.due(6100) && !capture.observe(6100,&acrossWrap));
    acrossWrap.euler.z=-3.14f;
    assert(capture.due(6150) && !capture.observe(6150,&acrossWrap));
    assert(capture.due(6200) && !capture.observe(6200,&acrossWrap));
    assert(capture.due(6250) && capture.observe(6250,&acrossWrap));
    puts("Mount capture keeps trying at a limited rate and publishes only a stable draw");
}
static void shotTests(){
    int player=1,other=2;
    alignas(16) const V right{610,408,32,0},left{609.5f,408.2f,32.1f,0},destination{610,430,32,1};
    ShotArgs shot{};
    shot.owner=&player;
    shot.muzzle=&right;
    shot.destination=&destination;
    assert(canCopyShot(shot,&player));
    assert(!canCopyShot(shot,&other));
    V leftDestination{};
    assert(parallelLeftDestination(right,left,destination,{.35f,0,0,0},leftDestination));
    assert(leftDestination.x==609.5f && leftDestination.w==destination.w);
    const auto difference=sub(sub(leftDestination,left),sub(destination,right));
    assert(dot(difference,difference)<1e-8f);
    assert(!parallelLeftDestination(right,right,destination,{.35f,0,0,0},leftDestination));
    assert(!parallelLeftDestination(right,left,right,{.35f,0,0,0},leftDestination));
    assert(!parallelLeftDestination(right,left,destination,{3.f,0,0,0},leftDestination));
    shot.flags=1u<<30;
    assert(!canCopyShot(shot,&player));
    shot.flags=0;
    shot.existingProjectile=&other;
    assert(!canCopyShot(shot,&player));
    shot.existingProjectile=nullptr;
    shot.destroyWeapon=1;
    assert(!canCopyShot(shot,&player));

    constexpr unsigned gunBones=3;
    const Tr identity{{0,0,0,1},{0,0,0,0},{1,1,1,1}};
    Tr stock[2*gunBones+1],replica[2*gunBones+1];
    std::fill(std::begin(stock),std::end(stock),identity);
    std::fill(std::begin(replica),std::end(replica),identity);
    stock[1].p.x=.02f;
    stock[gunBones+2].p.x=.03f;
    stock[2].q={0,.6f,0,.8f};
    stock[gunBones+3].q={0,.6f,0,.8f};
    stock[gunBones].p.x=10.f;
    assert(copyWeaponMechanism(stock,replica,gunBones)==2);
    assert(replica[1].p.x==.02f && replica[gunBones+2].p.x==.03f);
    assert(replica[2].q.y==.6f && replica[gunBones+3].q.y==.6f);
    assert(replica[0].p.x==0 && replica[gunBones].p.x==0 && replica[gunBones+1].p.x==0);
    assert(copyWeaponMechanism(stock,replica,gunBones)==0);
    stock[1].p.x=.04f;
    stock[gunBones+1].p.x=.12f;
    assert(copyWeaponMechanism(stock,replica,gunBones)==-1 && replica[1].p.x==.02f);
    stock[gunBones+1]=identity;
    stock[2].q={};
    assert(copyWeaponMechanism(stock,replica,gunBones)==-1 && replica[1].p.x==.02f);
    puts("Weapon mechanism copies matching model-space bones with the object root preserved");
    puts("Shot guards require a reusable shot and a valid second muzzle with a parallel trajectory");
}
static void aimTests(){
    const V barrel=barrelFromMount("[0,0.8,0.6]");
    assert(std::abs(barrel.y-.8f)<1e-6f && std::abs(barrel.z-.6f)<1e-6f);
    assert(dot(barrelFromMount("[0,1,1]"),barrelFromMount("[0,1,1]"))==0);
    assert(barrelFromMount("[0,1,0] trailing").y==0);
    assert(barrelFromMount("[0,1]").y==0);

    AimBlend blend;
    for(uint64_t time=1000;time<=1200;time+=10)blend.update(true,time);
    assert(blend.weight()==1.f);
    blend.update(false,1210);
    const float afterRelease=blend.weight();
    assert(afterRelease>.98f && afterRelease<1.f);
    blend.update(false,1210);
    assert(blend.weight()==afterRelease);
    for(uint64_t time=1220;time<=1550;time+=10)blend.update(false,time);
    assert(blend.weight()==0.f && blend.clearanceWeight(1550)==1.f);
    assert(blend.clearanceWeight(1660)>0 && blend.clearanceWeight(1660)<1);
    assert(blend.clearanceWeight(1720)==0);

    static Scratch rig{};
    Map map{};
    constexpr int chest=0,left=2,right=6,hand=4;
    const V normal{1,0,0,0};
    for(int j=0;j<4;j++){
        map.left[j]=j+1;
        map.right[j]=j+5;
    }
    for(int i=0;i<=8;i++){
        rig.bones[i].parent=i==5?chest:i-1;
        rig.local[i]={{0,0,0,1},{},{1,1,1,1}};
        rig.poseQ[i]=noRotation;
        rig.restQ[i]=noRotation;
    }
    rig.local[left].p={-.18f,0,0,0};
    rig.local[right].p={.18f,0,0,0};
    rig.local[3].p={-.04f,.20f,0,0};
    rig.local[hand].p={.01f,.23f,0,0};
    rig.plane[left]=normal;
    rig.restQ[hand]={0,1,0,0};
    for(float yaw:{-.62f,.42f,.85f}){
        V rightPose{.10f,0,std::sin(yaw*.5f),std::cos(yaw*.5f)};
        assert(unit(rightPose));
        rig.poseQ[8]=rightPose;
        rig.local[left].q=noRotation;
        const V source=turn(rightPose,reflect(barrel,{0,0,1,0}));
        // The left hand bind frame has the opposite Z axis under reflection.
        const V reflected=reflect(source,normal);
        rig.poseQ[hand]=product(rig.poseQ[hand],{0,1,0,0});
        // For this fixture the required bind map is S(normal)*S(local Z).
        rig.poseQ[hand]=product(reflectRotation(rightPose,normal),rig.restQ[hand]);
        assert(dot(turn(rig.poseQ[hand],barrel),reflected)>.9999f);
        const V grip=rig.local[hand].q;
        const auto aimed=solveLeftAim(rig,map,barrel,1.f,0.f);
        assert(aimed.active() && !aimed.limited && rotateArm(rig,left,aimed.rotation));
        assert(dot(turn(rig.local[left].q,reflected),source)>.9999f);
        assert(!std::memcmp(&grip,&rig.local[hand].q,sizeof(V)));
        assert(!std::memcmp(&rightPose,&rig.poseQ[8],sizeof(V)));
        assert(!std::memcmp(&noRotation,&rig.local[right].q,sizeof(V)));
    }

    // The stock aim-out pose reaches across the body. The correction keeps
    // the left wrist on its own side, with the same upper-arm and elbow locals.
    rig.local[left].q=noRotation;
    rig.poseQ[hand]=noRotation;
    rig.local[3].p={.20f,.12f,0,0};
    rig.local[hand].p={.18f,.16f,0,0};
    const auto released=solveLeftAim(rig,map,{0,1,0,0},0.f,1.f);
    assert(released.active() && released.limited && rotateArm(rig,left,released.rotation));
    const V wrist=add(rig.local[left].p,turn(rig.local[left].q,add(rig.local[3].p,rig.local[hand].p)));
    assert(std::abs(wrist.x+.025f)<.0001f);
    rig.local[left].q=noRotation;
    assert(!solveLeftAim(rig,map,barrel,0.f,0.f).active());
    puts("Aim aligns both barrels, keeps the right arm intact and bounds the left wrist on release");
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
    gripTests();
    gripCaptureTests();
    shoulderTests();
    aimTests();
    shotTests();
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
