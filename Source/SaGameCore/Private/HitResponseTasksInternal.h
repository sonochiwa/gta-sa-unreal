#pragma once
#include "PedReactionInternal.h"

namespace sa::jumptask {
// CTaskComplexHitResponse, adapted from Almamu/gtasa-pc-matching (GPL-3.0).
// Side: 0 front, 1 left, 2 back, 3 right. Others create no child.
struct HitResponse final : Complex {
    explicit HitResponse(std::int32_t side) : side(side) {} // 0x631D70
    ~HitResponse() override = default; // 0x631DA0
    std::int32_t Type() const override { return 230; } // 0x631D90
    std::unique_ptr<HitResponse> Clone() const; // 0x6365E0
    std::unique_ptr<Task> CreateFirstSubTask(Context&) override; // 0x638040
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; } // 0x631DB0
    std::unique_ptr<Task> ControlSubTask(Context&) override { return nullptr; } // 0x631DC0: keep sub
    std::int32_t side{};
};
} // namespace sa::jumptask
