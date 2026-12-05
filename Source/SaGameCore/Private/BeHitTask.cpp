#include "BeHitTaskInternal.h"
#include "PedPhysicsInternal.h"

#include <cmath>

namespace sa::jumptask {

BeHit::BeHit(BeHitServices& services, std::uint32_t attacker, std::int32_t hitZone,
             std::int32_t direction, std::int32_t power)
    : services(services), attacker(attacker), hitZone(hitZone), power(power), direction(direction) {
    if (attacker) services.RegisterReference(this->attacker);
}

BeHit::~BeHit() {
    if (anim) {
        anim->blendDelta = -4.f;
        anim->SetFinishCallback(nullptr);
    }
    if (attacker) services.CleanupReference(attacker);
}

std::unique_ptr<BeHit> BeHit::Clone() const {
    // The native Clone dereferences its allocation unconditionally: successful allocation
    // is required. Ordinary C++ allocation failure throws instead of a native null dereference.
    auto clone = std::make_unique<BeHit>(services, attacker, hitZone, direction, power);
    clone->animId = animId;
    clone->animGroup = animGroup;
    clone->animAdded = animAdded;
    return clone;
}

bool BeHit::MakeAbortable(Context&, int priority, const Event* event) {
    if (priority == kAbortUrgent || priority == kAbortImmediate) {
        if (event && event->priority < 62) return false;
        if (anim) {
            anim->SetFinishCallback(nullptr);
            anim = nullptr;
        }
        finished = true;
        return true;
    }
    if (anim && !anim->HasFlag(kAnimPlaying)) {
        anim->flags |= kAnimBlendAutoRemove;
        anim->blendDelta = -4.f;
    }
    return false;
}

void BeHitFinishCallback::operator()(AnimBlendAssociation&) const {
    task->anim = nullptr;
    task->finished = true;
}

void BeHit::StartAnim(Context& c) {
    if (animId == 191) {
        const auto fight = direction == 0 && attacker ? services.Fighting(attacker) : std::nullopt;
        if (fight && fight->combo >= 4 && fight->move <= 2) {
            animId = 219 + fight->move;
            animGroup = services.ComboGroups()[static_cast<std::size_t>(fight->combo - 4)];
        } else if (hitZone == 3) {
            animId = 32;
        } else {
            switch (direction) {
            case 1: animId = 33; break;
            case 2: animId = 34; break;
            case 3: animId = 35; break;
            default: animId = power > 5 ? 37 : 32; break;
            }
        }
    }
    if (!animAdded) {
        anim = services.Blend(c, animGroup, animId, 8.f);
        anim->SetCurrentTime(0.f); // Blend must return a live association, as in the EXE.
        animAdded = true;
    } else {
        anim = services.Find(c, animId);
        if (!anim) {
            finished = true;
            return;
        }
    }
    anim->SetFinishCallback(BeHitFinishCallback{this});
}

bool BeHit::ProcessPed(Context& c) {
    if (finished) return true;
    if (direction == 0 && attacker && !pedphys::IsPlayer(c.ped)) {
        const auto target = services.Position(attacker);
        // 0x620A6D..0x620A7F: two PC=24 subtractions, then FPATAN, without
        // intermediate float stores. FPATAN takes atan2(-x, y) in this executable.
        const double x = pedphys::Round24(static_cast<double>(target.x) - c.ped.matrix.position.x);
        const double y = pedphys::Round24(static_cast<double>(target.y) - c.ped.matrix.position.y);
        c.ped.aimingRotation = static_cast<float>(std::atan2(-x, y));
        c.player.aimingRotation = c.ped.aimingRotation;
    }
    if (!anim) {
        const auto type = attacker ? services.PedType(attacker) : -1;
        if ((type == 0 || type == 1) && c.ped.pedType == 8) {
            services.DisableSpeech(c, true);
            services.EnableSpeech(c);
            if (services.Say(c, 16, 1000) < 0) services.Say(c, 345, 0);
        } else {
            services.Say(c, 345, 0);
        }
        StartAnim(c);
    }
    return false; // Even if StartAnim just set finished; reported on the next call.
}

} // namespace sa::jumptask
