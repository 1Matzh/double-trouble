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

}
