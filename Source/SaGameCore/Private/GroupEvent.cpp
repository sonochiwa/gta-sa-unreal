#include "GroupEvent.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/Events.cpp and Events.h (GPL-3.0); verified against 1.0 US.
GroupEvent::GroupEvent(GroupEventServices& services, std::int32_t ped, GroupBaseEventHandle base):
    services_(services), distressedPed_(ped), baseEvent_(base) { // 0x4ADFD0
    if (distressedPed_!=-1) { services_.RegisterPedReference(distressedPed_); }
}
GroupEvent::~GroupEvent() { // 0x4AE070
    if (distressedPed_!=-1) { services_.CleanPedReference(distressedPed_); }
    if (baseEvent_) { services_.DestroyBaseEvent(baseEvent_); }
}
std::int32_t GroupEvent::GetEventType() { return 47; } // 0x4AE030
std::int32_t GroupEvent::GetLifeTime() { return 0; } // 0x4AE040
float GroupEvent::GetLocalSoundLevel() { return 100.0f; } // 0x4AE050
std::int32_t GroupEvent::GetEventPriority() { return 41; } // 0x4AE060
bool GroupEvent::AffectsPed(std::int32_t) { return false; } // 0x4AE0D0
bool GroupEvent::AffectsPedGroup(const PedGroups& groups, int group) const { // 0x4AE0E0
    return groups.IsMember(group,distressedPed_);
}
namespace {
bool IsPlayerCommand(std::int32_t type) {
    return type==54 || type==55 || type==57 || type==71 || type==76 || type==7 || type==77;
}
}
bool GroupEvent::BaseEventTakesPriorityOverBaseEvent(const GroupEvent& other) const { // 0x4AE100
    const bool command=IsPlayerCommand(services_.BaseEventType(baseEvent_));
    const bool otherCommand=IsPlayerCommand(services_.BaseEventType(other.baseEvent_));
    if (command) { return true; }
    if (otherCommand) { return false; }
    return services_.BaseTakesPriority(baseEvent_,other.baseEvent_);
}
std::unique_ptr<GroupEvent> GroupEvent::Clone() const { // 0x4B6EE0
    auto result=services_.AllocateGroupEvent();
    if (result) {
        result->baseEvent_=services_.CloneBaseEvent(baseEvent_);
        result->distressedPed_=distressedPed_;
        if (result->distressedPed_!=-1) { services_.RegisterPedReference(result->distressedPed_); }
    }
    return result;
}
}
