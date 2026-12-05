#include "MoveBackJumpTaskInternal.h"

#include <new>

namespace sa::jumptask {

MoveBackAndJump::~MoveBackAndJump() = default;

std::unique_ptr<MoveBackAndJump> MoveBackAndJump::Clone() const {
    return std::unique_ptr<MoveBackAndJump>(new (std::nothrow) MoveBackAndJump);
}

std::unique_ptr<Task> MoveBackAndJump::CreateSubTask(std::int32_t type) const {
    switch (type) {
    case task_type::ComplexJump:
        return std::unique_ptr<Task>(new (std::nothrow) ComplexJump(0, false));
    case 411: // CTaskSimpleHitWall's ordinary, untimed RunAnim recipe.
        return std::unique_ptr<Task>(new (std::nothrow) RunAnim(411, 0, 38, 4.f, false, 0));
    default: // Includes TASK_FINISHED (1302).
        return nullptr;
    }
}

std::unique_ptr<Task> MoveBackAndJump::CreateNextSubTask(Context&) {
    switch (sub->Type()) {
    case 411: return CreateSubTask(task_type::ComplexJump);
    case task_type::ComplexJump: return CreateSubTask(task_type::Finished);
    default: return nullptr;
    }
}

std::unique_ptr<Task> MoveBackAndJump::CreateFirstSubTask(Context&) {
    return CreateSubTask(411);
}

} // namespace sa::jumptask
