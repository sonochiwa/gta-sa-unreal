#pragma once
#include "SaCoreExport.h"
#include "Collision.h"
#include <cstdint>
#include <memory>

namespace sa {
struct ThreatScannerActivation {
    std::uint8_t everywhere{}, inVehicle{}, duringScriptCommands{};
};
class SA_CORE_API ToggleThreatScannerTask {
public:
    explicit ToggleThreatScannerTask(ThreatScannerActivation activation); // 0x492D10
    // allocationAvailable is the host task-pool allocation result, not a gameplay option.
    std::unique_ptr<ToggleThreatScannerTask> Clone(bool allocationAvailable=true) const; // 0x492D50
    static std::int32_t GetTaskType(); // 0x492DD0
    static bool MakeAbortable(std::int32_t priority); // 0x492DE0
    bool ProcessPed(ThreatScannerActivation& scanner) const; // 0x6337A0
    const ThreatScannerActivation& Activation() const { return activation_; }
private:
    ThreatScannerActivation activation_;
};
struct TriggerLookAtInfo {
    std::uint32_t entity{}; // portable handle, zero is null
    std::int32_t time{}, offsetBone{-1};
    Vector3 offset;
    std::uint8_t useTorso{}; // native bool8 storage, copied without normalization
    float speed{};
    std::int32_t blendTime{}, priority{}; // constructor stores only priority's low signed byte
};
class SA_CORE_API TriggerLookAtServices {
public:
    virtual ~TriggerLookAtServices()=default;
    virtual void RegisterReference(std::uint32_t& slot)=0;
    virtual void CleanUpReference(std::uint32_t& slot)=0;
    // IKChainManager_c::LookAt("TaskTriggerLookAt", ..., force=false).
    virtual void LookAt(std::uint32_t ped, const TriggerLookAtInfo& info)=0;
};
// Services outlive tasks; registered slots keep stable addresses. Entity removal clears
// those slots to zero. Callbacks do not throw or reenter the task.
class SA_CORE_API TriggerLookAtTask {
public:
    TriggerLookAtTask(TriggerLookAtServices&, TriggerLookAtInfo); // 0x634440
    ~TriggerLookAtTask(); // 0x634500, supporting reference cleanup
    TriggerLookAtTask(const TriggerLookAtTask&)=delete;
    TriggerLookAtTask& operator=(const TriggerLookAtTask&)=delete;
    TriggerLookAtTask(TriggerLookAtTask&&)=delete;
    TriggerLookAtTask& operator=(TriggerLookAtTask&&)=delete;
    static std::int32_t GetTaskType(); // 0x6344F0
    std::unique_ptr<TriggerLookAtTask> Clone(bool allocationAvailable=true) const; // 0x634560
    static bool MakeAbortable(std::int32_t priority); // 0x634610
    bool ProcessPed(std::uint32_t ped) const; // 0x634620
    const TriggerLookAtInfo& Info() const { return info_; }
    bool EntityExisted() const { return entityExisted_; }
private:
    TriggerLookAtServices& services_;
    TriggerLookAtInfo info_;
    bool entityExisted_;
};
}
