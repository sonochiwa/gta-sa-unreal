#pragma once
#include "Fire.h"
#include "PedDamage.h"
#include "SaCoreExport.h"

// Adapted from gtasa-pc-matching, TaskBasic.cpp (GPL-3.0).
// CTaskComplexOnFire: docs/notes/ped_on_fire.ru.md.
namespace sa::pedonfire {
using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t Die = 0xD9;
inline constexpr std::int32_t SmartFlee = 0x38F;

struct Task { Handle subTask{None}; };
struct ChildRequest {
    std::int32_t type{};
    Handle target{None};
    bool scream{};
    float safeDistance{};
    std::int32_t duration{}, checkPeriod{};
    float changeThreshold{};
    std::int32_t weapon{}, animGroup{}, animId{};
    float blendDelta{}, animSpeed{};
    bool stealth{}, falling{};
    std::int32_t fallDirection{};
    bool overRailing{};
};

class SA_CORE_API World {
public:
    virtual ~World() = default;
    bool pedsOnFire{true}; // CLocalisation::PedsOnFire 0x56D2D0.
    std::int32_t entityCheckPeriod{1000};
    float entityChangeThreshold{1.0f};
    virtual bool AllocateTask() = 0;
    virtual Handle AllocateChild(std::int32_t type) = 0;
    virtual void ConstructChild(Handle child, const ChildRequest& request) = 0;
    virtual void DeleteChild(Handle child) = 0;
    virtual Handle PlayerPed() = 0;
    virtual std::int32_t ChildType(Handle child) = 0;
    virtual bool AbortChild(Handle child, PedPhysicsState& ped) = 0; // urgent, null event
    virtual void SayPain(const PedPhysicsState& ped, float probability) = 0; // context 0x15A
    virtual void RegisterKill(const PedPhysicsState& ped, Handle starter, std::int32_t weapon) = 0;
    virtual DamageSource SourceType(Handle source) = 0;
};

struct Context {
    PedPhysicsState& ped;
    Handle& fire; // The ped's link; FireWorld::SetEntityFire must update this same link.
    float damageMultiplier;
    FireManager& fires;
    FireWorld& fireWorld;
    PedDamageWorld& damageWorld;
};

SA_CORE_API void Construct(Task& task); // 0x633390
SA_CORE_API std::int32_t GetTaskType(); // 0x6333B0
SA_CORE_API void Destroy(Task& task, World& world); // 0x6333C0; call once.
SA_CORE_API bool Clone(Task& copy, World& world); // 0x636E30; no transient child state is copied.
SA_CORE_API Handle CreateSubTask(std::int32_t type, World& world); // 0x633470
SA_CORE_API Handle CreateFirstSubTask(World& world); // 0x6391F0
SA_CORE_API Handle CreateNextSubTask(const Task& task, World& world); // 0x6391B0
SA_CORE_API Handle ControlSubTask(Task& task, Context& context, World& world); // 0x639200
} // namespace sa::pedonfire
