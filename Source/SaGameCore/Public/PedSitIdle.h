#pragma once

#include "PedAvoidOtherPed.h"
#include "SaCoreExport.h"
#include <memory>

namespace sa {
class AnimBlendAssociation;

// CTaskSimpleSitIdle configuration/runtime state, composed by PedSitSequence.
// The clump owns animation; construction/Clone never inherit an active association or timer.
struct SA_CORE_API PedSitIdleState {
    PedSitIdleState(std::int32_t duration, bool sitOnStep); // 0x631160
    std::int32_t GetTaskType() const; // 0x6311A0
    std::unique_ptr<PedSitIdleState> Clone() const; // 0x636280

    std::int32_t duration;
    bool sitOnStep;
    AnimBlendAssociation* animation{};
    TaskTimer timer;
};
}
