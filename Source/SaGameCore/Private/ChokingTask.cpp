#include "ChokingTask.h"

#include "PedPhysicsInternal.h"

#include <bit>
#include <cmath>
#include <new>

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskAttack.cpp/.h (GPL-3.0). See docs/notes/choking_task.ru.md.
namespace sa {
namespace {
double R(double value) { return pedphys::Round24(value); }
float F(std::uint32_t bits) { return std::bit_cast<float>(bits); }
}

ChokingTask::ChokingTask(ChokingServices& services, CrtRandom& random, std::uint32_t attacker,
                         std::uint8_t teargas)
    : attacker(attacker), teargas(teargas), services_(services), random_(random) {
    if (this->attacker) services_.RegisterReference(this->attacker);
    remaining = Duration();
    started = services_.Now();
}

ChokingTask::~ChokingTask() {
    if (anim) {
        anim->blendDelta = -4.0f;
        anim->SetFinishCallback({});
    }
    if (attacker) services_.CleanUpReference(attacker);
}

std::unique_ptr<ChokingTask> ChokingTask::Clone() const {
    return std::unique_ptr<ChokingTask>(new (std::nothrow) ChokingTask(services_, random_, attacker, teargas));
}

std::uint32_t ChokingTask::Duration() {
    const auto value = static_cast<std::int32_t>(R(R(double(random_.Next()) / 32768.0) * -1000.0));
    return static_cast<std::uint32_t>(1000 - value);
}

float ChokingTask::RandomSpeed(float scale, float offset) {
    return static_cast<float>(R(R(R(double(random_.Next()) * F(0x38000100)) * scale) + offset));
}

void ChokingTask::BindCallback() {
    anim->SetFinishCallback([this](auto&) { DeleteAnimChoke(); });
}

void ChokingTask::DeleteAnimChoke() {
    anim = nullptr;
    finished = 1;
}

bool ChokingTask::MakeAbortable(std::int32_t priority, std::optional<std::int32_t> eventPriority) {
    if (priority == 1 || priority == 2) {
        if (eventPriority && *eventPriority < 57) return false;
        if (anim) {
            anim->blendDelta = -4.0f;
            anim->SetFinishCallback({});
            anim = nullptr;
        }
        finished = 1;
        return true;
    }
    if (anim) {
        anim->flags |= kAnimBlendAutoRemove;
        anim->blendDelta = -4.0f;
        anim->SetFinishCallback({});
        anim = nullptr;
    }
    return true;
}

bool ChokingTask::ProcessPed(std::uint32_t pedId, ChokingPed& ped, float timeStep) {
    if (finished) return true;
    if (attacker && ped.pedType != 0 && ped.pedType != 1 && !teargas) {
        const auto source = services_.Position(attacker);
        const double x = R(double(source.x) - ped.position.x);
        const double y = R(double(source.y) - ped.position.y);
        const double z = R(double(source.z) - ped.position.z);
        if (R(R(R(z * ped.forward.z) + R(y * ped.forward.y)) + R(x * ped.forward.x)) > 0) {
            ped.desiredHeading = static_cast<float>(std::atan2(-x, y));
        }
    }
    const auto elapsed = static_cast<std::uint32_t>(static_cast<std::int64_t>(R(R(double(timeStep) * F(0x3CA3D70A)) * 1000.0)));
    remaining = remaining > elapsed ? remaining - elapsed : 0;
    if (!anim) {
        anim = &services_.Blend(pedId, 21, 4.0f);
        BindCallback();
        anim->speed = RandomSpeed(0.25f, 0.75f);
    } else if (remaining == 0) {
        if (static_cast<std::uint16_t>(anim->animId) == 21) {
            anim->SetFinishCallback({});
            anim = &services_.Blend(pedId, 10, 4.0f);
            BindCallback();
            remaining = services_.Now() - started;
            const auto threshold = 8000u + static_cast<std::uint32_t>(R(R(double(random_.Next()) / 32768.0) * 4000.0));
            if (remaining >= threshold) {
                remaining = 8000u + static_cast<std::uint32_t>(R(R(double(random_.Next()) / 32768.0) * 4000.0));
            }
        } else {
            anim->blendDelta = -4.0f;
            anim->flags |= kAnimBlendAutoRemove;
        }
    }
    services_.SayCough(pedId);
    return false;
}

void ChokingTask::UpdateChoke(std::uint32_t pedId, std::uint32_t source, std::uint8_t gas) {
    teargas = gas;
    if (source != attacker) {
        if (attacker) services_.CleanUpReference(attacker);
        attacker = source;
        if (attacker) services_.RegisterReference(attacker);
    }
    if (finished) finished = 0;
    if (anim && static_cast<std::uint16_t>(anim->animId) != 21) {
        anim->SetFinishCallback({});
        anim = &services_.Blend(pedId, 21, 4.0f);
        BindCallback();
        anim->speed = RandomSpeed(F(0x3E99999A), F(0x3F4CCCCD));
        started = services_.Now() - remaining;
    }
    remaining = Duration();
}
}
