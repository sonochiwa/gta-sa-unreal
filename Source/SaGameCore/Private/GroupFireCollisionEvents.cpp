// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Event/Events.{cpp,h}.
// Addresses, revision and proof: docs/notes/group_fire_collision_events.ru.md.
#include "GroupFireCollisionEvents.h"
#include <bit>

namespace sa {
namespace {
bool HasReference(GroupFireEventKind kind) {
    return kind==GroupFireEventKind::AreaCodes || kind==GroupFireEventKind::LeaderEntryExit ||
           kind==GroupFireEventKind::LeanOnVehicle || kind==GroupFireEventKind::NewGangMember ||
           kind==GroupFireEventKind::ObjectCollision;
}
}
void InitializeGroupFireEvent(GroupFireEventState& event, GroupFireEventKind kind, const GroupFireEventPayload& payload,
                              const GroupFireEventServices& services) { // 0x43E1C0, 0x4B8300, 0x63A110, 0x65DAF0, 0x608F70, 0x4ACCF0
    event=GroupFireEventState{};
    event.kind=kind==GroupFireEventKind::LeaderEntryExit ? GroupFireEventKind::AreaCodes : kind;
    event.payload=payload;
    // Both collision shorts are copied as words; move state is signed on later reads.
    event.payload.moveState=std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(payload.moveState));
    if (HasReference(kind) && event.payload.source) { services.registerReference(event.payload.source); }
    event.kind=kind;
}
void DestroyGroupFireEvent(GroupFireEventState& event, const GroupFireEventServices& services) { // 0x4B2210, 0x65DC10, 0x609080, 0x4ACDD0
    if (event.kind==GroupFireEventKind::LeaderEntryExit) { event.kind=GroupFireEventKind::AreaCodes; }
    if (HasReference(event.kind) && event.payload.source) { services.cleanReference(event.payload.source); }
}
GroupFireEventState* CloneLowAngerEvent(const GroupFireEventServices& services) { // 0x5FF610
    auto* copy=services.allocateLowAnger();
    if (copy) { InitializeGroupFireEvent(*copy,GroupFireEventKind::LowAnger,{},services); }
    return copy;
}
std::int32_t LowAngerEventType() { return 50; } // 0x5FF5F0
std::int32_t LowAngerEventLifeTime() { return 0; } // 0x5FF600
std::int32_t LowAngerEventPriority() { return 33; } // 0x5FF910
bool LowAngerEventAffectsPed(std::uint32_t ped, const GroupFireEventServices& services) { return services.isAlive(ped); } // 0x4B0EA0
bool LeaderExitedCarAffectsGroup(const GroupExitQuery& group, const GroupFireEventServices& services) { // 0x4B0F80
    for (const auto& follower : group.followers) {
        if (!follower.ped) { continue; }
        if (follower.vehicle && follower.inVehicle && follower.vehicle==group.leaderVehicle) { return true; }
        if (services.findTask(follower.ped,0x2BC)) { return true; }
        if (services.findTask(follower.ped,0x2CE)) { return true; }
    }
    return false;
}
bool LeaderQuitEnteringCarAffectsGroup(std::optional<std::int32_t> type) { // 0x4B1010
    return type && *type==54;
}
bool LeanOnVehicleEventIsValid(const GroupFireEventState& event, std::uint32_t ped, const GroupFireEventServices& services) { // 0x4B16C0
    if (ped) { return services.isAlive(ped); }
    return event.persistent || event.accumulatedTime<=0;
}
bool OnFireEventAffectsPed(std::uint32_t ped, bool fire, bool immune, const GroupFireEventServices& services) { // 0x4B1050
    if (!fire || immune) { return false; }
    const auto active=services.activeTaskType(ped);
    if (active && *active==250) { return false; }
    const auto secondary=services.secondaryPartialAnimTaskType(ped);
    if (secondary && *secondary==255) { return false; }
    return services.isAlive(ped);
}
} // namespace sa
