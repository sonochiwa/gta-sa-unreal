// Adapted from gtasa-pc-matching b9840f3f, TaskAttack/TaskCarAccessories.{cpp,h}
// (GPL-3.0). Consulted gta-reversed 7beed6d0 TaskSimpleBeKickedOnGround.cpp and
// TaskSimpleCarCloseDoorFromInside.cpp. docs/notes/ground_kick_close_door.ru.md.
#include "PedTaskAnimations.h"
#include "AnimManager.h"

namespace sa {
// GetTaskType 0x61FC40; Clone 0x623120 restarts its animation and clears parent ownership.
std::int32_t KickedOnGroundTaskType() { return 1007; }
KickedOnGroundTask* CloneKickedOnGround(const KickedOnGroundServices& services) {
    auto* task = services.allocate();
    if (task) *task = {};
    return task;
}
// Destructor 0x61FC50: replace the task-bound callback before its state/context disappears.
void DestroyKickedOnGround(KickedOnGroundTask& task) {
    if (task.animation) {
        task.animation->blendDelta = -4.0f;
        task.animation->SetFinishCallback({});
    }
}
// MakeAbortable 0x61FCC0. Urgent/immediate detach; other priorities fade without detaching.
bool MakeKickedOnGroundAbortable(KickedOnGroundTask& task, std::int32_t priority) {
    if (priority == 1 || priority == 2) {
        if (task.animation) task.animation->SetFinishCallback({});
        task.animation = nullptr;
        return true;
    }
    if (task.animation) {
        task.animation->flags |= kAnimBlendAutoRemove;
        task.animation->blendDelta = -4.0f;
    }
    return false;
}
// FinishAnimBeKickedOnGroundCB 0x61FD10.
void FinishKickedOnGround(KickedOnGroundTask& task) { task.animation = nullptr; task.finished = true; }
// StartAnim 0x61FD20. CLocalisation::KickingWhenDown (0x56D270) always returns true in this US exe.
void StartKickedOnGround(KickedOnGroundTask& task, const AnimBlendClump& clump, const KickedOnGroundServices& services) {
    bool front = false;
    for (const auto& association : clump.associations) if ((association.flags & kAnimFront) != 0) { front = true; break; }
    task.animation = services.blend(0, front ? 39 : 36, 8.0f);
    task.animation->SetCurrentTime(0.0f);
    task.animation->flags |= kAnimPlaying;
    task.animation->flags &= static_cast<std::uint16_t>(~kAnimFinishAutoRemove);
    services.observeHeadPosition();
    task.animation->SetFinishCallback([&task](auto&) { FinishKickedOnGround(task); });
}
// ProcessPed 0x61FE00: starting is false even if StartAnim changes completion state.
bool ProcessKickedOnGround(KickedOnGroundTask& task, const AnimBlendClump& clump, const KickedOnGroundServices& services) {
    if (task.finished) return true;
    if (!task.animation) StartKickedOnGround(task, clump, services);
    return false;
}
// Constructor 0x646300.
void InitializeCloseDoorInside(CloseDoorInsideTask& task, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> lineUp, const CloseDoorInsideServices& services) {
    task.parentTask.reset(); task.finished = false; task.animation = nullptr;
    task.vehicle = vehicle; task.door = door; task.lineUp = lineUp;
    if (vehicle) services.registerReference(task);
}
// GetTaskType 0x646370; Destructor 0x646380 resets a FINISH callback, not a delete callback.
std::int32_t CloseDoorInsideTaskType() { return 805; }
void DestroyCloseDoorInside(CloseDoorInsideTask& task, const CloseDoorInsideServices& services) {
    if (task.vehicle) services.unregisterReference(task);
    if (task.animation) task.animation->SetFinishCallback({});
}
// Clone 0x649AF0: line-up handle is shared, task animation/completion are fresh.
CloseDoorInsideTask* CloneCloseDoorInside(const CloseDoorInsideTask& source, const CloseDoorInsideServices& services) {
    auto* task = services.allocate();
    if (task) InitializeCloseDoorInside(*task, source.vehicle, source.door, source.lineUp, services);
    return task;
}
namespace {
void FinalDoor(CloseDoorInsideTask& task, std::span<const VehicleAnimationGroup> groups, std::int32_t index,
    const CloseDoorInsideServices& services, bool hasPed) {
    std::int32_t group = 0, anim = 0;
    ComputeCloseDoorInsideAnimation(groups, index, task.door, group, anim);
    services.processDoor(*task.vehicle, task.door, group, anim, 1.0f, hasPed);
}
}
// MakeAbortable 0x64AF50 always returns FALSE, including after immediate-priority side effects.
bool MakeCloseDoorInsideAbortable(CloseDoorInsideTask& task, std::int32_t priority,
    std::span<const VehicleAnimationGroup> groups, std::int32_t index, const CloseDoorInsideServices& services) {
    if (priority == 2) {
        if (task.animation) task.animation->blendDelta = -1000.0f;
        if (task.vehicle) FinalDoor(task, groups, index, services, true);
    }
    return false;
}
// Dependency callback 0x646490, called by the original StartAnim (0x64AFB0).
void FinishCloseDoorInside(CloseDoorInsideTask& task, std::span<const VehicleAnimationGroup> groups,
    std::int32_t index, const CloseDoorInsideServices& services) {
    task.finished = true;
    if (task.vehicle) FinalDoor(task, groups, index, services, false);
    if (task.animation) task.animation->blendDelta = -1000.0f;
    task.animation = nullptr;
}
// ProcessPed 0x64D9A0 and its StartAnim 0x64AFB0 dependency.
bool ProcessCloseDoorInside(CloseDoorInsideTask& task, std::int32_t pedState,
    std::span<const VehicleAnimationGroup> groups, std::int32_t index, const CloseDoorInsideServices& services) {
    if (task.finished || !task.vehicle) return true;
    if ((groups[index].specialFlags & 2u) != 0) { FinalDoor(task, groups, index, services, true); return true; }
    if (!task.animation) {
        if (pedState == 63) return true;
        std::int32_t group = 0, anim = 0;
        ComputeCloseDoorInsideAnimation(groups, index, task.door, group, anim);
        task.animation = services.blend(group, anim, 1000.0f);
        task.animation->SetFinishCallback([&task, groups, index, services](auto&) { FinishCloseDoorInside(task, groups, index, services); });
    }
    const auto& animation = *task.animation;
    const std::int32_t anim = static_cast<std::int16_t>(animation.animId); // MOVSX word, 0x64DA3A / 0x64DA6A
    services.processDoor(*task.vehicle, task.door, VehicleDataGroupForAnim(groups, index, anim),
        anim, animation.currentTime, true);
    return false;
}
}
