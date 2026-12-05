#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include <functional>
#include <cstdint>
namespace sa {
struct LeaveCarFleeConfig {
    std::uint32_t vehicle{};
    Vector3 point{};
    std::int32_t door{},delay{};
    bool waitUntilSlowed{};
};
struct LeaveCarFleeState { std::uint32_t parent{},subTask{}; LeaveCarFleeConfig config; };
struct LeaveCarFleeTuning { float safeDistance{},goToRadius{}; std::int32_t fleeTime{}; };
struct LeaveCarFleeVehicle {
    bool present{};
    std::int32_t baseType{};
    Vector3 position{},forward{};
    float radius{}; // bound radius; a boat must have a valid matrix
};
enum class LeaveCarFleeKind : std::uint8_t { Leave, SmartFlee, GoTo };
struct LeaveCarFleeServices {
    std::function<void(std::uint32_t&)> registerReference,cleanReference;
    std::function<void(std::uint32_t)> deleteTask;
    std::function<LeaveCarFleeState*()> allocateSelf;
    std::function<std::uint32_t(LeaveCarFleeKind)> allocateTask;
    std::function<void(std::uint32_t,const LeaveCarFleeConfig&,bool)> initializeLeave;
    std::function<void(std::uint32_t,const Vector3&,bool,float,std::int32_t)> initializeFlee;
    std::function<void(std::uint32_t,std::int32_t,const Vector3&,float,bool,bool)> initializeGoTo;
    std::function<Vector3(std::uint32_t)> position;
    std::function<std::int32_t(std::uint32_t)> taskType;
    std::function<std::uint32_t(std::uint32_t)> createWander;
    std::function<void(std::uint32_t,std::uint32_t,std::int32_t,bool)> setDefault;
};
// Fresh stable storage; destroy exactly once before freeing. Reference slots must not move.
SA_CORE_API void InitializeLeaveCarFlee(LeaveCarFleeState&,const LeaveCarFleeConfig&,const LeaveCarFleeServices&); // 0x63BF90
SA_CORE_API void DestroyLeaveCarFlee(LeaveCarFleeState&,const LeaveCarFleeServices&); // 0x63C030
SA_CORE_API LeaveCarFleeState* CloneLeaveCarFlee(const LeaveCarFleeState&,const LeaveCarFleeServices&); // 0x63DB40
SA_CORE_API std::int32_t LeaveCarFleeType(); // 0x63C020
SA_CORE_API std::uint32_t ControlLeaveCarFlee(const LeaveCarFleeState&); // 0x63C090
// waitUntilSlowed=true requires a live target vehicle when SmartFlee allocation succeeds.
SA_CORE_API std::uint32_t CreateLeaveCarFleeSubTask(const LeaveCarFleeState&,std::int32_t,const LeaveCarFleeTuning&,const LeaveCarFleeServices&); // 0x63C0A0
SA_CORE_API std::uint32_t FirstLeaveCarFleeSubTask(const LeaveCarFleeState&,bool inVehicle,const LeaveCarFleeTuning&,const LeaveCarFleeServices&); // 0x6424C0
// Current subTask must exist. Caller installs the returned task and handles replacement ownership.
SA_CORE_API std::uint32_t NextLeaveCarFleeSubTask(LeaveCarFleeState&,std::uint32_t ped,const LeaveCarFleeVehicle&,const LeaveCarFleeTuning&,const LeaveCarFleeServices&); // 0x642390
}
