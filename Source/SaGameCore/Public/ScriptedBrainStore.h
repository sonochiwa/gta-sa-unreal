#pragma once
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <span>

namespace sa {
using BrainPed=std::uint32_t;
using BrainTask=std::uint32_t; // zero is null; these are handles, never native pointers
struct SA_CORE_API BrainTaskEntry {
    BrainPed ped{};
    BrainTask task{};
    BrainTaskEntry(); // 0x62EC40
};
class SA_CORE_API BrainTaskServices {
public:
    virtual ~BrainTaskServices()=default;
    virtual void RegisterPed(BrainPed& slot)=0;
    virtual void CleanPed(BrainPed& slot)=0;
    virtual void DestroyTask(BrainTask)=0;
};
// Services outlive this fixed-address store; entity removal clears registered ped
// slots but leaves tasks owned. Callbacks do not throw or mutate/reenter the store.
// No implicit destructor flush: the native entries have process lifetime. Clear
// owned tasks/references explicitly before destroying a host store.
class SA_CORE_API ScriptedBrainStore {
public:
    explicit ScriptedBrainStore(BrainTaskServices& services):services_(services) {}
    ScriptedBrainStore(const ScriptedBrainStore&)=delete;
    ScriptedBrainStore& operator=(const ScriptedBrainStore&)=delete;
    ScriptedBrainStore(ScriptedBrainStore&&)=delete;
    ScriptedBrainStore& operator=(ScriptedBrainStore&&)=delete;
    // Transfers ownership, even when full (the input task is then destroyed).
    // Do not pass an already-owned task: native replacement would delete it first.
    BrainTask SetTask(BrainPed,BrainTask); // 0x635720
    BrainTask GetTask(BrainPed) const; // 0x6357C0
    void ClearTask(BrainTask); // 0x6357F0: first matching entry, including null
    void ClearPed(BrainPed); // 0x635850: first matching entry, including null
    const std::array<BrainTaskEntry,48>& Entries() const { return entries_; }
private:
    void ClearEntry(BrainTaskEntry&);
    BrainTaskServices& services_;
    std::array<BrainTaskEntry,48> entries_;
};
class SA_CORE_API TaskTypeSource {
public:
    virtual ~TaskTypeSource()=default;
    virtual std::int32_t GetTaskType(BrainTask) const=0;
};
struct TaskCategoryFlags { bool ped{},player{}; };
SA_CORE_API void StopTaskTimer(); // 0x421180: base no-op
SA_CORE_API bool IsGoToTask(BrainTask,const TaskTypeSource&); // 0x61A360: nonnull task required
struct TaskPoolSlot { BrainTask handle{};bool allocated{}; };
// Adapter supplies every native pool slot, with explicit identities and allocation state.
SA_CORE_API bool IsTaskHandle(BrainTask,std::span<const TaskPoolSlot>); // 0x61A4B0
SA_CORE_API TaskCategoryFlags IsKillPedTask(BrainTask,const TaskTypeSource&); // 0x6985E0: nonnull required
SA_CORE_API TaskCategoryFlags IsFollowPedTask(BrainTask); // 0x698610: does not dereference task
SA_CORE_API std::uint8_t ComputeTaskCategory(BrainTask,const TaskTypeSource&); // 0x698680: nonnull required
}
