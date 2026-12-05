#include "SimpleUtilityTasksInternal.h"

#include <new>

namespace sa::jumptask {

std::unique_ptr<UseAtm> UseAtm::Clone() const {
    return std::unique_ptr<UseAtm>(new (std::nothrow) UseAtm);
}

Turn180::~Turn180() {
    if (anim) anim->SetFinishCallback(nullptr);
}

std::unique_ptr<Turn180> Turn180::Clone() const {
    return std::unique_ptr<Turn180>(new (std::nothrow) Turn180(services));
}

void Turn180FinishCallback::operator()(AnimBlendAssociation&) const {
    task->finished = true;
    task->anim = nullptr;
}

bool Turn180::ProcessPed(Context& c) {
    if (finished) {
        c.headingRateMultiplier = 1.f;
        return true;
    }
    if (!anim) {
        c.headingRateMultiplier = 0.f;
        anim = services.Blend(c, 0, 136, 4.f);
        anim->SetFinishCallback(Turn180FinishCallback{this});
    }
    return false;
}

} // namespace sa::jumptask
