#pragma once

#include "PedReactionInternal.h"

#include <optional>
#include <span>

namespace sa::jumptask {

struct BeHitFightState {
    std::int8_t combo{}, move{};
};

// ADR 0202: stable, null=0 handles; services and associations outlive their task.
// Fighting exposes only a CTaskSimpleFight (nullopt for any other task type).
// ComboGroups must contain the entry combo-4 for each supplied combo >= 4.
// These expose world state and data, not an animation decision. Blend must succeed.
struct BeHitServices {
    virtual ~BeHitServices() = default;
    virtual void RegisterReference(std::uint32_t& attacker) = 0;
    virtual void CleanupReference(std::uint32_t& attacker) = 0;
    virtual Vector3 Position(std::uint32_t attacker) const = 0;
    virtual std::int32_t PedType(std::uint32_t attacker) const = 0;
    virtual std::optional<BeHitFightState> Fighting(std::uint32_t attacker) const = 0;
    virtual std::span<const std::int32_t> ComboGroups() const = 0;
    virtual AnimBlendAssociation* Blend(Context& c, std::int32_t group, std::int32_t id, float blend) = 0;
    virtual AnimBlendAssociation* Find(Context& c, std::int32_t id) = 0;
    virtual void DisableSpeech(Context& c, bool stop) = 0;
    virtual void EnableSpeech(Context& c) = 0;
    virtual std::int16_t Say(Context& c, std::int32_t context, std::uint32_t delay) = 0;
};

struct BeHit;
struct BeHitFinishCallback {
    BeHit* task;
    void operator()(AnimBlendAssociation&) const; // 0x620900
};

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskAttack.{cpp,h}.
struct BeHit final : Simple {
    BeHit(BeHitServices& services, std::uint32_t attacker, std::int32_t hitZone,
          std::int32_t direction, std::int32_t power); // 0x620780
    ~BeHit() override; // 0x620810
    BeHit(const BeHit&) = delete;
    BeHit& operator=(const BeHit&) = delete;
    BeHit(BeHit&&) = delete;
    BeHit& operator=(BeHit&&) = delete;
    std::int32_t Type() const override { return 1008; } // 0x620800 (not BeHitWhileMoving)
    std::unique_ptr<BeHit> Clone() const; // 0x623290
    bool MakeAbortable(Context& c, int priority, const Event* event) override; // 0x620890
    bool ProcessPed(Context& c) override; // 0x620A20
    void StartAnim(Context& c); // 0x620910

    BeHitServices& services;
    std::uint32_t attacker{};
    bool finished{}, animAdded{};
    std::int32_t animId{191}, animGroup{};
    std::int32_t hitZone{}, power{}, direction{};
    AnimBlendAssociation* anim{};
};

} // namespace sa::jumptask
