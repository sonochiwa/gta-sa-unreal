#pragma once

#include "Duck.h"
#include "PedReactionInternal.h"

namespace sa::jumptask {

// Current primary leaf (only when it is a duck) and the owned duck secondary slot. Other
// task types are absent from this view. Context::duckToggle must supply it for ProcessPed.
// The view and its references need only outlive that call, not the toggle or its clones.
// DuckHost::ClearGunAnimation resolves the optional gun task before clearing its animation.
struct DuckToggleView {
    UseGunPed& ped;
    const DuckInputs& inputs;
    DuckHost& host;
    DuckTask* activeDuck{};
    std::unique_ptr<DuckTask>& secondary;
};

// CTaskSimpleDuckToggle: TaskBasic.cpp in Almamu/gtasa-pc-matching (GPL-3.0).
struct DuckToggle final : Simple {
    explicit DuckToggle(std::int32_t mode) : mode(mode) {} // 0x62F690
    ~DuckToggle() override = default; // 0x62F6D0
    std::int32_t Type() const override { return 1306; } // 0x62F6B0
    bool MakeAbortable(Context&, int, const Event*) override { return true; } // 0x62F6C0
    std::unique_ptr<DuckToggle> Clone() const; // 0x635C90
    bool ProcessPed(Context&) override; // 0x62F6E0
    std::int32_t mode{}; // -1 toggle, 0 off, 1 on; other values do nothing
};

} // namespace sa::jumptask
