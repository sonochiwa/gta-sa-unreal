// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Task/TaskCar.{cpp,h}.
// Source revision and proof: docs/notes/leave_car_wander.ru.md.
#include "LeaveCarWander.h"
namespace sa {
void InitializeLeaveCarWander(LeaveCarWanderState& state,const LeaveCarWanderConfig& config,const LeaveCarWanderServices& s) { // 0x63BDD0
    state={0,0,config};
    if (state.config.vehicle) { s.registerReference(state.config.vehicle); }
}
void DestroyLeaveCarWander(LeaveCarWanderState& state,const LeaveCarWanderServices& s) { // 0x63BE50, 0x61A3D0
    if (state.config.vehicle) { s.cleanReference(state.config.vehicle); }
    if (state.subTask) { s.deleteTask(state.subTask); }
    state.subTask=0;
}
LeaveCarWanderState* CloneLeaveCarWander(const LeaveCarWanderState& state,const LeaveCarWanderServices& s) { // 0x63DAD0
    auto* copy=s.allocateSelf();
    if (copy) { InitializeLeaveCarWander(*copy,state.config,s); }
    return copy;
}
std::int32_t LeaveCarWanderType() { return 707; } // 0x63BE40
std::uint32_t ControlLeaveCarWander(const LeaveCarWanderState& state) { return state.subTask; } // 0x63BEB0
std::uint32_t CreateLeaveCarWanderSubTask(const LeaveCarWanderState& state,std::int32_t type,const LeaveCarWanderServices& s) { // 0x63BEC0
    if (type==704) { return s.createLeave(state.config,false); }
    if (type==200) { return s.createNone(); }
    return 0;
}
std::uint32_t FirstLeaveCarWanderSubTask(const LeaveCarWanderState& state,bool inVehicle,const LeaveCarWanderServices& s) { // 0x642340
    return CreateLeaveCarWanderSubTask(state,inVehicle?704:200,s);
}
std::uint32_t NextLeaveCarWanderSubTask(const LeaveCarWanderState& state,std::uint32_t ped,std::uint32_t defaultTask,const LeaveCarWanderServices& s) { // 0x6422C0
    const auto type=s.taskType(state.subTask);
    if (type==200 || type==704) {
        if (!defaultTask || s.taskType(defaultTask)!=912) {
            const auto wander=s.createWander(ped);
            s.setDefault(ped,wander,4,false);
        }
    }
    return 0;
}
}
