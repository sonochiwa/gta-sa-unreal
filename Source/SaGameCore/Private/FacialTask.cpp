#include "FacialTask.h"

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Task/TaskSecondary.cpp. Verified against the player's 1.0 US executable.
namespace sa {
namespace {
// Actual native child constructors: pause 0x48E750 and simple facial 0x690C70.
std::uint32_t Create(const FacialTaskServices& services, bool facial, std::int32_t type,
                     const std::int32_t& duration) {
    const auto handle = services.allocate(facial);
    if (handle) {
        const auto time = duration; // Requested duration is read after the allocation callback.
        auto& state = services.childState(handle);
        state.taskType = facial ? 303 : 202;
        state.timerStart = 0;
        state.timerInterval = 0;
        state.timerStarted = false;
        state.timerStopped = false;
        if (facial) state.facialType = type;
        state.duration = time;
    }
    return handle;
}
std::uint32_t Pause(const FacialTaskServices& services) { return Create(services, false, 0, 5000); }
}
// CTaskComplexFacial::Constructor (0x690D20). Native duration slots remain untouched.
void FacialTask::Initialise(CrtRandom& random) {
    child = 0;
    request = -1;
    queuedRequest = -1;
    chews = static_cast<std::int32_t>((float(random.Next()) * (1.f / 32768.f)) * 100.f) > 70;
    talkingLastFrame = false;
    stopAll = false;
}
// CTaskComplexFacial::GetTaskType (0x690D80).
std::int32_t FacialTask::Type() { return 305; }
// CTaskComplexFacial::MakeAbortable (0x690DA0).
bool FacialTask::MakeAbortable(std::uint32_t ped, std::int32_t priority, std::uint32_t event,
                              const FacialTaskServices& services) {
    return priority == 2 && services.abort(child, ped, 2, event);
}
// CTaskComplexFacial::CreateFirstSubTask (0x690F30).
std::uint32_t FacialTask::First(const FacialPedInputs& ped, const FacialTaskServices& services) {
    if (ped.player) chews = false;
    return Pause(services);
}
// CTaskComplexFacial::CreateNextSubTask (0x690DC0).
std::uint32_t FacialTask::Next(const FacialPedInputs& ped, const FacialTaskServices& services) {
    if (!ped.alive && services.abort(child, ped.ped, 2, 0)) return Pause(services);
    if (queuedRequest != -1) {
        const auto type = queuedRequest;
        queuedRequest = -1;
        return Create(services, true, type, queuedTime);
    }
    if (services.childType(child) == 303) return Pause(services);
    if (chews) return Create(services, true, 8, 5000);
    return Pause(services);
}
// CTaskComplexFacial::ControlSubTask (0x690FC0).
std::uint32_t FacialTask::Control(const FacialPedInputs& ped, const FacialTaskServices& services) {
    if (!ped.alive && services.abort(child, ped.ped, 2, 0)) return Pause(services);
    if (stopAll && services.abort(child, ped.ped, 1, 0)) {
        stopAll = false;
        talkingLastFrame = false;
        return Pause(services);
    }
    if (services.hasAnimation(ped.ped, 12)) {
        const bool talking = services.hasAnimation(ped.ped, 160);
        queuedRequest = -1;
        talkingLastFrame = true;
        if (!talking) return Create(services, true, 7, 0);
    } else {
        if (talkingLastFrame && services.abort(child, ped.ped, 1, 0)) {
            talkingLastFrame = false;
            return Pause(services);
        }
        if (request != -1) {
            bool create = true;
            if (services.childType(child) == 303) {
                auto& state = services.childState(child);
                if (state.facialType == request) {
                    state.timerStarted = true;
                    state.timerStart = ped.now;
                    state.timerInterval = static_cast<std::uint32_t>(requestTime);
                    create = false; // timerStopped is deliberately left alone.
                }
            }
            const auto type = request;
            request = -1;
            if (create) return Create(services, true, type, requestTime);
        }
    }
    return child;
}
// CTaskComplexFacial::SetRequest (0x691230).
void FacialTask::SetRequest(std::int32_t type, std::int32_t time, std::int32_t nextType, std::int32_t nextTime) {
    request = type;
    requestTime = time;
    queuedRequest = nextType;
    queuedTime = nextTime;
}
// CTaskComplexFacial::StopAll (0x691250).
void FacialTask::StopAll(const FacialTaskServices& services) {
    if (services.childType(child) == 303) stopAll = true;
}
// CTaskComplexFacial::Clone (0x6928B0): a fresh randomized task, no state copied.
std::optional<FacialTask> FacialTask::Clone(CrtRandom& random, const std::function<bool()>& allocate) const {
    if (!allocate()) return std::nullopt;
    FacialTask result;
    result.Initialise(random);
    return result;
}
}
