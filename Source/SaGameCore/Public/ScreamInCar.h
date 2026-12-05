#pragma once
#include "SaCoreExport.h"
#include "PedAvoidOtherPed.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {
struct ScreamInCarState {
    std::uint32_t parent{}, child{}, vehicle{};
    std::int32_t door{};
    TaskTimer timer;
    bool timerStopped{};
};
struct ScreamInCarServices {
    // Handles are world-owned, zero is absent. Factory views survive callbacks.
    std::function<void(std::uint32_t, std::uint32_t)> registerVehicle, cleanVehicle;
    std::function<void(std::uint32_t)> deleteChild;
    std::function<std::int32_t(std::uint32_t)> childType;
    std::function<bool(std::uint32_t, std::uint32_t, std::int32_t, std::uint32_t)> abortChild;
    std::function<bool()> onMission;
    std::function<std::uint32_t()> random;
    std::function<std::uint32_t(std::int32_t)> allocateTask;
    std::function<void(std::uint32_t, std::uint32_t)> constructDrive;
    std::function<const std::array<float, 3>&(std::uint32_t)> vehiclePosition;
    std::function<void(std::uint32_t, std::uint32_t, const std::array<float, 3>&,
        std::int32_t, std::int32_t, bool)> constructFlee;
    std::function<std::uint32_t(std::uint32_t)> createWander;
    // SetTask(wander, primary-default=4, force=false); accepts a null factory result too.
    std::function<void(std::uint32_t, std::uint32_t)> setDefaultTask;
    std::function<bool(std::uint32_t)> vehicleHasDriver;
    std::function<bool(std::uint32_t)> canStepOut; // CanPedStepOutCar(false)
    std::function<bool(std::uint32_t, std::uint32_t)> canJumpOut;
    // Say(context, delay=0, volume=1, override=false, force=false, frontend=false).
    std::function<void(std::uint32_t, std::int32_t)> say;
};
SA_CORE_API void InitialiseScreamInCar(ScreamInCarState& state, std::uint32_t self,
    std::uint32_t vehicle, std::int32_t door, const ScreamInCarServices& services); // 0x63C240
SA_CORE_API std::int32_t ScreamInCarTaskType(); // 0x63C2B0
SA_CORE_API void DestroyScreamInCar(ScreamInCarState& state, std::uint32_t self,
    const ScreamInCarServices& services); // 0x63C2C0
SA_CORE_API bool AbortScreamInCar(ScreamInCarState& state, std::uint32_t ped,
    std::int32_t priority, std::uint32_t event, const ScreamInCarServices& services); // 0x63C320
// Allocation is observable before vehicle/door reads. Returns zero on allocation failure.
SA_CORE_API std::uint32_t CloneScreamInCar(const ScreamInCarState& state, ScreamInCarState& clone,
    const ScreamInCarServices& services); // 0x63DBB0
SA_CORE_API std::uint32_t CreateScreamInCarSubTask(ScreamInCarState& state, std::int32_t type,
    std::uint32_t ped, std::uint32_t now, const ScreamInCarServices& services); // 0x642510
SA_CORE_API std::uint32_t NextScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& services); // 0x6442D0
SA_CORE_API std::uint32_t FirstScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& services); // 0x644320
SA_CORE_API std::uint32_t ControlScreamInCarSubTask(ScreamInCarState& state, std::uint32_t ped,
    std::uint32_t now, const ScreamInCarServices& services); // 0x644360
}
