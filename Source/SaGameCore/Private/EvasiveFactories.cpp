// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskCollisionResponse.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "PedReactionInternal.h"
#include "PlayerControl.h"

#include <new>

namespace sa::jumptask {

// 0x655CD0: construction, not a copy of the active tree.
std::unique_ptr<EvasiveCower> EvasiveCower::Clone() const {
    return std::unique_ptr<EvasiveCower>(new (std::nothrow) EvasiveCower(entity, direction));
}

// 0x655570. The heading helper's quadrant/zero rules are not atan2's.
std::unique_ptr<Task> EvasiveCower::CreateSubTask(std::int32_t type) const {
    switch (type) {
    case ped_task::AchieveHeading:
        return std::make_unique<AchieveHeading>(
            GetRadianAngleBetweenPoints(-direction.x, -direction.y, 0.0f, 0.0f), 2.0f, 0.2f);
    case ped_task::Cower:
        return std::make_unique<RunAnim>(ped_task::Cower, 0, 143, 4.0f, false, 0);
    default:
        return nullptr;
    }
}

// 0x6556A0.
std::unique_ptr<Task> EvasiveCower::CreateNextSubTask(Context&) {
    return sub->Type() == ped_task::AchieveHeading ? CreateSubTask(ped_task::Cower) : nullptr;
}

// 0x6556F0.
std::unique_ptr<Task> EvasiveCower::CreateFirstSubTask(Context&) {
    return CreateSubTask(ped_task::AchieveHeading);
}

// 0x655940: retain constructor inputs, reset parent and owned child.
std::unique_ptr<EvasiveDiveAndGetUp> EvasiveDiveAndGetUp::Clone() const {
    return std::unique_ptr<EvasiveDiveAndGetUp>(
        new (std::nothrow) EvasiveDiveAndGetUp(vehicle, unconsciousTime, direction, achieveHeading));
}

// 0x653820. Actual existing task classes, shared by first/next transitions.
std::unique_ptr<Task> EvasiveDiveAndGetUp::CreateSubTask(std::int32_t type) const {
    switch (type) {
    case ped_task::AchieveHeading:
        return std::make_unique<AchieveHeading>(
            GetRadianAngleBetweenPoints(direction.x, direction.y, 0.0f, 0.0f), 2.0f, 0.2f);
    case ped_task::EvasiveDive:
        return std::make_unique<EvasiveDive>(vehicle);
    case ped_task::Pause:
        return std::make_unique<Pause>(unconsciousTime);
    case task_type::SimpleGetUp:
        return std::make_unique<GetUp>();
    default:
        return nullptr;
    }
}

}
