#include "HitReactionTasks.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskAnims.h (GPL-3.0); verified against GTA SA 1.0 US.
HitReactionTask::HitReactionTask(HitReactionKind kind):kind_(kind) {
    switch (kind) {
    case HitReactionKind::GunRear: state_.animId=30;state_.taskType=407;break; // 0x62EF20
    case HitReactionKind::GunRight: state_.animId=31;state_.taskType=410;break; // 0x62F080
    case HitReactionKind::Back: state_.animId=34;state_.taskType=403;break; // 0x62EC60
    case HitReactionKind::Behind: state_.animId=40;state_.taskType=414;break; // 0x652EE0
    case HitReactionKind::Front: state_.animId=32;state_.taskType=404;break; // 0x637250
    }
}
std::unique_ptr<HitReactionTask> HitReactionTask::Clone(bool allocationAvailable) const {
    // 0x62EF50 / 0x62F0B0 / 0x62EC90 / 0x652F10 / 0x637290:
    // reconstruct from the derived type, never copy a running association or state.
    return allocationAvailable ? std::make_unique<HitReactionTask>(kind_) : nullptr;
}
bool HitReactionTask::IsInterruptable(std::uint32_t) const {
    // 0x62EFC0 / 0x62F120 / 0x62ED00 / 0x652F80 / 0x637280
    return false;
}
}
