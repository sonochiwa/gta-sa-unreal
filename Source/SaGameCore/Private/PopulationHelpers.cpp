#include "PopulationHelpers.h"
#include <bit>

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Peds/Population.cpp. The player's 1.0 US executable is the behavioral reference.
namespace sa {
// CPopulation::UpdatePedCount (0x611570, patched load at 0x407005).
void UpdatePopulationPedCount(PopulationPedCounters& counters, std::int32_t pedType,
                              bool& counted, std::uint8_t addOrSubtract) {
    const bool adding = addOrSubtract == 0;
    if (counted == adding) return;
    counted = adding; // Even uncounted ped types change the flag.
    std::uint32_t* counter = nullptr;
    switch (pedType) {
    case 4: case 20: counter = &counters.male; break;
    case 5: case 22: counter = &counters.female; break;
    case 6: counter = &counters.cops; break;
    case 18: case 19: counter = &counters.emergency; break;
    case 17: counter = &counters.dealers; break;
    default:
        if (pedType >= 7 && pedType <= 16) counter = &counters.gangs[pedType - 7];
        break;
    }
    if (counter) *counter += adding ? 1u : 0xFFFFFFFFu;
}

// CPopulation::ChooseGangOccupation (0x611550): tail call to CGangs (0x5DE5A0).
std::int32_t ChoosePopulationGangOccupation(std::int32_t gang, unsigned worldZone,
    bool pedOverride, const PopulationGroups& groups, CrtRandom& random) {
    const auto index = std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(gang));
    return groups.ChooseGangOccupation(static_cast<unsigned>(index), worldZone, pedOverride, random);
}
// CPopulation::AddExistingPedInCar (0x611560).
std::uint32_t AddExistingPopulationPedInCar(std::uint32_t ped, std::uint32_t vehicle) {
    static_cast<void>(vehicle);
    return ped;
}
// CPopulation::MoveCarsAndPedsOutOfAbandonedZones (0x6116A0).
void MovePopulationOutOfAbandonedZones() {}
// CPopulation::DealWithZoneChange (0x6116B0).
void DealWithPopulationZoneChange(std::int32_t, std::int32_t, bool) {}
// CPopulation::CanSolicitPlayerOnFoot (0x611780): no model lookup.
bool CanPopulationSolicitPlayerOnFoot(std::int32_t model) {
    static_cast<void>(model);
    return false;
}
// CPopulation::CanSolicitPlayerInCar (0x611790), resolved model supplied by the host.
bool CanPopulationSolicitPlayerInCar(const PopulationModel& model) { return model.pedType == 22; }
// CPopulation::CanJeerAtStripper (0x6117B0).
bool CanPopulationJeerAtStripper(const PopulationModel& model) { return model.pedType == 4; }
// CPopulation::IsCorrectTimeOfDayForEffect (0x611B20).
bool IsPopulationEffectTimeCorrect(std::uint8_t attractorType, std::uint8_t hour) {
    if (attractorType == 0 || attractorType == 1 || attractorType == 2 || attractorType == 8)
        return hour > 8 && hour < 20;
    return true;
}
namespace {
std::int32_t FixedDriver(std::int32_t car) {
    switch (car) {
    case 409: return 255;
    case 423: return 264;
    case 428: return 71;
    case 448: return 155;
    case 481: return 23;
    default: return -1;
    }
}
// Both streaming paths visit the same models; the Freeway does not consume random numbers.
template <typename Visit>
void VisitDrivers(std::int32_t car, const PopulationDriverServices& services, Visit visit) {
    if (car == 463) {
        visit(247);
        visit(248);
    } else if (car == 420 || car == 438) {
        const auto cab = services.defaultCabDriver();
        visit(cab);
    } else {
        const auto fixed = FixedDriver(car);
        if (fixed >= 0) visit(fixed);
    }
}
}
// CPopulation::FindSpecificDriverModelForCar_ToUse (0x611900).
std::int32_t FindPopulationDriverModel(std::int32_t car,
    const std::function<std::int32_t()>& defaultCabDriver, CrtRandom& random) {
    if (car == 420 || car == 438) return defaultCabDriver();
    if (car == 463) {
        const auto choice = static_cast<std::int32_t>((float(random.Next()) * (1.f / 32768.f)) * 3.f);
        return choice == 0 ? 247 : choice == 1 ? 248 : -1;
    }
    return FixedDriver(car);
}
// CPopulation::LoadSpecificDriverModelsForCar (0x6117F0).
void LoadPopulationDriverModels(std::int32_t car, const PopulationDriverServices& services) {
    VisitDrivers(car, services, [&](std::int32_t model) { services.requestModel(model, 10u); });
}
// CPopulation::RemoveSpecificDriverModelsForCar (0x6119D0).
void RemovePopulationDriverModels(std::int32_t car, const PopulationDriverServices& services) {
    VisitDrivers(car, services, [&](std::int32_t model) {
        services.setModelDeletable(model);
        services.setTxdDeletable(model);
    });
}
}
