#include "ThreatLookTasks.h"
#include <bit>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskBasic.cpp and TaskBasic.h (GPL-3.0); verified against 1.0 US.
ToggleThreatScannerTask::ToggleThreatScannerTask(ThreatScannerActivation activation):activation_(activation) {} // 0x492D10
std::unique_ptr<ToggleThreatScannerTask> ToggleThreatScannerTask::Clone(bool allocationAvailable) const { // 0x492D50
    return allocationAvailable ? std::make_unique<ToggleThreatScannerTask>(activation_) : nullptr;
}
std::int32_t ToggleThreatScannerTask::GetTaskType() { return 1301; } // 0x492DD0
bool ToggleThreatScannerTask::MakeAbortable(std::int32_t) { return false; } // 0x492DE0
bool ToggleThreatScannerTask::ProcessPed(ThreatScannerActivation& scanner) const { // 0x6337A0
    scanner=activation_;
    return true;
}
TriggerLookAtTask::TriggerLookAtTask(TriggerLookAtServices& services, TriggerLookAtInfo info): // 0x634440
    services_(services), info_(info), entityExisted_(info.entity!=0) {
    info_.priority=std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(info.priority));
    if (info_.entity) { services_.RegisterReference(info_.entity); }
}
TriggerLookAtTask::~TriggerLookAtTask() { // 0x634500
    if (info_.entity) { services_.CleanUpReference(info_.entity); }
}
std::int32_t TriggerLookAtTask::GetTaskType() { return 269; } // 0x6344F0
std::unique_ptr<TriggerLookAtTask> TriggerLookAtTask::Clone(bool allocationAvailable) const { // 0x634560
    auto info=info_;
    if (info.offsetBone>-1 && !info.entity) { info.offsetBone=-1;info.time=100; }
    return allocationAvailable ? std::make_unique<TriggerLookAtTask>(services_,info) : nullptr;
}
bool TriggerLookAtTask::MakeAbortable(std::int32_t) { return true; } // 0x634610
bool TriggerLookAtTask::ProcessPed(std::uint32_t ped) const { // 0x634620
    if (entityExisted_ && !info_.entity) { return true; }
    services_.LookAt(ped,info_);
    return true;
}
}
