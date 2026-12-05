// Adapted from Almamu/gtasa-pc-matching, TaskBasic.cpp and TaskCollisionResponse.h,
// GPL-3.0, revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "DuckToggleTaskInternal.h"

#include <new>

namespace sa::jumptask {

std::unique_ptr<DuckToggle> DuckToggle::Clone() const {
    return std::unique_ptr<DuckToggle>(new (std::nothrow) DuckToggle(mode));
}

bool DuckToggle::ProcessPed(Context& c) {
    auto& v = *c.duckToggle;
    DuckTask* current = v.secondary ? v.secondary.get() : v.activeDuck;
    auto inputs = v.inputs;
    inputs.primaryDuck = v.activeDuck;
    inputs.secondaryDuck = v.secondary.get();
    if ((mode == 0 || mode == -1) && current) {
        current->MakeAbortable(v.ped, inputs, v.host, kAbortLeisure);
        v.host.ClearGunAnimation();
    } else if (mode == 1 || mode == -1) {
        const auto install = [&] {
            v.secondary.reset(new (std::nothrow) DuckTask(4, 0, -1, v.inputs.timeMs));
        };
        if (!v.secondary) {
            if (v.activeDuck) v.activeDuck->MakeAbortable(v.ped, inputs, v.host, kAbortUrgent);
            install();
            v.host.ClearGunAnimation();
        } else if (v.secondary->controlType != 4) {
            if (v.activeDuck) v.activeDuck->AbortBecauseOfOtherDuck();
            if (!v.secondary->SetControlType(4, v.inputs.timeMs)) {
                v.secondary->AbortBecauseOfOtherDuck();
                install();
            }
        }
    }
    return true;
}

std::unique_ptr<EvasiveStep> EvasiveStep::Clone() const { // 0x655810
    return std::unique_ptr<EvasiveStep>(new (std::nothrow) EvasiveStep(entity));
}

std::unique_ptr<EvasiveDive> EvasiveDive::Clone() const { // 0x6558E0
    return std::unique_ptr<EvasiveDive>(new (std::nothrow) EvasiveDive(vehicle));
}

} // namespace sa::jumptask
