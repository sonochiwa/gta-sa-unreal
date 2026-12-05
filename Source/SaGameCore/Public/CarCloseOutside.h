#pragma once

#include "CarJack.h"
#include "CarDamage.h"
#include "AnimBlendClump.h"
#include "PlayerControl.h"
#include <functional>
#include <optional>

namespace sa {
// Host-owned stable state; association/utility borrowed. Native parent ownership is not represented.
// Initialize/Destroy once, do not move a live registered task; clump/callback contexts must outlive it.
struct CarCloseOutsideTask {
    std::optional<std::uint32_t> targetVehicle;
    std::int32_t door{};
    std::optional<std::uint32_t> lineUpUtility;
    bool finished{};
    AnimBlendAssociation* animation{};
};
struct CarCloseOutsidePed {
    std::uint32_t handle{};
    Vector3 position;
    std::int32_t pedType{4}; // original IsPlayer accepts only 0/1
    PadInput pad;
};
struct CarCloseOutsideVehicle {
    std::int32_t baseVehicleType{};
    DamageManager* damage{}; // required for an automobile (type 0)
    Vector3 moveSpeed, turnSpeed;
    std::uint8_t staticFrames{};
    std::int32_t doorLock{};
    bool onFire{};
    VehicleAnimationGroup animationGroup;
};
struct CarCloseOutsideAnim { std::int32_t group{}, anim{}; };
struct CarCloseOutsideServices {
    std::function<void(CarCloseOutsideTask&)> registerReference, unregisterReference;
    std::function<CarCloseOutsideTask*()> allocateTask; // distinct stable host-owned state or null
    std::function<CarCloseOutsideVehicle&(std::uint32_t)> vehicle;
    // Bind the existing FindZCoorForPed(CollisionWorld&, Vector3&), not a constant ground estimate.
    std::function<void(Vector3&)> findZCoorForPed;
    std::function<AnimBlendAssociation*(std::int32_t group, std::int32_t anim)> addAnimation; // non-null, Add rather than Blend
    std::function<void(std::uint32_t ped, std::uint32_t vehicle, std::int32_t door,
        std::int32_t group, std::int32_t anim, float time)> processOpenDoor;
};
SA_CORE_API void InitializeCarCloseOutside(CarCloseOutsideTask&, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, const CarCloseOutsideServices&);
SA_CORE_API std::int32_t CarCloseOutsideTaskType();
SA_CORE_API void DestroyCarCloseOutside(CarCloseOutsideTask&, const CarCloseOutsideServices&);
SA_CORE_API CarCloseOutsideTask* CloneCarCloseOutside(const CarCloseOutsideTask&, const CarCloseOutsideServices&);
// The following operations require a live target and valid door 8..11 whenever ComputeAnimID runs.
SA_CORE_API CarCloseOutsideAnim ComputeCarCloseOutsideAnim(const CarCloseOutsideTask&, const CarCloseOutsideServices&);
SA_CORE_API bool MakeCarCloseOutsideAbortable(CarCloseOutsideTask&, std::uint32_t ped, std::int32_t priority, const CarCloseOutsideServices&);
SA_CORE_API void StartCarCloseOutsideAnim(CarCloseOutsideTask&, const CarCloseOutsidePed&, const CarCloseOutsideServices&);
SA_CORE_API bool ProcessCarCloseOutside(CarCloseOutsideTask&, const CarCloseOutsidePed&, const CarCloseOutsideServices&);
SA_CORE_API void FinishAnimCarCloseOutside(CarCloseOutsideTask&);
}
