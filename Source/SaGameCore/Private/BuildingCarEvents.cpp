// Adapted from Almamu/gtasa-pc-matching, src/Game/Event/Events.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "BuildingCarEvents.h"

#include <bit>
#include <cmath>

namespace sa {
namespace {
// 0x59C910 / 0x4AD0C8: flatten before normalising. As in CarHitsPed's
// normalisation pattern, with the original unordered branch retained.
Vector3 FlatNormal(const Vector3& source) {
    Vector3 n{source.x, source.y, 0.0f};
    const float squared = (n.x*n.x + n.y*n.y) + n.z*n.z;
    if (squared <= 0.0f) n.x = 1.0f;
    else {
        const float inverse = 1.0f/std::sqrt(squared);
        n = {inverse*n.x, inverse*n.y, inverse*n.z};
    }
    return n;
}
// The inlined dot order in both building queries: y+z, then x.
float Dot(const Vector3& a, const Vector3& b) { return (a.y*b.y + a.z*b.z) + a.x*b.x; }
}

BuildingContactEvent MakeBuildingContactEvent(std::uint16_t piece, float impulse, std::uint32_t building,
                                             const Vector3& normal, const Vector3& position,
                                             std::int32_t move) { // 0x4ACF00
    return {{}, piece, std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(move)), impulse, building, normal, position};
}

bool BuildingContactAffectsPed(const BuildingContactEvent& e, const BuildingContactQuery& q) { // 0x4AD070
    if (q.player || !q.alive || e.moveState == 1) return false;
    if (e.normal.z > 0.707f && !q.temporaryBuilding) return false;
    if (q.attached) return false;
    const float dot = Dot(q.forward, FlatNormal(e.normal));
    if (dot > -0.422f) return false;
    if ((q.currentEventType == 6 || q.currentEventType == 60) && q.currentBuilding == e.building && dot > -0.5f)
        return false;
    return !q.climbTask && q.currentEventType != 31;
}

bool BuildingContactIsHeadOn(const BuildingContactEvent& e, const Vector3& forward) { // 0x4AD1E0
    return -Dot(forward, FlatNormal(e.normal)) > 0.866f;
}

bool TreatBuildingAsObject(bool temporary, const Vector3& boxMin, const Vector3& boxMax) { // 0x4B3120
    if (temporary) return true;
    const float dx = std::abs(boxMax.x-boxMin.x), dy = std::abs(boxMax.y-boxMin.y);
    const float dz = boxMax.z-boxMin.z;
    return (dz < 2.0f && (dx < 6.0f || dy < 6.0f)) || (dx < 6.0f && dy < 6.0f);
}

CarUpsideDownEvent MakeCarUpsideDownEvent(std::uint32_t vehicle) { return {{}, vehicle}; } // 0x4B1CC0
bool CarUpsideDownAffectsPed(const CarUpsideDownQuery& q) { // 0x4B1DB0
    if (q.player || !q.getOut || !q.inVehicle) return false;
    if (q.createdBy == 2 && (!q.currentVehicle || q.vehicleBaseType == 5)) return false;
    if (q.vehicleBaseType == 9 || q.vehicleBaseType == 2) return false;
    return q.alive;
}

ChatPartnerEvent MakeChatPartnerEvent(bool leader, std::uint32_t other) { return {{}, leader, other}; } // 0x4AECD0
std::int32_t ChatPartnerEventType() { return 19; } // 0x4AED30
std::int32_t ChatPartnerEventLifeTime() { return 0; } // 0x4AED40
std::int32_t ChatPartnerEventPriority() { return 5; } // 0x4AED50
bool ChatPartnerAffectsPed(const ChatPartnerEvent& e, bool alive) { return alive && e.other; } // 0x4AEDC0
std::optional<ChatPartnerEvent> CloneChatPartnerEvent(const ChatPartnerEvent& e, bool allocated) { // 0x4B7210
    return allocated ? std::optional<ChatPartnerEvent>{MakeChatPartnerEvent(e.leader, e.other)} : std::nullopt;
}

CopCarStolenEvent MakeCopCarStolenEvent(std::uint32_t criminal, std::uint32_t vehicle) { // 0x4B1740
    return {{}, criminal, vehicle};
}
bool CopCarStolenAffectsPed(const CopCarStolenEvent& e, bool criminalAlive, bool alive, std::int32_t pedType,
                           bool inVehicle, std::uint32_t currentVehicle) { // 0x4B1860
    return e.criminal && e.vehicle && criminalAlive && alive && pedType == 6 && e.vehicle == currentVehicle && inVehicle;
}

}
