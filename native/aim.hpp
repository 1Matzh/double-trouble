// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#pragma once
#include <charconv>
#include <initializer_list>
#include <string_view>
#include "pose.hpp"

namespace dt {

inline V barrelFromMount(std::string_view text){
    V axis{};
    for(float* component:{&axis.x,&axis.y,&axis.z}){
        const char separator=component==&axis.z?']':',';
        const char prefix=component==&axis.x?'[':',';
        if(text.size()<3 || text.front()!=prefix)return {};
        const auto end=text.data()+text.size();
        auto result=std::from_chars(text.data()+1,end,*component);
        if(result.ec!=std::errc{} || result.ptr==end || *result.ptr!=separator)return {};
        text.remove_prefix(size_t(result.ptr-text.data()));
    }
    return text.size()==1 && unit(axis)?axis:V{};
}

struct AimBlend {
    uint64_t lastPose{},lastAim{};
    float blend{};

    void update(bool aiming,uint64_t now){
        if(!lastPose || now<lastPose || now-lastPose>200){
            *this={now,aiming?now:0,0};
            return;
        }
        const float dt=float(now-lastPose)*.001f;
        lastPose=now;
        if(aiming)lastAim=now;
        blend=std::clamp(blend+dt*(aiming?1/.14f:-1/.32f),0.f,1.f);
    }

    float weight()const{return blend*blend*(3-2*blend);}
    float clearanceWeight(uint64_t now)const{
        if(!lastAim || now<lastAim)return 0;
        // The task can finish before the upper body's aim-out pose does.
        return std::clamp((520.f-float(now-lastAim))/120.f,0.f,1.f);
    }
};

inline constexpr V noRotation{0,0,0,1};
inline bool rotateArm(Scratch& s,int upper,V correction){
    const V parent=s.poseQ[s.bones[upper].parent];
    V rotation=product(product(inv(parent),product(correction,parent)),s.local[upper].q);
    if(!unit(rotation))return false;
    s.local[upper].q=rotation;
    return true;
}

inline V shoulderOffset(const Scratch& s,int joint,int parent){
    V offset{};
    while(joint>parent && s.bones[joint].parent>=parent){
        const int above=s.bones[joint].parent;
        offset=add(offset,turn(s.poseQ[above],s.local[joint].p));
        joint=above;
    }
    return joint==parent?offset:V{};
}

struct AimPose {
    V rotation=noRotation;
    bool limited=false;
    bool active()const{return dot(rotation,rotation)>=1e-8f;}
};

inline AimPose solveLeftAim(const Scratch& s,const Map& m,V leftBarrel,float weight,float clearance){
    if(!(weight>0 || clearance>0) || !unit(leftBarrel))return {};

    const int left=m.left[1],right=m.right[1],hand=m.left[3],rightHand=m.right[3];
    const int chest=s.bones[m.left[0]].parent;
    const V normal=s.plane[left];
    const V rightBindBarrel=reflect(turn(s.restQ[hand],leftBarrel),normal);
    const V rightBarrel=turn(s.poseQ[rightHand],turn(inv(s.restQ[rightHand]),rightBindBarrel));
    V aimPlane=sub(normal,mul(rightBarrel,dot(normal,rightBarrel)));
    const float width2=dot(aimPlane,aimPlane);
    V correction=noRotation;
    if(width2>.0016f && weight>0){
        // Two reflections give a rotation about the existing shoulder. The
        // second plane contains the right barrel, so both muzzles point along it.
        const float width=std::sqrt(width2);
        aimPlane=mul(aimPlane,1/width);
        // At a lateral singularity there is no stable reflection plane.
        weight*=std::clamp((width-.04f)/.16f,0.f,1.f);
        correction=mul(cross(normal,aimPlane),weight);
        correction.w=1+weight*(dot(normal,aimPlane)-1);
        const float length=std::sqrt(dot(correction,correction)+correction.w*correction.w);
        const float w=correction.w/length;
        correction=mul(correction,1/length);
        correction.w=w;
    }
    bool limited=false;
    if(clearance>0){
        const V separation=sub(shoulderOffset(s,right,chest),shoulderOffset(s,left,chest));
        const float available=.5f*dot(separation,normal)-.025f;
        const V reach=turn(correction,shoulderOffset(s,hand,left));
        const float inward=dot(reach,normal);
        const float length2=dot(reach,reach);
        if(available>0 && inward>available && length2<.8f){
            V tangent=sub(reach,mul(normal,inward));
            const float tangent2=dot(tangent,tangent);
            if(tangent2>1e-6f){
                // Preserve reach and the bend of the arm when the native aim-out
                // pose would bring the reflected hand across the torso.
                const float goal=inward+(available-inward)*clearance;
                V safe=add(mul(normal,goal),mul(tangent,std::sqrt((length2-goal*goal)/tangent2)));
                V turnBack=mul(cross(reach,safe),1/length2);
                turnBack.w=1+dot(reach,safe)/length2;
                const float magnitude=std::sqrt(dot(turnBack,turnBack)+turnBack.w*turnBack.w);
                if(magnitude>1e-5f){
                    turnBack={turnBack.x/magnitude,turnBack.y/magnitude,turnBack.z/magnitude,turnBack.w/magnitude};
                    correction=product(turnBack,correction);
                    limited=true;
                }
            }
        }
    }
    return {correction,limited};
}

}
