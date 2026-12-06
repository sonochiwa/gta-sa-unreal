#pragma once
#include "PedGeometry.h"
#include "SaCoreExport.h"

// Adapted from gtasa-pc-matching, TaskCollisionResponse.cpp (GPL-3.0).
// CTaskComplexHitPedWithCar: docs/notes/hit_ped_with_car.ru.md.
namespace sa::hitpedwithcar {
using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t NoTask = 200, Fall = 208, HitBehind = 414, Evasive = 502, Kill = 506, Hurt = 507;
struct Task {
    Handle subTask{None}, vehicle{None};
    float impulse{};
    std::int32_t hitSide{}, downTime{1000};
    Vector3 moveDirection{};
};
struct Ped {
    Matrix matrix;
    std::int32_t type{};
    float damageNormalZ{};
};
struct Vehicle {
    pedgeometry::Entity entity;
    Vector3 moveSpeed{};
};
struct ChildRequest {
    std::int32_t type{};
    Handle vehicle{None};
    float impulse{};
    Vector3 direction{};
    std::int32_t animId{}, animGroup{}, downTime{};
};
class SA_CORE_API World {
public:
    virtual ~World() = default;
    virtual void RegisterVehicle(Handle& vehicle) = 0;
    virtual void CleanUpVehicle(Handle& vehicle) = 0;
    virtual bool AllocateTask() = 0;
    virtual Handle AllocateChild(std::int32_t type) = 0;
    virtual void ConstructChild(Handle child,const ChildRequest& request) = 0;
    virtual void DeleteChild(Handle child) = 0;
    virtual std::int32_t ChildType(Handle child) = 0;
    virtual bool HurtChildWillKill(Handle child) = 0;
};
SA_CORE_API void Construct(Task& task,Handle vehicle,float impulse,World& world); // 0x6539A0
SA_CORE_API std::int32_t GetTaskType(); // 0x653A20
SA_CORE_API void Destroy(Task& task,World& world); // 0x653A30; call once.
SA_CORE_API Handle ControlSubTask(const Task& task); // 0x653A90
SA_CORE_API bool HitKillsPed(const Task& task,const Ped& ped); // 0x653AA0
SA_CORE_API bool HitHurtsPed(const Task& task,const Ped& ped); // 0x653AE0
SA_CORE_API Vector3 ComputeEvasiveStepMoveDir(const Ped& ped,const Vehicle& vehicle); // 0x653B40
SA_CORE_API bool Clone(const Task& task,Task& copy,World& world); // 0x6559B0
SA_CORE_API Handle CreateSubTask(const Task& task,std::int32_t type,World& world); // 0x6560E0
SA_CORE_API Handle CreateFirstSubTask(Task& task,const Ped& ped,const Vehicle& vehicle,World& world); // 0x656300
SA_CORE_API Handle CreateNextSubTask(const Task& task,World& world); // 0x657AF0
} // namespace sa::hitpedwithcar
