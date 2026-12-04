#pragma once

#include "TimeCycle.h"
#include "SaCoreExport.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace sa {
struct SlideNamedClip {
    std::string name, block;
    std::uint32_t flags{};
    float blend{};
    std::int32_t time{};
    bool runInSequence{};
};

// Lifecycle/configuration of CTaskSimpleSlideToCoord, not a new task scheduler.
struct SA_CORE_API PedSlideToCoordState {
    // The basic EXE constructor does not write its end time. The owner supplies prior
    // storage bits explicitly; do not silently substitute -1 (the named constructor's value).
    PedSlideToCoordState(Vector3 position, float heading, float speed, std::uint32_t priorEndTime); // 0x66C3E0
    PedSlideToCoordState(Vector3 position, float heading, float speed, SlideNamedClip clip); // 0x66C450
    std::int32_t GetTaskType() const; // 0x66C440
    std::unique_ptr<PedSlideToCoordState> Clone(std::uint32_t newStorageEndTime) const; // 0x66D300
    using AbortAnimation = std::function<bool(std::int32_t priority, const void* event)>;
    bool MakeAbortable(std::int32_t priority, const void* event, const AbortAnimation& abortAnimation) const; // 0x66C4D0

    Vector3 position;
    float heading, speed;
    SlideNamedClip clip;
    bool runningAnimation{}, firstTime{true};
    std::uint32_t endTime;
};
}
