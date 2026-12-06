#pragma once
#include "Fire.h"
#include "SaCoreExport.h"

// Adapted from gtasa-pc-matching, TaskThreatResponse.cpp (GPL-3.0).
// CTaskComplexExtinguishFires: docs/notes/extinguish_fires.ru.md.
namespace sa::extinguishfires {
using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t GoTo = 0x387;
inline constexpr std::int32_t Stand = 0xCB;
inline constexpr std::int32_t Gun = 0x3FC;
struct Task { Handle subTask{None}; std::int32_t fire{None}; };
struct ChildRequest {
    std::int32_t type{};
    Vector3 position{};
    std::int32_t moveState{};
    float radius{}, slowDownDistance{};
    std::int32_t duration{};
    float blendDelta{};
    std::int8_t command{};
    std::int16_t burstLength{};
    std::int32_t maxDuration{};
    bool flag1{}, flag2{};
};
class SA_CORE_API World {
public:
    virtual ~World() = default;
    float slowDownDistance{2.0f};
    virtual bool AllocateTask() = 0;
    virtual Handle AllocateChild(std::int32_t type) = 0;
    virtual void ConstructChild(Handle child, const ChildRequest& request) = 0;
    virtual void DeleteChild(Handle child) = 0;
    virtual std::int32_t ChildType(Handle child) = 0;
    virtual bool AbortChild(Handle child) = 0; // urgent, null event
    virtual void RetargetGoTo(Handle child, const Vector3& position, float radius, float slowDownDistance) = 0;
};
struct Context {
    const Vector3& pedPosition;
    std::int32_t activeWeapon;
    FireManager& fires;
    FireWorld& fireWorld;
};
SA_CORE_API void Construct(Task& task); // 0x6975C0
SA_CORE_API std::int32_t GetTaskType(); // 0x6975E0
SA_CORE_API void Destroy(Task& task, World& world); // 0x6975F0; call once.
SA_CORE_API bool Clone(Task& copy, World& world); // 0x6977B0
SA_CORE_API std::int32_t GetNearestFire(const Context& context); // 0x697600
SA_CORE_API Handle CreateFirstSubTask(Task& task, Context& context, World& world); // 0x698290
SA_CORE_API Handle CreateNextSubTask(Task& task, Context& context, World& world); // 0x698110
SA_CORE_API Handle ControlSubTask(Task& task, Context& context, World& world); // 0x698330
} // namespace sa::extinguishfires
