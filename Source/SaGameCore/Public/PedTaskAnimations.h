#pragma once
#include "AnimBlendClump.h"
#include "CarEnterExit.h"
#include <optional>

namespace sa {
// Associations are borrowed from the host clump. Task states, group tables and service capture
// contexts must outlive the association, or detach a running callback with Destroy before teardown.
// Completion clears the task's animation pointer; the clump then owns association removal.
struct KickedOnGroundTask {
    std::optional<std::uint32_t> parentTask;
    bool finished{};
    AnimBlendAssociation* animation{};
};
using TaskBlendAnimation = std::function<AnimBlendAssociation*(std::int32_t, std::int32_t, float)>;
struct KickedOnGroundServices {
    TaskBlendAnimation blend;
    // Renderer hierarchy/head-position query; its result is discarded by the executable.
    std::function<void()> observeHeadPosition;
    std::function<KickedOnGroundTask*()> allocate;
};
SA_CORE_API std::int32_t KickedOnGroundTaskType();
SA_CORE_API KickedOnGroundTask* CloneKickedOnGround(const KickedOnGroundServices&);
SA_CORE_API void DestroyKickedOnGround(KickedOnGroundTask&);
SA_CORE_API bool MakeKickedOnGroundAbortable(KickedOnGroundTask&, std::int32_t priority);
SA_CORE_API void FinishKickedOnGround(KickedOnGroundTask&);
SA_CORE_API void StartKickedOnGround(KickedOnGroundTask&, const AnimBlendClump&, const KickedOnGroundServices&);
SA_CORE_API bool ProcessKickedOnGround(KickedOnGroundTask&, const AnimBlendClump&, const KickedOnGroundServices&);

struct CloseDoorInsideTask {
    std::optional<std::uint32_t> parentTask, vehicle, lineUp;
    bool finished{};
    AnimBlendAssociation* animation{};
    std::int32_t door{};
};
struct CloseDoorInsideServices {
    std::function<void(CloseDoorInsideTask&)> registerReference, unregisterReference;
    std::function<CloseDoorInsideTask*()> allocate;
    TaskBlendAnimation blend;
    // The existing vehicle implementation owns door geometry; last flag distinguishes ped/null.
    std::function<void(std::uint32_t, std::int32_t, std::int32_t, std::int32_t, float, bool)> processDoor;
};
SA_CORE_API void InitializeCloseDoorInside(CloseDoorInsideTask&, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> lineUp, const CloseDoorInsideServices&);
SA_CORE_API std::int32_t CloseDoorInsideTaskType();
SA_CORE_API void DestroyCloseDoorInside(CloseDoorInsideTask&, const CloseDoorInsideServices&);
SA_CORE_API CloseDoorInsideTask* CloneCloseDoorInside(const CloseDoorInsideTask&, const CloseDoorInsideServices&);
// Process/abort/callback require one of the four valid doors (8..11), as the native local anim
// variable is otherwise uninitialized. ComputeCloseDoorInsideAnimation supports seeded unknown ids.
SA_CORE_API bool MakeCloseDoorInsideAbortable(CloseDoorInsideTask&, std::int32_t priority,
    std::span<const VehicleAnimationGroup>, std::int32_t index, const CloseDoorInsideServices&);
SA_CORE_API bool ProcessCloseDoorInside(CloseDoorInsideTask&, std::int32_t pedState,
    std::span<const VehicleAnimationGroup>, std::int32_t index, const CloseDoorInsideServices&);
SA_CORE_API void FinishCloseDoorInside(CloseDoorInsideTask&, std::span<const VehicleAnimationGroup>,
    std::int32_t index, const CloseDoorInsideServices&);
}
