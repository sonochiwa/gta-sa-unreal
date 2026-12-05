#include "BusAreaWaitTasks.h"
#include "AreaCodesWaitInternal.h"
#include "PedPhysicsInternal.h"

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskBasic.cpp/.h (GPL-3.0); verified against GTA SA 1.0 US.
namespace sa {
WaitForBusTask::WaitForBusTask()=default; // 0x632A50
WaitForBusTask::~WaitForBusTask()=default; // 0x632A90
std::int32_t WaitForBusTask::GetTaskType() { return 238; } // 0x632A70
bool WaitForBusTask::MakeAbortable(std::int32_t) { return true; } // 0x632A80
std::unique_ptr<WaitForBusTask> WaitForBusTask::Clone(bool allocationAvailable) const { // 0x636AD0
    return allocationAvailable ? std::make_unique<WaitForBusTask>() : nullptr;
}
bool WaitForBusTask::ProcessPed(const std::array<BusWaitVehicle,16>& nearby) { // 0x632AA0
    const double threshold=0.005f;
    const auto limit=pedphys::Round24(threshold*threshold);
    for (const auto& vehicle:nearby) {
        if (!vehicle.handle || !vehicle.isBus) { continue; }
        const double x=vehicle.speed.x,y=vehicle.speed.y,z=vehicle.speed.z;
        const auto speedSquared=pedphys::Round24(pedphys::Round24(pedphys::Round24(x*x)+pedphys::Round24(y*y))+pedphys::Round24(z*z));
        if (speedSquared<limit && static_cast<std::int32_t>(vehicle.passengers)<static_cast<std::int32_t>(vehicle.capacity)-1) {
            bus=vehicle.handle;return true;
        }
    }
    return false;
}
}
namespace sa::jumptask {
AreaCodesWait::AreaCodesWait(AreaWaitReferences& references,std::uint32_t target): // 0x635540
    standStill(1000,true,false,8.0f),references_(references),target_(target) {
    if (target_) { references_.Register(target_); }
}
AreaCodesWait::~AreaCodesWait() { if (target_) { references_.Clean(target_); } } // 0x6355E0
std::int32_t AreaCodesWait::Type() { return 1307; } // 0x6355C0
bool AreaCodesWait::MakeAbortable(std::int32_t priority) { return priority==2; } // 0x6355D0
std::unique_ptr<AreaCodesWait> AreaCodesWait::Clone(bool allocationAvailable) const { // 0x637190
    return allocationAvailable ? std::make_unique<AreaCodesWait>(references_,target_) : nullptr;
}
bool AreaCodesWait::ProcessPed(Context& c,std::uint8_t ownArea,std::uint8_t targetArea,std::int32_t enterExitState) { // 0x635640
    if (!target_) { return true; }
    if (enterExitState==0 && ownArea==targetArea) { return true; }
    if ((c.ped.pedFlags[0]&PedFlag::kInVehicle)!=0) { return false; }
    return standStill.ProcessPed(c);
}
}
