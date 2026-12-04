// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskBasic.h/.cpp (GPL-3.0). Also consulted gta-reversed
// @7beed6d04dc4a113dcce06e096c1d432882896de, TaskSimpleSitIdle.h/.cpp.
#include "PedSitIdle.h"
#include <new>

namespace sa {
PedSitIdleState::PedSitIdleState(std::int32_t ms, bool step) : duration(ms), sitOnStep(step) {} // 0x631160
std::int32_t PedSitIdleState::GetTaskType() const { return 221; } // 0x6311A0
std::unique_ptr<PedSitIdleState> PedSitIdleState::Clone() const { // 0x636280
    return std::unique_ptr<PedSitIdleState>(new (std::nothrow) PedSitIdleState(duration, sitOnStep));
}
}
