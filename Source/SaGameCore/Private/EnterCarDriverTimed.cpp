// Adapted from Almamu/gtasa-pc-matching src/Game/Task/TaskCar.cpp/.h (GPL-3.0).
// gta-reversed supplied additional names; gta_sa.exe 1.0 US defines behavior.
#include "EnterCarDriverTimed.h"

namespace sa {
namespace {
void Pause(EnterCarDriverTimedState& state, const EnterCarDriverTimedServices& s) {
    if (state.timer.started) {
        state.timerStopped = true;
        state.timer.interval -= s.now() - state.timer.start;
    }
}
}
void InitialiseEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t self,
    std::uint32_t vehicle, std::int32_t maximumTime, const EnterCarDriverTimedServices& s) { // 0x63AD70
    state.parent = 0;
    state.child = 0;
    state.vehicle = vehicle;
    state.maximumTime = maximumTime;
    state.moveState = 6;
    state.timer = {};
    state.timerStopped = false;
    if (state.vehicle) s.registerVehicle(state.vehicle, self);
}
std::int32_t EnterCarDriverTimedTaskType() { return 713; } // 0x63ADF0
void DestroyEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t self,
    const EnterCarDriverTimedServices& s) { // 0x63AE00
    if (state.vehicle) s.cleanVehicle(state.vehicle, self);
    if (state.child) s.deleteChild(state.child);
    state.child = 0;
}
bool AbortEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t ped,
    std::int32_t priority, std::uint32_t event, const EnterCarDriverTimedServices& s) { // 0x63AE60
    const bool aborted = s.abortChild(state.child, ped, priority, event);
    if (aborted && (priority == 1 || priority == 2) && (!event || !s.temporaryEvent(event)))
        Pause(state, s);
    return aborted;
}
std::uint32_t NextEnterCarDriverTimedTask() { return 0; } // 0x63AED0
std::uint32_t ControlEnterCarDriverTimedTask(EnterCarDriverTimedState& state, std::uint32_t ped,
    const EnterCarDriverTimedServices& s) { // 0x63AEE0
    if (!state.vehicle) return 0;
    bool expired = false;
    if (state.timer.started) {
        if (state.timerStopped) {
            state.timer.start = s.now();
            state.timerStopped = false;
        }
        expired = state.timer.IsOutOfTime(s.now());
    }
    if (expired && s.abortChild(state.child, ped, 1, 0) && !s.pedInVehicle(ped) && !s.vehicleHasDriver(state.vehicle)) {
        const auto task = s.allocate(EnterCarDriverAllocation::SetPedInAsDriver);
        s.constructSetPedInAsDriver(task, state.vehicle);
        s.setWarping(task);
        return task;
    }
    return state.child;
}
void StopEnterCarDriverTimer(EnterCarDriverTimedState& state, std::uint32_t event,
    const EnterCarDriverTimedServices& s) { // 0x63AFF0
    if (!s.temporaryEvent(event)) Pause(state, s);
}
std::uint32_t CloneEnterCarDriverTimed(const EnterCarDriverTimedState& state, EnterCarDriverTimedState& clone,
    const EnterCarDriverTimedServices& s) { // 0x63D780
    const auto task = s.allocate(EnterCarDriverAllocation::Parent);
    InitialiseEnterCarDriverTimed(clone, task, state.vehicle, state.maximumTime, s);
    clone.moveState = state.moveState;
    return task;
}
std::uint32_t FirstEnterCarDriverTimedTask(EnterCarDriverTimedState& state,
    const EnterCarDriverTimedServices& s) { // 0x6405B0
    if (state.maximumTime >= 0)
        state.timer.Start(s.now(), static_cast<std::uint32_t>(state.maximumTime));
    const auto task = s.allocate(EnterCarDriverAllocation::EnterCar);
    s.constructEnterCar(task, state.vehicle);
    s.setMoveState(task, state.moveState);
    return task;
}
}
