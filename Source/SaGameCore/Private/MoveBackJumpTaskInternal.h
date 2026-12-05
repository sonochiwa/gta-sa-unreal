#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// CTaskComplexMoveBackAndJump. Adapted from Almamu/gtasa-pc-matching (GPL-3.0),
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskCollisionResponse.cpp.
struct MoveBackAndJump final : Complex {
    MoveBackAndJump() = default; // 0x655340
    ~MoveBackAndJump() override; // 0x655370: Complex owns the current child.
    MoveBackAndJump(const MoveBackAndJump&) = delete;
    MoveBackAndJump& operator=(const MoveBackAndJump&) = delete;
    MoveBackAndJump(MoveBackAndJump&&) = delete;
    MoveBackAndJump& operator=(MoveBackAndJump&&) = delete;
    std::int32_t Type() const override { return 511; } // 0x655360
    std::unique_ptr<MoveBackAndJump> Clone() const; // 0x655C80: no parent/child progress.
    std::unique_ptr<Task> CreateSubTask(std::int32_t type) const; // 0x655390
    std::unique_ptr<Task> CreateNextSubTask(Context&) override; // 0x657770
    std::unique_ptr<Task> CreateFirstSubTask(Context&) override; // 0x6577C0
    std::unique_ptr<Task> ControlSubTask(Context&) override { return nullptr; } // 0x655380: keep child.
};

} // namespace sa::jumptask
