#include "DeadPedEvent.h"
#include "PedPhysicsInternal.h"
#include <new>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp, Events.h (GPL-3.0); verified against 1.0 US.
DeadPedEvent::DeadPedEvent(DeadPedReferences& references, std::uint32_t deadPed,
    std::uint8_t drowned, std::int32_t timeOfDeath)
    :references_(references),deadPed_(deadPed),drowned_(drowned),timeOfDeath_(timeOfDeath) { // 0x4ADEA0
    if (deadPed_) { references_.Register(deadPed_); }
}
DeadPedEvent::~DeadPedEvent() { // 0x4ADF70
    if (deadPed_) { references_.CleanUp(deadPed_); }
}
std::unique_ptr<DeadPedEvent> DeadPedEvent::CloneEditable(const Allocator& allocate) const { // 0x4B6E70
    if (allocate) { return allocate(references_,deadPed_,drowned_,timeOfDeath_); }
    return std::unique_ptr<DeadPedEvent>(new (std::nothrow) DeadPedEvent(references_,deadPed_,drowned_,timeOfDeath_));
}
std::int32_t DeadPedEvent::GetEventType() const { return 11; } // 0x4ADF20
std::int32_t DeadPedEvent::GetLifeTime() const { return 0; } // 0x4ADF30
std::uint32_t DeadPedEvent::GetSourceEntity() const { return deadPed_; } // 0x4ADF40
float DeadPedEvent::GetLocalSoundLevel() const { return 60.f; } // 0x4ADF50
std::int32_t DeadPedEvent::GetEventPriority() const { return 15; } // 0x4ADF60
bool DeadPedEvent::AffectsPed(const DeadPedObserver& observer, const DeadPedSubject& subject) const { // 0x4B4830
    if (!deadPed_ || observer.handle==deadPed_ || !observer.alive) { return false; }
    if (observer.looking && observer.lookAtEntity==deadPed_) { return false; }
    if (subject.inWater) { return false; }
    using pedphys::Round24;
    const double dx=Round24(static_cast<double>(subject.position.x)-observer.position.x);
    const double dy=Round24(static_cast<double>(subject.position.y)-observer.position.y);
    const double dz=Round24(static_cast<double>(subject.position.z)-observer.position.z);
    const double squared=Round24(Round24(Round24(dz*dz)+Round24(dy*dy))+Round24(dx*dx));
    const float distance=static_cast<float>(squared); // native FSTP dword before the range tests
    if (subject.killedByStealth) {
        const auto& forward=observer.forward;
        const double dot=Round24(Round24(Round24(dz*forward.z)+Round24(dy*forward.y))+Round24(dx*forward.x));
        if (dot<0.0 || distance>Round24(8.0*8.0)) { return false; }
    }
    const double normalSquared=Round24(20.0*20.0);
    return distance<normalSquared;
}
}
