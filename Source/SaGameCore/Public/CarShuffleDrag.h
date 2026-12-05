#pragma once

#include "CarJack.h"
#include "CarDamage.h"
#include "AnimBlendClump.h"
#include <functional>
#include <optional>

namespace sa {
// Host-owned stable states; clump associations and line-up utilities are borrowed.
// Keep state/callback addresses stable until Destroy or finish; call Destroy once.
// Native CTask's parent link is not represented by these plain states.
struct CarEntryAnimationState {
    std::optional<std::uint32_t> targetVehicle;
    std::int32_t door{};
    std::optional<std::uint32_t> lineUpUtility;
    bool finished{};
    AnimBlendAssociation* animation{};
};
struct CarShuffleTask : CarEntryAnimationState {};
struct CarSlowDragPedOutTask : CarEntryAnimationState { bool quitAfterDragging{}; };
struct CarEntryTaskVehicle {
    VehicleAnimationGroup animationGroup;
    std::int32_t baseVehicleType{}; // 0 is an automobile
    DamageManager* damage{};
};
struct CarShuffleDragServices {
    // Same stable reference contract as WaitPedOutCar: may clear targetVehicle on deletion.
    std::function<void(CarEntryAnimationState&)> registerReference, unregisterReference;
    std::function<CarShuffleTask*()> allocateShuffle;
    std::function<CarSlowDragPedOutTask*()> allocateSlowDrag;
    std::function<CarEntryTaskVehicle&(std::uint32_t)> vehicle;
    std::function<AnimBlendAssociation*(std::int32_t group, std::int32_t anim, float delta)> blend;
    // Existing vehicle door processing, with explicit ped/vehicle handles; not an animation stub.
    std::function<void(std::optional<std::uint32_t> ped, std::uint32_t vehicle, std::int32_t door,
        std::int32_t group, std::int32_t anim, float time)> processOpenDoor;
};
SA_CORE_API void InitializeCarShuffle(CarShuffleTask&, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, const CarShuffleDragServices&);
SA_CORE_API void InitializeCarSlowDragPedOut(CarSlowDragPedOutTask&, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, bool quit, const CarShuffleDragServices&);
SA_CORE_API std::int32_t CarShuffleTaskType();
SA_CORE_API std::int32_t CarSlowDragPedOutTaskType();
SA_CORE_API void DestroyCarShuffle(CarShuffleTask&, const CarShuffleDragServices&);
SA_CORE_API void DestroyCarSlowDragPedOut(CarSlowDragPedOutTask&, const CarShuffleDragServices&);
SA_CORE_API CarShuffleTask* CloneCarShuffle(const CarShuffleTask&, const CarShuffleDragServices&);
SA_CORE_API CarSlowDragPedOutTask* CloneCarSlowDragPedOut(const CarSlowDragPedOutTask&, const CarShuffleDragServices&);
SA_CORE_API bool MakeCarShuffleAbortable(CarShuffleTask&, std::int32_t priority);
// When targetVehicle exists, SlowDrag abort/finish require a valid door node 8..11.
// Other native ComputeAnimID inputs leave an output uninitialized. Lifecycle preserves any int32 door.
SA_CORE_API bool MakeCarSlowDragPedOutAbortable(CarSlowDragPedOutTask&, std::optional<std::uint32_t> ped,
    std::int32_t priority, const CarShuffleDragServices&);
SA_CORE_API void FinishAnimCarShuffle(CarShuffleTask&);
SA_CORE_API void FinishAnimCarSlowDragPedOut(CarSlowDragPedOutTask&, const CarShuffleDragServices&);
SA_CORE_API bool ProcessCarShuffle(CarShuffleTask&, const CarShuffleDragServices&);
}
