#include "ScriptedBrainStore.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// TaskBasic.cpp/.h, Task.cpp and TaskTypes.cpp (GPL-3.0); verified against 1.0 US.
BrainTaskEntry::BrainTaskEntry()=default; // 0x62EC40
BrainTask ScriptedBrainStore::SetTask(BrainPed ped,BrainTask task) { // 0x635720
    BrainTaskEntry* free=nullptr;
    for (auto& entry:entries_) {
        if (!entry.ped && !free) { free=&entry; }
        if (entry.ped==ped) {
            if (entry.task) { services_.DestroyTask(entry.task); }
            entry.task=task;return task;
        }
    }
    if (free) {
        free->ped=ped;services_.RegisterPed(free->ped);
        if (free->task) { services_.DestroyTask(free->task); }
        free->task=task;return task;
    }
    if (task) { services_.DestroyTask(task); }
    return 0;
}
BrainTask ScriptedBrainStore::GetTask(BrainPed ped) const { // 0x6357C0
    for (const auto& entry:entries_) { if (entry.ped==ped) { return entry.task; } }
    return 0;
}
void ScriptedBrainStore::ClearEntry(BrainTaskEntry& entry) {
    if (entry.task) { services_.DestroyTask(entry.task); }
    entry.task=0;
    if (entry.ped) { services_.CleanPed(entry.ped);entry.ped=0; }
}
void ScriptedBrainStore::ClearTask(BrainTask task) { // 0x6357F0
    for (auto& entry:entries_) { if (entry.task==task) { ClearEntry(entry);return; } }
}
void ScriptedBrainStore::ClearPed(BrainPed ped) { // 0x635850
    for (auto& entry:entries_) { if (entry.ped==ped) { ClearEntry(entry);return; } }
}
void StopTaskTimer() {} // 0x421180
bool IsGoToTask(BrainTask task,const TaskTypeSource& source) { // 0x61A360
    return source.GetTaskType(task)==900 || source.GetTaskType(task)==926;
}
bool IsTaskHandle(BrainTask task,std::span<const TaskPoolSlot> slots) { // 0x61A4B0
    for (auto i=slots.size();i>0;--i) {
        const auto& slot=slots[i-1];
        if (slot.allocated && slot.handle && slot.handle==task) { return true; }
    }
    return false;
}
TaskCategoryFlags IsKillPedTask(BrainTask task,const TaskTypeSource& source) { // 0x6985E0
    const auto type=source.GetTaskType(task);return {type>=1019 && type<=1021,false};
}
TaskCategoryFlags IsFollowPedTask(BrainTask) { return {}; } // 0x698610
std::uint8_t ComputeTaskCategory(BrainTask task,const TaskTypeSource& source) { // 0x698680
    std::uint8_t category=1;
    if (IsKillPedTask(task,source).ped) { category=4; }
    // The executable calls IsKillPedTask three times, even for the nominal follow/flee arms.
    if (IsKillPedTask(task,source).ped) { category=2; }
    if (IsKillPedTask(task,source).ped) { category=4; }
    return category;
}
}
