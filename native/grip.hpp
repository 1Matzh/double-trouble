// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#pragma once
#include "pose.hpp"

namespace dt {
struct alignas(16) GripFrame {
    V axis[3];
    V origin;
};
static_assert(sizeof(GripFrame)==64);

struct GripMount {
    V position;
    V euler;
};

inline V gripRotation(V euler){
    const float x=euler.x*.5f,y=euler.y*.5f,z=euler.z*.5f;
    return product(product({0,0,std::sin(z),std::cos(z)},{std::sin(x),0,0,std::cos(x)}),
                   {0,std::sin(y),0,std::cos(y)});
}

struct GripCapture {
    static constexpr uint64_t initialDelay=100,sampleInterval=50,stableWindow=150;
    static constexpr uint64_t retryAfter=850,retryInterval=100;
    bool active{},waitingLogged{};
    uint64_t started{},nextSample{},stableSince{};
    unsigned samples{},matching{};
    GripMount anchor{};

    void start(uint64_t now){
        *this={};
        active=true;
        started=now;
        nextSample=now+initialDelay;
    }

    void pause(){started=0;}

    bool due(uint64_t now){
        if(!active)return false;
        if(!started)start(now);
        if(now<nextSample)return false;
        if(now-nextSample>=stableWindow)matching=0;
        nextSample=now+(now-started>=retryAfter?retryInterval:sampleInterval);
        ++samples;
        return true;
    }

    bool observe(uint64_t now,const GripMount* mount){
        if(!mount){matching=0;return false;}
        const auto difference=sub(mount->position,anchor.position);
        const auto from=gripRotation(anchor.euler), to=gripRotation(mount->euler);
        // Compare with the first sample so small changes cannot accumulate.
        constexpr float maxPositionDifference=.005f;
        constexpr float minRotationDot=.99966f; // Three degrees, accounting for quaternion sign.
        if(!matching || dot(difference,difference)>maxPositionDifference*maxPositionDifference ||
           std::abs(dot(from,to)+from.w*to.w)<minRotationDot){
            anchor=*mount;
            stableSince=now;
            matching=1;
            return false;
        }
        return ++matching>=4 && now-stableSince>=stableWindow;
    }
};

inline bool normalizeGripFrame(GripFrame& frame,float (&scale)[3]){
    for(int i=0;i<3;i++){
        const float length=std::sqrt(dot(frame.axis[i],frame.axis[i]));
        if(!(length>.8f && length<1.2f))return false;
        scale[i]=length;
        frame.axis[i]=mul(frame.axis[i],1.f/length);
    }
    return std::abs(dot(frame.axis[0],frame.axis[1]))<.01f &&
           dot(cross(frame.axis[0],frame.axis[1]),frame.axis[2])>.99f;
}

inline bool mirroredGripMount(GripFrame wrist,GripFrame socket,GripFrame child,GripMount& mount){
    float handScale[3]{},socketScale[3]{},childScale[3]{};
    if(!normalizeGripFrame(wrist,handScale) || !normalizeGripFrame(socket,socketScale) ||
       !normalizeGripFrame(child,childScale) || !(dot(child.origin,child.origin)<.30f*.30f))return false;

    const auto inWrist=[&](V world){
        return V{dot(wrist.axis[0],world),dot(wrist.axis[1],world),dot(wrist.axis[2],world),0};
    };
    // The stock weapon root is the hand socket composed with the inverse of
    // the weapon's own attachment bone. Both ped bones come from the same pose.
    V weaponAxis[3];
    for(int i=0;i<3;i++){
        const V unitAxis{float(i==0),float(i==1),float(i==2),0};
        weaponAxis[i]=inWrist(add(add(mul(socket.axis[0],dot(child.axis[0],unitAxis)),
                                     mul(socket.axis[1],dot(child.axis[1],unitAxis))),
                                 mul(socket.axis[2],dot(child.axis[2],unitAxis))));
    }
    auto position=inWrist(sub(socket.origin,wrist.origin));
    position={position.x/handScale[0],position.y/handScale[1],position.z/handScale[2],0};
    position=sub(position,add(add(mul(weaponAxis[0],child.origin.x),mul(weaponAxis[1],child.origin.y)),
                              mul(weaponAxis[2],child.origin.z)));
    if(!(dot(position,position)<.30f*.30f))return false;

    // Reflect the wrist's lateral axis and the model's lateral axis so the
    // original weapon mesh keeps a proper rotation on the left.
    const V x{weaponAxis[0].x,weaponAxis[0].y,-weaponAxis[0].z,0};
    const V y{-weaponAxis[1].x,-weaponAxis[1].y,weaponAxis[1].z,0};
    const auto z=cross(x,y);
    const bool regular=std::abs(y.z)<.999999f;
    mount={{position.x,position.y,-position.z,0},
           {std::asin(std::clamp(y.z,-1.f,1.f)),regular?std::atan2(-x.z,z.z):0.f,
            regular?std::atan2(-y.x,y.y):std::atan2(x.y,x.x),0}};
    return true;
}
}
