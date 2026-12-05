// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), TaskBasic.{cpp,h},
// TaskCarAccessories.{cpp,h}; revision and exe checks: docs/notes/ped_wait_conditions.ru.md.
#include "PedWaitConditions.h"

namespace sa {
void InitializeLeaderAreaWait(LeaderAreaWaitTask& task, std::uint32_t target,
                              const PedWaitConditionServices& services) { // 0x5F67B0, 0x635540
    task.parent = 0;
    task.target = target;
    task.startTime = 0;
    task.timerStarted = false;
    task.grabbedStartPosition = false;
    task.collisionDisabled = false;
    if (task.target) { services.registerReference(task.target); }
}
void DestroyLeaderAreaWait(LeaderAreaWaitTask& task, const PedWaitConditionServices& services) { // 0x6355E0
    if (task.target) { services.cleanReference(task.target); }
}
LeaderAreaWaitTask* CloneLeaderAreaWait(const LeaderAreaWaitTask& source,
                                       const PedWaitConditionServices& services) { // 0x5F67F0
    auto* task = services.allocateLeader();
    if (task) { InitializeLeaderAreaWait(*task, source.target, services); }
    return task;
}
std::int32_t LeaderAreaWaitType() { return 0x116; } // 0x5F6870
bool AbortLeaderAreaWait(WaitConditionActor& actor, std::int32_t priority) { // 0x6356A0
    if (priority != 2) { return false; }
    actor.entityFlags |= 1;
    return true;
}
bool ProcessLeaderAreaWait(LeaderAreaWaitTask& task, WaitConditionActor& actor,
                           const LeaderAreaWaitInputs& in, const PedWaitConditionServices& services) { // 0x6356C0
    // 0x635640: the target's existence precedes the global transition check.
    const bool done = !task.target || (in.entryExitState == 0 && in.actorArea == in.targetArea);
    if (!done && !in.inVehicle) {
        // 0x62F370, specialised to this task's fixed StandStill(1000,true,false,8).
        // Forever=true makes its result false. Keep the two separate duck query pairs.
        const auto duck = [&] {
            if (in.ducking && services.findDuckTask(actor.handle)) {
                services.findDuckTask(actor.handle)->ControlDuckMove(0.0f, 0.0f, in.timeStep);
                return true;
            }
            return false;
        };
        if (!task.timerStarted) {
            task.startTime = in.time;
            task.timerStarted = true;
            actor.moveState = 1;
            actor.moveStateAnim = 1;
            if (!duck()) { services.blendIdle(in.motionAnimGroup, 8.0f); }
            if (in.hasPlayerData) { actor.moveBlendRatio = 0.0f; }
        }
        if (!duck()) { actor.moveState = 1; }
    }
    if (done) { actor.entityFlags |= 1; }
    else if (!task.collisionDisabled && services.findActiveTask(actor.handle, LeaderAreaWaitType())) {
        task.collisionDisabled = true;
        actor.entityFlags &= ~std::uint32_t{1};
    }
    return done;
}
void InitializePedInCarWait(PedInCarWaitTask& task, std::uint32_t target,
                            const PedWaitConditionServices& services) { // 0x649620
    task.parent = 0;
    task.target = target;
    task.walkingToDoor = false;
    if (task.target) { services.registerReference(task.target); }
}
void DestroyPedInCarWait(PedInCarWaitTask& task, const PedWaitConditionServices& services) { // 0x6496A0
    if (task.target) { services.cleanReference(task.target); }
}
PedInCarWaitTask* ClonePedInCarWait(const PedInCarWaitTask& source,
                                   const PedWaitConditionServices& services) { // 0x64A520
    auto* task = services.allocateCar();
    if (task) { InitializePedInCarWait(*task, source.target, services); }
    return task;
}
std::int32_t PedInCarWaitType() { return 0x341; } // 0x649680
bool AbortPedInCarWait() { return true; } // 0x649690
bool ProcessPedInCarWait(PedInCarWaitTask& task, WaitConditionActor& actor,
                         const PedInCarWaitInputs& in, const PedWaitConditionServices& services) { // 0x649700
    actor.moveState = 1; // 0x5DEC00, even with no target
    if (!task.target) { return true; }
    if (services.findActiveTask(task.target, 0x320)) { task.walkingToDoor = true; }
    else if (task.walkingToDoor) { return true; }
    else if (services.findActiveTask(task.target, 0x327)) { return true; }
    else if (!in.isPlayer && in.stuckUnderCar) { return true; }
    return in.inVehicle;
}
} // namespace sa
