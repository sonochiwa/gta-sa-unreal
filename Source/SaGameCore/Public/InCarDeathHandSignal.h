#pragma once
#include "SaCoreExport.h"
#include "PedPhysics.h"
#include <cstdint>
#include <memory>

namespace sa {
using HandSignalTaskHandle=std::uint32_t;
class SA_CORE_API DoHandSignalServices {
public:
    virtual ~DoHandSignalServices()=default;
    virtual bool OnScreen(std::uint32_t ped) const=0;
    virtual HandSignalTaskHandle PartialTask(std::uint32_t ped) const=0;
    virtual std::int32_t TaskType(HandSignalTaskHandle) const=0;
    virtual void AbortUrgent(std::uint32_t ped,HandSignalTaskHandle)=0; // priority 1, null event; result ignored
    virtual HandSignalTaskHandle CreateHandSignal()=0; // PlayHandSignalAnim(-1,4.0), null on pool failure
    virtual void SetPartialTask(std::uint32_t ped,HandSignalTaskHandle)=0; // task manager slot 4; ownership transfer
};
class SA_CORE_API DoHandSignalTask {
public:
    DoHandSignalTask(); // 0x660880
    ~DoHandSignalTask(); // 0x6608B0: no owned resources
    static std::int32_t GetTaskType(); // 0x6608A0
    std::unique_ptr<DoHandSignalTask> Clone(bool allocationAvailable=true) const; // 0x6608C0
    static bool MakeAbortable(std::int32_t priority); // 0x660930
    bool ProcessPed(std::uint32_t ped,DoHandSignalServices&); // 0x660940
    std::uint8_t initialised{}; // native byte, copied by Clone
};
class SA_CORE_API DrownInCarServices {
public:
    virtual ~DrownInCarServices()=default;
    // CPed::SetPedState(DIE): release held entity and clear its special radar blip
    // when present. Called before the core writes pedState; no task reentry.
    virtual void PreparePedDying(std::uint32_t ped)=0;
    virtual std::uint32_t FocusPed() const=0;
    virtual void IncrementTimesDrowned()=0; // CStats::IncrementStat(170,1.0)
    virtual std::uint32_t TimeInMilliseconds() const=0;
    virtual void AddDeathEvent(std::uint32_t ped,std::uint32_t time,bool drowned,bool force)=0;
};
// Focus ped must have a valid vehicle. Services outlive the call; callbacks must
// not reenter it. Vehicle status preserves the low three entity-type bits.
SA_CORE_API bool ProcessDrownInCar(PedPhysicsState&,std::uint32_t ped,std::uint8_t& vehicleTypeStatus,DrownInCarServices&); // 0x62FF70
}
