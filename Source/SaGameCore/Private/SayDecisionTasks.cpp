#include "SayDecisionTasks.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// TaskSecondary.h, TaskAnims.h, TaskBasic.cpp/.h and PedIntelligence.cpp (GPL-3.0).
SayTask::SayTask(std::int32_t id, std::int32_t duration):id_(id),duration_(duration) {} // 0x48E360
SayTask::~SayTask()=default; // 0x48E4E0
std::unique_ptr<SayTask> SayTask::Clone(bool allocationAvailable) const { // 0x48E390
    return allocationAvailable ? std::make_unique<SayTask>(id_,duration_) : nullptr;
}
std::int32_t SayTask::GetTaskType() { return 301; } // 0x48E420
bool SayTask::MakeAbortable(std::int32_t) { return true; } // 0x48E430
bool SayTask::ProcessPed(std::uint32_t ped, SayTaskServices& services) { // 0x48E440
    if (!timer_.active) {
        timer_.start=services.TimeInMilliseconds();timer_.duration=static_cast<std::uint32_t>(duration_);timer_.active=1;
    }
    services.Say(ped,static_cast<std::uint16_t>(id_));
    if (!timer_.active) { return false; }
    if (timer_.stopped) { timer_.start=services.TimeInMilliseconds();timer_.stopped=0; }
    return services.TimeInMilliseconds()>=timer_.start+timer_.duration;
}
void SetPedDecisionMakerType(PedDecisionMakerState& state, std::int32_t type) { // 0x600B50
    if (state.type==0) { state.inGroup=type; }
    else if (type==0) { state.inGroup=state.type;state.type=0; }
    else { state.type=type; }
    if (state.type==7) { state.respectedFriendCount=15;state.respectedFriendRange=5.0f; }
}
SetCharDecisionMakerTask::SetCharDecisionMakerTask(std::int32_t type):type_(type) {} // 0x46A470
SetCharDecisionMakerTask::~SetCharDecisionMakerTask()=default; // 0x46AF10
std::unique_ptr<SetCharDecisionMakerTask> SetCharDecisionMakerTask::Clone(bool allocationAvailable) const { // 0x46A490
    return allocationAvailable ? std::make_unique<SetCharDecisionMakerTask>(type_) : nullptr;
}
std::int32_t SetCharDecisionMakerTask::GetTaskType() { return 271; } // 0x46A4F0
bool SetCharDecisionMakerTask::MakeAbortable(std::int32_t) { return false; } // 0x46A500
bool SetCharDecisionMakerTask::ProcessPed(PedDecisionMakerState& state) const { // 0x635430
    SetPedDecisionMakerType(state,type_);return true;
}
ScratchHeadTask::ScratchHeadTask()=default; // 0x48DF30
std::unique_ptr<ScratchHeadTask> ScratchHeadTask::Clone(bool allocationAvailable) const { // 0x48DF60
    return allocationAvailable ? std::make_unique<ScratchHeadTask>() : nullptr;
}
bool ScratchHeadTask::IsInterruptable(std::uint32_t) { return false; } // 0x48DFD0
}
