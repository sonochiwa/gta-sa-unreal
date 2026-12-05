#include "ScriptAnimTasks.h"

#include "PedPhysicsInternal.h"

#include <bit>
#include <new>
#include <utility>

// Adapted from Almamu/gtasa-pc-matching, revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskAnims.{cpp,h}.
// Executable widths and arithmetic order confirmed by the oracle; see the note.
namespace sa {

ScriptAnimTask::~ScriptAnimTask() {
    if (anim) {
        anim->SetFinishCallback({}); // native CDefaultAnimCallback, null data
        ReleaseNamedAnim(*anim, holdLastFrame);
        anim = nullptr;
    }
}

void ScriptAnimTask::Finish() {
    finished = true;
    anim = nullptr;
}

NamedAnimTask::NamedAnimTask(ScriptAnimServices& services, std::string name, std::string block,
                           std::uint32_t flags, float blend, std::int32_t time, bool dontInterrupt,
                           bool runInSequence, bool offsetPed, bool holdLastFrame)
    : ScriptAnimTask(holdLastFrame), name(std::move(name)), block(std::move(block)), blend(blend),
      time(time), flags(flags), runInSequence(runInSequence), offsetAtEnd(offsetPed) {
    this->dontInterrupt = dontInterrupt;
    hierarchy = services.FindHierarchy(this->block, this->name);
}

std::unique_ptr<NamedAnimTask> NamedAnimTask::Clone(ScriptAnimServices& services) const {
    return std::unique_ptr<NamedAnimTask>(new (std::nothrow) NamedAnimTask(
        services, name, block, flags, blend, time, dontInterrupt, runInSequence, offsetAtEnd, holdLastFrame));
}

void NamedAnimTask::StartAnim(ScriptAnimServices& services, std::uint32_t now) {
    if (time >= 0) {
        timer.start = now;
        timer.interval = time;
        timer.started = true; // deliberately leaves stopped unchanged
    }
    if (!(flags & kAnimFinishAutoRemove)) {
        flags |= kAnimBlendAutoRemove;
    }
    anim = &services.BlendNamed(hierarchy, flags, blend);
    if (offsetAtEnd) {
        anim->SetFinishCallback([this](auto& association) { FinishMovePed(association); });
    } else if (!(flags & kAnimFinishAutoRemove) && !runInSequence) {
        anim->SetDeleteCallback([this](auto&) { Finish(); });
    } else {
        anim->SetFinishCallback([this](auto&) { Finish(); });
    }
    animId = std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(anim->animId));
}

void NamedAnimTask::FinishMovePed(AnimBlendAssociation& association) {
    association.nodes.front().GetCurrentTranslation(offset, 0.0f);
    offsetAvailable = true;
    association.flags |= kAnimIgnoreRootTranslation;
    if ((association.flags & kAnimFinishAutoRemove) || association.callbackType == AnimCallbackType::Delete) {
        Finish();
    } else {
        association.SetDeleteCallback([this](auto&) { Finish(); });
    }
}

void NamedAnimTask::OffsetPedPosition(ScriptAnimServices& services, AnimRwMatrix& matrix, bool& dontUpdateHierarchy) {
    services.UpdateRpHAnim();
    dontUpdateHierarchy = true;
    // 0x59C790: x sums at*z + up*y + right*x, y/z at*z + right*x + up*y.
    // Each x87 operation rounds to 24 mantissa bits, with the wider x87 exponent.
    const auto product = [](float a, float b) { return pedphys::Round24(double(a) * b); };
    const auto add = [](double a, double b) { return pedphys::Round24(a + b); };
    const float x = static_cast<float>(add(add(product(matrix.at.x, offset.z), product(matrix.up.x, offset.y)), product(matrix.right.x, offset.x)));
    const float y = static_cast<float>(add(add(product(matrix.at.y, offset.z), product(matrix.right.y, offset.x)), product(matrix.up.y, offset.y)));
    const float z = static_cast<float>(add(add(product(matrix.at.z, offset.z), product(matrix.right.z, offset.x)), product(matrix.up.z, offset.y)));
    matrix.pos.x += x;
    matrix.pos.y += y;
    matrix.pos.z += z;
    offsetAvailable = false;
}

TimedAnimTask::TimedAnimTask(std::int32_t group, std::int32_t animId, float blend, float blendOut,
                           std::int32_t duration, bool hold)
    : TimedAnimTask(group, animId, blend, blendOut, duration, 402, hold) {}

TimedAnimTask::TimedAnimTask(std::int32_t group, std::int32_t animId, float blend, float blendOut,
                           std::int32_t duration, std::int32_t type, bool hold)
    : ScriptAnimTask(hold), group(group), animId(animId), blend(blend), blendOut(blendOut),
      duration(duration), type(static_cast<std::uint16_t>(type)) {}

std::unique_ptr<TimedAnimTask> TimedAnimTask::Clone() const {
    // The custom task type is intentionally not copied.
    return std::unique_ptr<TimedAnimTask>(new (std::nothrow) TimedAnimTask(group, animId, blend, blendOut, duration, holdLastFrame));
}

}
