// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), src/Game/Task/TaskBasic.{cpp,h},
// revision b9840f3f9d4783aeb12f178732f70dabe4159495. Proof: use_effect_task.ru.md.
#include "UseEffectTask.h"

namespace sa {
void InitializeUseEffect(UseEffectTask& task,std::uint32_t effect,std::uint32_t entity,
    const UseEffectServices& services) { // 0x6321F0
    task={};task.effect=effect;task.entity=entity;
    if (task.entity) { services.registerReference(task,false); }
}
std::int32_t UseEffectType() { return 233; } // 0x632260
void DestroyUseEffect(UseEffectTask& task,const UseEffectServices& services) { // 0x632270
    if (task.ped && task.attractor) { services.deregisterPed(task.ped,task.attractor); }
    if (task.entity) { services.cleanReference(task,false); }
    if (task.subTask) { services.destroyChild(task); } // base 0x61A3D0; clear after deleting child
    task.subTask=0;
}
bool MakeUseEffectAbortable(UseEffectTask& task,std::uint32_t ped,std::int32_t priority,
    std::uint32_t event,const UseEffectServices& services) { // 0x6322F0
    if (!services.abortChild(task.subTask,ped,priority,event)) { return false; }
    services.deregisterPed(ped,task.attractor);
    task.attractor=0;task.ped=0;
    if (event && services.childType(task.subTask)==915) {
        // Native caches this position's address before the virtual event-type call.
        const auto& position=services.attractPosition(task.subTask);
        const auto type=services.eventType(event);
        if (type==2 || type==3) {
            const auto& actor=services.ped(ped).position;
            const float dx=actor.x-position.x,dy=actor.y-position.y;
            if (dx*dx+dy*dy<2.25f) {
                const auto other=services.collisionPed(event);
                if (other) {
                    const auto& collision=services.ped(other);
                    const float ox=collision.position.x-position.x,oy=collision.position.y-position.y;
                    if (ox*ox+oy*oy<2.25f && collision.moveState==1) { task.abort=1; }
                }
            }
        }
    }
    return true;
}
std::uint32_t NextUseEffect(UseEffectTask& task,std::uint32_t ped,const UseEffectServices& services) { // 0x632420
    const auto attractor=task.attractor;
    if (attractor && services.relevantAttractor(ped,task.effect,task.entity)==attractor) {
        return services.taskForPed(attractor,ped);
    }
    return 0;
}
std::uint32_t FirstUseEffect(UseEffectTask& task,std::uint32_t ped,const UseEffectServices& services) { // 0x632460
    if (task.ped) { services.cleanReference(task,true); }
    task.ped=ped;
    if (ped) { services.registerReference(task,true); }
    if (task.abort) { task.attractor=0; }
    else if (task.entity || services.scriptedEffectIndex(task.effect)>=0) {
        task.attractor=services.registerPed(ped,task.effect,task.entity,task.moveState);
    } else { task.attractor=0; }
    return task.attractor?services.taskForPed(task.attractor,ped):services.createNoneTask();
}
std::uint32_t ControlUseEffect(UseEffectTask& task,std::uint32_t ped,const UseEffectServices& services) { // 0x632570
    if (services.ped(ped).type==6 && services.wanted().wantedLevel!=0 &&
        WantedCanCopJoinPursuit(services.wanted(),services.pursuit,ped) && services.abortChild(task.subTask,ped,1,0)) {
        services.deregisterPed(ped,task.attractor);
        return 0; // unlike MakeAbortable, this path retains the task's ped/attractor fields
    }
    if (task.attractor) { return services.taskForPed(task.attractor,ped); }
    return services.firstSubTask?services.firstSubTask(task,ped):FirstUseEffect(task,ped,services);
}
UseEffectTask* CloneUseEffect(const UseEffectTask& source,const UseEffectServices& services) { // 0x636710
    auto* clone=services.allocateTask();
    if (clone) { InitializeUseEffect(*clone,source.effect,source.entity,services); }
    return clone;
}
}
