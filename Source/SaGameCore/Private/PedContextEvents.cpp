#include "PedContextEvents.h"
#include <new>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp, Events.h (GPL-3.0); checked against 1.0 US.
DontJoinPlayerGroupEvent::DontJoinPlayerGroupEvent(PedContextReferences& references, std::uint32_t ped)
    :references_(references),ped_(ped) { // 0x6090E0
    if (ped_) { references_.Register(ped_); }
}
DontJoinPlayerGroupEvent::~DontJoinPlayerGroupEvent() { // 0x609140
    if (ped_) { references_.CleanUp(ped_); }
}
DraggedOutCarEvent::DraggedOutCarEvent(PedContextReferences& references, std::uint32_t vehicle,
    std::uint32_t draggingPed, std::uint8_t wasDriver)
    :references_(references),vehicle_(vehicle),draggingPed_(draggingPed),wasDriver_(wasDriver) { // 0x4AD250
    if (vehicle_) { references_.Register(vehicle_); }
    if (draggingPed_) { references_.Register(draggingPed_); }
}
DraggedOutCarEvent::~DraggedOutCarEvent() { // 0x4AD330
    if (vehicle_) { references_.CleanUp(vehicle_); }
    if (draggingPed_) { references_.CleanUp(draggingPed_); }
}
std::unique_ptr<DraggedOutCarEvent> DraggedOutCarEvent::CloneEditable(const Allocator& allocate) const { // 0x4B6DC0
    if (allocate) { return allocate(references_,vehicle_,draggingPed_,wasDriver_); }
    return std::unique_ptr<DraggedOutCarEvent>(new (std::nothrow) DraggedOutCarEvent(references_,vehicle_,draggingPed_,wasDriver_));
}
std::int32_t DraggedOutCarEvent::GetEventType() const { return 7; } // 0x4AD2E0
std::int32_t DraggedOutCarEvent::GetLifeTime() const { return 0; } // 0x4AD2F0
std::uint32_t DraggedOutCarEvent::GetSourceEntity() const { return draggingPed_; } // 0x4AD300
float DraggedOutCarEvent::GetLocalSoundLevel() const { return 100.f; } // 0x4AD310
bool DraggedOutCarEvent::AffectsPed(bool alive) const { return alive && draggingPed_!=0; } // 0x4AD3A0
bool DraggedOutCarEvent::AffectsPedGroup(std::uint32_t leader, std::uint32_t player) const { return leader==player; } // 0x4AD3C0
std::int32_t DraggedOutCarEventPriority() { return 40; } // 0x4AD320
bool EscalatorEventAffectsPed(bool alive, bool player, std::optional<std::int16_t> standingModel,
    std::uint16_t stepModel, std::uint16_t stepModel8) { // 0x4B2580
    return alive && !player && standingModel && (*standingModel==stepModel || *standingModel==stepModel8);
}
FireNearbyEvent MakeFireNearbyEvent(const Vector3& position) { // 0x4B1F10
    FireNearbyEvent event;event.position=position;return event;
}
std::int32_t FireNearbyEventType() { return 59; } // 0x4B1F50
std::int32_t FireNearbyEventLifeTime() { return 0; } // 0x4B1F60
std::int32_t FireNearbyEventPriority() { return 17; } // 0x4B1F70
bool FireNearbyEventAffectsPed(bool alive, bool activeExtinguishFiresTask) { return alive && !activeExtinguishFiresTask; } // 0x4B1F90
bool FireNearbyEventTakesPriorityOver() { return true; } // 0x4B1FC0
std::optional<FireNearbyEvent> CloneFireNearbyEvent(const FireNearbyEvent& event, bool allocationSucceeded) { // 0x4B7A70
    if (!allocationSucceeded) { return std::nullopt; }
    return MakeFireNearbyEvent(event.position);
}
}
