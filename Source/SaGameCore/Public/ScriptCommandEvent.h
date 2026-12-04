#pragma once
#include "SaCoreExport.h"
#include <cstdint>
#include <optional>

namespace sa {
// Snapshot of a polymorphic task. Handles are host identities, zero is null.
// The owner refreshes type/flags from its task before querying an event.
struct ScriptCommandTask {
    std::uint32_t handle{};
    std::int32_t type{};
    std::uint8_t namedAnimationFlags{};
};
struct ScriptCommandEvent {
    std::int32_t timeActive{}, taskPriority{};
    std::uint8_t persistent{}, acceptWhenDead{};
    ScriptCommandTask task;
};
// Task dispatch and event-pool allocation stay with their owning host/core system.
// CloneTask returns a new independent task or a null handle. Allocation does not
// destroy an already cloned task on failure, matching the native call order.
// Callbacks do not throw; pool ownership outlives these non-owning records.
class SA_CORE_API ScriptCommandAllocation {
public:
    virtual ~ScriptCommandAllocation() = default;
    virtual ScriptCommandTask CloneTask(const ScriptCommandTask&) = 0;
    virtual bool AllocateEvent() = 0;
};
struct ScriptCommandClone {
    std::optional<ScriptCommandEvent> event;
    // Also exposed when event allocation fails: the owning pool can reclaim it.
    ScriptCommandTask clonedTask;
};
SA_CORE_API ScriptCommandEvent MakeScriptCommandEvent(std::int32_t priority, ScriptCommandTask task, std::uint8_t acceptWhenDead); // 0x4B0A00
SA_CORE_API std::int32_t ScriptCommandEventType(); // 0x4B0A30
SA_CORE_API ScriptCommandTask CloneScriptTask(const ScriptCommandEvent&, ScriptCommandAllocation&); // 0x4B0AA0
// Null ped uses base event persistence/time; a present ped ignores those fields.
SA_CORE_API bool ScriptCommandIsValid(const ScriptCommandEvent&, std::optional<std::int32_t> pedState); // 0x4B0AB0
SA_CORE_API bool ScriptCommandAffectsPed(const ScriptCommandEvent&, std::int32_t pedState); // 0x4B0AF0
SA_CORE_API std::int32_t ScriptCommandPriority(const ScriptCommandEvent&); // 0x4B0B20
SA_CORE_API bool ScriptCommandTakesPriorityOver(const ScriptCommandEvent&, std::int32_t otherType, std::int32_t otherPriority); // 0x4B0BA0
SA_CORE_API ScriptCommandClone CloneScriptCommandEvent(const ScriptCommandEvent&, ScriptCommandAllocation&); // 0x4B6490
}
