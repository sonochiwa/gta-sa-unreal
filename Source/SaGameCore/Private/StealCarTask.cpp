// Adapted from Almamu/gtasa-pc-matching src/Game/Task/TaskCar.cpp/.h (GPL-3.0).
// gta-reversed supplied additional names; gta_sa.exe 1.0 US defines behavior.
#include "StealCarTask.h"

namespace sa {
void InitialiseStealCarTask(StealCarTaskState& state, std::uint32_t self, std::uint32_t vehicle,
    const StealCarTaskServices& s) { // 0x63B7D0
    state.parent = 0;
    state.child = 0;
    state.vehicle = vehicle;
    state.originalDriver = 0;
    state.timer = {};
    state.timerStopped = false;
    if (state.vehicle) s.registerReference(state.vehicle, self, StealCarReference::Vehicle);
}
std::int32_t StealCarTaskType() { return 702; } // 0x63B840
void DestroyStealCarTask(StealCarTaskState& state, std::uint32_t self,
    const StealCarTaskServices& s) { // 0x63B850
    if (state.vehicle) s.cleanReference(state.vehicle, self, StealCarReference::Vehicle);
    if (state.originalDriver) s.cleanReference(state.originalDriver, self, StealCarReference::OriginalDriver);
    if (state.child) s.deleteChild(state.child);
    state.child = 0;
}
std::uint32_t CloneStealCarTask(const StealCarTaskState& state, StealCarTaskState& clone,
    const StealCarTaskServices& s) { // 0x63D980
    const auto task = s.allocate(702);
    if (task) InitialiseStealCarTask(clone, task, state.vehicle, s);
    return task;
}
std::uint32_t CreateStealCarSubTask(StealCarTaskState& state, std::uint32_t self, std::int32_t type,
    std::uint32_t ped, const StealCarTaskServices& s) { // 0x640F30
    if (type == 701) {
        if (state.originalDriver) s.cleanReference(state.originalDriver, self, StealCarReference::OriginalDriver);
        if (state.vehicle && s.vehicle(state.vehicle).driver) {
            state.originalDriver = s.vehicle(state.vehicle).driver;
            s.registerReference(state.originalDriver, self, StealCarReference::OriginalDriver);
        }
        // Keep the backend post-cleanup value when no replacement exists.
    } else if (type == 1302) {
        if (ped && !s.ped(ped).inVehicle) s.ped(ped).usesCollision = true;
        return 0;
    } else if (type != 827 && type != 202 && type != 726) {
        return 0;
    }
    const auto task = s.allocate(type);
    if (task) s.constructChild(task, type, type == 202 ? 0 : state.vehicle);
    return task;
}
std::uint32_t NextStealCarSubTask(StealCarTaskState& state, std::uint32_t self, std::uint32_t ped,
    const StealCarTaskServices& s) { // 0x6440B0
    if (!state.vehicle) return CreateStealCarSubTask(state, self, 1302, 0, s);
    switch (s.childType(state.child)) {
    case 701: {
        if (!s.ped(ped).vehicle || !s.ped(ped).inVehicle)
            return CreateStealCarSubTask(state, self, 1302, 0, s);
        const auto task = CreateStealCarSubTask(state, self, 827, 0, s);
        if (s.ped(ped).type == 20) s.say(ped, 146);
        if (state.originalDriver && s.ped(state.originalDriver).type != 0 && s.ped(state.originalDriver).type != 1)
            s.say(state.originalDriver, 145);
        return task;
    }
    case 827: {
        const auto task = CreateStealCarSubTask(state, self, 726, 0, s);
        if (s.ped(ped).type == 20) {
            s.vehicle(s.ped(ped).vehicle).madDriver = true;
            s.ped(ped).wantedByPolice = true;
        }
        return task;
    }
    case 726:
        if (s.ped(ped).inVehicle) {
            s.vehicle(s.ped(ped).vehicle).mission = 1;
            s.vehicle(s.ped(ped).vehicle).cruiseSpeed = 10;
        }
        return CreateStealCarSubTask(state, self, 1302, 0, s);
    case 202:
        return CreateStealCarSubTask(state, self, 1302, 0, s);
    default:
        return 0;
    }
}
std::uint32_t FirstStealCarSubTask(StealCarTaskState& state, std::uint32_t self,
    const StealCarTaskServices& s) { // 0x644210
    if (!state.vehicle) return CreateStealCarSubTask(state, self, 202, 0, s);
    state.timer.Start(s.now(), 10000);
    return CreateStealCarSubTask(state, self, 701, 0, s);
}
std::uint32_t ControlStealCarSubTask(StealCarTaskState& state, std::uint32_t self, std::uint32_t ped,
    const StealCarTaskServices& s) { // 0x644250
    const auto current = state.child;
    if (s.childType(state.child) == 701 && state.timer.started) {
        if (state.timerStopped) {
            state.timer.start = s.now();
            state.timerStopped = false;
        }
        if (state.timer.IsOutOfTime(s.now()) && s.abortChild(state.child, ped, 1, 0))
            return CreateStealCarSubTask(state, self, 202, ped, s);
    }
    return current;
}
}
