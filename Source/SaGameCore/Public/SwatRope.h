#pragma once

#include "SaCoreExport.h"
#include "TimeCycle.h"
#include <cstdint>

// Adapted from gtasa-pc-matching, TaskEmergencyServices.cpp (GPL-3.0).
// CTaskComplexUseSwatRope: docs/notes/swat_rope.ru.md.
namespace sa::swatrope {
using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t TaskNone = 0xC8;
inline constexpr std::int32_t Pause = 0xCA;
inline constexpr std::int32_t Abseil = 0x1A7;
inline constexpr std::int32_t Finished = 0x516;

struct Task {
    Handle subTask{None};
    std::int32_t ropeId{};
    float positionAlongRope{};
    bool fromHeli{};
    Handle heli{None};
};

struct Ped {
    Vector3 position{}, moveSpeed{};
    float health{}, currentHeading{}, aimingHeading{};
    std::uint32_t entityFlags{}, pedFlags{}; // Collision and standing are bit 0 of each.
};

struct Heli {
    std::uint8_t mission{};
    float health{};
};

// Scene queries, child task ownership/dispatch, reference management and audio are the host's.
// The task and clone output must remain at stable addresses while heli references are registered.
class SA_CORE_API World {
public:
    virtual ~World() = default;
    virtual void RegisterHeli(Handle& heli) = 0;
    virtual void CleanUpHeli(Handle& heli) = 0;
    virtual bool AllocateTask() = 0;
    virtual void FreeTask() = 0;
    virtual void DeleteChild(Handle child) = 0;
    virtual Handle CreateChild(std::int32_t type, std::int32_t pauseMs) = 0;
    virtual std::int32_t ChildType(Handle child) = 0;
    virtual bool AbortChild(Handle child, Ped& ped, std::int32_t priority, Handle event) = 0;
    virtual std::int32_t EventType(Handle event) = 0;
    virtual void FindGround(Vector3& position) = 0;
    virtual bool FindCoorsAlongRope(std::int32_t ropeId, float fraction, Vector3& position) = 0;
    virtual void SayRope(const Ped& ped) = 0;
};

SA_CORE_API void Construct(Task& task, std::int32_t ropeId); // 0x659410
SA_CORE_API void Construct(Task& task, std::int32_t ropeId, Handle heli, World& world); // 0x659470
SA_CORE_API bool Clone(const Task& task, Task& copy, World& world); // 0x659C30
// Corresponds to the scalar deleting destructor. Call once; bit 0 requests host allocation release.
SA_CORE_API void Destroy(Task& task, std::uint8_t deleteFlags, World& world); // 0x6594D0 / 0x65A3C0
SA_CORE_API bool MakeAbortable(const Task& task, Ped& ped, std::int32_t priority, Handle event, World& world); // 0x659530
SA_CORE_API Handle CreateSubTask(std::int32_t type, Ped& ped, World& world); // 0x659620
SA_CORE_API Handle CreateFirstSubTask(Ped& ped, World& world); // 0x65A440
SA_CORE_API Handle CreateNextSubTask(const Task& task, Ped& ped, World& world); // 0x65A3E0
SA_CORE_API Handle ControlSubTask(Task& task, Ped& ped, const Heli& heli, float timeStep, World& world); // 0x65A460
} // namespace sa::swatrope
