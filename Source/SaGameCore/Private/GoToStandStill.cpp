// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskGoTo.cpp / TaskGoTo.h,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "GoToStandStill.h"
#include <cmath>

namespace sa::gotostand {
void SetTarget(Task& t,const Vector3& target,float radius,float slow,std::uint8_t force) { // 0x46FE60
    if (force || t.target.x != target.x || t.target.y != target.y || t.target.z != target.z ||
        std::isnan(t.radius) || t.slowDownDistance != slow) { // PC compares the old radius to itself.
        t.target = target;
        t.radius = radius;
        t.slowDownDistance = slow;
        t.flags |= 4;
    }
}
void Construct(Task& t,std::int32_t move,const Vector3& target,float radius,float slow,
               std::uint8_t overshoot,std::uint8_t exact) { // 0x668120
    t.subTask = None;
    t.moveState = move;
    t.flags = static_cast<std::uint8_t>((t.flags & 0xE4) | (overshoot & 1) | ((exact & 1) << 1));
    SetTarget(t,target,radius,slow);
    if (t.flags & 2) {
        t.flags &= 0xFE;
        const float minimum = move > 4 ? 1.0f : 0.5f;
        if (minimum > t.radius) t.radius = minimum;
        t.slowDownDistance = 0.0f;
    }
}
std::int32_t GetTaskType() { return 903; } // 0x668230
bool Clone(const Task& t,Task& copy,World& world) { // 0x66CEA0
    if (!world.AllocateTask()) return false;
    Construct(copy,t.moveState,t.target,t.radius,t.slowDownDistance,t.flags & 1,(t.flags >> 1) & 1);
    return true;
}
std::int32_t SelectMoveState(const Vector3& position,const Vector3& target,float run,float sprint) { // 0x668250
    const float x = position.x - target.x, y = position.y - target.y;
    const float xx = x*x, yy = y*y;
    const float distance = xx+yy;
    return distance < run*run ? 4 : distance < sprint*sprint ? 6 : 7;
}
namespace {
void Select(const Task& t,const Ped& ped,GoToState& child) {
    if (t.moveState == 6 || t.moveState == 7)
        child.moveState = SelectMoveState(ped.position,child.target,t.slowDownDistance,
                                         t.moveState == 6 ? 100000000.0f : 10.0f);
}
}
Handle CreateSubTask(const Task& t,std::int32_t type,const Ped& ped,World& world) { // 0x6682D0
    ChildRequest q;
    q.type = type;
    switch (type) {
    case LeaveCar: break; // Read the vehicle after the allocator returns.
    case Pause: q.duration = 1; break;
    case GoTo: break; // Constructor arguments are read after allocation, as in the EXE.
    case Stand:
        q.duration = 1; q.blendDelta = 8.0f;
        if ((t.flags & 2) && t.subTask != None && world.ChildType(t.subTask) == GoTo) {
            const float x = t.target.x-ped.position.x, y = t.target.y-ped.position.y, z = t.target.z-ped.position.z;
            const float pz = z*ped.forward.z, py = y*ped.forward.y, px = x*ped.forward.x;
            const float zy = pz+py;
            const float distance = zy+px; // DotProduct 0x40FDB0 sums Z, Y, X.
            float delta;
            if (ped.extractedVelocityY < 0.01f) delta = 8.0f;
            else if (distance > 0.01f) {
                const float speed = ped.extractedVelocityY*0.5f;
                const float steps = distance/speed;
                const float remaining = steps-1.0f;
                const float duration = remaining*ped.timeStep;
                delta = 50.0f/duration;
                if (delta > 16.0f) delta = 16.0f;
            } else delta = 16.0f;
            q.duration = 2000; q.flag2 = true; q.blendDelta = delta;
        }
        break;
    default: return None;
    }
    const auto child = world.AllocateChild(type);
    if (child != None) {
        if (type == LeaveCar) { q.vehicle = ped.vehicle; q.flag1 = true; }
        if (type == GoTo) {
            q.moveState = t.moveState; q.target = t.target; q.radius = t.radius;
            q.flag2 = (t.flags & 1) != 0;
        }
        world.ConstructChild(child,q);
    }
    // The EXE requires successful allocation when these post-construction writes are needed.
    if (type == GoTo) {
        if (t.flags & 8) world.GoToChild(child).flags |= 0x10;
        if (t.moveState == 6 || t.moveState == 7) Select(t,ped,world.GoToChild(child));
    }
    return child;
}
Handle CreateFirstSubTask(Task& t,const Ped& ped,World& world) { // 0x66DC40
    t.flags &= 0xFB;
    return CreateSubTask(t,ped.inVehicle ? LeaveCar : GoTo,ped,world);
}
Handle CreateNextSubTask(Task& t,const Ped& ped,World& world) { // 0x66DBA0
    switch (world.ChildType(t.subTask)) {
    case LeaveCar: return CreateSubTask(t,ped.inVehicle ? 0x516 : GoTo,ped,world);
    case Stand: return CreateSubTask(t,0x516,ped,world);
    case GoTo:
        t.flags = static_cast<std::uint8_t>((t.flags & ~16) | ((world.GoToChild(t.subTask).flags & 4) << 2));
        return CreateSubTask(t,Stand,ped,world);
    default: return None;
    }
}
Handle ControlSubTask(Task& t,const Ped& ped,World& world) { // 0x668570
    if (t.flags & 4) {
        if (world.AbortChild(t.subTask)) return CreateFirstSubTask(t,ped,world);
    } else if (world.ChildType(t.subTask) == GoTo && (t.moveState == 6 || t.moveState == 7)) {
        Select(t,ped,world.GoToChild(t.subTask));
    }
    return t.subTask;
}
} // namespace sa::gotostand
