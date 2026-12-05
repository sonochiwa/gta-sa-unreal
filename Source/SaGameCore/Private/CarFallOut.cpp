// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), src/Game/Task/TaskCarAccessories.{cpp,h}
// and TaskCarUtils.cpp, revision b9840f3f9d4783aeb12f178732f70dabe4159495.
// Addresses, contracts and proof: docs/notes/car_fall_out.ru.md.
#include "CarFallOut.h"
#include "CarJack.h"

namespace sa {
void InitializeCarFallOut(CarFallOutTask& task,std::uint32_t vehicle,std::int32_t door,
    std::uint32_t utility,const CarFallOutServices& services) { // 0x648D60
    task={};task.vehicle=vehicle;task.door=door;task.utility=utility;
    if (task.vehicle) { services.registerReference(task); }
}
std::int32_t CarFallOutType() { return 834; } // 0x648DD0
void DestroyCarFallOut(CarFallOutTask& task,const CarFallOutServices& services) { // 0x648DE0
    if (task.vehicle) { services.cleanReference(task); }
    // The original leaves the association's finish callback attached.
}
CarFallOutTask* CloneCarFallOut(const CarFallOutTask& source,const CarFallOutServices& services) { // 0x64A280
    auto* clone=services.allocateTask();
    if (clone) { InitializeCarFallOut(*clone,source.vehicle,source.door,source.utility,services); }
    return clone;
}
bool PositionCarFallOutPed(CarFallOutTask& task,std::uint32_t ped,const CarFallOutServices& services) { // 0x648E40
    if (task.vehicle) {
        if (!task.finished && (!task.animation || task.animation->blendAmount==0.f)) { services.positionInCar(ped); }
        else { services.lineUp(task.utility,ped,task.vehicle,task.animation); }
    }
    return true;
}
CarFallOutAnim ComputeCarFallOutAnim(const CarFallOutTask& task,const CarFallOutServices& services) { // 0x648E90
    const auto id=task.door==10 || task.door==11?387:388;
    return {VehicleAnimGroupForAnim(services.vehicle(task.vehicle).animationGroup,id),id};
}
void FinishCarFallOut(CarFallOutTask& task,const CarFallOutServices& services) { // 0x648EE0
    task.finished=1;task.animation=nullptr;
    if (!task.vehicle) { return; }
    auto& vehicle=services.vehicle(task.vehicle);
    if (vehicle.baseType!=0) { return; }
    const auto door=task.door==10?2:task.door==8?3:task.door==11?4:task.door==9?5:-1;
    const auto status=vehicle.damage.GetDoorStatus(door);
    if (status==0 || status==2) { vehicle.damage.SetDoorStatus(door,status+1u); }
}
bool AbortCarFallOut(CarFallOutTask& task,std::uint32_t ped,std::int32_t priority,
    const CarFallOutServices& services) { // 0x64CC60
    if (priority!=2) { return false; }
    if (task.animation) {
        task.animation->blendDelta=-1000.f;
        task.animation->SetFinishCallback({});
        task.animation=nullptr;
    }
    if (task.vehicle) {
        const auto anim=ComputeCarFallOutAnim(task,services);
        services.openDoor(task.vehicle,ped,task.door,anim.group,anim.id,1.f);
    }
    return true;
}
void RemoveCarSitAnimations(std::uint32_t ped,const CarFallOutServices& services) { // 0x64F680
    for (auto& association:services.clump(ped).associations) {
        if ((association.flags&0x1000u)!=0) {
            association.flags|=kAnimBlendAutoRemove;association.blendDelta=-1000.f;
        }
    }
    services.blend(ped,services.motionGroup(ped),3,1000.f);
}
void StartCarFallOutAnim(CarFallOutTask& task,std::uint32_t ped,const CarFallOutServices& services) { // 0x64CCE0
    RemoveCarSitAnimations(ped,services);
    const auto anim=ComputeCarFallOutAnim(task,services);
    task.animation=services.blend(ped,anim.group,anim.id,1000.f);
    task.animation->SetFinishCallback([&task,&services](AnimBlendAssociation&) { FinishCarFallOut(task,services); });
}
bool ProcessCarFallOut(CarFallOutTask& task,std::uint32_t ped,const CarFallOutServices& services) { // 0x64E2C0
    if (!task.vehicle || task.finished) { return true; }
    if (!task.animation) { StartCarFallOutAnim(task,ped,services);return false; }
    if (services.inVehicle(ped)) {
        const auto anim=ComputeCarFallOutAnim(task,services);
        services.openDoor(task.vehicle,ped,task.door,anim.group,anim.id,task.animation->currentTime);
        return false;
    }
    return true;
}
}
