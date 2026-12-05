// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskCarAccessories.h/.cpp (GPL-3.0). Also consulted gta-reversed
// @7beed6d04dc4a113dcce06e096c1d432882896de, TaskSimpleCarShuffle.cpp and
// TaskSimpleCarSlowDragPedOut.cpp. Original callbacks, including null animation, win.
#include "CarShuffleDrag.h"

namespace sa {
namespace {
void Initialize(CarEntryAnimationState& task, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility) {
    task.targetVehicle = vehicle;
    task.door = door;
    task.lineUpUtility = utility;
    task.finished = false;
    task.animation = nullptr;
}
void Destroy(CarEntryAnimationState& task, const CarShuffleDragServices& services) {
    if (task.targetVehicle) services.unregisterReference(task);
    if (task.animation) task.animation->SetFinishCallback(nullptr);
}
void OpenDragDoor(CarSlowDragPedOutTask& task, std::optional<std::uint32_t> ped,
    const CarShuffleDragServices& services) {
    const auto vehicle = *task.targetVehicle;
    const auto anim = SlowDragPedOutAnim(task.door); // 0x648100, valid target-door domain
    const auto group = VehicleAnimGroupForAnim(services.vehicle(vehicle).animationGroup, anim);
    services.processOpenDoor(ped, vehicle, task.door, group, anim, 1.0f); // native CVehicle body: 0x6D56C0
}
std::int32_t DoorIndex(std::int32_t node) {
    switch (node) {
    case car_door::LeftFront: return CarDoorId::kLeftFront;
    case car_door::RightFront: return CarDoorId::kRightFront;
    case car_door::LeftRear: return CarDoorId::kLeftRear;
    case car_door::RightRear: return CarDoorId::kRightRear;
    default: return -1;
    }
}
}
void InitializeCarShuffle(CarShuffleTask& task, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, const CarShuffleDragServices& services) { // 0x646810
    Initialize(task, vehicle, door, utility);
    if (task.targetVehicle) services.registerReference(task);
}
void InitializeCarSlowDragPedOut(CarSlowDragPedOutTask& task, std::optional<std::uint32_t> vehicle,
    std::int32_t door, std::optional<std::uint32_t> utility, bool quit, const CarShuffleDragServices& services) { // 0x647FE0
    Initialize(task, vehicle, door, utility);
    task.quitAfterDragging = quit;
    if (task.targetVehicle) services.registerReference(task);
}
std::int32_t CarShuffleTaskType() { return 808; } // 0x646880
std::int32_t CarSlowDragPedOutTaskType() { return 820; } // 0x648060
void DestroyCarShuffle(CarShuffleTask& task, const CarShuffleDragServices& services) { Destroy(task, services); } // 0x646890
void DestroyCarSlowDragPedOut(CarSlowDragPedOutTask& task, const CarShuffleDragServices& services) { Destroy(task, services); } // 0x648070
CarShuffleTask* CloneCarShuffle(const CarShuffleTask& task, const CarShuffleDragServices& services) { // 0x649C40
    auto* copy = services.allocateShuffle();
    if (copy) InitializeCarShuffle(*copy, task.targetVehicle, task.door, task.lineUpUtility, services);
    return copy;
}
CarSlowDragPedOutTask* CloneCarSlowDragPedOut(const CarSlowDragPedOutTask& task, const CarShuffleDragServices& services) { // 0x649FD0
    auto* copy = services.allocateSlowDrag();
    if (copy) InitializeCarSlowDragPedOut(*copy, task.targetVehicle, task.door, task.lineUpUtility, task.quitAfterDragging, services);
    return copy;
}
bool MakeCarShuffleAbortable(CarShuffleTask& task, std::int32_t priority) { // 0x646900
    if (priority != 2) return false;
    if (task.animation) task.animation->blendDelta = -1000.0f;
    return true;
}
bool MakeCarSlowDragPedOutAbortable(CarSlowDragPedOutTask& task, std::optional<std::uint32_t> ped,
    std::int32_t priority, const CarShuffleDragServices& services) { // 0x64BFB0
    if (priority != 2) return false;
    if (task.animation) task.animation->blendDelta = -1000.0f;
    if (task.targetVehicle) OpenDragDoor(task, ped, services);
    return true;
}
void FinishAnimCarShuffle(CarShuffleTask& task) { // 0x646970
    if (task.animation) task.animation->blendDelta = -1000.0f;
    task.animation = nullptr;
    task.finished = true;
}
void FinishAnimCarSlowDragPedOut(CarSlowDragPedOutTask& task, const CarShuffleDragServices& services) { // 0x648180
    task.finished = true;
    task.animation = nullptr;
    if (task.targetVehicle) OpenDragDoor(task, std::nullopt, services);
    if (task.targetVehicle) {
        auto& vehicle = services.vehicle(*task.targetVehicle);
        if (vehicle.baseVehicleType == 0) {
            const auto door = DoorIndex(task.door);
            const auto status = vehicle.damage->GetDoorStatus(door);
            if (status == 0 || status == 2) vehicle.damage->SetDoorStatus(door, status + 1);
        }
    }
}
bool ProcessCarShuffle(CarShuffleTask& task, const CarShuffleDragServices& services) { // 0x64DC40
    if (task.finished || !task.targetVehicle) return true;
    if (!task.animation) {
        // StartAnim 0x64B3E0: original group selection and finish callback, only blending is a host service.
        const auto group = VehicleAnimGroupForAnim(services.vehicle(*task.targetVehicle).animationGroup, 0x174);
        task.animation = services.blend(group, 0x174, 1000.0f);
        task.animation->SetFinishCallback([&task](AnimBlendAssociation&) { FinishAnimCarShuffle(task); });
    }
    return false;
}
}
