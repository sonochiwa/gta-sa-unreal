#pragma once
#include "SaCoreExport.h"
#include <cstdint>
#include <memory>

namespace sa {
struct SayTaskTimer {
    std::uint32_t start{}, duration{};
    std::uint8_t active{}, stopped{};
};
class SA_CORE_API SayTaskServices {
public:
    virtual ~SayTaskServices()=default;
    virtual std::uint32_t TimeInMilliseconds() const=0;
    // CPed::Say(context, delay=0, probability=1.0f, override=false,
    // forceAudible=false, forceFrontend=false). May advance the external clock.
    virtual void Say(std::uint32_t ped, std::uint16_t context)=0;
};
class SA_CORE_API SayTask {
public:
    SayTask(std::int32_t id, std::int32_t duration); // 0x48E360
    ~SayTask(); // 0x48E4E0: no owned resources
    // Host task-pool allocation result, not a gameplay option.
    std::unique_ptr<SayTask> Clone(bool allocationAvailable=true) const; // 0x48E390
    static std::int32_t GetTaskType(); // 0x48E420
    static bool MakeAbortable(std::int32_t priority); // 0x48E430
    bool ProcessPed(std::uint32_t ped, SayTaskServices&); // 0x48E440
    std::int32_t Id() const { return id_; }
    std::int32_t Duration() const { return duration_; }
    // External scheduler may load/stop the timer; callbacks must not mutate it.
    SayTaskTimer& Timer() { return timer_; }
    const SayTaskTimer& Timer() const { return timer_; }
private:
    std::int32_t id_, duration_;
    SayTaskTimer timer_;
};
struct PedDecisionMakerState {
    std::int32_t type{}, inGroup{};
    std::int32_t respectedFriendCount{};
    float respectedFriendRange{};
};
SA_CORE_API void SetPedDecisionMakerType(PedDecisionMakerState&, std::int32_t type); // 0x600B50
class SA_CORE_API SetCharDecisionMakerTask {
public:
    explicit SetCharDecisionMakerTask(std::int32_t type); // 0x46A470
    ~SetCharDecisionMakerTask(); // 0x46AF10: no owned resources
    std::unique_ptr<SetCharDecisionMakerTask> Clone(bool allocationAvailable=true) const; // 0x46A490
    static std::int32_t GetTaskType(); // 0x46A4F0
    static bool MakeAbortable(std::int32_t priority); // 0x46A500
    bool ProcessPed(PedDecisionMakerState&) const; // 0x635430
    std::int32_t Type() const { return type_; }
private:
    std::int32_t type_;
};
// Only the constructor/Clone recipe, not inherited RunAnim processing/ownership.
struct ScratchHeadRecipe {
    std::int32_t animGroup{}, animId{135};
    float blendDelta{4.0f};
    std::uint16_t taskType{421};
    bool finished{}, dontInterrupt{}, holdLastFrame{};
};
class SA_CORE_API ScratchHeadTask {
public:
    ScratchHeadTask(); // 0x48DF30 (the issue mislabels Clone 0x48DF60 as constructor)
    std::unique_ptr<ScratchHeadTask> Clone(bool allocationAvailable=true) const; // 0x48DF60
    static bool IsInterruptable(std::uint32_t ped); // 0x48DFD0
    const ScratchHeadRecipe& Recipe() const { return recipe_; }
private:
    ScratchHeadRecipe recipe_;
};
}
