#include "CrossRoadLookTaskInternal.h"

#include <new>

namespace sa::jumptask {

CrossRoadLook::~CrossRoadLook() = default;

std::unique_ptr<CrossRoadLook> CrossRoadLook::Clone() const {
    return std::unique_ptr<CrossRoadLook>(new (std::nothrow) CrossRoadLook(inputs, duration, targetHeading));
}

bool CrossRoadLook::MakeAbortable(Context& c, int priority, const Event* event) {
    if (priority == kAbortUrgent || priority == kAbortImmediate) {
        return sub->MakeAbortable(c, priority, event);
    }
    return false;
}

std::unique_ptr<Task> CrossRoadLook::CreateSubTask(std::int32_t type) const {
    switch (type) {
    case ped_task::AchieveHeading:
        return std::unique_ptr<Task>(new (std::nothrow) AchieveHeading(
            targetHeading, inputs.headingChangeRate, inputs.headingTolerance));
    case 400: { // TASK_SIMPLE_ANIM: the ordinary, untimed RunAnim constructor.
        auto task = std::unique_ptr<RunAnim>(new (std::nothrow) RunAnim(
            400, inputs.motionAnimGroup, 4, 4.f, false, 0));
        if (task) task->holdLastFrame = false;
        return task;
    }
    default: // Includes TASK_FINISHED (1302).
        return nullptr;
    }
}

std::unique_ptr<Task> CrossRoadLook::CreateFirstSubTask(Context&) {
    return CreateSubTask(ped_task::AchieveHeading);
}

std::unique_ptr<Task> CrossRoadLook::CreateNextSubTask(Context&) {
    switch (sub->Type()) {
    case ped_task::AchieveHeading: return CreateSubTask(400);
    case 400: return CreateSubTask(task_type::Finished);
    default: return nullptr;
    }
}

} // namespace sa::jumptask
