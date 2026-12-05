#pragma once

#include "SaCoreExport.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace sa {
struct AutoPilot;
struct CarAIState;
class CrtRandom;
class PathFind;
struct VehiclePhysicsState;

struct SA_CORE_API StayInSamePlaceTask {
    explicit StayInSamePlaceTask(bool enabled); // 0x62F590
    std::int32_t Type() const; // 0x62F5B0
    bool MakeAbortable() const; // 0x62F5C0
    bool Process(bool& stayInSamePlace) const; // 0x62F5E0
    std::unique_ptr<StayInSamePlaceTask> Clone() const; // 0x635BD0
    std::optional<std::uint32_t> parentTask;
    bool enabled;
};

struct AutoDriverTask {
    std::optional<std::uint32_t> parentTask, vehicle;
};
// Stable state and explicit handles follow WaitPedOutCarServices. The caller owns
// allocations; reference resolution clears vehicle when its entity disappears.
struct AutoDriverServices {
    std::function<void(AutoDriverTask&)> registerReference, unregisterReference;
    std::function<AutoDriverTask*()> allocate;
};
SA_CORE_API void InitializeAutoDriver(AutoDriverTask&, std::optional<std::uint32_t> vehicle,
    const AutoDriverServices&); // 0x648F40
SA_CORE_API void DestroyAutoDriver(AutoDriverTask&, const AutoDriverServices&); // 0x648FC0
SA_CORE_API AutoDriverTask* CloneAutoDriver(const AutoDriverTask&, const AutoDriverServices&); // 0x64A2F0
SA_CORE_API std::int32_t AutoDriverTaskType(); // 0x648FA0
SA_CORE_API bool AutoDriverAbortable(); // 0x648FB0
// 0x649020: requires the task's live target. The original does not test null here.
// The paths/car snapshot describe that target; physics and pilot are its state.
SA_CORE_API bool ProcessAutoDriver(const PathFind&, const CarAIState&, AutoPilot&,
    VehiclePhysicsState&, CrtRandom&);
}
