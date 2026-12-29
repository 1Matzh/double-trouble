// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#pragma once
#include "pose.hpp"
#include <cstdint>

namespace dt {

// Input to the native projectile dispatcher on story build 1.0.2.1.
// Pointer fields are borrowed from the right shot for this synchronous call.
struct alignas(16) ShotArgs {
    uint8_t prefix[0x50];
    const void* owner;
    const void* targetEntity;
    const void* existingProjectile;
    const void* launchTransform;
    const V* muzzle;
    const V* destination;
    uint8_t geometry[0x58];
    uint32_t flags;
    uint8_t settings[0x29];
    uint8_t destroyWeapon;
    uint8_t suffix[0x0a];
};
static_assert(offsetof(ShotArgs,owner)==0x50 && offsetof(ShotArgs,muzzle)==0x70 &&
              offsetof(ShotArgs,flags)==0xd8 && offsetof(ShotArgs,destroyWeapon)==0x105 &&
              sizeof(ShotArgs)==0x110);

inline bool usableShotPoint(V point){
    return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
}

inline bool canCopyShot(const ShotArgs& args,const void* owner){
    constexpr uint32_t movesExistingProjectile=1u<<30;
    return owner && args.owner==owner && !args.existingProjectile && !args.destroyWeapon &&
           !(args.flags&movesExistingProjectile) && args.muzzle && args.destination;
}

inline bool parallelLeftDestination(V right,V left,V destination,V weaponLocal,V& output){
    if(!usableShotPoint(right) || !usableShotPoint(left) || !usableShotPoint(destination) || !usableShotPoint(weaponLocal))
        return false;
    const auto delta=sub(left,right);
    const auto aim=sub(destination,right);
    const float separation=dot(delta,delta),distance=dot(aim,aim);
    if(!(dot(weaponLocal,weaponLocal)<1.5f*1.5f && separation>.001f && separation<2.25f &&
         distance>.0025f && distance<25000000.f))return false;
    output=add(destination,delta);
    output.w=destination.w;
    return usableShotPoint(output);
}

inline bool weaponBoneTransform(const Tr& transform){
    auto q=transform.q;
    const auto finite=[](V v){return usableShotPoint(v) && std::isfinite(v.w);};
    return unit(q) && finite(transform.p) && finite(transform.s);
}

inline bool sameWeaponTransform(const Tr& a,const Tr& b){
    const auto position=sub(a.p,b.p),scale=sub(a.s,b.s);
    const float orientation=std::abs(dot(a.q,b.q)+a.q.w*b.q.w);
    return weaponBoneTransform(a) && weaponBoneTransform(b) &&
           dot(position,position)<1e-6f && dot(scale,scale)<1e-6f &&
           std::abs(orientation-1.f)<1e-4f;
}

// The attachment controls the object and its root. Copy only the mechanism's
// local and model-space bones once the two copies have evaluated their poses.
inline int copyWeaponMechanism(const Tr* from,Tr* to,unsigned count){
    if(count<2 || !sameWeaponTransform(from[0],to[0]) || !sameWeaponTransform(from[count+1],to[count+1]))return -1;
    int changed=0;
    for(unsigned i=1;i<count;++i){
        const unsigned model=count+1+i;
        if(!weaponBoneTransform(from[i]) || !weaponBoneTransform(from[model]))return -1;
        if(!sameWeaponTransform(from[i],to[i]) || !sameWeaponTransform(from[model],to[model]))++changed;
    }
    if(changed){
        std::copy_n(from+1,count-1,to+1);
        std::copy_n(from+count+2,count-1,to+count+2);
    }
    return changed;
}

}
