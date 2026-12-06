#pragma once
#include "SaCoreExport.h"
#include "PedAvoidOtherPed.h"
#include <cstdint>
#include <functional>

namespace sa {
struct StealCarTaskState {
    std::uint32_t parent{}, child{}, vehicle{}, originalDriver{};
    TaskTimer timer;
    bool timerStopped{};
};
struct StealCarPed {
    std::int32_t type{};
    std::uint32_t vehicle{};
    bool inVehicle{}, usesCollision{true}, wantedByPolice{};
};
struct StealCarVehicle {
    std::uint32_t driver{};
    bool madDriver{};
    std::uint8_t mission{}, cruiseSpeed{};
};
enum class StealCarReference { Vehicle, OriginalDriver };
struct StealCarTaskServices {
    // Stable live views; metadata reads are observational. Zero handles mean absent.
    std::function<StealCarPed&(std::uint32_t)> ped;
    std::function<StealCarVehicle&(std::uint32_t)> vehicle;
    std::function<std::uint32_t()> now;
    std::function<void(std::uint32_t, std::uint32_t, StealCarReference)> registerReference, cleanReference;
    std::function<void(std::uint32_t)> deleteChild;
    std::function<std::int32_t(std::uint32_t)> childType;
    std::function<bool(std::uint32_t, std::uint32_t, std::int32_t, std::uint32_t)> abortChild;
    std::function<std::uint32_t(std::int32_t)> allocate; // type 702 allocates a parent; zero is failure
    // 701 EnterCarAsDriver defaults; 827 SetPedAsAutoDriver; 202 Pause(0);
    // 726 CarDriveMissionFleeScene(vehicle, target=null, mission=1, style=2, speed=40).
    std::function<void(std::uint32_t, std::int32_t, std::uint32_t)> constructChild;
    // Say(context, delay=0, volume=1, override=false, force=false, frontend=false).
    std::function<void(std::uint32_t, std::int32_t)> say;
};
SA_CORE_API void InitialiseStealCarTask(StealCarTaskState& state, std::uint32_t self,
    std::uint32_t vehicle, const StealCarTaskServices& services); // 0x63B7D0
SA_CORE_API std::int32_t StealCarTaskType(); // 0x63B840
SA_CORE_API void DestroyStealCarTask(StealCarTaskState& state, std::uint32_t self,
    const StealCarTaskServices& services); // 0x63B850
SA_CORE_API std::uint32_t CloneStealCarTask(const StealCarTaskState& state, StealCarTaskState& clone,
    const StealCarTaskServices& services); // 0x63D980
SA_CORE_API std::uint32_t CreateStealCarSubTask(StealCarTaskState& state, std::uint32_t self,
    std::int32_t type, std::uint32_t ped, const StealCarTaskServices& services); // 0x640F30
SA_CORE_API std::uint32_t NextStealCarSubTask(StealCarTaskState& state, std::uint32_t self,
    std::uint32_t ped, const StealCarTaskServices& services); // 0x6440B0
SA_CORE_API std::uint32_t FirstStealCarSubTask(StealCarTaskState& state, std::uint32_t self,
    const StealCarTaskServices& services); // 0x644210
SA_CORE_API std::uint32_t ControlStealCarSubTask(StealCarTaskState& state, std::uint32_t self,
    std::uint32_t ped, const StealCarTaskServices& services); // 0x644250
}
