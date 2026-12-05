// Adapted from Almamu/gtasa-pc-matching src/Game/Task/TaskCar.cpp/.h (GPL-3.0).
// gta-reversed supplied additional names; verified against gta_sa.exe 1.0 US.
#include "LeaveBoat.h"

namespace sa {
void InitialiseLeaveBoat(LeaveBoatState& state, std::uint32_t self, std::uint32_t vehicle,
    std::int32_t delay, const LeaveBoatServices& s) { // 0x63BB60
    state.parent = 0;
    state.child = 0;
    state.vehicle = vehicle;
    state.delay = delay;
    if (state.vehicle) s.registerVehicle(state.vehicle, self);
}
std::int32_t LeaveBoatTaskType() { return 716; } // 0x63BBC0
void DestroyLeaveBoat(LeaveBoatState& state, std::uint32_t self,
    const LeaveBoatServices& s) { // 0x63BBD0
    if (state.vehicle) s.cleanVehicle(state.vehicle, self);
    if (state.child) s.deleteChild(state.child);
    state.child = 0;
}
std::uint32_t NextLeaveBoatSubTask() { return 0; } // 0x63BC30
std::uint32_t ControlLeaveBoatSubTask(const LeaveBoatState& state) { return state.child; } // 0x63BC40
std::uint32_t CreateLeaveBoatSubTask(const LeaveBoatState& state, std::int32_t type,
    const LeaveBoatServices& s) { // 0x63BC50
    if (type != 816) return 0;
    const auto task = s.allocate(LeaveBoatAllocation::SetPedOut);
    if (task) s.constructSetPedOut(task, state.vehicle, 0, true);
    return task;
}
std::uint32_t CloneLeaveBoat(const LeaveBoatState& state, LeaveBoatState& clone,
    const LeaveBoatServices& s) { // 0x63DA60
    const auto task = s.allocate(LeaveBoatAllocation::Parent);
    if (task) InitialiseLeaveBoat(clone, task, state.vehicle, state.delay, s);
    return task;
}
std::uint32_t FirstLeaveBoatSubTask(const LeaveBoatState& state,
    const LeaveBoatServices& s) { // 0x642270
    return CreateLeaveBoatSubTask(state, 816, s);
}
}
