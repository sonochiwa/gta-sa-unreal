#pragma once
#include "SaCoreExport.h"
#include "TimeCycle.h"

// Adapted from gtasa-pc-matching, TaskGoTo.cpp / TaskGoTo.h (GPL-3.0).
// CTaskComplexGoToPointAndStandStill: docs/notes/go_to_stand_still.ru.md.
namespace sa::gotostand {
using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t GoTo = 900, Stand = 203, Pause = 202, LeaveCar = 704;
struct Task {
    Handle subTask{None};
    std::int32_t moveState{};
    Vector3 target{};
    float radius{}, slowDownDistance{};
    std::uint8_t flags{}; // overshoot 1, exact 2, new target 4, tracking 8, successful 16.
};
struct GoToState {
    std::int32_t moveState{};
    Vector3 target{};
    float radius{};
    std::uint8_t flags{}; // success 4, overshoot 8, don't-complete-this-frame 16.
};
struct Ped {
    Vector3 position{}, forward{0.0f,1.0f,0.0f};
    float extractedVelocityY{}, timeStep{1.0f};
    bool inVehicle{};
    Handle vehicle{None};
};
struct ChildRequest {
    std::int32_t type{}, moveState{};
    Vector3 target{};
    float radius{};
    std::int32_t duration{};
    float blendDelta{};
    bool flag1{}, flag2{};
    Handle vehicle{None};
};
class SA_CORE_API World {
public:
    virtual ~World() = default;
    virtual bool AllocateTask() = 0;
    virtual Handle AllocateChild(std::int32_t type) = 0;
    virtual void ConstructChild(Handle child, const ChildRequest& request) = 0;
    virtual std::int32_t ChildType(Handle child) = 0;
    virtual bool AbortChild(Handle child) = 0; // urgent, null event
    virtual GoToState& GoToChild(Handle child) = 0;
};
SA_CORE_API void SetTarget(Task& task,const Vector3& target,float radius,float slowDownDistance,
                          std::uint8_t force = 0); // 0x46FE60
// target/radius/slowDownDistance and unused flag bits describe the prior pool cell's storage.
SA_CORE_API void Construct(Task& task,std::int32_t moveState,const Vector3& target,float radius,
                          float slowDownDistance,std::uint8_t overshoot,std::uint8_t exact); // 0x668120
SA_CORE_API std::int32_t GetTaskType(); // 0x668230
SA_CORE_API bool Clone(const Task& task,Task& copy,World& world); // 0x66CEA0
SA_CORE_API std::int32_t SelectMoveState(const Vector3& position,const Vector3& target,
                                      float runDistance,float sprintDistance); // 0x668250
SA_CORE_API Handle CreateSubTask(const Task& task,std::int32_t type,const Ped& ped,World& world); // 0x6682D0
SA_CORE_API Handle CreateFirstSubTask(Task& task,const Ped& ped,World& world); // 0x66DC40
SA_CORE_API Handle CreateNextSubTask(Task& task,const Ped& ped,World& world); // 0x66DBA0
SA_CORE_API Handle ControlSubTask(Task& task,const Ped& ped,World& world); // 0x668570
} // namespace sa::gotostand
