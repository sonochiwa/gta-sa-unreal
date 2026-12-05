// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskCarAccessories.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "SlowDraggedTask.h"
#include "CarJack.h"

#include <new>

namespace sa {

SlowDraggedTask::SlowDraggedTask(SlowDraggedHost& host, std::uint32_t vehicle, std::int32_t door,
                               LineUpPedWithCar* utility, bool draggedBySelf) // 0x648230
    : host_(host), vehicle_(vehicle), door_(door), utility_(utility), draggedBySelf_(draggedBySelf) {
    if (vehicle_) host_.Register(vehicle_);
}

SlowDraggedTask::~SlowDraggedTask() { // 0x6482C0: reference cleanup precedes callback reset.
    if (vehicle_) host_.CleanUp(vehicle_);
    if (anim) anim->SetFinishCallback(nullptr);
}

std::unique_ptr<SlowDraggedTask> SlowDraggedTask::Clone() const { // 0x64A040
    return std::unique_ptr<SlowDraggedTask>(new (std::nothrow) SlowDraggedTask(host_, vehicle_, door_, utility_, false));
}

std::int32_t SlowDraggedTask::AnimId() const { return SlowBeDraggedOutAnim(door_); } // 0x648330
std::int32_t SlowDraggedTask::AnimGroup(std::int32_t id) const {
    return VehicleAnimGroupForAnim(host_.AnimationGroup(vehicle_), id);
}

bool SlowDraggedTask::MakeAbortable(std::int32_t priority) { // 0x64C080
    if (priority != 2) return false;
    if (anim) anim->blendDelta = -1000.0f;
    if (vehicle_) {
        const auto id = AnimId();
        host_.OpenDoor(vehicle_, door_, AnimGroup(id), id, 1.0f);
    }
    return true;
}

bool SlowDraggedTask::SetPedPosition() { // 0x64C0E0
    if (!vehicle_) return true;
    if (!finished && (!anim || anim->blendAmount == 0.0f)) host_.PutPedInCar();
    else if (anim) host_.LineUp(utility_, vehicle_, *anim);
    else {
        anim = host_.FindAnimation(AnimId());
        if (anim) host_.LineUp(utility_, vehicle_, *anim);
        anim = nullptr; // a borrowed finished association is never retained.
    }
    return true;
}

void SlowDraggedTask::StartAnim() { // 0x64C190
    host_.RemoveCarSitAnim();
    const auto id = AnimId();
    anim = host_.BlendAnimation(AnimGroup(id), id, 1000.0f);
    anim->SetFinishCallback([this](AnimBlendAssociation&) { FinishAnim(); });
    frontAnim = (anim->flags & 0x800) != 0;
}

void SlowDraggedTask::FinishAnim() { finished = true; anim = nullptr; } // 0x6483A0

}
