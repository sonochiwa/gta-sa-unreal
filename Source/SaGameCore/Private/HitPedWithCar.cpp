// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskCollisionResponse.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "HitPedWithCar.h"

namespace sa::hitpedwithcar {
void Construct(Task& t,Handle vehicle,float impulse,World& world) { // 0x6539A0
    t.subTask = None;
    t.vehicle = vehicle;
    t.impulse = impulse;
    t.downTime = 1000;
    if (t.vehicle != None) world.RegisterVehicle(t.vehicle);
}
std::int32_t GetTaskType() { return 505; } // 0x653A20
void Destroy(Task& t,World& world) { // 0x653A30 / CTaskComplex::~CTaskComplex 0x61A3D0
    if (t.vehicle != None) world.CleanUpVehicle(t.vehicle);
    if (t.subTask != None) world.DeleteChild(t.subTask);
    t.subTask = None;
}
Handle ControlSubTask(const Task& t) { return t.subTask; } // 0x653A90
bool HitKillsPed(const Task& t,const Ped& ped) { // 0x653AA0
    const bool player = ped.type == 0 || ped.type == 1;
    return t.impulse > (player ? 20.0f : 12.0f);
}
bool HitHurtsPed(const Task& t,const Ped& ped) { // 0x653AE0
    const bool player = ped.type == 0 || ped.type == 1;
    if (t.impulse > (player ? 10.0f : 6.0f)) return true;
    return ped.damageNormalZ < -0.8f && t.impulse > 3.0f;
}
Vector3 ComputeEvasiveStepMoveDir(const Ped& ped,const Vehicle& vehicle) { // 0x653B40
    const auto side = pedgeometry::HitSide(ped.matrix.position,vehicle.entity);
    const auto& m = vehicle.entity.matrix;
    switch (side) {
    case 1: return {m.right.x * -1.0f,m.right.y * -1.0f,m.right.z * -1.0f};
    case 2: return {m.forward.x * -1.0f,m.forward.y * -1.0f,m.forward.z * -1.0f};
    case 3: return m.right;
    default: return m.forward; // Valid geometry produces sides 0..3.
    }
}
bool Clone(const Task& t,Task& copy,World& world) { // 0x6559B0
    if (!world.AllocateTask()) return false;
    Construct(copy,t.vehicle,t.impulse,world);
    return true;
}
Handle CreateSubTask(const Task& t,std::int32_t type,World& world) { // 0x6560E0
    switch (type) {
    case Kill: case Hurt: case Evasive: case HitBehind: case Fall: case NoTask: break;
    default: return None;
    }
    ChildRequest q;
    q.type = type;
    // The animation is selected before allocation; the rest of the constructor inputs follow it.
    if (type == Fall) {
        switch (t.hitSide) {
        case 0: q.animId = 26; break;
        case 1: q.animId = 25; break;
        case 2: q.animId = 24; break;
        case 3: q.animId = 27; break;
        }
    }
    const auto child = world.AllocateChild(type);
    if (child == None) return None;
    switch (type) {
    case Kill: case Hurt: q.vehicle = t.vehicle; q.impulse = t.impulse; break;
    case Evasive: q.vehicle = t.vehicle; q.direction = t.moveDirection; break;
    case Fall:
        // m_hitSide is established by First: 0 back, 1 left, 2 front, 3 right.
        q.downTime = t.downTime;
        break;
    default: break;
    }
    world.ConstructChild(child,q);
    return child;
}
Handle CreateFirstSubTask(Task& t,const Ped& ped,const Vehicle& vehicle,World& world) { // 0x656300
    t.hitSide = pedgeometry::PedHitSide(ped.matrix,vehicle.moveSpeed);
    if (HitKillsPed(t,ped)) return CreateSubTask(t,Kill,world);
    if (HitHurtsPed(t,ped)) return CreateSubTask(t,Hurt,world);
    t.moveDirection = ComputeEvasiveStepMoveDir(ped,vehicle);
    return CreateSubTask(t,Evasive,world);
}
Handle CreateNextSubTask(const Task& t,World& world) { // 0x657AF0
    switch (world.ChildType(t.subTask)) {
    case Hurt: return world.HurtChildWillKill(t.subTask) ? None : CreateSubTask(t,Fall,world);
    case NoTask: case Fall: case HitBehind: case Evasive: case Kill: return CreateSubTask(t,0x516,world);
    default: return None;
    }
}
} // namespace sa::hitpedwithcar
