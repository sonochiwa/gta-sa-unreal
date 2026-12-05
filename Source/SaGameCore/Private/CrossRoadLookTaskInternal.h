#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// Current host/world inputs, read when the child is created (not captured on construction).
// This view must outlive the task and its clones.
struct CrossRoadLookInputs {
    std::int32_t motionAnimGroup{}; // CPed::m_motionAnimGroup
    float headingChangeRate{0.5f}; // CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac
    float headingTolerance{0.2f}; // CTaskSimpleAchieveHeading::ms_fHeadingTolerance
};

// CTaskComplexCrossRoadLookAndAchieveHeading. Adapted from Almamu/gtasa-pc-matching,
// GPL-3.0, 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskBasic.{cpp,h}.
struct CrossRoadLook final : Complex {
    CrossRoadLook(const CrossRoadLookInputs& inputs, std::int32_t duration, float targetHeading)
        : inputs(inputs), duration(duration), targetHeading(targetHeading) {} // 0x631AE0
    ~CrossRoadLook() override; // 0x631B50: Complex owns and destroys the child.
    CrossRoadLook(const CrossRoadLook&) = delete;
    CrossRoadLook& operator=(const CrossRoadLook&) = delete;
    CrossRoadLook(CrossRoadLook&&) = delete;
    CrossRoadLook& operator=(CrossRoadLook&&) = delete;
    std::int32_t Type() const override { return 227; } // 0x631B10
    std::unique_ptr<CrossRoadLook> Clone() const; // 0x636500
    bool MakeAbortable(Context& c, int priority, const Event* event) override; // 0x631B20
    std::unique_ptr<Task> CreateSubTask(std::int32_t type) const; // 0x631B60
    std::unique_ptr<Task> CreateFirstSubTask(Context&) override; // 0x631C90
    std::unique_ptr<Task> CreateNextSubTask(Context&) override; // 0x631C40
    std::unique_ptr<Task> ControlSubTask(Context&) override { return nullptr; } // 0x631CB0: keep child.

    const CrossRoadLookInputs& inputs;
    std::int32_t duration{}; // Stored/cloned, but never used to time the native animation.
    float targetHeading{};
};

} // namespace sa::jumptask
