#pragma once

#include "CarJack.h"
#include "AnimBlendClump.h"
#include <functional>
#include <optional>

namespace sa {
// Host-owned stable state. Vehicle/line-up handles and the clump association are borrowed.
// Native parent ownership/layout is not represented. Initialize/Destroy exactly once;
// keep the task and callback context stable, and the association alive through either finish or Destroy.
struct CarAlignTask {
    std::optional<std::uint32_t> targetVehicle;
    Vector3 targetDoorPosition;
    std::int32_t door{};
    std::optional<std::uint32_t> lineUpUtility;
    bool finished{};
    AnimBlendAssociation* animation{};
};
struct CarAlignPed {
    Vector3 position, forward;
    float aimingRotation{}, currentRotation{};
};
struct CarAlignVehicle {
    CarDoorVehicle doorVehicle;
    VehicleAnimationGroup animationGroup;
};
struct CarAlignServices {
    std::function<void(CarAlignTask&)> registerReference, unregisterReference;
    std::function<CarAlignTask*()> allocateTask; // distinct stable host-owned state or null
    std::function<const CarAlignVehicle&(std::uint32_t)> vehicle;
    // Must return a live non-null clump-owned association, as the native StartAnim requires.
    std::function<AnimBlendAssociation*(std::int32_t group, std::int32_t anim, float delta)> blend;
};
SA_CORE_API void InitializeCarAlign(CarAlignTask&, std::optional<std::uint32_t> vehicle,
    const Vector3& doorPosition, std::int32_t door, std::optional<std::uint32_t> utility, const CarAlignServices&);
SA_CORE_API std::int32_t CarAlignTaskType();
SA_CORE_API void DestroyCarAlign(CarAlignTask&, const CarAlignServices&);
SA_CORE_API CarAlignTask* CloneCarAlign(const CarAlignTask&, const CarAlignServices&);
SA_CORE_API bool MakeCarAlignAbortable(CarAlignTask&, std::int32_t priority);
SA_CORE_API void FinishAnimCarAlign(CarAlignTask&);
SA_CORE_API void FixCarAlignHeading(const CarAlignTask&, CarAlignPed&, const CarAlignServices&);
// StartAnim uses valid native door nodes 8..11. Lifecycle/FixHeading preserve any int32 door.
SA_CORE_API bool ProcessCarAlign(CarAlignTask&, CarAlignPed&, const CarAlignServices&);
}
