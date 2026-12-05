#pragma once
#include "SaCoreExport.h"
#include <cstdint>
#include <functional>
namespace sa {
struct LeaveCarWanderConfig { std::uint32_t vehicle{}; std::int32_t door{},delay{}; bool sensible{}; };
struct LeaveCarWanderState { std::uint32_t parent{},subTask{}; LeaveCarWanderConfig config; };
struct LeaveCarWanderServices {
    std::function<void(std::uint32_t&)> registerReference,cleanReference;
    std::function<void(std::uint32_t)> deleteTask;
    std::function<LeaveCarWanderState*()> allocateSelf;
    std::function<std::uint32_t(const LeaveCarWanderConfig&,bool)> createLeave;
    std::function<std::uint32_t()> createNone;
    std::function<std::int32_t(std::uint32_t)> taskType;
    std::function<std::uint32_t(std::uint32_t)> createWander;
    std::function<void(std::uint32_t,std::uint32_t,std::int32_t,bool)> setDefault;
};
// Fresh stable storage; destroy once before freeing. Factories may return null handles.
SA_CORE_API void InitializeLeaveCarWander(LeaveCarWanderState&,const LeaveCarWanderConfig&,const LeaveCarWanderServices&); // 0x63BDD0
SA_CORE_API void DestroyLeaveCarWander(LeaveCarWanderState&,const LeaveCarWanderServices&); // 0x63BE50
SA_CORE_API LeaveCarWanderState* CloneLeaveCarWander(const LeaveCarWanderState&,const LeaveCarWanderServices&); // 0x63DAD0
SA_CORE_API std::int32_t LeaveCarWanderType(); // 0x63BE40
SA_CORE_API std::uint32_t ControlLeaveCarWander(const LeaveCarWanderState&); // 0x63BEB0
SA_CORE_API std::uint32_t CreateLeaveCarWanderSubTask(const LeaveCarWanderState&,std::int32_t type,const LeaveCarWanderServices&); // 0x63BEC0
SA_CORE_API std::uint32_t FirstLeaveCarWanderSubTask(const LeaveCarWanderState&,bool inVehicle,const LeaveCarWanderServices&); // 0x642340
// Current subTask must exist. defaultTask is the ped intelligence's default-slot snapshot.
// Caller installs the returned subtask; Next does not change state.subTask itself.
SA_CORE_API std::uint32_t NextLeaveCarWanderSubTask(const LeaveCarWanderState&,std::uint32_t ped,std::uint32_t defaultTask,const LeaveCarWanderServices&); // 0x6422C0
}
