#pragma once

#include "PedReactionInternal.h"

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8:
// src/Game/Task/TaskBasic.{cpp,h}, TaskAnims.h, Control/{entryexits,script8}.cpp.
namespace sa::jumptask {

struct Uninterruptable final : Simple {
    Uninterruptable() = default; // 0x43E2E0 (US body 0x156CBA0)
    std::int32_t Type() const override { return 201; } // 0x43E380
    bool MakeAbortable(Context&, int priority, const Event*) override { return priority == kAbortImmediate; } // 0x43E390
    bool ProcessPed(Context&) override { return false; } // 0x43E3A0
};

struct UseAtm final : RunAnim {
    UseAtm() : RunAnim(420, 0, 151, 4.f, false, 0) {} // 0x48DFE0 (US body 0x1565D10)
    ~UseAtm() override = default; // 0x48E960: inherited animation cleanup.
    std::unique_ptr<UseAtm> Clone() const; // 0x48E010: fresh recipe, not progress.
    bool IsInterruptable(const Context&) const { return false; } // 0x48E080
};

struct Turn180Services {
    virtual ~Turn180Services() = default;
    virtual AnimBlendAssociation* Blend(Context& c, std::int32_t group, std::int32_t id, float blend) = 0;
};

struct Turn180;
struct Turn180FinishCallback {
    Turn180* task;
    void operator()(AnimBlendAssociation&) const; // 0x631D60
};

struct Turn180 final : Simple {
    explicit Turn180(Turn180Services& services) : services(services) {} // 0x631CC0
    ~Turn180() override; // 0x631D00
    Turn180(const Turn180&) = delete;
    Turn180& operator=(const Turn180&) = delete;
    Turn180(Turn180&&) = delete;
    Turn180& operator=(Turn180&&) = delete;
    std::int32_t Type() const override { return 228; } // 0x631CE0
    std::unique_ptr<Turn180> Clone() const; // 0x636570
    bool MakeAbortable(Context&, int, const Event*) override { return false; } // 0x631CF0
    bool ProcessPed(Context& c) override; // 0x639990
    // Services and animation storage must outlive the task and its clones; Blend must succeed.
    Turn180Services& services;
    bool finished{};
    AnimBlendAssociation* anim{};
};

} // namespace sa::jumptask
