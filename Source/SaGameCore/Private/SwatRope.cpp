// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskEmergencyServices.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "SwatRope.h"
#include <bit>

namespace sa::swatrope {
namespace {
float Quiet(float value) {
    auto bits = std::bit_cast<std::uint32_t>(value);
    if ((bits & 0x7FFFFFFFu) > 0x7F800000u) bits |= 0x00400000u;
    return std::bit_cast<float>(bits);
}

float AddX87(float accumulator, float memory) {
    const auto a = std::bit_cast<std::uint32_t>(accumulator);
    const auto b = std::bit_cast<std::uint32_t>(memory);
    const auto magnitudeA = a & 0x7FFFFFFFu, magnitudeB = b & 0x7FFFFFFFu;
    const bool nanA = magnitudeA > 0x7F800000u, nanB = magnitudeB > 0x7F800000u;
    // FADD's ST0 is already quiet after FMUL. A signaling memory NaN loses to it;
    // two quiet NaNs choose the larger significand, then the positive sign on a tie.
    if (nanA && nanB) {
        if (!(b & 0x00400000u)) return Quiet(accumulator);
        if (magnitudeA > magnitudeB) return Quiet(accumulator);
        if (magnitudeA < magnitudeB) return Quiet(memory);
        return std::bit_cast<float>((a < b ? a : b) | 0x00400000u);
    }
    if (nanA) return Quiet(accumulator);
    if (nanB) return Quiet(memory);
    return accumulator + memory;
}

void ReleasePed(Ped& ped, bool clearStanding) {
    ped.entityFlags |= 1;
    if (clearStanding) ped.pedFlags &= ~std::uint32_t{1};
    ped.moveSpeed = {};
}
}

void Construct(Task& task, std::int32_t ropeId) { // 0x659410
    task = {};
    task.ropeId = ropeId;
}

void Construct(Task& task, std::int32_t ropeId, Handle heli, World& world) { // 0x659470
    Construct(task, ropeId);
    task.fromHeli = true;
    task.heli = heli;
    world.RegisterHeli(task.heli); // Unconditional, including a reference invalidated by the host.
}

bool Clone(const Task& task, Task& copy, World& world) { // 0x659C30
    if (!world.AllocateTask()) return false;
    if (task.fromHeli) Construct(copy, task.ropeId, task.heli, world);
    else Construct(copy, task.ropeId);
    return true;
}

void Destroy(Task& task, std::uint8_t deleteFlags, World& world) { // 0x6594D0 / 0x65A3C0
    if (task.fromHeli && task.heli != None) world.CleanUpHeli(task.heli);
    if (task.subTask != None) world.DeleteChild(task.subTask); // CTaskComplex::~CTaskComplex 0x61A3D0
    task.subTask = None;
    if (deleteFlags & 1) world.FreeTask();
}

bool MakeAbortable(const Task& task, Ped& ped, std::int32_t priority, Handle event, World& world) { // 0x659530
    // Keep virtual queries in their original short-circuit order. Event is not read at priority 2.
    const bool abort = priority == 2 || world.EventType(event) == 10 || world.EventType(event) == 52
        || world.EventType(event) == 58 || world.EventType(event) == 66 || world.EventType(event) == 64
        || world.EventType(event) == 73 || world.EventType(event) == 41 || ped.health < 20.0f;
    if (!abort || !world.AbortChild(task.subTask, ped, priority, event)) return false;
    ReleasePed(ped, true);
    return true;
}

Handle CreateSubTask(std::int32_t type, Ped& ped, World& world) { // 0x659620
    switch (type) {
    case TaskNone: case Abseil: return world.CreateChild(type, 0);
    case Pause: return world.CreateChild(type, 100000);
    case Finished: ReleasePed(ped, false); return None;
    default: return None;
    }
}

Handle CreateFirstSubTask(Ped& ped, World& world) { // 0x65A440
    return CreateSubTask(Abseil, ped, world);
}

Handle CreateNextSubTask(const Task& task, Ped& ped, World& world) { // 0x65A3E0
    switch (world.ChildType(task.subTask)) {
    case Abseil: return CreateSubTask(Pause, ped, world);
    case TaskNone: case Pause: return CreateSubTask(Finished, ped, world);
    default: return None;
    }
}

Handle ControlSubTask(Task& task, Ped& ped, const Heli& heli, float timeStep, World& world) { // 0x65A460
    if (task.fromHeli && (task.heli == None || heli.mission == 58 || heli.health <= 0.0f)
        && world.AbortChild(task.subTask, ped, 1, None)) {
        ReleasePed(ped, true);
        return None;
    }
    const Handle current = task.subTask; // EBP keeps the original return task across scene queries.
    const auto type = world.ChildType(current);
    if (type != Pause && type != Abseil) return current;
    Vector3 ground = ped.position;
    world.FindGround(ground);
    const float aboveGround = ped.position.z - 2.0f;
    if (aboveGround < ground.z) {
        if (world.AbortChild(task.subTask, ped, 1, None)) return CreateSubTask(TaskNone, ped, world);
        return current;
    }
    const float distanceStep = timeStep * 0.003f;
    task.positionAlongRope = AddX87(distanceStep, task.positionAlongRope);
    Vector3 position;
    if (world.FindCoorsAlongRope(task.ropeId, task.positionAlongRope, position)) {
        ped.position = position; // CPlaceable::SetPosition 0x4241C0: copy the scene coordinates.
        const float turnStep = timeStep * -0.05f;
        ped.aimingHeading = AddX87(turnStep, ped.currentHeading);
        ped.moveSpeed.z = -0.03f;
        world.SayRope(ped);
    } else if (world.AbortChild(task.subTask, ped, 1, None)) {
        return CreateSubTask(TaskNone, ped, world);
    }
    return current;
}
} // namespace sa::swatrope
