#pragma once
#include "SaCoreExport.h"
#include "Duck.h"
#include <cstdint>
#include <functional>

namespace sa {
// Stable reference slots, explicit host handles (0 = null); ADR 0202.
struct LeaderAreaWaitTask {
    LeaderAreaWaitTask() = default;
    LeaderAreaWaitTask(const LeaderAreaWaitTask&) = delete;
    LeaderAreaWaitTask& operator=(const LeaderAreaWaitTask&) = delete;
    std::uint32_t parent{}, target{}, startTime{};
    bool timerStarted{}, grabbedStartPosition{}, collisionDisabled{};
};
struct PedInCarWaitTask {
    PedInCarWaitTask() = default;
    PedInCarWaitTask(const PedInCarWaitTask&) = delete;
    PedInCarWaitTask& operator=(const PedInCarWaitTask&) = delete;
    std::uint32_t parent{}, target{};
    bool walkingToDoor{};
};
struct WaitConditionActor {
    std::uint32_t handle{}, entityFlags{};
    std::int32_t moveState{}, moveStateAnim{};
    float moveBlendRatio{};
};
struct LeaderAreaWaitInputs {
    std::uint32_t time{};
    std::int32_t entryExitState{}, motionAnimGroup{};
    std::uint8_t actorArea{}, targetArea{};
    bool inVehicle{}, ducking{}, hasPlayerData{};
    float timeStep{1.0f};
};
struct PedInCarWaitInputs { bool isPlayer{}, stuckUnderCar{}, inVehicle{}; };
struct PedWaitConditionServices {
    std::function<void(std::uint32_t&)> registerReference;
    std::function<void(std::uint32_t&)> cleanReference;
    std::function<bool(std::uint32_t, std::int32_t)> findActiveTask;
    std::function<DuckTask*(std::uint32_t)> findDuckTask; // GetTaskDuck(false), stable core task
    std::function<void(std::int32_t, float)> blendIdle; // anim 3, supplied motion group
    std::function<LeaderAreaWaitTask*()> allocateLeader;
    std::function<PedInCarWaitTask*()> allocateCar;
};
SA_CORE_API void InitializeLeaderAreaWait(LeaderAreaWaitTask&, std::uint32_t target, const PedWaitConditionServices&); // 0x5F67B0
SA_CORE_API void DestroyLeaderAreaWait(LeaderAreaWaitTask&, const PedWaitConditionServices&); // base 0x6355E0
SA_CORE_API LeaderAreaWaitTask* CloneLeaderAreaWait(const LeaderAreaWaitTask&, const PedWaitConditionServices&); // 0x5F67F0
SA_CORE_API std::int32_t LeaderAreaWaitType(); // 0x5F6870
SA_CORE_API bool AbortLeaderAreaWait(WaitConditionActor&, std::int32_t priority); // 0x6356A0
SA_CORE_API bool ProcessLeaderAreaWait(LeaderAreaWaitTask&, WaitConditionActor&, const LeaderAreaWaitInputs&,
                                      const PedWaitConditionServices&); // 0x6356C0, base 0x635640
SA_CORE_API void InitializePedInCarWait(PedInCarWaitTask&, std::uint32_t target, const PedWaitConditionServices&); // 0x649620
SA_CORE_API void DestroyPedInCarWait(PedInCarWaitTask&, const PedWaitConditionServices&); // 0x6496A0
SA_CORE_API PedInCarWaitTask* ClonePedInCarWait(const PedInCarWaitTask&, const PedWaitConditionServices&); // 0x64A520
SA_CORE_API std::int32_t PedInCarWaitType(); // 0x649680
SA_CORE_API bool AbortPedInCarWait(); // 0x649690
SA_CORE_API bool ProcessPedInCarWait(PedInCarWaitTask&, WaitConditionActor&, const PedInCarWaitInputs&,
                                    const PedWaitConditionServices&); // 0x649700
} // namespace sa
