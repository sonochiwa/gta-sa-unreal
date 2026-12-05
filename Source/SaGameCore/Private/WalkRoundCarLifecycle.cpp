// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), src/Game/Task/TaskCollisionResponse.{cpp,h},
// revision b9840f3f9d4783aeb12f178732f70dabe4159495. Proof: walk_round_car_lifecycle.ru.md.
#include "WalkRoundCarLifecycle.h"
#include <bit>

namespace sa {
namespace {
std::int32_t MoveByte(std::int32_t value) {
    return std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(value));
}
std::int32_t ForceNibble(std::int32_t value) {
    const auto nibble=static_cast<std::uint32_t>(value)&15u;
    return nibble>=8u?static_cast<std::int32_t>(nibble)-16:static_cast<std::int32_t>(nibble);
}
}
std::int32_t WalkRoundCarType() { return 508; } // 0x654280
void InitializeWalkRoundCar(WalkRoundCar& task,std::int32_t move,const Vector3& target,std::int32_t vehicle,
    bool goingForDoor,std::int32_t force,const WalkRoundCarLifecycleServices& services) { // 0x6541B0, Clone dependency
    task.parentTask=0;task.childTask=0;task.subTask=WalkRoundCar::SubTask::None;task.moveState=MoveByte(move);task.goingForDoor=goingForDoor;
    task.firstSubTaskNeedsCreating=false;task.forceDirection=ForceNibble(force);task.target=target;task.vehicle=vehicle;
    task.timerStart=0;task.timerInterval=0;task.timerStarted=false;task.timerStopped=false;task.enterCarStartTime=-1;
    task.routeStoragePresent=false;
    if (task.vehicle!=-1) { services.registerReference(task); }
    task.routeStoragePresent=services.allocateRoute?services.allocateRoute(task):true;
    if (task.routeStoragePresent) { task.route.count=0; }
}
void SetWalkRoundCarVehicle(WalkRoundCar& task,std::int32_t vehicle,std::int32_t force,
    const WalkRoundCarLifecycleServices& services) { // 0x654290
    if (task.vehicle!=-1) { services.cleanReference(task); }
    task.vehicle=vehicle;services.registerReference(task);
    task.forceDirection=ForceNibble(force);task.firstSubTaskNeedsCreating=true;task.route.count=0;
}
bool WalkRoundCarGoingForDoor(const WalkRoundCar& task,bool bigVehicle) { // 0x654720
    return task.goingForDoor && task.vehicle!=-1 && bigVehicle;
}
WalkRoundCar* CloneWalkRoundCar(const WalkRoundCar& source,const WalkRoundCarLifecycleServices& services) { // 0x655B00
    auto* clone=services.allocateTask();
    if (clone) { InitializeWalkRoundCar(*clone,source.moveState,source.target,source.vehicle,source.goingForDoor,
        source.forceDirection,services); }
    return clone;
}
void DestroyWalkRoundCar(WalkRoundCar& task,const WalkRoundCarLifecycleServices& services) { // 0x656B00
    if (task.vehicle!=-1) { services.cleanReference(task); }
    if (task.routeStoragePresent) {
        if (services.releaseRoute) { services.releaseRoute(task); }
        task.routeStoragePresent=false;
    }
    if (task.childTask) { services.destroyChild(task); }
    task.childTask=0;
}
std::uint32_t CreateWalkRoundCarRouteTask(WalkRoundCar& task,const WalkRoundCarLifecycleServices& services) { // 0x6542E0
    if (!task.route.count) { return 0; }
    const auto child=services.allocateFollowRoute();
    if (!child) { return 0; }
    services.initializeFollowRoute(child,{MoveByte(task.moveState),task.route,0,services.targetRadius,0.f,true,false,false});
    return child;
}
std::uint32_t NextWalkRoundCarTask(WalkRoundCar& task,std::int32_t type,
    const WalkRoundCarLifecycleServices& services) { // 0x656B70
    return type==902?CreateWalkRoundCarRouteTask(task,services):0;
}
float WalkRoundCar::ComputeRoute(const Vector3& ped,const pedgeometry::Entity& car,bool bigCar,
    const pedgeometry::LineOfSight& lineOfSight) { // 0x657B80
    return bigCar?ComputeRouteRoundBigCar(ped,car,lineOfSight):ComputeRouteRoundSmallCar(ped,car,lineOfSight);
}
}
