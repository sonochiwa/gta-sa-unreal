// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskCar.cpp/.h (GPL-3.0).
// gta-reversed supplied additional names; verified against gta_sa.exe 1.0 US.
#include "ScreamInCar.h"

namespace sa {
void InitialiseScreamInCar(ScreamInCarState& state, std::uint32_t self,
    std::uint32_t vehicle, std::int32_t door, const ScreamInCarServices& s) { // 0x63C240
    state.parent = 0;
    state.child = 0;
    state.vehicle = vehicle;
    state.door = door;
    state.timer = {};
    state.timerStopped = false;
    if (state.vehicle) s.registerVehicle(state.vehicle, self);
}
std::int32_t ScreamInCarTaskType() { return 708; } // 0x63C2B0
void DestroyScreamInCar(ScreamInCarState& state, std::uint32_t self,
    const ScreamInCarServices& s) { // 0x63C2C0
    if (state.vehicle) s.cleanVehicle(state.vehicle, self);
    if (state.child) s.deleteChild(state.child);
    state.child = 0;
}
bool AbortScreamInCar(ScreamInCarState& state, std::uint32_t ped, std::int32_t priority,
    std::uint32_t event, const ScreamInCarServices& s) { // 0x63C320
    return priority == 2 && s.abortChild(state.child, ped, 2, event);
}
std::uint32_t CloneScreamInCar(const ScreamInCarState& state, ScreamInCarState& clone,
    const ScreamInCarServices& s) { // 0x63DBB0
    const auto task = s.allocateTask(708);
    if (task) InitialiseScreamInCar(clone, task, state.vehicle, state.door, s);
    return task;
}
std::uint32_t CreateScreamInCarSubTask(ScreamInCarState& state, std::int32_t type,
    std::uint32_t ped, std::uint32_t now, const ScreamInCarServices& s) { // 0x642510
    if (type == 709) {
        state.timer.Start(now, 5000); // Start leaves the stopped byte unchanged.
        const auto task = s.allocateTask(709);
        if (task) s.constructDrive(task, state.vehicle);
        return task;
    }
    if (type == 1302) {
        const auto task = s.createWander(ped);
        s.setDefaultTask(ped, task);
        return 0;
    }
    if (type == 706) {
        const bool wait = !s.onMission() && (s.random() & 1023u) <= 512u;
        const auto task = s.allocateTask(706);
        if (task) {
            const auto vehicle = state.vehicle;
            s.constructFlee(task, vehicle, s.vehiclePosition(vehicle), 0, 0, wait);
        }
        return task;
    }
    return 0;
}
std::uint32_t NextScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& s) { // 0x6442D0
    const auto type = s.childType(state.child);
    if (type == 709) return CreateScreamInCarSubTask(state, 706, ped, now, s);
    if (type == 706) return CreateScreamInCarSubTask(state, 1302, ped, now, s);
    return 0;
}
std::uint32_t FirstScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& s) { // 0x644320
    return CreateScreamInCarSubTask(state, s.onMission() ? 706 : 709, ped, now, s);
}
std::uint32_t ControlScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& s) { // 0x644360
    if (state.timer.started && state.timerStopped) {
        state.timer.start = now;
        state.timerStopped = false;
    }
    if (state.timer.IsOutOfTime(now) && s.childType(state.child) == 709 && state.vehicle) {
        if (!s.vehicleHasDriver(state.vehicle) || s.canStepOut(state.vehicle) || s.canJumpOut(state.vehicle, ped))
            return CreateScreamInCarSubTask(state, 706, ped, now, s);
        const auto task = state.child;
        s.say(ped, 347); // CONTEXT_GLOBAL_PAIN_PANIC
        return task;
    }
    if (s.childType(state.child) == 709) {
        const auto task = state.child;
        s.say(ped, 227); // CONTEXT_GLOBAL_TRAPPED
        return task;
    }
    return state.child;
}
}
