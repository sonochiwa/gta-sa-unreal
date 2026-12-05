#include "InteriorChairTaskInternal.h"
#include "PedPhysicsInternal.h"

#include <bit>
#include <cmath>
#include <new>

namespace sa::jumptask {
namespace {
constexpr std::int32_t kIn = 343, kOut = 344, kLoop = 345;
std::int32_t RandomRange(CrtRandom& random, std::int32_t low, std::int32_t high) {
    return low + static_cast<std::int32_t>(static_cast<float>(random.Next()) * (1.f / 32768.f) *
                                           static_cast<float>(high - low));
}
void Align(Context& c, const ChairInfo& info) {
    using pedphys::Round24;
    const auto& p = c.ped.matrix.position;
    const float x = info.position.x - p.x, y = info.position.y - p.y, z = info.position.z - p.z;
    const double length = Round24(std::sqrt(Round24(Round24(Round24(double(z)*z) +
        Round24(double(y)*y)) + Round24(double(x)*x))));
    const float storedLength = static_cast<float>(length);
    const double distance = length < .02f ? storedLength : .02f;
    const double reciprocal = Round24(1.0 / storedLength);
    const double dx = Round24(Round24(double(x) * reciprocal) * distance);
    const double dy = Round24(static_cast<float>(Round24(double(y) * reciprocal)) * distance);
    const double dz = Round24(static_cast<float>(Round24(double(z) * reciprocal)) * distance);
    const auto dot = [&](const Vector3& v) {
        return static_cast<float>(Round24(Round24(Round24(v.z*dz) + Round24(v.y*dy)) + Round24(v.x*dx)));
    };
    c.ped.animMovingShiftX = dot(c.ped.matrix.right);
    c.ped.animMovingShiftY = dot(c.ped.matrix.forward);
    c.ped.aimingRotation = LimitRadianAngle(GetRadianAngleBetweenPoints(info.direction.x, info.direction.y, 0.f, 0.f));
    c.player.aimingRotation = c.ped.aimingRotation;
}
}

InteriorChair::~InteriorChair() { if (anim) anim->SetDeleteCallback(nullptr); }

std::unique_ptr<InteriorChair> InteriorChair::Clone() const {
    return std::unique_ptr<InteriorChair>(new (std::nothrow) InteriorChair(services, random, duration, info, instantly));
}

bool InteriorChair::MakeAbortable(Context& c, int priority, const Event*) {
    if (priority == kAbortImmediate) {
        if (services.IsLooking(c)) services.AbortLookAt(c, 250);
        if (anim) {
            anim->blendDelta = -1000.f;
            anim->SetDeleteCallback(nullptr);
            anim = nullptr;
        }
        return true;
    }
    aborting = true;
    return false;
}

void ChairFinishCallback::operator()(AnimBlendAssociation& association) const {
    task->previousAnim = static_cast<std::int16_t>(association.animId);
    if (task->previousAnim == kOut || (task->aborting && task->previousAnim == kIn)) {
        association.blendDelta = -1000.f;
        task->finished = true;
    }
    task->anim = nullptr;
}

bool InteriorChair::ProcessPed(Context& c) {
    const auto current = anim ? static_cast<std::int32_t>(static_cast<std::int16_t>(anim->animId)) : -1;
    c.ped.moveState = 1;
    if (finished && !services.Find(c, kOut)) return true;
    const auto blend = [&](std::int32_t id, float rate) {
        anim = services.Blend(c, 84, id, rate); // Native requires a live association.
        anim->SetFinishCallback(ChairFinishCallback{this});
    };
    if (aborting) {
        if (!services.AnimationsLoaded()) return true;
        if (current == kIn) anim->blendDelta = -8.f;
        else if (current == kLoop && !updatePosition) {
            anim->SetDeleteCallback(nullptr);
            blend(kOut, 1000.f); updatePosition = true;
            return false;
        } else if (current == kOut) anim->speed = 3.f;
    }
    if (!anim) {
        if (services.AnimationsLoaded()) {
            if (previousAnim == -1 && !instantly) blend(kIn, 4.f);
            else if (previousAnim == -1 || previousAnim == kIn) {
                if (duration >= 0) timer.Start(c.in.timeInMilliseconds, duration);
                blend(kLoop, 1000.f); updatePosition = true;
            }
        }
    } else {
        if (updatePosition) {
            auto position = c.ped.matrix.position;
            const float z = position.z;
            if (current == kLoop || current == kOut) position = TransformPoint(c.ped.matrix, services.chairOffset);
            if (current == kLoop) {
                const float heading = LimitRadianAngle(c.ped.currentRotation + std::bit_cast<float>(0x40490FDBu));
                c.ped.currentRotation = c.ped.aimingRotation = c.player.aimingRotation = heading;
                const float cosine = static_cast<float>(std::cos(double(heading)));
                const float sine = static_cast<float>(std::sin(double(heading)));
                c.ped.matrix.right = {cosine, sine, 0.f};
                c.ped.matrix.forward = {-sine, cosine, 0.f};
                c.ped.matrix.up = {0.f, 0.f, 1.f};
            }
            position.z = z; c.ped.matrix.position = position; updatePosition = false;
        }
        if (timer.started && timer.IsOutOfTime(c.in.timeInMilliseconds) && anim->animId != kOut) {
            anim->SetDeleteCallback(nullptr); blend(kOut, 1000.f); updatePosition = true;
        }
        if (anim->animId == kIn) Align(c, *info);
    }
    if (anim && anim->animId == kLoop) {
        if (!services.IsLooking(c) && RandomRange(random, 0, 1000) > 980) {
            if (const auto target = services.WatchTarget(c)) services.LookAt(c, *target, RandomRange(random, 10000, 20000));
        }
    } else if (services.IsLooking(c)) services.AbortLookAt(c, 250);
    return false;
}

} // namespace sa::jumptask
