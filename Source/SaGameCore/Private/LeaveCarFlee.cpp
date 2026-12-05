// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Task/TaskCar.{cpp,h}.
// Source revision and proof: docs/notes/leave_car_flee.ru.md.
#include "LeaveCarFlee.h"
#include "PedPhysicsInternal.h"
namespace sa {
void InitializeLeaveCarFlee(LeaveCarFleeState& state,const LeaveCarFleeConfig& config,const LeaveCarFleeServices& s) { // 0x63BF90
    state={0,0,config};
    if (state.config.vehicle) { s.registerReference(state.config.vehicle); }
}
void DestroyLeaveCarFlee(LeaveCarFleeState& state,const LeaveCarFleeServices& s) { // 0x63C030, 0x61A3D0
    if (state.config.vehicle) { s.cleanReference(state.config.vehicle); }
    if (state.subTask) { s.deleteTask(state.subTask); }
    state.subTask=0;
}
LeaveCarFleeState* CloneLeaveCarFlee(const LeaveCarFleeState& state,const LeaveCarFleeServices& s) { // 0x63DB40
    auto* copy=s.allocateSelf();
    if (copy) { auto config=state.config;config.waitUntilSlowed=false;InitializeLeaveCarFlee(*copy,config,s); }
    return copy;
}
std::int32_t LeaveCarFleeType() { return 706; } // 0x63C020
std::uint32_t ControlLeaveCarFlee(const LeaveCarFleeState& state) { return state.subTask; } // 0x63C090
std::uint32_t CreateLeaveCarFleeSubTask(const LeaveCarFleeState& state,std::int32_t type,const LeaveCarFleeTuning& tuning,const LeaveCarFleeServices& s) { // 0x63C0A0
    if (type==704) {
        const auto task=s.allocateTask(LeaveCarFleeKind::Leave);
        if (task) { s.initializeLeave(task,state.config,true); }
        return task;
    }
    if (type==910) {
        const auto task=s.allocateTask(LeaveCarFleeKind::SmartFlee);
        if (task) {
            const auto point=state.config.waitUntilSlowed?s.position(state.config.vehicle):state.config.point;
            s.initializeFlee(task,point,false,tuning.safeDistance,tuning.fleeTime);
        }
        return task;
    }
    if (type==900) {
        const auto task=s.allocateTask(LeaveCarFleeKind::GoTo);
        if (task) { s.initializeGoTo(task,6,state.config.point,tuning.goToRadius,false,false); }
        return task;
    }
    return 0;
}
std::uint32_t FirstLeaveCarFleeSubTask(const LeaveCarFleeState& state,bool inVehicle,const LeaveCarFleeTuning& tuning,const LeaveCarFleeServices& s) { // 0x6424C0
    return CreateLeaveCarFleeSubTask(state,inVehicle?704:910,tuning,s);
}
std::uint32_t NextLeaveCarFleeSubTask(LeaveCarFleeState& state,std::uint32_t ped,const LeaveCarFleeVehicle& vehicle,const LeaveCarFleeTuning& tuning,const LeaveCarFleeServices& s) { // 0x642390
    switch (s.taskType(state.subTask)) {
    case 704:
        if (vehicle.present && vehicle.baseType==5) {
            using pedphys::Round24;
            const double scale=Round24(static_cast<double>(vehicle.radius)*-2.0f);
            const float x=static_cast<float>(Round24(static_cast<double>(vehicle.forward.x)*scale));
            const float y=static_cast<float>(Round24(static_cast<double>(vehicle.forward.y)*scale));
            const double z=Round24(static_cast<double>(vehicle.forward.z)*scale);
            state.config.point={static_cast<float>(Round24(static_cast<double>(x)+vehicle.position.x)),
                                static_cast<float>(Round24(static_cast<double>(y)+vehicle.position.y)),
                                static_cast<float>(Round24(z+vehicle.position.z))};
            return CreateLeaveCarFleeSubTask(state,900,tuning,s);
        }
        return CreateLeaveCarFleeSubTask(state,910,tuning,s);
    case 900: return CreateLeaveCarFleeSubTask(state,910,tuning,s);
    case 910: {
        const auto task=CreateLeaveCarFleeSubTask(state,1302,tuning,s);
        const auto wander=s.createWander(ped);s.setDefault(ped,wander,4,false);return task;
    }
    default: return 0;
    }
}
}
