#include "DirectionalHitTasksInternal.h"

#include <new>

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskAnims.h and TaskCollisionResponse.cpp (GPL-3.0).
namespace sa::jumptask {

DirectionalHit::DirectionalHit(DirectionalHitKind kind)
    : RunAnim(kind == DirectionalHitKind::Left ? 405 : kind == DirectionalHitKind::Right ? 406 : 411,
              0, kind == DirectionalHitKind::Left ? 33 : kind == DirectionalHitKind::Right ? 35 : 38,
              4.0f, false, 0), kind_(kind) {}

std::unique_ptr<DirectionalHit> DirectionalHit::Clone() const {
    // Reconstruct the recipe; running association, parent and changed fields are not copied.
    return std::unique_ptr<DirectionalHit>(new (std::nothrow) DirectionalHit(kind_));
}

bool DirectionalHit::IsInterruptable() const { return false; }

HitHead::HitHead() : finished(false), anim(nullptr) {} // 0x653060

}
