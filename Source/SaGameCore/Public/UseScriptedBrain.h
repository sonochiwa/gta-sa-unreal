#pragma once
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {
struct ScriptedBrainTaskState {
    std::uint32_t parent{}, subTask{};
    bool aborting{};
    std::array<char,8> name{};
    std::uint32_t performedTask{}; // store-owned original; subTask is its separately owned clone
};
struct ScriptedBrainStoreEntry {
    std::uint32_t ped{};
    std::array<char,8> name{}; // untouched by GetTask/Clear(task)
    std::uint32_t task{};
};
struct ScriptedBrainTaskStore { std::array<ScriptedBrainStoreEntry,48> entries{}; };
struct ScriptedBrainAbortEvent {
    std::uint32_t handle{}; // 0 means no event
    std::int32_t type{};
    std::uint32_t commandTask{}; // meaningful only for EVENT_SCRIPT_COMMAND (32)
};
struct ScriptedBrainTaskServices {
    std::function<void(std::uint32_t)> deleteTask;
    std::function<void(std::uint32_t&)> cleanPedReference;
    std::function<std::uint32_t(std::uint32_t)> cloneTask;
    std::function<std::int32_t(std::uint32_t)> taskType;
    std::function<bool(std::uint32_t,std::uint32_t,std::int32_t,std::uint32_t)> abortTask;
    std::function<std::uint32_t(std::int32_t)> createPause;
    std::function<ScriptedBrainTaskState*()> allocateBrain;
};
// Name must be NUL-terminated within 8 bytes (at most seven characters), as strcpy's valid domain.
// Initialize fresh storage. Store/reference slots must remain stable; deleteTask must not re-enter.
SA_CORE_API void InitializeScriptedBrainTask(ScriptedBrainTaskState&, const char* name); // 0x6358B0
SA_CORE_API void DestroyScriptedBrainTask(ScriptedBrainTaskState&, ScriptedBrainTaskStore&, const ScriptedBrainTaskServices&); // 0x635900
SA_CORE_API ScriptedBrainTaskState* CloneScriptedBrainTask(const ScriptedBrainTaskState&, const ScriptedBrainTaskServices&); // 0x6371F0
SA_CORE_API std::int32_t ScriptedBrainTaskType(); // 0x6358F0
SA_CORE_API bool MakeScriptedBrainTaskAbortable(ScriptedBrainTaskState&, std::uint32_t ped, std::int32_t priority,
                                               const ScriptedBrainAbortEvent&, const ScriptedBrainTaskServices&); // 0x635970
// First/Next/Control return the requested subtask; caller installs it and handles replacement ownership.
// Next, Control and ordinary abort require a non-null current subTask, like the executable.
SA_CORE_API std::uint32_t FirstScriptedBrainSubTask(ScriptedBrainTaskState&, std::uint32_t ped,
                                                  const ScriptedBrainTaskStore&, const ScriptedBrainTaskServices&); // 0x635A90
SA_CORE_API std::uint32_t NextScriptedBrainSubTask(ScriptedBrainTaskState&, std::uint32_t ped,
                                                 ScriptedBrainTaskStore&, const ScriptedBrainTaskServices&); // 0x6359C0
SA_CORE_API std::uint32_t ControlScriptedBrainSubTask(ScriptedBrainTaskState&, std::uint32_t ped,
                                                    const ScriptedBrainTaskStore&, const ScriptedBrainTaskServices&); // 0x635B60
} // namespace sa
