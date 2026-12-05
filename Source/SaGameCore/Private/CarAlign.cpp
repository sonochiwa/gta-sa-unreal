// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskCarAccessories.h/.cpp (GPL-3.0). Also consulted gta-reversed
// @7beed6d04dc4a113dcce06e096c1d432882896de, TaskSimpleCarAlign.cpp.
// Native FixHeading subtracts APrime twice; reversed's single subtraction is not used.
#include "CarAlign.h"
#include "PedPhysicsInternal.h"
#include "PlayerControl.h"

namespace sa {
void InitializeCarAlign(CarAlignTask& task, std::optional<std::uint32_t> vehicle, const Vector3& position,
    std::int32_t door, std::optional<std::uint32_t> utility, const CarAlignServices& services) { // 0x645B40
    task.targetVehicle = vehicle;
    task.targetDoorPosition = position;
    task.door = door;
    task.lineUpUtility = utility;
    task.finished = false;
    task.animation = nullptr;
    if (task.targetVehicle) services.registerReference(task);
}
std::int32_t CarAlignTaskType() { return 801; } // 0x645BD0
void DestroyCarAlign(CarAlignTask& task, const CarAlignServices& services) { // 0x645BE0
    if (task.targetVehicle) services.unregisterReference(task);
    if (task.animation) task.animation->SetFinishCallback(nullptr);
}
CarAlignTask* CloneCarAlign(const CarAlignTask& task, const CarAlignServices& services) { // 0x649930
    auto* copy = services.allocateTask();
    if (copy) InitializeCarAlign(*copy, task.targetVehicle, task.targetDoorPosition, task.door, task.lineUpUtility, services);
    return copy;
}
bool MakeCarAlignAbortable(CarAlignTask& task, std::int32_t priority) { // 0x645C50
    if (priority != 2) return false;
    if (task.animation) task.animation->blendDelta = -1000.0f;
    return true;
}
void FinishAnimCarAlign(CarAlignTask& task) { task.animation = nullptr; task.finished = true; } // 0x645E40
void FixCarAlignHeading(const CarAlignTask& task, CarAlignPed& ped, const CarAlignServices& services) { // 0x645CB0
    if (!task.targetVehicle) return;
    const auto& vehicle = services.vehicle(*task.targetVehicle).doorVehicle;
    if (vehicle.vehicleType != 0) return;
    Vector3 side = vehicle.matrix.right;
    if (task.door == car_door::LeftFront || task.door == car_door::LeftRear) {
        side.x = side.x * -1.0f; side.y = side.y * -1.0f; side.z = side.z * -1.0f;
    }
    using pedphys::Round24;
    // FMUL z, FMUL y, FADDP, FMUL x, FADDP. Keep the x87 exponent until the explicit stores.
    const double zy = Round24(Round24(static_cast<double>(side.z) * ped.forward.z) + Round24(static_cast<double>(side.y) * ped.forward.y));
    const double alpha = Round24(zy + Round24(static_cast<double>(side.x) * ped.forward.x));
    if (!(alpha > 0.0 && alpha < static_cast<double>(0.1f))) return;
    const float apx = static_cast<float>(Round24(static_cast<double>(side.x) * alpha));
    const float apy = static_cast<float>(Round24(static_cast<double>(side.y) * alpha));
    const float x = static_cast<float>(Round24(Round24(static_cast<double>(ped.forward.x) - apx) - apx));
    const float y = static_cast<float>(Round24(Round24(static_cast<double>(ped.forward.y) - apy) - apy));
    const float heading = LimitRadianAngle(GetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f));
    ped.aimingRotation = heading;
    ped.currentRotation = heading;
}
bool ProcessCarAlign(CarAlignTask& task, CarAlignPed& ped, const CarAlignServices& services) { // 0x64D6D0
    if (task.finished || !task.targetVehicle) return true;
    if (!task.animation) {
        FixCarAlignHeading(task, ped, services);
        // StartAnim 0x64AC00: real door-position geometry, clamp only negative height, strict >4.4.
        const auto& vehicle = services.vehicle(*task.targetVehicle);
        const auto doorPosition = GetPositionToOpenCarDoor(vehicle.doorVehicle, task.door);
        double height = pedphys::Round24(static_cast<double>(doorPosition.z) - ped.position.z);
        if (height < 0.0) height = 0.0;
        const bool left = task.door == car_door::LeftFront || task.door == car_door::LeftRear;
        const auto anim = (left ? 351 : 352) + (height > static_cast<double>(4.4f) ? 2 : 0);
        const auto group = VehicleAnimGroupForAnim(vehicle.animationGroup, anim);
        task.animation = services.blend(group, anim, 4.0f);
        task.animation->SetFinishCallback([&task](AnimBlendAssociation&) { FinishAnimCarAlign(task); });
    }
    return false;
}
}
