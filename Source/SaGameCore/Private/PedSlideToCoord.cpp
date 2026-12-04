// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskGoTo.h/.cpp (GPL-3.0). Also consulted gta-reversed
// @7beed6d04dc4a113dcce06e096c1d432882896de, TaskSimpleSlideToCoord.h/.cpp.
// The basic constructor's untouched timer is preserved, not gta-reversed's optional fix.
#include "PedSlideToCoord.h"
#include <new>
#include <utility>

namespace sa {
PedSlideToCoordState::PedSlideToCoordState(Vector3 at, float angle, float rate, std::uint32_t priorEndTime)
    : position(at), heading(angle), speed(rate), endTime(priorEndTime) {} // 0x66C3E0
PedSlideToCoordState::PedSlideToCoordState(Vector3 at, float angle, float rate, SlideNamedClip named)
    : position(at), heading(angle), speed(rate), clip(std::move(named)), runningAnimation(true), endTime(UINT32_MAX) {} // 0x66C450
std::int32_t PedSlideToCoordState::GetTaskType() const { return 934; } // 0x66C440
std::unique_ptr<PedSlideToCoordState> PedSlideToCoordState::Clone(std::uint32_t newStorageEndTime) const { // 0x66D300
    if (runningAnimation) {
        return std::unique_ptr<PedSlideToCoordState>(new (std::nothrow) PedSlideToCoordState(position, heading, speed, clip));
    }
    return std::unique_ptr<PedSlideToCoordState>(new (std::nothrow) PedSlideToCoordState(position, heading, speed, newStorageEndTime));
}
bool PedSlideToCoordState::MakeAbortable(std::int32_t priority, const void* event, const AbortAnimation& abortAnimation) const { // 0x66C4D0
    return !runningAnimation || abortAnimation(priority, event);
}
}
