#pragma once
#include "SaCoreExport.h"
#include "Scripted2dEffects.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>

namespace sa {
struct ClosestScriptedAttractorState {
    std::uint32_t parent{}, child{};
    std::int32_t moveState{4};
};
struct ScriptedAttractorPed {
    std::int16_t model{};
    std::int32_t type{};
    std::array<float, 3> position{};
};
struct ClosestScriptedAttractorServices {
    std::function<const std::array<float, 3>&(std::uint16_t)> effectPosition;
    std::function<bool(std::uint16_t)> hasEmptySlot; // manager query, entity=null
    std::function<void(std::uint32_t)> deleteChild;
    std::function<void(std::int32_t, std::uint32_t)> interestingEvent;
    std::function<std::uint32_t(bool)> allocate; // true: parent; false: UseEffect variant
    std::function<void(std::uint32_t, std::uint16_t, std::uint32_t, std::int32_t)> constructUseEffect;
};
SA_CORE_API void InitialiseClosestScriptedAttractor(ClosestScriptedAttractorState& state,
    bool useCoverNodesOnly); // 0x6346F0: the argument is ignored by the executable
SA_CORE_API std::int32_t ClosestScriptedAttractorTaskType(); // 0x634710
SA_CORE_API void DestroyClosestScriptedAttractor(ClosestScriptedAttractorState& state,
    const ClosestScriptedAttractorServices& services); // 0x634720
SA_CORE_API std::uint32_t NextClosestScriptedAttractorTask(); // 0x634730
SA_CORE_API std::optional<std::uint16_t> ComputeClosestFreeScriptedEffect(
    const Scripted2dEffectsState& effects, const ScriptedAttractorPed& ped,
    const ClosestScriptedAttractorServices& services); // 0x634740
SA_CORE_API std::uint32_t ControlClosestScriptedAttractorTask(const ClosestScriptedAttractorState& state); // 0x634890
SA_CORE_API std::uint32_t CloneClosestScriptedAttractor(ClosestScriptedAttractorState& clone,
    const ClosestScriptedAttractorServices& services); // 0x636F70: fresh walk state
SA_CORE_API std::uint32_t FirstClosestScriptedAttractorTask(ClosestScriptedAttractorState& state,
    std::uint32_t pedHandle, const Scripted2dEffectsState& effects, const ScriptedAttractorPed& ped,
    const ClosestScriptedAttractorServices& services); // 0x639530
}
