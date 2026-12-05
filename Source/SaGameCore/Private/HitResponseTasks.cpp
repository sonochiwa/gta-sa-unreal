// Adapted from Almamu/gtasa-pc-matching, Task/TaskBasic.cpp/.h, TaskAnims.h and TaskJumpFall.h,
// GPL-3.0, revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "HitResponseTasksInternal.h"
#include <new>

namespace sa::jumptask {
std::unique_ptr<HitResponse> HitResponse::Clone() const {
    return std::unique_ptr<HitResponse>(new (std::nothrow) HitResponse(side));
}
std::unique_ptr<Task> HitResponse::CreateFirstSubTask(Context&) {
    std::int32_t type{}, animation{};
    switch (side) {
    case 0: type = 404; animation = 32; break;
    case 1: type = 405; animation = 33; break;
    case 2: type = 403; animation = 34; break;
    case 3: type = 406; animation = 35; break;
    default: return nullptr;
    }
    return std::unique_ptr<Task>(new (std::nothrow) RunAnim(type, 0, animation, 4.0f, false, 0));
}
std::unique_ptr<ComplexInWater> ComplexInWater::Clone() const {
    return std::unique_ptr<ComplexInWater>(new (std::nothrow) ComplexInWater());
}
std::unique_ptr<ComplexJump> ComplexJump::Clone() const {
    return std::unique_ptr<ComplexJump>(new (std::nothrow) ComplexJump(forceClimb, usePlayerLaunchForce));
}
} // namespace sa::jumptask
