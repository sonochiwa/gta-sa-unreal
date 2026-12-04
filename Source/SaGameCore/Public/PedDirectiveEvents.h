#pragma once
#include "Weather.h"
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace sa {
// Opaque handles, zero is null. Stable reference fields, registry and entities
// outlive registrations; callbacks never throw or move the owner (ADR 0202).
class SA_CORE_API PedDirectiveReferences {
public:
    virtual ~PedDirectiveReferences() = default;
    virtual void Register(std::uint32_t& field) = 0;
    virtual void CleanUp(std::uint32_t& field) = 0;
};
enum class PedDirectiveKind:std::uint8_t { Chase, Flee };
class SA_CORE_API PedDirectiveEvent {
public:
    PedDirectiveEvent(PedDirectiveReferences&, PedDirectiveKind, std::uint32_t ped); // 0x4AF130 / 0x4AF240
    ~PedDirectiveEvent(); // 0x4AF1C0 / 0x4AF2D0
    PedDirectiveEvent(const PedDirectiveEvent&) = delete;
    PedDirectiveEvent& operator=(const PedDirectiveEvent&) = delete;
    PedDirectiveEvent(PedDirectiveEvent&&) = delete;
    PedDirectiveEvent& operator=(PedDirectiveEvent&&) = delete;
    using Allocator=std::function<std::unique_ptr<PedDirectiveEvent>(PedDirectiveReferences&, PedDirectiveKind, std::uint32_t)>;
    std::unique_ptr<PedDirectiveEvent> Clone(const Allocator& allocate={}) const; // 0x4B7360 / 0x4B73D0
    std::int32_t GetEventType() const; // 0x4AF190 / 0x4AF2A0
    std::int32_t GetLifeTime() const; // 0x4AF1A0 / 0x4AF2B0
    std::int32_t GetEventPriority() const; // 0x4AF1B0 / 0x4AF2C0
    bool AffectsPed(bool alive) const; // 0x4AF220 / 0x4AF330; independent of target presence
    PedDirectiveKind kind() const { return kind_; }
    const std::uint32_t& ped() const { return ped_; }
    std::int32_t timeActive{};
    std::uint8_t persistent{};
private:
    PedDirectiveReferences& references_;
    PedDirectiveKind kind_;
    std::uint32_t ped_{};
};
struct PlayerGroupCommandResponse {
    std::int32_t timeActive{};
    std::uint8_t persistent{}, witnessedFirstHand{1};
    std::int16_t task{200}, facialTask{-1};
};
struct PlayerCommandGroupAreas {
    bool leaderPresent{}, leaderIsPlayer{};
    std::uint8_t leaderArea{};
    std::array<std::optional<std::uint8_t>,7> followerAreas;
};
class SA_CORE_API PlayerGroupCommandEvent {
public:
    PlayerGroupCommandEvent(PedDirectiveReferences&, std::int32_t command, std::uint32_t ped); // 0x4B23D0
    ~PlayerGroupCommandEvent(); // 0x4B2470
    PlayerGroupCommandEvent(const PlayerGroupCommandEvent&) = delete;
    PlayerGroupCommandEvent& operator=(const PlayerGroupCommandEvent&) = delete;
    PlayerGroupCommandEvent(PlayerGroupCommandEvent&&) = delete;
    PlayerGroupCommandEvent& operator=(PlayerGroupCommandEvent&&) = delete;
    bool AffectsPedGroup(const PlayerCommandGroupAreas&) const; // 0x4B24D0
    std::int32_t command() const { return command_; }
    const std::uint32_t& ped() const { return ped_; }
    PlayerGroupCommandResponse response;
private:
    PedDirectiveReferences& references_;
    std::int32_t command_{};
    std::uint32_t ped_{};
};
struct PlayerCollisionData {
    std::uint16_t pieceType{};
    float impulse{};
    Vector3 normal, position;
    std::int16_t moveState{}, otherMoveState{};
};
class SA_CORE_API PlayerPedCollisionEvent {
public:
    PlayerPedCollisionEvent(PedDirectiveReferences&, std::uint16_t piece, float impulse, std::uint32_t otherPed,
        const Vector3& normal, const Vector3& position, std::int32_t moveState, std::int32_t otherMoveState); // 0x5FEE40, base 0x4AC990
    ~PlayerPedCollisionEvent(); // base 0x4ACA70
    PlayerPedCollisionEvent(const PlayerPedCollisionEvent&) = delete;
    PlayerPedCollisionEvent& operator=(const PlayerPedCollisionEvent&) = delete;
    PlayerPedCollisionEvent(PlayerPedCollisionEvent&&) = delete;
    PlayerPedCollisionEvent& operator=(PlayerPedCollisionEvent&&) = delete;
    const PlayerCollisionData& data() const { return data_; }
    const std::uint32_t& otherPed() const { return otherPed_; }
    std::int32_t timeActive{};
    std::uint8_t persistent{};
private:
    PedDirectiveReferences& references_;
    std::uint32_t otherPed_{};
    PlayerCollisionData data_;
};
}
