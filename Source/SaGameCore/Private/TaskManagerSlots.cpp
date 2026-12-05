#include "TaskManagerSlotsInternal.h"

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskManager.cpp (GPL-3.0). Existing task-tree helpers are reused.
namespace sa::jumptask {

TaskManagerSlots::TaskManagerSlots(Context& context) : context_(context) {}
TaskManagerSlots::~TaskManagerSlots() { Flush(); }

void TaskManagerSlots::Destroy(std::unique_ptr<Task>& task) {
    // The slot remains observable until the destructor and deallocation return.
    // reset() would clear it before deleting, unlike the executable.
    delete task.get();
    (void)task.release();
}

Task* TaskManagerSlots::FindTaskByType(std::int32_t priority, std::int32_t type) const {
    Task* result = nullptr;
    Task* task = primary[priority].get();
    while (task && !result) {
        if (task->Type() == type) result = task;
        task = task->GetSubTask(); // also queried on a matching task
    }
    return result;
}

Task* TaskManagerSlots::GetTaskSecondary(std::int32_t slot) const { return secondary[slot].get(); }
bool TaskManagerSlots::HasTaskSecondary(const Task* task) const {
    for (const auto& slot : secondary) if (slot.get() == task) return true;
    return false;
}

void TaskManagerSlots::Flush() {
    for (auto& task : primary) Destroy(task);
    for (auto& task : secondary) Destroy(task);
}

void TaskManagerSlots::FlushImmediately() {
    for (auto& task : primary) {
        if (task && task->MakeAbortable(context_, kAbortImmediate, nullptr)) Destroy(task);
    }
    for (auto& task : secondary) {
        if (task && task->MakeAbortable(context_, kAbortImmediate, nullptr)) Destroy(task);
    }
}

void TaskManagerSlots::StopTimers(const Event* event) {
    for (auto& task : primary) if (task) task->StopTimer(event);
}

Task* TaskManagerSlots::GetLastTaskOf(std::int32_t priority) const { return LastOf(primary[priority].get()); }

void TaskManagerSlots::SetTaskSecondary(Task* task, std::int32_t slot) {
    if (secondary[slot].get() == task) return;
    Destroy(secondary[slot]);
    secondary[slot].reset(task);
    AddSubTasks(task, context_);
    if (secondary[slot] && !LastOf(secondary[slot].get())->IsSimple()) Destroy(secondary[slot]);
}

void TaskManagerSlots::ClearTaskEventResponse() {
    if (primary[1]) Destroy(primary[1]);
    else if (primary[2]) Destroy(primary[2]);
}
}
