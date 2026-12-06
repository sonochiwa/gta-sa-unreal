// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskBasic.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "PedOnFire.h"

namespace sa::pedonfire {
void Construct(Task& task) { task = {}; } // 0x633390
std::int32_t GetTaskType() { return 0xFA; } // 0x6333B0
void Destroy(Task& task, World& world) { // 0x6333C0 / CTaskComplex::~CTaskComplex 0x61A3D0
    if (task.subTask != None) world.DeleteChild(task.subTask);
    task.subTask = None;
}
bool Clone(Task& copy, World& world) { // 0x636E30
    if (!world.AllocateTask()) return false;
    Construct(copy);
    return true;
}

Handle CreateSubTask(std::int32_t type, World& world) { // 0x633470
    if (type != Die && type != SmartFlee) return None;
    const Handle child = world.AllocateChild(type);
    if (child == None) return None;
    ChildRequest request;
    request.type = type;
    if (type == SmartFlee) {
        request.safeDistance = 1000.0f;
        request.duration = 100000;
        request.checkPeriod = world.entityCheckPeriod;
        request.changeThreshold = world.entityChangeThreshold;
        request.target = world.PlayerPed();
    } else {
        request.animId = 15;
        request.blendDelta = 4.0f;
    }
    world.ConstructChild(child, request);
    return child;
}
Handle CreateFirstSubTask(World& world) { return CreateSubTask(SmartFlee, world); } // 0x6391F0
Handle CreateNextSubTask(const Task& task, World& world) { // 0x6391B0
    const auto type = world.ChildType(task.subTask);
    if (type == Die || type == SmartFlee) return CreateSubTask(0x516, world);
    return None;
}

Handle ControlSubTask(Task& task, Context& c, World& world) { // 0x639200
    const Handle current = task.subTask;
    if ((c.ped.physicalFlags & PedPhysicalFlag::kSubmergedInWater) && c.fire != None)
        c.fires.Extinguish(c.fire, c.fireWorld);
    if (world.ChildType(task.subTask) != SmartFlee) return current;
    if (c.fire == None) return world.AbortChild(task.subTask, c.ped) ? None : current;
    if (world.pedsOnFire) world.SayPain(c.ped, 0.1f);
    PedDamageEvent damage;
    if (!(c.ped.physicalFlags & 0x80000u)) { // ComputeFireDamage 0x6333D0
        damage.source = c.fire == None ? None : c.fires.fires[static_cast<std::size_t>(c.fire)].entityStartedFire;
        damage.sourceType = damage.source == None ? DamageSource::None : world.SourceType(damage.source);
        damage.weapon = 0x25;
        damage.piece = 3;
        ComputeDamageResponse(c.ped, damage, FireDamage(c.fireWorld.timeStep, c.damageMultiplier),
                              false, false, c.damageWorld);
    }
    if (!damage.response.healthZero || !world.AbortChild(task.subTask, c.ped)) return current;
    const auto next = CreateSubTask(Die, world);
    // The EXE rereads the fire and starter after constructing the death task, even on allocation failure.
    world.RegisterKill(c.ped, c.fires.fires[static_cast<std::size_t>(c.fire)].entityStartedFire, 0x12);
    return next;
}
} // namespace sa::pedonfire
