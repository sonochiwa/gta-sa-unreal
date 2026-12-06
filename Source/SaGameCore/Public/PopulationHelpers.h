#pragma once

#include "PopulationGroups.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {
// Separate from the host's recomputed PopCycle counts: these are native uint32 counters.
struct PopulationPedCounters {
    std::uint32_t dealers{};
    std::array<std::uint32_t, 10> gangs{};
    std::uint32_t emergency{}, cops{}, female{}, male{};
};
SA_CORE_API void UpdatePopulationPedCount(PopulationPedCounters& counters, std::int32_t pedType,
                                         bool& counted, std::uint8_t addOrSubtract);
SA_CORE_API std::int32_t ChoosePopulationGangOccupation(std::int32_t gang, unsigned worldZone,
    bool pedOverride, const PopulationGroups& groups, CrtRandom& random);
// Identity/no-op entry points in 1.0 US. Arguments are explicit host handles, zero is null.
SA_CORE_API std::uint32_t AddExistingPopulationPedInCar(std::uint32_t ped, std::uint32_t vehicle);
SA_CORE_API void MovePopulationOutOfAbandonedZones();
SA_CORE_API void DealWithPopulationZoneChange(std::int32_t oldLevel, std::int32_t newLevel, bool atStart);
SA_CORE_API bool CanPopulationSolicitPlayerOnFoot(std::int32_t model);
SA_CORE_API bool CanPopulationSolicitPlayerInCar(const PopulationModel& model);
SA_CORE_API bool CanPopulationJeerAtStripper(const PopulationModel& model);
SA_CORE_API bool IsPopulationEffectTimeCorrect(std::uint8_t attractorType, std::uint8_t hour);

// Streaming residency/requests belong to the host. A cab provider may consume random numbers
// and change its cached driver; the removal path must retain its result across both callbacks.
struct PopulationDriverServices {
    std::function<std::int32_t()> defaultCabDriver;
    std::function<void(std::int32_t, std::uint32_t)> requestModel;
    std::function<void(std::int32_t)> setModelDeletable;
    std::function<void(std::int32_t)> setTxdDeletable;
};
SA_CORE_API std::int32_t FindPopulationDriverModel(std::int32_t car,
    const std::function<std::int32_t()>& defaultCabDriver, CrtRandom& random);
SA_CORE_API void LoadPopulationDriverModels(std::int32_t car, const PopulationDriverServices& services);
SA_CORE_API void RemovePopulationDriverModels(std::int32_t car, const PopulationDriverServices& services);
}
