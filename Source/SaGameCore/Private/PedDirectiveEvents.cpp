#include "PedDirectiveEvents.h"
#include <bit>
#include <new>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp, Events.h (GPL-3.0); verified against 1.0 US.
PedDirectiveEvent::PedDirectiveEvent(PedDirectiveReferences& references, PedDirectiveKind kind, std::uint32_t ped)
    :references_(references),kind_(kind),ped_(ped) { // 0x4AF130 / 0x4AF240
    if (ped_) { references_.Register(ped_); }
}
PedDirectiveEvent::~PedDirectiveEvent() { // 0x4AF1C0 / 0x4AF2D0
    if (ped_) { references_.CleanUp(ped_); }
}
std::unique_ptr<PedDirectiveEvent> PedDirectiveEvent::Clone(const Allocator& allocate) const { // 0x4B7360 / 0x4B73D0
    if (allocate) { return allocate(references_,kind_,ped_); }
    return std::unique_ptr<PedDirectiveEvent>(new (std::nothrow) PedDirectiveEvent(references_,kind_,ped_));
}
std::int32_t PedDirectiveEvent::GetEventType() const { return kind_==PedDirectiveKind::Chase ? 25 : 26; } // 0x4AF190 / 0x4AF2A0
std::int32_t PedDirectiveEvent::GetLifeTime() const { return 0; } // 0x4AF1A0 / 0x4AF2B0
std::int32_t PedDirectiveEvent::GetEventPriority() const { return kind_==PedDirectiveKind::Chase ? 1 : 2; } // 0x4AF1B0 / 0x4AF2C0
bool PedDirectiveEvent::AffectsPed(bool alive) const { return alive; } // 0x4AF220 / 0x4AF330
PlayerGroupCommandEvent::PlayerGroupCommandEvent(PedDirectiveReferences& references, std::int32_t command, std::uint32_t ped)
    :references_(references),command_(command),ped_(ped) { // 0x4B23D0
    if (ped_) { references_.Register(ped_); }
}
PlayerGroupCommandEvent::~PlayerGroupCommandEvent() { // 0x4B2470
    if (ped_) { references_.CleanUp(ped_); }
}
bool PlayerGroupCommandEvent::AffectsPedGroup(const PlayerCommandGroupAreas& group) const { // 0x4B24D0
    if (!group.leaderPresent || !group.leaderIsPlayer) { return false; }
    for (const auto& area : group.followerAreas) {
        if (area && *area!=group.leaderArea) { return false; }
    }
    return true;
}
PlayerPedCollisionEvent::PlayerPedCollisionEvent(PedDirectiveReferences& references, std::uint16_t piece, float impulse,
    std::uint32_t otherPed, const Vector3& normal, const Vector3& position, std::int32_t moveState, std::int32_t otherMoveState)
    :references_(references),otherPed_(otherPed),data_{piece,impulse,normal,position,
        std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(moveState)),
        std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(otherMoveState))} { // 0x5FEE40, base 0x4AC990
    if (otherPed_) { references_.Register(otherPed_); }
}
PlayerPedCollisionEvent::~PlayerPedCollisionEvent() { // base 0x4ACA70
    if (otherPed_) { references_.CleanUp(otherPed_); }
}
}
