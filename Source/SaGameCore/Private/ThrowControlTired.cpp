// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskAttack.cpp/.h and TaskBasic.cpp,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "ThrowControlTired.h"

#include <cmath>
#include <new>

namespace sa {

std::unique_ptr<ThrowProjectileTask> ThrowProjectileTask::Clone(std::uint32_t nowMs) const { // 0x623030
    return std::unique_ptr<ThrowProjectileTask>(new (std::nothrow) ThrowProjectileTask(target, position, nowMs));
}

ThrowControlTask::ThrowControlTask(std::int32_t target, const Vector3* position) // 0x61F8B0
    : target(target), position(position ? *position : Vector3{}) {}

std::unique_ptr<ThrowControlTask> ThrowControlTask::Clone() const { // 0x6230B0
    return std::unique_ptr<ThrowControlTask>(new (std::nothrow) ThrowControlTask(target, &position));
}

bool ThrowControlTask::MakeAbortable(ThrowControlHost& host, std::int32_t priority, const void* event) { // 0x61F9B0
    return host.GetThrow() ? host.AbortSecondary(priority, event) : true;
}

bool ThrowControlTask::ProcessPed(ThrowControlHost& host, const Vector3& pedPosition, std::int32_t& moveState,
                                float& desiredHeading, std::uint32_t nowMs) { // 0x61F9F0
    if (finished) return true;
    moveState = 1;
    const auto type = host.SecondaryType();
    if (type == -1) {
        if (started) return true;
        host.AddThrow(std::make_unique<ThrowProjectileTask>(target, position, nowMs));
        started = true;
    } else if (type != 1018) {
        host.AbortSecondary(1, nullptr);
        return false;
    }
    auto* task = host.GetThrow();
    const auto* point = position.x != 0.0f || position.y != 0.0f || position.z != 0.0f ? &position : nullptr;
    if (target != -1 || point) {
        const auto goal = target != -1 ? host.TargetPosition(target) : *point;
        const float dx = goal.x - pedPosition.x, dy = goal.y - pedPosition.y;
        desiredHeading = static_cast<float>(std::atan2(-static_cast<double>(dx), static_cast<double>(dy)));
    }
    return started && task->ControlThrow(false, -1, point, nowMs);
}

void TiredTask::StartAnim(TiredHost& host, std::int32_t& moveState, const TiredInputs& in) { // 0x630F70
    moveState = 1;
    host.SetMoveAnimation();
    timerStart = in.nowMs;
    timerInterval = static_cast<std::uint32_t>(duration); // negative intervals are stored, not rejected.
    timerStarted = true;
    const auto group = in.isFocusPlayer && in.defaultPlayerMotionGroup == 55 ? 76 : 0;
    anim = host.BlendAnimation(group, 10, 4.0f);
}

bool TiredTask::MakeAbortable(TiredHost& host, std::int32_t) { // 0x630FF0
    if (anim && anim == host.FindAnimation(10)) anim->blendDelta = -4.0f;
    return true;
}

bool TiredTask::ProcessPed(TiredHost& host, std::int32_t& moveState, const TiredInputs& in) { // 0x637970
    if (!anim) StartAnim(host, moveState, in);
    if (!timerStarted) return false;
    if (timerStopped) { timerStart = in.nowMs; timerStopped = false; }
    if (timerStart + timerInterval > in.nowMs) return false;
    MakeAbortable(host, 0);
    return true;
}

} // namespace sa
