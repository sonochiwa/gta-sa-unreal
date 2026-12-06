#pragma once
#include "SaCoreExport.h"
#include "Weather.h"
#include <cstdint>
#include <functional>
#include <optional>

namespace sa {
struct FacialChild {
    std::int32_t taskType{}, facialType{}, duration{};
    std::uint32_t timerStart{}, timerInterval{};
    bool timerStarted{}, timerStopped{};
};
// Host task handles, zero is null. Callbacks may change the parent's child handle; objects
// returned by childState must remain alive while the current callback is executing.
struct FacialTaskServices {
    std::function<std::uint32_t(bool facial)> allocate;
    std::function<FacialChild&(std::uint32_t)> childState;
    std::function<std::int32_t(std::uint32_t)> childType;
    std::function<bool(std::uint32_t child, std::uint32_t ped, std::int32_t priority, std::uint32_t event)> abort;
    std::function<bool(std::uint32_t ped, std::int32_t animation)> hasAnimation;
};
struct FacialPedInputs {
    std::uint32_t ped{}, now{};
    bool alive{true}, player{};
};
struct SA_CORE_API FacialTask {
    std::uint32_t child{};
    std::int32_t request{-1}, requestTime{}, queuedRequest{-1}, queuedTime{};
    bool chews{}, talkingLastFrame{}, stopAll{};

    void Initialise(CrtRandom& random);
    static std::int32_t Type();
    bool MakeAbortable(std::uint32_t ped, std::int32_t priority, std::uint32_t event,
                       const FacialTaskServices& services);
    std::uint32_t First(const FacialPedInputs& ped, const FacialTaskServices& services);
    std::uint32_t Next(const FacialPedInputs& ped, const FacialTaskServices& services);
    std::uint32_t Control(const FacialPedInputs& ped, const FacialTaskServices& services);
    void SetRequest(std::int32_t type, std::int32_t time, std::int32_t nextType, std::int32_t nextTime);
    void StopAll(const FacialTaskServices& services);
    std::optional<FacialTask> Clone(CrtRandom& random, const std::function<bool()>& allocate) const;
};
}
