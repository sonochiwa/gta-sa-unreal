// Adapted from Almamu/gtasa-pc-matching src/Game/Task/TaskBasic.cpp/.h (GPL-3.0).
// gta-reversed supplied additional names; gta_sa.exe 1.0 US defines behavior.
#include "ClosestScriptedAttractor.h"
#include "PedPhysicsInternal.h"
#include <limits>

namespace sa {
void InitialiseClosestScriptedAttractor(ClosestScriptedAttractorState& state, bool) { // 0x6346F0
    state.parent = 0;
    state.child = 0;
    state.moveState = 4;
}
std::int32_t ClosestScriptedAttractorTaskType() { return 258; } // 0x634710
void DestroyClosestScriptedAttractor(ClosestScriptedAttractorState& state,
    const ClosestScriptedAttractorServices& s) { // 0x634720
    if (state.child) s.deleteChild(state.child);
    state.child = 0;
}
std::uint32_t NextClosestScriptedAttractorTask() { return 0; } // 0x634730
std::uint32_t ControlClosestScriptedAttractorTask(const ClosestScriptedAttractorState& state) { return state.child; } // 0x634890
std::optional<std::uint16_t> ComputeClosestFreeScriptedEffect(const Scripted2dEffectsState& effects,
    const ScriptedAttractorPed& ped, const ClosestScriptedAttractorServices& s) { // 0x634740
    std::optional<std::uint16_t> closest;
    float minimum = std::numeric_limits<float>::max();
    for (std::uint16_t i = 0; i < kScripted2dEffectCount; ++i) {
        const auto& slot = effects.slots[i];
        if (!slot.active) continue;
        bool allowed = !slot.useList;
        if (!allowed) {
            for (const auto model : slot.userTypes)
                if (model == ped.model) { allowed = true; break; }
        }
        if (!allowed) {
            for (std::uint16_t j = 0; j < 4; ++j)
                if (slot.userTypes[j] == -2 && slot.userPedTypes[j] == ped.type) { allowed = true; break; }
        }
        if (!allowed) continue;
        using pedphys::Round24;
        const auto& point = s.effectPosition(i);
        const auto x = Round24(static_cast<double>(ped.position[0]) - point[0]);
        const auto y = Round24(static_cast<double>(ped.position[1]) - point[1]);
        const auto z = Round24(static_cast<double>(ped.position[2]) - point[2]);
        const auto zy = Round24(Round24(z * z) + Round24(y * y));
        const auto squared = Round24(zy + Round24(x * x));
        const float stored = static_cast<float>(squared);
        if (squared < minimum && s.hasEmptySlot(i)) {
            minimum = stored;
            closest = i;
        }
    }
    return closest;
}
std::uint32_t CloneClosestScriptedAttractor(ClosestScriptedAttractorState& clone,
    const ClosestScriptedAttractorServices& s) { // 0x636F70
    const auto task = s.allocate(true);
    if (task) InitialiseClosestScriptedAttractor(clone, false);
    return task;
}
std::uint32_t FirstClosestScriptedAttractorTask(ClosestScriptedAttractorState& state, std::uint32_t pedHandle,
    const Scripted2dEffectsState& effects, const ScriptedAttractorPed& ped,
    const ClosestScriptedAttractorServices& s) { // 0x639530
    const auto effect = ComputeClosestFreeScriptedEffect(effects, ped, s);
    if (!effect) return 0;
    s.interestingEvent(3, pedHandle);
    const auto move = state.moveState == 6 ? 6 : state.moveState == 7 ? 7 : 4;
    const auto task = s.allocate(false);
    if (task) s.constructUseEffect(task, *effect, 0, move);
    return task;
}
}
