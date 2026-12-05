#pragma once

#include "PedJumpInternal.h"
#include <array>

namespace sa::jumptask {

// Slot ownership/queries, not ManageTasks or the complete event dispatcher.
// The Context (and its ped) outlives the manager; slot indexes must be valid.
struct TaskManagerSlots {
    explicit TaskManagerSlots(Context& context); // 0x6816A0
    ~TaskManagerSlots(); // 0x6816D0
    TaskManagerSlots(const TaskManagerSlots&) = delete;
    TaskManagerSlots& operator=(const TaskManagerSlots&) = delete;
    Task* FindTaskByType(std::int32_t priority, std::int32_t type) const; // 0x6817D0
    Task* GetTaskSecondary(std::int32_t slot) const; // 0x681810
    bool HasTaskSecondary(const Task* task) const; // 0x681820: nullptr matches empty slot
    void Flush(); // 0x681850
    void FlushImmediately(); // 0x6818A0: keep tasks refusing immediate abort
    void StopTimers(const Event* event); // 0x6819A0: primary roots only
    Task* GetLastTaskOf(std::int32_t priority) const; // 0x681A00, shared LastOf 0x681970
    // Raw pointer transfers ownership unless already installed at this exact slot.
    void SetTaskSecondary(Task* task, std::int32_t slot); // 0x681B60
    void ClearTaskEventResponse(); // 0x681BD0: temporary (1) before non-temporary (2)
    std::array<std::unique_ptr<Task>, 5> primary;
    std::array<std::unique_ptr<Task>, 6> secondary;
private:
    static void Destroy(std::unique_ptr<Task>& task);
    Context& context_;
};
}
