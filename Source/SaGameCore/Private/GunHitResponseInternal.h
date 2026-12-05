#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// CTaskComplexHitByGunResponse, using the existing owned task tree.
struct GunHitResponse : Complex {
    explicit GunHitResponse(std::int32_t hitSide) : hitSide(hitSide) {} // 0x631DD0
    ~GunHitResponse() override = default; // 0x631E30: Complex destroys the owned child.
    std::int32_t Type() const override { return 231; } // 0x631DF0
    std::unique_ptr<GunHitResponse> Clone() const; // 0x636640
    bool MakeAbortable(Context&, int priority, const Event*) override; // 0x631E00
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; } // 0x631E40
    std::unique_ptr<Task> CreateFirstSubTask(Context&) override; // 0x631E50
    // 0x631F70 returns the current child. In Complex's portable control protocol,
    // nullptr means keep it; returning its unique_ptr would transfer ownership twice.
    std::unique_ptr<Task> ControlSubTask(Context&) override { return nullptr; }
    std::int32_t hitSide{};
};

} // namespace sa::jumptask
