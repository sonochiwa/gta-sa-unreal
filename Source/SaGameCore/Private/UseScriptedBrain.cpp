// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Task/TaskBasic.{cpp,h}.
// Addresses, revision and proof: docs/notes/use_scripted_brain.ru.md.
#include "UseScriptedBrain.h"
#include <cstring>

namespace sa {
namespace {
std::uint32_t GetStoredTask(const ScriptedBrainTaskStore& store, std::uint32_t ped) { // 0x6357C0, inlined in task bodies
    for (const auto& entry : store.entries) { if (entry.ped==ped) { return entry.task; } }
    return 0;
}
void ClearStoredTask(ScriptedBrainTaskStore& store, std::uint32_t task, const ScriptedBrainTaskServices& services) { // 0x6357F0
    for (auto& entry : store.entries) {
        if (entry.task!=task) { continue; }
        if (entry.task) { services.deleteTask(entry.task); }
        entry.task=0;
        if (entry.ped) { services.cleanPedReference(entry.ped); entry.ped=0; }
        return;
    }
}
void ClearPerformed(ScriptedBrainTaskState& state, ScriptedBrainTaskStore& store, const ScriptedBrainTaskServices& services) {
    if (state.performedTask) { ClearStoredTask(store,state.performedTask,services); state.performedTask=0; }
}
}
void InitializeScriptedBrainTask(ScriptedBrainTaskState& state, const char* name) { // 0x6358B0
    state=ScriptedBrainTaskState{};
    std::memcpy(state.name.data(),name,std::strlen(name)+1);
}
void DestroyScriptedBrainTask(ScriptedBrainTaskState& state, ScriptedBrainTaskStore& store, const ScriptedBrainTaskServices& services) { // 0x635900, 0x61A3D0
    ClearPerformed(state,store,services);
    if (state.subTask) { services.deleteTask(state.subTask); }
    state.subTask=0;
}
ScriptedBrainTaskState* CloneScriptedBrainTask(const ScriptedBrainTaskState& state, const ScriptedBrainTaskServices& services) { // 0x6371F0
    auto* copy=services.allocateBrain();
    if (copy) { InitializeScriptedBrainTask(*copy,state.name.data()); }
    return copy;
}
std::int32_t ScriptedBrainTaskType() { return 1800; } // 0x6358F0
bool MakeScriptedBrainTaskAbortable(ScriptedBrainTaskState& state, std::uint32_t ped, std::int32_t priority,
                                   const ScriptedBrainAbortEvent& event, const ScriptedBrainTaskServices& services) { // 0x635970
    if (event.handle && event.type==32 && event.commandTask && services.taskType(event.commandTask)==233) {
        state.aborting=true;
        return false;
    }
    return services.abortTask(state.subTask,ped,priority,event.handle);
}
std::uint32_t FirstScriptedBrainSubTask(ScriptedBrainTaskState& state, std::uint32_t ped, const ScriptedBrainTaskStore& store,
                                      const ScriptedBrainTaskServices& services) { // 0x635A90
    state.performedTask=GetStoredTask(store,ped);
    return state.performedTask ? services.cloneTask(state.performedTask) : services.createPause(2000);
}
std::uint32_t NextScriptedBrainSubTask(ScriptedBrainTaskState& state, std::uint32_t ped, ScriptedBrainTaskStore& store,
                                     const ScriptedBrainTaskServices& services) { // 0x6359C0
    ClearPerformed(state,store,services);
    if (services.taskType(state.subTask)==1801) { return 0; }
    return FirstScriptedBrainSubTask(state,ped,store,services);
}
std::uint32_t ControlScriptedBrainSubTask(ScriptedBrainTaskState& state, std::uint32_t ped, const ScriptedBrainTaskStore& store,
                                        const ScriptedBrainTaskServices& services) { // 0x635B60
    const auto task=GetStoredTask(store,ped);
    if (task==state.performedTask) { return state.subTask; }
    if (!services.abortTask(state.subTask,ped,1,0)) { return state.subTask; }
    state.performedTask=task;
    return task ? services.cloneTask(task) : 0;
}
} // namespace sa
