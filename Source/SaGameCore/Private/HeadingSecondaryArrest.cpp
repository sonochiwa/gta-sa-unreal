// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskGoTo.cpp,
// TaskSecondary.cpp, TaskPolice.cpp and TaskAnims.cpp/.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "HeadingSecondaryArrest.h"
#include "PedReactionInternal.h"

#include <cmath>
#include <new>

namespace sa {

void SetUpHeadingIk(bool& doingIk, float heading, const HeadingIkInputs& in, HeadingIkHost& host) { // 0x667F20
    if ((in.isFocusPlayer && !in.playerControlsDisabled) || !in.onScreen || doingIk ||
        in.hasLookAtEntity || in.hasSecondaryIk || in.parentType == 917 || in.parentType == 939) return;
    IkLookAtInfo request;
    request.duration = 5000;
    request.offsetBone = -1;
    const float sx = static_cast<float>(std::sin(static_cast<double>(heading)) * 2.0);
    const float cy = static_cast<float>(std::cos(static_cast<double>(heading)) * 2.0);
    request.offset = {in.position.x + sx, in.position.y + cy, in.position.z + 0.61f};
    request.speed = 0.25f;
    request.blendDuration = 500;
    host.LookAt(request, 3);
    doingIk = true;
}

void QuitHeadingIk(bool doingIk, bool isLooking, HeadingIkHost& host) { // 0x667E80
    if (doingIk && isLooking) host.AbortLookAt(250);
    // The original does not clear m_bDoingIK.
}

AffectSecondaryBehaviour::AffectSecondaryBehaviour(SecondaryBehaviourHost& host, std::uint8_t add,
        std::int32_t slot, SecondaryTaskToken prototype) // 0x691270
    : host_(host), add_(add), slot_(slot), prototype_(prototype) {}

AffectSecondaryBehaviour::~AffectSecondaryBehaviour() { // 0x6912C0
    if (prototype_) host_.DestroyTask(prototype_);
}

std::unique_ptr<AffectSecondaryBehaviour> AffectSecondaryBehaviour::Clone() const { // 0x692910
    const auto copy = prototype_ ? host_.CloneTask(prototype_) : 0;
    return std::unique_ptr<AffectSecondaryBehaviour>(new (std::nothrow) AffectSecondaryBehaviour(host_, add_, slot_, copy));
}

bool AffectSecondaryBehaviour::ProcessPed() { // 0x691320
    const auto current = host_.Current(slot_);
    if (add_) {
        if (current && !host_.Abort(current, 1)) return false;
        host_.Install(host_.CloneTask(prototype_), slot_);
        return true;
    }
    if (current) { host_.Abort(current, 0); return false; }
    return true;
}

void ReleaseArrestPed(AnimBlendAssociation* anim, ArrestLifecycleTarget& target, ArrestCleanupHost& host) { // 0x68B690
    if (anim) anim->SetFinishCallback(nullptr);
    if (target.exists) host.CleanUpTargetReference();
    if (anim && target.exists && !target.isPlayer && target.inVehicle && target.pedState == 63)
        target.pedState = 50;
}

bool AbortArrestPed(AnimBlendAssociation*& anim, ArrestLifecycleTarget& target, std::int32_t priority,
                    const ArrestAbortEvent& event) { // 0x68B740
    if (priority == 2) {
        if (anim) { anim->blendDelta = -1000.0f; anim->SetFinishCallback(nullptr); anim = nullptr; }
        return true;
    }
    if (event.type != 9) return false;
    if (event.damageCalculated && event.damageFatal) {
        target.pedState = target.inVehicle ? 50 : 0;
        target.beingArrested = false;
    }
    return true;
}

} // namespace sa

namespace sa::jumptask {

std::unique_ptr<AchieveHeading> AchieveHeading::Clone() const { // 0x66CCF0
    return std::unique_ptr<AchieveHeading>(new (std::nothrow) AchieveHeading(heading, rate, tolerance));
}
void AchieveHeading::SetUpIK(HeadingIkInputs in, HeadingIkHost& host) { // 0x667F20
    in.parentType = parent ? parent->Type() : -1;
    SetUpHeadingIk(doingIk, heading, in, host);
}
void AchieveHeading::QuitIK(bool isLooking, HeadingIkHost& host) { // 0x667E80
    QuitHeadingIk(doingIk, isLooking, host);
}

} // namespace sa::jumptask
