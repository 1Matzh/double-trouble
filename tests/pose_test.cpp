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
    float raw[164]{};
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
    // Put the right arm behind the body while the chest turns independently.
    // The root bone can also rotate inside the entity's model coordinates.
    const int rightClavicle=map.right[0],leftClavicle=map.left[0];
    channels[0].rot=160;
    V modelRotation[40],modelPosition[40];
    for(int k=0;k<120;k++){
        float t=.09f*k;
        float yaw=.55f*std::sin(t),tilt=.23f*std::cos(t);
        V chest=product({0,0,std::sin(yaw),std::cos(yaw)}, {std::sin(tilt),0,0,std::cos(tilt)});
        float rootYaw=.23f*std::cos(t);
        V root{0,0,std::sin(rootYaw),std::cos(rootYaw)};
        V body=product(root,chest);
        constexpr V behind{0,0,-.70710678f,.70710678f};
        V rightClavicleLocal=product(inv(body),behind);
        float elbowAngle=k<60?0.f:.8f*std::sin(t);
        V elbow{std::sin(elbowAngle),0,0,std::cos(elbowAngle)};
        std::memcpy(raw+channels[0].rot,&root,16);
        std::memcpy(raw+4,&chest,16);
        std::memcpy(raw+rightClavicle*4,&rightClavicleLocal,16);
        std::memcpy(raw+map.right[1]*4,&identity,16);
        std::memcpy(raw+map.right[2]*4,&elbow,16);
        assert(!mirrorCurrentPose(rig,map,40,raw,channels,40));
        assert(rig.bodyAxisResolved && rig.wristError<.01f && rig.shoulderError<.01f);
        for(int i=0;i<40;i++){
            const Bone& bone=rig.bones[i];
            const V q=rig.frame[i*3];
            const V p=channel(reinterpret_cast<const float*>(rig.frame),rig.records[i].pos,bone.rest.p);
            if(bone.parent<0){
                modelRotation[i]=q;
                modelPosition[i]=p;
            }else{
                modelRotation[i]=product(modelRotation[bone.parent],q);
                modelPosition[i]=add(modelPosition[bone.parent],turn(modelRotation[bone.parent],p));
            }
            assert(!std::memcmp(rig.frame+3*i+1,raw,16));
            assert(!std::memcmp(rig.frame+3*i+2,raw,16));
            if(!rig.target[i])assert(!std::memcmp(rig.frame+3*i,raw+channels[i].rot,16));
        }
        for(int j=1;j<=3;j++){
            const V right=sub(modelPosition[map.right[j]],modelPosition[rightClavicle]);
            const V left=sub(modelPosition[map.left[j]],modelPosition[leftClavicle]);
            const V difference=sub(left,reflect(right,n));
            assert(dot(difference,difference)<1e-10f);
        }
        if(k<60){
            const V behindBody=sub(modelPosition[map.left[3]],modelPosition[leftClavicle]);
            assert(behindBody.y<-.6f && std::fabs(behindBody.x)<.00001f);
        }
    }
    const V invalidRoot{1,1,1,1};
    std::memcpy(raw+channels[0].rot,&invalidRoot,16);
    assert(!mirrorCurrentPose(rig,map,40,raw,channels,40) && !rig.bodyAxisResolved);
    channels[0].rot=0;
    std::memcpy(raw+rightClavicle*4,&identity,16);
    std::puts("Body-axis reflection keeps the clavicle pivot and mirrors model-space shoulders, elbows and wrists");
    for(int hz:{30,60,144})for(float period:{1.12f,.61f})for(bool rev:{false,true}){
        float err=0,forearmError=0;
        Swing swing{};
        float amplitude=period>1?.18f:.49f;
        for(int k=0;k<5*hz;k++){
            double now=1.+double(k)/hz;
            float a=k>=4*hz?-.65f:amplitude*std::sin(6.2831853f*k/(period*hz));
            V right=product({std::sin(a/2),0,0,std::cos(a/2)},V{0,.70710678f,0,.70710678f});
            float flex=k>=4*hz?0.f:.32f*std::cos(6.2831853f*k/(period*hz));
            V elbow{0,0,std::sin(flex/2),std::cos(flex/2)};
            std::memcpy(raw+4*map.right[2],&elbow,16);
            std::memcpy(raw+4,&identity,16);
            std::memcpy(raw+4*map.right[1],&right,16);
            assert(!prepare(rig,map,40,raw,channels,0,0,40,&swing,now,true,rev,period<1));
            assert(!std::memcmp(rig.frame+3*map.right[1],&right,16));
            V l=turn(rig.poseQ[map.left[1]],mul(n,-1));
            V r=turn(right,n);
            if(k>=.04f*hz && k<.14f*hz)assert(l.y*r.y<0);
            if(k>=2*hz && k<4*hz){
                assert(swing.locked);
                assert(!std::memcmp(rig.frame+3*map.right[2],&elbow,16));
                V leftForearm=turn(rig.poseQ[map.left[2]],mul(n,-1));
                V expected=reflect(turn(product(right,elbow),n),n);
                // The desired arm is half a cycle ahead in both joint angles.
                expected.y=-expected.y;
                V diff=sub(expected,leftForearm);
                forearmError=std::fmax(forearmError,260*std::sqrt(dot(diff,diff)));
                err=std::fmax(err,std::abs(l.y+r.y));
                assert(rig.wristError<.01f);
            }
            if(k==5*hz-1){
                std::printf("%d %.2f reverse %d peak %.4f forearm mm %.2f\n",hz,period,int(rev),err,forearmError);
                assert(err<.015f);
                if(!rev)assert(forearmError<5.f);
            }
            if(k>4.4*hz)assert(!swing.locked && std::abs(l.y-r.y)<.001f);
        }
    }
    std::puts("Opposite walk/run and sustained gesture OK at 30/60/144 Hz");
    // Two identical right arms, unrelated animated inputs on the left.
    // Compare a rotating chest with a fixed one. For identical local right
    // inputs, torso rotation must not inject a second local left rotation.
    // Switch from walk to run mid-stride.
    Swing a{},b{};
    float phase=0,prevDelay=0;
    for(int k=0;k<200;k++){
        bool run=k>=80;
        phase+=6.2831853f/(30*(run?.52f:.9f));
        float yaw=.28f*std::sin(phase+.5f);
        V chest{0,0,std::sin(yaw),std::cos(yaw)};
        float arc=(run?.26f:.11f)*std::sin(phase);
        V upper=product({std::sin(arc),0,0,std::cos(arc)},V{0,.70710678f,0,.70710678f});
        float bend=.35f+.12f*std::cos(phase);
        V fore{0,0,std::sin(bend),std::cos(bend)};
        std::memcpy(raw+4,&chest,16);
        std::memcpy(raw+4*map.right[1],&upper,16);
        std::memcpy(raw+4*map.right[2],&fore,16);
        V reference[3]{};
        for(int pass=0;pass<2;pass++){
            std::memcpy(raw+4,pass?&identity:&chest,16);
            for(int j=1;j<=3;j++)std::memcpy(raw+4*map.left[j],pass?&chest:&identity,16);
            assert(!prepare(rig,map,40,raw,channels,0,0,40,pass?&b:&a,1.+k/30.,true,false,run));
            for(int j=1;j<=3;j++){
                V left=rig.poseQ[map.left[j]];
                if(!pass)reference[j-1]=left;
                else assert(!std::memcmp(&reference[j-1],&left,16));
            }
        }
        if(k)assert(std::abs(a.delay-prevDelay)<.019f);
        prevDelay=a.delay;
    }
    std::puts("Left input isolation and chest-relative walk/run invariance OK");
    // The live phase path takes whole poses from the opposite footfall.
    // Vary frame rate and stride length independently of the speed flag.
    static LegPhase legs;
    // Change gait twice, including a crossing without a usable match.
    // After acquisition never seek backwards or fall back to the current pose.
    double lastSample=0;
    float cycleAngle=0;
    for(int k=0;k<600;k++){
        int period=(k>=120 && k<360)?16:28;
        cycleAngle+=6.2831853f/period;
        Step step{{0,std::sin(cycleAngle),0,0},{0,.4f*std::cos(cycleAngle),0,0}};
        if(k==139 || k==379)step={};
        auto sample=legs.capture(step,1.+k/30.);
        if(!sample){assert(!lastSample && k<28);continue;}
        if(lastSample){
            double advance=30*(sample->time-lastSample);
            assert(advance>=0 && advance<2.001 && std::abs(advance-legs.advance)<.001);
        }
        if(k==139 || k==379)assert(legs.advance==1);
        if(k==110 || k==350 || k==590)assert(legs.offset==period/2);
        lastSample=sample->time;
    }
    map.thigh={43,40};map.knee={44,41};map.foot={45,42};
    Record channels46[46]{};
    float data[46*4]{};
    std::memcpy(channels46,channels,sizeof channels);
    std::memcpy(data,raw,sizeof raw);
    for(int i=40;i<46;i++){
        rig.slot[i]=i;
        bool hip=(i-40)%3==0;
        rig.bones[i].parent=hip?0:i-1;
        rig.bones[i].rest={identity,hip?V{i<43?-.1f:.1f,0,0,0}:V{0,0,-.4f,0},{1,1,1,1}};
        channels46[i].rot=uint16_t(i*4);
        data[i*4+3]=1;
    }
    for(int cycle:{16,28,60}){
        legs.reset();
        for(int k=0;k<cycle*4;k++){
            float a=k*6.2831853f/cycle;
            for(int side=0;side<2;side++){
                float sign=side?1.f:-1.f;
                float t=sign*.25f*std::sin(a),c=sign*.18f*std::cos(a);
                V q{std::sin(t),0,0,std::cos(t)},bent{std::sin(c),0,0,std::cos(c)};
                std::memcpy(data+4*(40+3*side),&q,16);
                std::memcpy(data+4*(41+3*side),&bent,16);
            }
            float f=.001f*k;
            V finger{0,std::sin(f),0,std::cos(f)};
            std::memcpy(data+4*map.right[5],&finger,16);
            assert(!prepare(rig,map,46,data,channels46,0,0,46,nullptr,1.+k/(cycle==60?60.:30.),true,false,false,&legs));
            assert(!std::memcmp(rig.frame+3*map.right[5],&finger,16));
            if(k>=cycle){
                assert(std::abs(legs.lag-cycle/(cycle==60?120.f:60.f))<.001f);
                assert(std::abs(rig.local[map.right[5]].q.y-std::sin(.001f*(k-cycle/2)))<1e-5f);
            }
        }
        assert(!prepare(rig,map,46,data,channels46,0,0,46,nullptr,6.,false,false,false,&legs));
        assert(!legs.size && !legs.lag);
    }
    std::puts("Native leg phase, exact finger frame and unmodified right arm OK");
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
    map.sternum=0;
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
    assert(!prepare(rig,map,count,raw,channels));
    assert(rig.branchMask==0xffffff && rig.ribMask==7);
    for(auto pair:map.branch){
        assert(!std::memcmp(rig.frame+3*pair.right,raw+4*pair.right,16));
        assert(std::abs(rig.local[pair.left].q.y+.6f)<.0001f);
    }
    for(int i:map.rib)assert(!std::memcmp(rig.frame+3*i,raw+4*i,16));
    assert(rig.ribDegrees[0]>70 && rig.branchDegrees[1]>0);
    // Keep the main arm's geometry and the other original channels.
    // The auxiliary branches reflect their animation relative to bind pose.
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
    assert(!mirrorCurrentPose(rig,map,count,geometry,binding,count));
    assert(rig.branchMask==0xffffff);
    assert(rig.skinPaired==5 && rig.skinMirrored==4 && rig.skinDegrees>70);
    assert(rig.positionsMirrored==branchCount+4 && rig.scalesMirrored==branchCount+4);
    assert(std::abs(rig.frame[3*map.skin[4].left].y+.6f)<.0001f);
    for(int i=0;i<count;i++){
        if(!(rig.geometry[i]&mirrorPosition))assert(!std::memcmp(rig.frame+3*i+1,geometry+binding[i].pos,16));
        if(!(rig.geometry[i]&mirrorScale))assert(!std::memcmp(rig.frame+3*i+2,geometry+binding[i].scale,16));
        if(!rig.target[i])assert(!std::memcmp(rig.frame+3*i,geometry+binding[i].rot,16));
    }
    assert(!rig.geometry[map.left[3]] && !rig.geometry[map.right[3]]);
    auto checkGeometry=[&](){
        for(int b:{map.branch[0].left,skin+1}){
            const V p=rig.frame[3*b+1],scale=rig.frame[3*b+2];
            assert(std::abs(p.x+.10f)<.0001f && std::abs(p.y-.06f)<.0001f && std::abs(p.z-.08f)<.0001f);
            assert(std::abs(scale.x-.72f)<.0001f && std::abs(scale.y-1.32f)<.0001f && std::abs(scale.z-1.25f)<.0001f);
        }
    };
    checkGeometry();
    assert(std::abs(rig.frame[3*map.branch[0].left].y+.6f)<.0001f);
    for(int j=0;j<3;j++){
        const auto pair=map.skin[j];
        assert(rig.target[pair.left] && !rig.target[pair.right]);
        assert(!rig.geometry[pair.right] && rig.geometry[pair.left]==(mirrorPosition|mirrorScale));
        assert(std::abs(rig.frame[3*pair.left].y+.6f)<.0001f);
        // A second input with a different animation on the left.
        geometry[pair.left*4]=.8f;
        geometry[pair.left*4+3]=.6f;
    }
    assert(!rig.target[map.sternum] && !rig.target[skin+7]);
    geometry[4*count+4]=-.16f;
    geometry[4*count+12]=1.2f;
    assert(!mirrorCurrentPose(rig,map,count,geometry,binding,count));
    checkGeometry();
    for(int j=0;j<3;j++)
        assert(std::abs(rig.frame[3*map.skin[j].left].y+.6f)<.0001f);

    // A swapped bind axis moves the right X stretch onto the left Y axis.
    constexpr V identity{0,0,0,1},quarterTurn{0,0,.70710678f,.70710678f};
    rig.geometry[skin+1]=0;
    mirrorAuxiliaryGeometry(rig,skin,skin+1,identity,quarterTurn,identity,identity,{1,0,0,0});
    const Tr swapped=rig.local[skin+1];
    assert(std::abs(swapped.p.x-.01f)<.0001f && std::abs(swapped.p.y-.13f)<.0001f);
    assert(std::abs(swapped.s.x-1.08f)<.0001f && std::abs(swapped.s.y-.88f)<.0001f);
    rig.bones[skin].rest.s.x=0;
    assert(!mirrorCurrentPose(rig,map,count,geometry,binding,count));
    assert(rig.geometry[skin+1]==mirrorPosition);
    assert(!std::memcmp(rig.frame+3*(skin+1)+2,geometry+binding[skin+1].scale,16));
    puts("Auxiliary poses mirror rotation, displacement and scale in bind axes");
    puts("Right channels and main arm geometry remain byte-for-byte unchanged");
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
    // An abrupt change on the right must appear on the left in the same
    // evaluation. Re-evaluating the original input must yield its exact pose.
    const int rightHand=m.right[3],leftHand=m.left[3];
    V originalLeft=s.frame[3*leftHand];
    float nextPose[4*count];
    std::memcpy(nextPose,frame,sizeof nextPose);
    const V nextRight{0,-.8f,0,.6f};
    std::memcpy(nextPose+r[rightHand].rot,&nextRight,sizeof nextRight);
    assert(!prepare(s,m,count,nextPose,r,0,0,count));
    assert(angleDegrees(s.frame[3*leftHand],originalLeft)>10.f);
    for(int j=0;j<pairs;j++){
        int a=m.right[j];
        assert(!std::memcmp(&s.frame[3*a],nextPose+r[a].rot,sizeof(V)));
    }
    assert(!prepare(s,m,count,frame,r,0,0,count));
    assert(!std::memcmp(&s.frame[3*leftHand],&originalLeft,sizeof originalLeft));
    puts("Current pose mirror responds immediately and preserves right-arm channels");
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
