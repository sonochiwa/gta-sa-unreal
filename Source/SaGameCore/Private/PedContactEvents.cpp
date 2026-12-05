// Adapted from Almamu/gtasa-pc-matching, src/Game/Event/Events.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "PedContactEvents.h"

#include <bit>

namespace sa {

PassObjectEvent MakePassObjectEvent(std::uint32_t ped, std::uint8_t isPasser) { // 0x65DC70
    return {{}, ped, isPasser};
}

bool PassObjectIsValid(const PassObjectEvent& e, bool pedPresent, bool alive) { // 0x4B1700
    return pedPresent ? alive : (e.base.valid || e.base.timeActive <= 0);
}

PedContactEvent MakePedContactEvent(std::uint16_t piece, float impulse, std::uint32_t other,
                                   const Vector3& normal, const Vector3& position,
                                   std::int32_t move, std::int32_t otherMove, bool withPlayer) { // 0x4AC990 / 0x5FED40
    return {{}, piece, impulse, other, normal, position,
            std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(move)),
            std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(otherMove)), withPlayer};
}

bool PedContactTakesPriority(std::int32_t otherType, std::int32_t otherPriority) { // 0x4ACAD0
    return IsTemporaryPedEvent(otherType) || 60 >= otherPriority;
}

bool PedContactAffectsPed(const PedContactEvent& e, const PedContactQuery& q) { // 0x4ACB10
    if (!q.alive || q.attached || !e.otherPed || q.inVehicle || q.otherInVehicle) return false;
    if (q.otherStaticCounter > 30 || q.threatened) return false;
    if (e.moveState < 4 && !q.otherGroupLeader) return false;
    // 0x40FDB0: the x87 dot product adds z+y, then x (PC=24).
    const float dot = (e.normal.z * q.forward.z + e.normal.y * q.forward.y) + e.normal.x * q.forward.x;
    if (dot > -0.5f) return false; // unordered passes, as TEST AH,0x41 in the exe.
    const std::int32_t partner = q.deal ? 1202 : q.greet ? 1203 : -1;
    const std::int32_t otherPartner = q.otherDeal ? 1202 : q.otherGreet ? 1203 : -1;
    if (partner != -1 && partner == otherPartner) return false;
    if (q.activeTaskType == 917 && q.avoidTarget == e.otherPed) return false;
    if (q.killTask && q.killTarget == e.otherPed && q.fightControl) return false;
    return true;
}

std::int32_t EnteredVehicleEventType() { return 17; } // 0x4AEB40
std::int32_t EnteredVehicleEventLifeTime() { return 0; } // 0x4AEB50
std::uint32_t EnteredVehicleSource(const EnteredVehicleEvent& e) { return e.entrant; } // 0x4AEB60
float EnteredVehicleSoundLevel() { return 60.0f; } // 0x4AEB70

bool EnteredVehicleAffectsPed(const EnteredVehicleEvent& e, bool alive, bool inVehicle,
                             std::uint32_t currentVehicle) { // 0x4AEC00
    return alive && currentVehicle && inVehicle && currentVehicle == e.vehicle && e.entrant;
}

std::optional<EnteredVehicleEvent> CloneEnteredVehicleEvent(const EnteredVehicleEvent& e, bool allocated) { // 0x4B7170
    if (!allocated) return std::nullopt;
    EnteredVehicleEvent clone;
    clone.entrant = e.entrant;
    clone.vehicle = e.vehicle;
    clone.door = e.door;
    return clone;
}

}
