#pragma once

#include "PedEventHistory.h"
#include "PedWalkRoundObject.h"
#include "Wanted.h"

namespace sa {

// Value-owned event summaries, as in PedEventHistory. Handles use zero for null.
// The caller resolves live entities for each query; these values own no CEntity reference.
struct SpecialEvent {
    PedBasicEvent base;
    bool witnessedFirstHand{true};
    std::int16_t task{200}, facialTask{-1};
};
SA_CORE_API std::int32_t SpecialEventType(); // 0x4B1B10
SA_CORE_API std::int32_t SpecialEventLifeTime(); // 0x4B1B20
SA_CORE_API bool SpecialAffectsPed(); // 0x4B1B30
SA_CORE_API std::int32_t SpecialEventPriority(); // 0x4B1B40
SA_CORE_API std::optional<SpecialEvent> CloneSpecialEvent(const SpecialEvent&, bool allocated); // 0x4B7920

struct StuckInAirEvent {
    PedBasicEvent base;
    std::uint32_t ped{};
};
struct StuckInAirQuery {
    bool standing{};
    std::uint16_t stuckState{};
    std::int32_t currentEventType{-1}, queuedEvents{};
};
SA_CORE_API StuckInAirEvent MakeStuckInAirEvent(std::uint32_t ped); // 0x4B1490
SA_CORE_API bool StuckInAirAffectsPed(const StuckInAirQuery&); // 0x4B1580
SA_CORE_API std::int32_t StuckInAirPriority(const StuckInAirEvent&, const StuckInAirQuery&); // 0x4B1600
SA_CORE_API bool StuckInAirTakesPriority(const StuckInAirEvent&, const StuckInAirQuery&,
                                       std::int32_t otherType, std::int32_t otherPriority); // 0x4B15B0

SA_CORE_API std::optional<VehicleCollisionEvent> CloneVehicleCollisionEvent(
    const VehicleCollisionEvent&, bool allocated); // 0x4B6BC0

struct VehicleDamageEvent {
    std::uint32_t vehicle{}, inflictor{};
};
struct VehicleDamagePed {
    bool alive{true}, inVehicle{}, passenger{};
    std::uint32_t vehicle{}, driver{};
};
// Resolved view of the event's inflictor, not of its GetSourceEntity result.
struct VehicleDamageInflictor {
    std::uint8_t entityType{}; // native entity type: 2 vehicle, 3 ped
    std::int32_t pedType{};
    std::uint32_t driver{};
    Vector3 position{};
};
SA_CORE_API bool VehicleDamageAffectsPed(const VehicleDamageEvent&, const VehicleDamagePed&); // 0x4B1A00
SA_CORE_API std::uint32_t VehicleDamageSource(const VehicleDamageEvent&, const VehicleDamageInflictor&); // 0x4B1A70
SA_CORE_API bool VehicleDamageIsCriminal(const VehicleDamageEvent&, const VehicleDamageInflictor&,
                                       std::uint32_t player); // 0x4B1A90
SA_CORE_API void VehicleDamageReportCrime(const VehicleDamageEvent&, const VehicleDamageInflictor&,
                                         std::uint32_t player, std::int32_t victimPedType,
                                         std::uint32_t victim, WantedState&, const WantedWorld&); // 0x4B50B0

}
