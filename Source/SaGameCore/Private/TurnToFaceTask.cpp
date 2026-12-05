#include "TurnToFaceTaskInternal.h"
#include "PedPhysicsInternal.h"
#include "PlayerControl.h"

#include <cmath>
#include <new>

namespace sa::jumptask {

TurnToFace::TurnToFace(TurnToFaceServices& services, std::uint32_t entity, float rate, float tolerance)
    : services(services), entity(entity), facingEntity(true), rate(rate), tolerance(tolerance) {
    if (entity) {
        services.RegisterReference(this->entity);
    }
}

TurnToFace::TurnToFace(TurnToFaceServices& services, Vector3 target, float rate, float tolerance)
    : services(services), target(target), rate(rate), tolerance(tolerance) {}

TurnToFace::~TurnToFace() {
    if (entity) {
        services.CleanupReference(entity);
    }
    // Complex owns the child: its destruction follows the reference cleanup.
}

std::unique_ptr<TurnToFace> TurnToFace::Clone() const {
    if (facingEntity) {
        return std::unique_ptr<TurnToFace>(new (std::nothrow) TurnToFace(services, entity, rate, tolerance));
    }
    return std::unique_ptr<TurnToFace>(new (std::nothrow) TurnToFace(services, target, rate, tolerance));
}

float TurnToFace::ComputeTargetHeading(const Context& c) const {
    const auto position = facingEntity ? services.Position(entity) : target;
    const auto& ped = c.ped.matrix.position;
    Vector3 direction{position.x - ped.x, position.y - ped.y, position.z - ped.z};
    // CVector::Normalise (0x59C910). The x87 keeps its exponent range between
    // operations, even with 24-bit precision: float products would overflow here.
    using pedphys::Round24;
    const double x = direction.x, y = direction.y, z = direction.z;
    const double squared = Round24(Round24(Round24(x * x) + Round24(y * y)) + Round24(z * z));
    if (!(squared <= 0.0)) {
        const double reciprocal = Round24(1.0 / Round24(std::sqrt(squared)));
        direction = {static_cast<float>(Round24(reciprocal * x)),
                     static_cast<float>(Round24(reciprocal * y)),
                     static_cast<float>(Round24(reciprocal * z))};
    } else {
        direction.x = 1.f;
    }
    return GetRadianAngleBetweenPoints(direction.x, direction.y, 0.f, 0.f);
}

std::unique_ptr<Task> TurnToFace::CreateFirstSubTask(Context& c) {
    if (facingEntity && !entity) {
        return nullptr;
    }
    const float heading = ComputeTargetHeading(c);
    return std::unique_ptr<Task>(new (std::nothrow) AchieveHeading(heading, rate, tolerance));
}

std::unique_ptr<Task> TurnToFace::ControlSubTask(Context& c) {
    if (facingEntity) {
        const float heading = entity ? ComputeTargetHeading(c) : c.ped.currentRotation;
        auto& child = static_cast<AchieveHeading&>(*sub);
        // Inlined SetHeading(..., false): equality preserves signed-zero bits;
        // an unequal parameter (including NaN) replaces all three parameters.
        if (child.heading != heading || child.rate != rate || child.tolerance != tolerance) {
            child.heading = heading;
            child.rate = rate;
            child.tolerance = tolerance;
        }
    }
    return nullptr; // Complex's convention: keep the current owned child.
}

} // namespace sa::jumptask
