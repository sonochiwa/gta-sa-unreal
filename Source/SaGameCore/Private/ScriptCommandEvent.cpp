#include "ScriptCommandEvent.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp and Events.h (GPL-3.0); verified against 1.0 US.
ScriptCommandEvent MakeScriptCommandEvent(std::int32_t priority, ScriptCommandTask task, std::uint8_t accept) { // 0x4B0A00
    ScriptCommandEvent event;event.taskPriority=priority;event.task=task;event.acceptWhenDead=accept;return event;
}
std::int32_t ScriptCommandEventType() { return 32; } // 0x4B0A30
ScriptCommandTask CloneScriptTask(const ScriptCommandEvent& event, ScriptCommandAllocation& allocation) { // 0x4B0AA0
    return event.task.handle ? allocation.CloneTask(event.task) : ScriptCommandTask{};
}
bool ScriptCommandIsValid(const ScriptCommandEvent& event, std::optional<std::int32_t> pedState) { // 0x4B0AB0
    if (pedState) { return *pedState!=54 && *pedState!=55; } // CPed::IsAlive, 0x5E0170
    return event.persistent!=0 || event.timeActive<=0; // lifetime is 0
}
bool ScriptCommandAffectsPed(const ScriptCommandEvent& event, std::int32_t pedState) { // 0x4B0AF0
    return (pedState!=54 && pedState!=55) || event.acceptWhenDead!=0;
}
std::int32_t ScriptCommandPriority(const ScriptCommandEvent& event) { // 0x4B0B20
    if (event.acceptWhenDead) { return 75; }
    if (event.task.handle) {
        const auto type=event.task.type;
        if ((type==401 && (event.task.namedAnimationFlags&2)!=0) ||
            type==212 || type==1304 || type==1600 || type==217) { return 71; }
    }
    return 53;
}
bool ScriptCommandTakesPriorityOver(const ScriptCommandEvent& event, std::int32_t otherType, std::int32_t otherPriority) { // 0x4B0BA0
    if (event.acceptWhenDead && (otherType==10 || otherType==9)) { return true; }
    return ScriptCommandPriority(event)>=otherPriority;
}
ScriptCommandClone CloneScriptCommandEvent(const ScriptCommandEvent& event, ScriptCommandAllocation& allocation) { // 0x4B6490
    ScriptCommandClone result;result.clonedTask=CloneScriptTask(event,allocation);
    if (allocation.AllocateEvent()) {
        result.event=MakeScriptCommandEvent(event.taskPriority,result.clonedTask,event.acceptWhenDead);
    }
    return result;
}
}
