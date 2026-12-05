// Adapted from Almamu/gtasa-pc-matching, TaskCarAccessories.cpp, GPL-3.0,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "LockedCarDoorTaskInternal.h"

#include "CarJack.h"

#include <new>

namespace sa::jumptask {

LockedCarDoor::LockedCarDoor(LockedCarDoorServices& services, std::uint32_t vehicle,
                             std::int32_t door, LineUpPedWithCar* utility)
    : services(services), vehicle(vehicle), door(door), utility(utility) {
    if (vehicle) services.RegisterVehicle(this->vehicle);
}

LockedCarDoor::~LockedCarDoor() {
    if (vehicle) services.CleanupVehicle(vehicle);
    if (anim) anim->SetFinishCallback(nullptr);
}

std::unique_ptr<LockedCarDoor> LockedCarDoor::Clone() const {
    return std::unique_ptr<LockedCarDoor>(new (std::nothrow) LockedCarDoor(services, vehicle, door, utility));
}

bool LockedCarDoor::MakeAbortable(Context&, int priority, const Event*) {
    if (priority != kAbortImmediate) return false;
    if (anim) anim->blendDelta = -1000.0f;
    return true;
}

bool LockedCarDoor::ProcessPed(Context& c) {
    if (finished || !vehicle) return true;
    if (!anim) StartAnim(c);
    return false;
}

bool LockedCarDoor::SetPedPosition(Context& c) {
    services.LineUp(c, utility, vehicle, anim);
    return true;
}

void LockedCarDoor::StartAnim(Context& c) {
    const std::int32_t id = door == 10 || door == 11 ? 389 : 390;
    const auto group = VehicleAnimGroupForAnim(services.AnimationGroup(vehicle), id);
    anim = &services.Blend(c, group, id, 4.0f);
    anim->SetFinishCallback([this](AnimBlendAssociation&) { FinishAnim(); });
}

void LockedCarDoor::FinishAnim() {
    anim = nullptr;
    finished = true;
}

} // namespace sa::jumptask
