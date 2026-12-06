// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskThreatResponse.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "ExtinguishFires.h"

namespace sa::extinguishfires {
void Construct(Task& task) { task = {}; } // 0x6975C0
std::int32_t GetTaskType() { return 0x25C; } // 0x6975E0
void Destroy(Task& task, World& world) { // 0x6975F0 / CTaskComplex::~CTaskComplex 0x61A3D0
    if (task.subTask != None) world.DeleteChild(task.subTask);
    task.subTask = None;
}
bool Clone(Task& copy, World& world) { // 0x6977B0
    if (!world.AllocateTask()) return false;
    Construct(copy);
    return true;
}
std::int32_t GetNearestFire(const Context& c) { // 0x697600
    const auto fire = c.fires.FindNearestFire(c.pedPosition, false, false, c.fireWorld);
    if (fire == None) return None;
    const auto& position = c.fires.fires[static_cast<std::size_t>(fire)].position;
    const float x = c.pedPosition.x - position.x, y = c.pedPosition.y - position.y, z = c.pedPosition.z - position.z;
    const float zz = z * z, xx = x * x, yy = y * y;
    const float zx = zz + xx;
    const float distance = zx + yy; // The executable sums Z, X, Y, in that order.
    return distance > 20.0f * 20.0f ? None : fire;
}
Handle CreateFirstSubTask(Task& task, Context& c, World& world) { // 0x698290
    task.fire = GetNearestFire(c);
    if (task.fire == None) return None;
    const auto child = world.AllocateChild(GoTo);
    if (child == None) return None;
    ChildRequest q;
    q.type = GoTo;
    q.position = c.fires.fires[static_cast<std::size_t>(task.fire)].position;
    q.moveState = 6;
    q.radius = 1.5f;
    q.slowDownDistance = world.slowDownDistance;
    world.ConstructChild(child, q);
    return child;
}
Handle CreateNextSubTask(Task& task, Context& c, World& world) { // 0x698110
    switch (world.ChildType(task.subTask)) {
    case GoTo: {
        const auto fire = GetNearestFire(c);
        if (fire != task.fire) return CreateFirstSubTask(task, c, world);
        const auto type = c.activeWeapon == 0x2A ? Gun : Stand;
        const auto child = world.AllocateChild(type);
        if (child == None) return None;
        ChildRequest q;
        q.type = type;
        if (type == Gun) {
            q.position = c.fires.fires[static_cast<std::size_t>(fire)].position;
            q.command = 5;
            q.burstLength = 1;
            q.maxDuration = -1;
        } else {
            q.duration = 2000;
            q.blendDelta = 8.0f;
        }
        world.ConstructChild(child, q);
        return child;
    }
    case Stand: case Gun:
        if (GetNearestFire(c) == task.fire) {
            c.fires.Extinguish(task.fire, c.fireWorld);
            task.fire = None;
        }
        return CreateFirstSubTask(task, c, world);
    default: return None;
    }
}
Handle ControlSubTask(Task& task, Context& c, World& world) { // 0x698330
    if (world.ChildType(task.subTask) == Gun) {
        if (GetNearestFire(c) != task.fire && world.AbortChild(task.subTask))
            return CreateFirstSubTask(task, c, world);
    } else if (world.ChildType(task.subTask) == GoTo) {
        const auto fire = GetNearestFire(c);
        if (fire == None) return None;
        if (task.fire != fire) {
            task.fire = fire;
            world.RetargetGoTo(task.subTask, c.fires.fires[static_cast<std::size_t>(fire)].position,
                              1.5f, world.slowDownDistance);
        }
    }
    return task.subTask;
}
} // namespace sa::extinguishfires
