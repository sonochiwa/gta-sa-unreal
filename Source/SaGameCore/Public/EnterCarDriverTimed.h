#pragma once
#include "SaCoreExport.h"
#include "PedAvoidOtherPed.h"
#include <cstdint>
#include <functional>

namespace sa {
struct EnterCarDriverTimedState {
    std::uint32_t parent{}, child{}, vehicle{};
    std::int32_t maximumTime{}, moveState{6};
    TaskTimer timer;
    bool timerStopped{};
};
enum class EnterCarDriverAllocation { Parent, EnterCar, SetPedInAsDriver };
struct EnterCarDriverTimedServices {
    std::function<std::uint32_t()> now; // live clock, may change during backend callbacks
    std::function<void(std::uint32_t, std::uint32_t)> registerVehicle, cleanVehicle;
    std::function<void(std::uint32_t)> deleteChild;
    std::function<bool(std::uint32_t, std::uint32_t, std::int32_t, std::uint32_t)> abortChild;
    std::function<bool(std::uint32_t)> temporaryEvent;
    std::function<bool(std::uint32_t)> pedInVehicle, vehicleHasDriver;
    // Native callers dereference these allocations unconditionally: all three require success.
    std::function<std::uint32_t(EnterCarDriverAllocation)> allocate;
    // EnterCar(vehicle, asDriver=true, quitAfterOpening=false, quitAfterDragging=false, carryOn=false).
    std::function<void(std::uint32_t, std::uint32_t)> constructEnterCar;
    std::function<void(std::uint32_t, std::int32_t)> setMoveState;
    // CarSetPedInAsDriver(vehicle, utility=null); warping is set after construction.
    std::function<void(std::uint32_t, std::uint32_t)> constructSetPedInAsDriver;
    std::function<void(std::uint32_t)> setWarping;
};
SA_CORE_API void InitialiseEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t self,
    std::uint32_t vehicle, std::int32_t maximumTime, const EnterCarDriverTimedServices& services); // 0x63AD70
SA_CORE_API std::int32_t EnterCarDriverTimedTaskType(); // 0x63ADF0
SA_CORE_API void DestroyEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t self,
    const EnterCarDriverTimedServices& services); // 0x63AE00
SA_CORE_API bool AbortEnterCarDriverTimed(EnterCarDriverTimedState& state, std::uint32_t ped,
    std::int32_t priority, std::uint32_t event, const EnterCarDriverTimedServices& services); // 0x63AE60
SA_CORE_API std::uint32_t NextEnterCarDriverTimedTask(); // 0x63AED0
SA_CORE_API std::uint32_t ControlEnterCarDriverTimedTask(EnterCarDriverTimedState& state,
    std::uint32_t ped, const EnterCarDriverTimedServices& services); // 0x63AEE0
// event is non-null, matching the native virtual GetEventType call.
SA_CORE_API void StopEnterCarDriverTimer(EnterCarDriverTimedState& state, std::uint32_t event,
    const EnterCarDriverTimedServices& services); // 0x63AFF0
SA_CORE_API std::uint32_t CloneEnterCarDriverTimed(const EnterCarDriverTimedState& state,
    EnterCarDriverTimedState& clone, const EnterCarDriverTimedServices& services); // 0x63D780
SA_CORE_API std::uint32_t FirstEnterCarDriverTimedTask(EnterCarDriverTimedState& state,
    const EnterCarDriverTimedServices& services); // 0x6405B0
}
