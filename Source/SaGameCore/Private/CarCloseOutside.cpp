// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskCarAccessories.h/.cpp (GPL-3.0). Also consulted gta-reversed
// @7beed6d04dc4a113dcce06e096c1d432882896de, TaskSimpleCarCloseDoorFromOutside.cpp.
// The native strict ground test, finish (not delete) callback and AddAnimation win over reversed.
#include "CarCloseOutside.h"
#include "PedPhysicsInternal.h"

namespace sa {
namespace {
std::int32_t DoorIndex(std::int32_t node) {
    switch (node) {
    case 8: return CarDoorId::kRightFront;
    case 9: return CarDoorId::kRightRear;
    case 10: return CarDoorId::kLeftFront;
    case 11: return CarDoorId::kLeftRear;
    default: return -1;
    }
}
void ProcessDoor(const CarCloseOutsideTask& task, std::uint32_t ped, float time, const CarCloseOutsideServices& services) {
    const auto id = ComputeCarCloseOutsideAnim(task, services);
    services.processOpenDoor(ped, *task.targetVehicle, task.door, id.group, id.anim, time);
}
}
void InitializeCarCloseOutside(CarCloseOutsideTask& task, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, const CarCloseOutsideServices& services) { // 0x6464F0
    task = {vehicle, door, utility, false, nullptr};
    if (task.targetVehicle) services.registerReference(task);
}
std::int32_t CarCloseOutsideTaskType() { return 806; } // 0x646560
void DestroyCarCloseOutside(CarCloseOutsideTask& task, const CarCloseOutsideServices& services) { // 0x646570
    if (task.targetVehicle) services.unregisterReference(task);
    if (task.animation) task.animation->SetFinishCallback(nullptr);
}
CarCloseOutsideTask* CloneCarCloseOutside(const CarCloseOutsideTask& task, const CarCloseOutsideServices& services) { // 0x649B60
    auto* copy = services.allocateTask();
    if (copy) InitializeCarCloseOutside(*copy, task.targetVehicle, task.door, task.lineUpUtility, services);
    return copy;
}
CarCloseOutsideAnim ComputeCarCloseOutsideAnim(const CarCloseOutsideTask& task, const CarCloseOutsideServices& services) { // 0x646600
    const auto anim = (task.door == 8 ? 381 : task.door == 9 ? 383 : task.door == 10 ? 380 : 382);
    return {VehicleAnimGroupForAnim(services.vehicle(*task.targetVehicle).animationGroup, anim), anim};
}
bool MakeCarCloseOutsideAbortable(CarCloseOutsideTask& task, std::uint32_t ped, std::int32_t priority,
    const CarCloseOutsideServices& services) { // 0x64B020
    if (priority != 2) return false;
    if (task.animation) task.animation->blendDelta = -1000.0f;
    if (task.targetVehicle) ProcessDoor(task, ped, 1.0f, services);
    return true;
}
void FinishAnimCarCloseOutside(CarCloseOutsideTask& task) { task.animation = nullptr; task.finished = true; } // 0x646680
void StartCarCloseOutsideAnim(CarCloseOutsideTask& task, const CarCloseOutsidePed& ped,
    const CarCloseOutsideServices& services) { // 0x64B080
    Vector3 road = ped.position;
    services.findZCoorForPed(road);
    if (road.z < pedphys::Round24(static_cast<double>(ped.position.z) - 1.0)) {
        task.finished = true;
        return;
    }
    auto& vehicle = services.vehicle(*task.targetVehicle);
    vehicle.staticFrames = 0;
    vehicle.moveSpeed.x = vehicle.moveSpeed.x + 0.001f;
    vehicle.moveSpeed.y = vehicle.moveSpeed.y + 0.001f;
    vehicle.moveSpeed.z = vehicle.moveSpeed.z + 0.001f;
    vehicle.turnSpeed.x = vehicle.turnSpeed.x + 0.001f;
    vehicle.turnSpeed.y = vehicle.turnSpeed.y + 0.001f;
    vehicle.turnSpeed.z = vehicle.turnSpeed.z + 0.001f;
    if (ped.pedType == 0 || ped.pedType == 1) {
        const auto& pad = ped.pad;
        const auto& input = pad.newState;
        const bool engineFire = vehicle.baseVehicleType == 0 && vehicle.damage->GetEngineStatus() >= 225;
        if ((pad.disablePlayerControls == 0 && vehicle.doorLock != 6 &&
            (pad.GetTarget() || input.leftStickX || input.leftStickY || input.dPadUp || input.dPadDown || input.dPadLeft || input.dPadRight)) || vehicle.onFire || engineFire) {
            if (vehicle.baseVehicleType == 0) {
                const auto door = DoorIndex(task.door);
                const auto status = vehicle.damage->GetDoorStatus(door);
                if (status == 0 || status == 2) vehicle.damage->SetDoorStatus(door, status + 1);
            }
            task.finished = true;
            return;
        }
    }
    const auto id = ComputeCarCloseOutsideAnim(task, services);
    task.animation = services.addAnimation(id.group, id.anim);
    task.animation->SetFinishCallback([&task](AnimBlendAssociation&) { FinishAnimCarCloseOutside(task); });
}
bool ProcessCarCloseOutside(CarCloseOutsideTask& task, const CarCloseOutsidePed& ped,
    const CarCloseOutsideServices& services) { // 0x64DA90
    if (task.finished || !task.targetVehicle) return true;
    if ((services.vehicle(*task.targetVehicle).animationGroup.specialFlags & 1u) != 0) return true;
    if (!task.animation) {
        StartCarCloseOutsideAnim(task, ped, services);
        if (!task.animation) return true;
    }
    ProcessDoor(task, ped.handle, task.animation->currentTime, services);
    return false;
}
}
