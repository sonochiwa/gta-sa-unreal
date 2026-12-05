// Adapted from Almamu/gtasa-pc-matching, src/Game/Event/Events.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "PedVehicleEvents.h"

#include <bit>

namespace sa {

std::int32_t SpecialEventType() { return 42; } // 0x4B1B10
std::int32_t SpecialEventLifeTime() { return 0; } // 0x4B1B20
bool SpecialAffectsPed() { return true; } // 0x4B1B30
std::int32_t SpecialEventPriority() { return 52; } // 0x4B1B40

// 0x4B7920: CloneEditable constructs a fresh editable response.
std::optional<SpecialEvent> CloneSpecialEvent(const SpecialEvent&, bool allocated) {
    return allocated ? std::optional<SpecialEvent>{SpecialEvent{}} : std::nullopt;
}

// 0x4B1490: the existing value-owned event projection, not intrusive references.
StuckInAirEvent MakeStuckInAirEvent(std::uint32_t ped) { return {{}, ped}; }

bool StuckInAirAffectsPed(const StuckInAirQuery& q) { // 0x4B1580
    return !q.standing && q.stuckState != 0;
}

std::int32_t StuckInAirPriority(const StuckInAirEvent& e, const StuckInAirQuery& q) { // 0x4B1600
    return e.ped && q.currentEventType != 93 && q.queuedEvents > 1 ? 75 : 63;
}

bool StuckInAirTakesPriority(const StuckInAirEvent& e, const StuckInAirQuery& q,
                            std::int32_t otherType, std::int32_t otherPriority) { // 0x4B15B0
    if (otherPriority < 74 && otherType != 93) return true;
    return StuckInAirPriority(e, q) >= otherPriority;
}

// 0x4B6BC0: copy the constructor inputs, not the active event's transient state.
std::optional<VehicleCollisionEvent> CloneVehicleCollisionEvent(const VehicleCollisionEvent& source, bool allocated) {
    if (!allocated) return std::nullopt;
    VehicleCollisionEvent result = source;
    result.moveState = std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(source.moveState));
    result.evadeType = 0;
    result.walkRoundDirection = 0;
    result.timeActive = 0;
    result.valid = false;
    return result;
}

bool VehicleDamageAffectsPed(const VehicleDamageEvent& e, const VehicleDamagePed& p) { // 0x4B1A00
    if (!p.alive || !e.inflictor) return false;
    if (p.inVehicle && p.vehicle && p.passenger && p.driver) return false;
    return e.vehicle && p.vehicle == e.vehicle;
}

std::uint32_t VehicleDamageSource(const VehicleDamageEvent& e, const VehicleDamageInflictor& s) { // 0x4B1A70
    return e.inflictor && s.entityType == 2 && s.driver ? s.driver : e.inflictor;
}

bool VehicleDamageIsCriminal(const VehicleDamageEvent& e, const VehicleDamageInflictor& s,
                            std::uint32_t player) { // 0x4B1A90
    if (!e.inflictor) return false;
    if (s.entityType == 3 && (s.pedType == 0 || s.pedType == 1)) return true;
    return s.entityType == 2 && s.driver == player;
}

void VehicleDamageReportCrime(const VehicleDamageEvent& e, const VehicleDamageInflictor& s,
                              std::uint32_t player, std::int32_t victimPedType, std::uint32_t victim,
                              WantedState& wanted, const WantedWorld& world) { // 0x4B50B0
    if (VehicleDamageIsCriminal(e, s, player) && e.inflictor && victimPedType == 6) {
        const float position[]{s.position.x, s.position.y, s.position.z};
        WantedRegisterCrime(wanted, world, 8, position, victim,
                            PoliceDontCareAboutCrimesAgainstPedType(victimPedType));
    }
}

}
