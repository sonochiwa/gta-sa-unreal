#pragma once
#include "SaCoreExport.h"
#include <cstdint>
#include <functional>

namespace sa {
struct LeaveBoatState {
    std::uint32_t parent{}, child{}, vehicle{};
    std::int32_t delay{};
};
enum class LeaveBoatAllocation { Parent, SetPedOut };
struct LeaveBoatServices {
    // World-owned handles, zero absent. Callbacks may update live state.
    std::function<void(std::uint32_t, std::uint32_t)> registerVehicle, cleanVehicle;
    std::function<void(std::uint32_t)> deleteChild;
    std::function<std::uint32_t(LeaveBoatAllocation)> allocate;
    std::function<void(std::uint32_t, std::uint32_t, std::int32_t, bool)> constructSetPedOut;
};
SA_CORE_API void InitialiseLeaveBoat(LeaveBoatState& state, std::uint32_t self,
    std::uint32_t vehicle, std::int32_t delay, const LeaveBoatServices& services); // 0x63BB60
SA_CORE_API std::int32_t LeaveBoatTaskType(); // 0x63BBC0
SA_CORE_API void DestroyLeaveBoat(LeaveBoatState& state, std::uint32_t self,
    const LeaveBoatServices& services); // 0x63BBD0
SA_CORE_API std::uint32_t NextLeaveBoatSubTask(); // 0x63BC30
SA_CORE_API std::uint32_t ControlLeaveBoatSubTask(const LeaveBoatState& state); // 0x63BC40
SA_CORE_API std::uint32_t CreateLeaveBoatSubTask(const LeaveBoatState& state, std::int32_t type,
    const LeaveBoatServices& services); // 0x63BC50
// Clone storage must be distinct from source, allocation returns a world-owned parent handle.
SA_CORE_API std::uint32_t CloneLeaveBoat(const LeaveBoatState& state, LeaveBoatState& clone,
    const LeaveBoatServices& services); // 0x63DA60
SA_CORE_API std::uint32_t FirstLeaveBoatSubTask(const LeaveBoatState& state,
    const LeaveBoatServices& services); // 0x642270
}
