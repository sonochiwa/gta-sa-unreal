#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// Adapted from Almamu/gtasa-pc-matching, TaskCollisionResponse.cpp (GPL-3.0).
// CreateFirstSubTask precedes ControlSubTask; sub must be this task's GoToPoint.
// First/control require geometry which writes a detour. The native wrappers otherwise consume
// an uninitialised local; that input domain is outside their contract here. ComputeDetourTarget
// itself preserves the caller's output on that branch. docs/notes/walk_round_fire.ru.md.
struct WalkRoundFire final : Complex {
    WalkRoundFire(std::int32_t moveState, const Vector3& firePosition, float fireRadius,
                  const Vector3& target); // 0x655720
    ~WalkRoundFire() override = default; // 0x655780: base owns and destroys the child
    std::int32_t Type() const override { return 514; } // 0x655770
    std::unique_ptr<WalkRoundFire> Clone() const; // 0x655D40
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; } // 0x655790
    std::unique_ptr<Task> CreateFirstSubTask(Context& c) override; // 0x6584E0
    std::unique_ptr<Task> ControlSubTask(Context& c) override; // 0x6585C0: updates same child
    void ComputeDetourTarget(const Vector3& pedPosition, Vector3& detour) const; // 0x6581B0

    std::int32_t moveState{};
    Vector3 firePosition{};
    float fireRadius{};
    Vector3 target{};
    Vector3 startPosition{}; // captured by CreateFirstSubTask, never inherited by Clone
};

} // namespace sa::jumptask
