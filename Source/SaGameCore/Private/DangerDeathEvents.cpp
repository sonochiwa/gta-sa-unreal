#include "DangerDeathEvents.h"
#include "PedPhysicsInternal.h"
#include <bit>
#include <new>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp, Events.h (GPL-3.0); verified against 1.0 US.
CreatePartnerTaskEvent::CreatePartnerTaskEvent(DangerEventReferences& references, std::int32_t type,
    std::uint32_t partner, std::uint8_t isLeader, float meetDistance)
    :references_(references),type_(type),partner_(partner),isLeader_(isLeader),meetDistance_(meetDistance) { // 0x5F6190
    if (partner_) { references_.Register(partner_); }
}
CreatePartnerTaskEvent::~CreatePartnerTaskEvent() { // 0x5F6200
    if (partner_) { references_.CleanUp(partner_); }
}
std::unique_ptr<CreatePartnerTaskEvent> CreatePartnerTaskEvent::Clone(const Allocator& allocate) const { // 0x5F6280
    if (allocate) { return allocate(references_,type_,partner_,isLeader_,meetDistance_); }
    return std::unique_ptr<CreatePartnerTaskEvent>(new (std::nothrow) CreatePartnerTaskEvent(references_,type_,partner_,isLeader_,meetDistance_));
}
std::int32_t CreatePartnerTaskEvent::GetEventType() const { return 70; } // 0x5F6260
std::int32_t CreatePartnerTaskEvent::GetLifeTime() const { return 0; } // 0x5F6270
std::int32_t CreatePartnerTaskEvent::GetEventPriority() const { return 6; } // 0x5F6410
bool CreatePartnerTaskEvent::AffectsPed() const { return true; } // 0x5F62F0
DangerEvent::DangerEvent(DangerEventReferences& references, std::uint32_t entity, float radius)
    :references_(references),entity_(entity),radius_(radius) { // 0x4B2600
    if (entity_) { references_.Register(entity_); }
}
DangerEvent::~DangerEvent() { // 0x4B26A0
    if (entity_) { references_.CleanUp(entity_); }
}
std::uint32_t DangerEvent::GetSourceEntity(const DangerEntityView& entity) const { // 0x4B2700
    if (!entity_) { return 0; }
    if ((entity.type&7)==2 && entity.driver) { return entity.driver; }
    return entity_;
}
namespace {
bool WithinDangerRadius(const Vector3& a, const Vector3& b, float radius) {
    using pedphys::Round24; // existing PC=24 helper preserves the x87 exponent range
    const double dx=Round24(static_cast<double>(a.x)-b.x);
    const double dy=Round24(static_cast<double>(a.y)-b.y);
    const double distance=Round24(Round24(dx*dx)+Round24(dy*dy));
    const double radiusSquared=Round24(static_cast<double>(radius)*radius);
    return !(distance>radiusSquared); // equality and unordered comparisons pass
}
}
bool DangerEvent::AffectsPed(const DangerEntityView& entity, const Vector3& position,
    std::uint32_t ownVehicle, bool alive) const { // 0x4B5470
    return entity_ && entity_!=ownVehicle && WithinDangerRadius(position,entity.position,radius_) && alive;
}
bool DangerEvent::AffectsPedGroup(const DangerEntityView& entity, const std::optional<Vector3>& leaderPosition) const { // 0x4B54E0
    const auto source=GetSourceEntity(entity);
    const auto sourceType=source==entity_ ? entity.type : entity.driverType;
    return source && (sourceType&7)==3 && leaderPosition && WithinDangerRadius(*leaderPosition,entity.position,radius_);
}
DeathEventRecord MakeDeathEvent(std::uint8_t drowned, std::uint32_t currentTime) { // 0x4ADDF0
    DeathEventRecord event;event.drowned=drowned;event.timeOfDeath=std::bit_cast<std::int32_t>(currentTime);return event;
}
std::int32_t DeathEventType() { return 10; } // 0x4ADE20
std::int32_t DeathEventLifeTime() { return 0; } // 0x4ADE30
std::int32_t DeathEventPriority() { return 73; } // 0x4ADE40
bool DeathEventAffectsPed() { return true; } // 0x4ADE80
std::optional<DeathEventRecord> CloneDeathEvent(const DeathEventRecord& source, bool allocationSucceeded) { // 0x4B6E30
    if (!allocationSucceeded) { return std::nullopt; }
    DeathEventRecord clone;clone.drowned=source.drowned;clone.timeOfDeath=source.timeOfDeath;return clone;
}
}
