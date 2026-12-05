// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Event/Events.{cpp,h},
// EventGroup.cpp and Maths/Vector.cpp. Revision and proof: docs/notes/gunshot_global_events.ru.md.
#include "GunshotGlobalEvents.h"
#include "GunshotGlobalEventsInternal.h"
#include "PedPhysicsInternal.h"
#include <cmath>

namespace sa {
namespace gunshot_detail {
Vector3 Normalize(Vector3 v) { // 0x59C910
    using pedphys::Round24;
    const double x=v.x, y=v.y, z=v.z;
    const double squared=Round24(Round24(Round24(x*x)+Round24(y*y))+Round24(z*z));
    if (squared <= 0.0) { v.x=1.0f; return v; }
    const double inverse=Round24(1.0/Round24(std::sqrt(squared)));
    return {static_cast<float>(Round24(inverse*x)),static_cast<float>(Round24(inverse*y)),
            static_cast<float>(Round24(inverse*z))};
}
} // namespace gunshot_detail

void InitializeGunshotEvent(GunshotEventState& event, GunshotEventKind kind, std::uint32_t source,
                            const Vector3& origin, const Vector3& target, bool silent,
                            const GunshotEventServices& services) { // 0x4AC610, 0x4B1FD0, 0x4B1B60
    // WhizzedBy's base constructor registers while virtual dispatch is still GunShot.
    event.kind=kind==GunshotEventKind::WhizzedBy ? GunshotEventKind::GunShot : kind;
    event.response=GunshotEventResponse{}; // 0x4AC450
    event.source=source;
    event.origin=origin;
    event.target=target;
    event.silent=silent;
    if (event.source) { services.registerReference(event.source); }
    event.kind=kind;
}
void DestroyGunshotEvent(GunshotEventState& event, const GunshotEventServices& services) { // 0x4AC720, 0x4B1C10
    if (event.kind==GunshotEventKind::WhizzedBy) { event.kind=GunshotEventKind::GunShot; }
    if (event.source) { services.cleanReference(event.source); }
}
GunshotEventState* CloneGunshotEditable(const GunshotEventState& event,
                                       const GunshotEventServices& services) { // 0x4B6B20, 0x4B7960, 0x4B7AC0
    auto* copy=services.allocateEvent(event.kind);
    if (copy) { InitializeGunshotEvent(*copy,event.kind,event.source,event.origin,event.target,event.silent,services); }
    return copy;
}
GunshotEventState& CloneGunshotEvent(const GunshotEventState& event,
                                    const GunshotEventServices& services) { // 0x420ED0
    auto& copy=*CloneGunshotEditable(event,services);
    copy.response.taskType=event.response.taskType;
    copy.response.facialTaskType=event.response.facialTaskType;
    copy.response.witnessedFirstHand=event.response.witnessedFirstHand;
    return copy;
}
std::int32_t KnockedOverEventType() { return 43; } // 0x4B1BD0
std::int32_t KnockedOverEventLifeTime() { return 0; } // 0x4B1BE0
float KnockedOverEventSoundLevel() { return 55.0f; } // 0x4B1BF0
std::int32_t KnockedOverEventPriority() { return 37; } // 0x4B1C00
std::uint32_t KnockedOverEventSource(const GunshotEventState& event,
                                    const GunshotEventServices& services) { // 0x4B1CA0
    return event.source ? services.vehicleDriver(event.source) : 0;
}
bool GunshotIsCriminalEvent(const GunshotEventState& event, std::uint8_t entityType,
                            std::int32_t pedType) { // 0x4AC810
    return event.source && entityType==3 && (pedType==0 || pedType==1);
}
bool GunshotWhizzedByAffectsPed(const GunshotEventState& event, bool isPlayer, bool alive,
                               const Vector3& ped) { // 0x4B5120
    if (isPlayer || !alive) { return false; }
    using pedphys::Round24;
    const Vector3 w=gunshot_detail::Normalize({event.target.x-event.origin.x,
                                             event.target.y-event.origin.y,event.target.z-event.origin.z});
    // The dot product is (z*wz + y*wy) + x*wx; its inputs and result stay on x87.
    const double z=Round24(Round24(static_cast<double>(ped.z)-event.origin.z)*w.z);
    const double y=Round24(Round24(static_cast<double>(ped.y)-event.origin.y)*w.y);
    const double x=Round24(Round24(static_cast<double>(ped.x)-event.origin.x)*w.x);
    const double t=Round24(Round24(z+y)+x);
    if (!(t > 0.0)) { return false; }
    const float scaledX=static_cast<float>(Round24(t*w.x));
    const float scaledY=static_cast<float>(Round24(t*w.y));
    const double closestX=Round24(static_cast<double>(scaledX)+event.origin.x);
    // Only the y addition is stored to float before subtraction (0x4B51E2).
    const float closestY=static_cast<float>(Round24(static_cast<double>(scaledY)+event.origin.y));
    const double dx=Round24(static_cast<double>(ped.x)-closestX);
    const double dy=Round24(static_cast<double>(ped.y)-closestY);
    const double squared=Round24(Round24(dy*dy)+Round24(dx*dx)); // z is explicitly discarded
    return squared < 4.0; // 0x8A6264: threshold 2, strict comparison
}
void AddGlobalEventsToGroup(GlobalGunshotEventGroup& events, std::uint32_t group,
                             const GlobalGunshotEventServices& services) { // 0x4AB8A0
    for (std::int32_t i=0;i<events.count;++i) {
        const auto copy=services.cloneEvent(events.events[i]);
        services.addToGroup(group,copy);
        if (copy) { services.destroyEvent(copy); }
    }
}
void AddGlobalEventsToPed(GlobalGunshotEventGroup& events, std::uint32_t ped,
                           const GlobalGunshotEventServices& services) { // 0x4AB9C0
    for (std::int32_t i=0;i<events.count;++i) {
        const auto copy=services.cloneEvent(events.events[i]);
        services.addToPed(ped,copy,false);
        if (copy) { services.destroyEvent(copy); }
    }
}
} // namespace sa
