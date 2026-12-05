// Adapted from Almamu/gtasa-pc-matching, TaskCollisionResponse.cpp, GPL-3.0,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "WalkRoundFireTaskInternal.h"

#include "PedAvoidOtherPed.h"

#include <new>

namespace sa::jumptask {

WalkRoundFire::WalkRoundFire(std::int32_t moveState, const Vector3& firePosition, float fireRadius,
                           const Vector3& target)
    : moveState(moveState), firePosition(firePosition), fireRadius(fireRadius), target(target) {}

std::unique_ptr<WalkRoundFire> WalkRoundFire::Clone() const {
    return std::unique_ptr<WalkRoundFire>(new (std::nothrow) WalkRoundFire(moveState, firePosition, fireRadius, target));
}

void WalkRoundFire::ComputeDetourTarget(const Vector3& pedPosition, Vector3& detour) const {
    Vector3 newTarget{};
    const ColSphere sphere{firePosition, fireRadius};
    pedgeometry::RouteRoundSphere(pedPosition, sphere, startPosition, target, newTarget, detour);
}

std::unique_ptr<Task> WalkRoundFire::CreateFirstSubTask(Context& c) {
    startPosition = c.ped.matrix.position;
    Vector3 detour{};
    ComputeDetourTarget(c.ped.matrix.position, detour);
    return std::unique_ptr<Task>(new (std::nothrow) GoToPoint(moveState, detour, 0.5f));
}

std::unique_ptr<Task> WalkRoundFire::ControlSubTask(Context& c) {
    Vector3 detour{};
    ComputeDetourTarget(c.ped.matrix.position, detour);
    static_cast<GoToPoint&>(*sub).UpdatePoint(detour, 0.5f);
    return nullptr; // Complex's convention: retain the existing child, not a second owner
}

} // namespace sa::jumptask
