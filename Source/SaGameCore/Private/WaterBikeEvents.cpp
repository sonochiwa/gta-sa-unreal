// Adapted from Almamu/gtasa-pc-matching, src/Game/Event/Events.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "WaterBikeEvents.h"

namespace sa {

std::int32_t InWaterEventType() { return 66; } // 0x4B1390
std::int32_t InWaterEventLifeTime() { return 0; } // 0x4B13A0
std::int32_t InWaterEventPriority() { return 62; } // 0x4B13B0
bool InWaterAffectsPed(bool alive, bool player, std::int32_t activeTask) { // 0x4B13D0
    return alive && (player || activeTask != 268);
}
std::optional<InWaterEvent> CloneInWaterEvent(const InWaterEvent& e, bool allocated) { // 0x4B7810
    return allocated ? std::optional<InWaterEvent>{{{}, e.buoyancyFraction}} : std::nullopt;
}

bool InteriorUseIsValid(const InteriorUseEvent& e, bool pedPresent, bool alive) { // 0x4B1640
    return pedPresent ? alive : (e.base.valid || e.base.timeActive <= 0);
}
std::int32_t InteriorUseEventType() { return 81; } // 0x674EE0
std::int32_t InteriorUseEventLifeTime() { return 0; } // 0x674EF0
std::optional<InteriorUseEvent> CloneInteriorUseEvent(const InteriorUseEvent& e, bool allocated) { // 0x674F00
    return allocated ? std::optional<InteriorUseEvent>{{{}, e.info, e.interior, e.duration, e.instantly}} : std::nullopt;
}
bool InteriorUseAffectsPed() { return true; } // 0x674F80
std::int32_t InteriorUseEventPriority() { return 9; } // 0x674FB0

void InitializeKnockOffBikeEvent(KnockOffBikeEvent& e) { // 0x4AFC70
    e.damageIntensity = 0;
    e.damage = 0;
    e.time = 0;
    e.forcedPed = false;
    e.direction = 0;
    e.victimDriver = false;
    e.type = 0;
    e.vehicle = 0;
    e.draggingPed = 0;
    e.exitDoor = 0;
    e.timeActive = 0;
    e.persistent = false;
}

void CopyKnockOffBikeEvent(KnockOffBikeEvent& to, const KnockOffBikeEvent& from) { // 0x4AFDD0
    to.vehicle = from.vehicle;
    to.moveSpeed = from.moveSpeed;
    to.collisionImpactVelocity = from.collisionImpactVelocity;
    to.damageIntensity = from.damageIntensity;
    to.damage = from.damage;
    to.type = from.type;
    to.direction = from.direction;
    to.time = from.time;
    to.draggingPed = from.draggingPed;
    to.forcedPed = from.forcedPed;
    to.victimDriver = from.victimDriver;
    to.exitDoor = from.exitDoor;
}

void KnockOffBikeReportCrime(const KnockOffBikeEvent& e, std::int32_t draggingPedType,
                             std::int32_t victimPedType, const Vector3& victimPosition,
                             std::uint32_t victim, WantedState& wanted, const WantedWorld& world) { // 0x4B4E80
    // The base event's IsCriminalEvent is always true (0x4B06F0).
    if (victimPedType == 6 && e.draggingPed && (draggingPedType == 0 || draggingPedType == 1)) {
        const float position[]{victimPosition.x, victimPosition.y, victimPosition.z};
        WantedRegisterCrime(wanted, world, 5, position, victim, false);
    }
}

LeaderEnteredCarEvent MakeLeaderEnteredCarEvent(std::uint32_t vehicle) { // 0x48E1C0 -> 0x156DC10
    LeaderEnteredCarEvent e;
    e.vehicle = vehicle;
    return e;
}

}
