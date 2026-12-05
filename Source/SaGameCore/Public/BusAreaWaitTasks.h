#pragma once
#include "SaCoreExport.h"
#include "Collision.h"
#include <array>
#include <cstdint>
#include <memory>

namespace sa {
struct BusWaitVehicle {
    std::uint32_t handle{}; // zero is a null scanner slot
    bool isBus{};
    Vector3 speed;
    std::uint8_t passengers{},capacity{};
};
class SA_CORE_API WaitForBusTask {
public:
    WaitForBusTask(); // 0x632A50
    ~WaitForBusTask(); // 0x632A90: no owned resources/references
    static std::int32_t GetTaskType(); // 0x632A70
    static bool MakeAbortable(std::int32_t priority); // 0x632A80
    std::unique_ptr<WaitForBusTask> Clone(bool allocationAvailable=true) const; // 0x636AD0
    bool ProcessPed(const std::array<BusWaitVehicle,16>& nearby); // 0x632AA0
    std::uint32_t bus{}; // host-owned vehicle handle; native no-match path retains it
};
// Used by the area wait's stable target-ped slot. Service outlives all tasks;
// entity removal writes zero to registered slots. No throwing/reentrant callbacks.
class SA_CORE_API AreaWaitReferences {
public:
    virtual ~AreaWaitReferences()=default;
    virtual void Register(std::uint32_t& slot)=0;
    virtual void Clean(std::uint32_t& slot)=0;
};
}
