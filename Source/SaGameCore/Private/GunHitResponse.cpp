// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskBasic.cpp and TaskAnims.h,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "GunHitResponseInternal.h"

#include <new>

namespace sa::jumptask {

std::unique_ptr<GunHitResponse> GunHitResponse::Clone() const { // 0x636640
    return std::unique_ptr<GunHitResponse>(new (std::nothrow) GunHitResponse(hitSide));
}

bool GunHitResponse::MakeAbortable(Context& c, int priority, const Event* event) { // 0x631E00
    if (priority != kAbortUrgent && priority != kAbortImmediate) return false;
    // Like the executable, urgent/immediate abort requires an installed child.
    return sub->MakeAbortable(c, priority, event);
}

std::unique_ptr<Task> GunHitResponse::CreateFirstSubTask(Context&) { // 0x631E50
    std::int32_t type{}, anim{};
    switch (hitSide) {
    case 0: type = 408; anim = 28; break; // front: 0x62EE70
    case 1: type = 409; anim = 29; break; // left: 0x62EFD0
    case 2: type = 407; anim = 30; break; // rear: 0x62EF20
    case 3: type = 410; anim = 31; break; // right: 0x62F080
    default: return nullptr;
    }
    return std::unique_ptr<Task>(new (std::nothrow) RunAnim(type, 0, anim, 4.0f, false, 0));
}

} // namespace sa::jumptask
