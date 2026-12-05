#include "EventGroupQueue.h"
#include <bit>

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Event/EventGroup.cpp (GPL-3.0); verified against 1.0 US.
void TickEventTime(std::int32_t& time) { // 0x4AB6E2
    time=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(time)+1u);
}
EventGroupQueue::EventGroupQueue(EventGroupServices& services, std::uint32_t ped):services_(services) { // 0x4AB340
    state_.ped=ped;
}
EventGroupQueue::~EventGroupQueue() { Flush(false); } // 0x4AB980
void EventGroupQueue::Flush(bool keepJoinGroupScriptCommands) { // 0x4AB370
    GroupEventHandle kept=0;
    if (keepJoinGroupScriptCommands) {
        for (std::int32_t i=0;i<state_.count;++i) {
            const auto event=state_.events[static_cast<std::size_t>(i)];
            if (services_.EventType(event)==32 && services_.ScriptTaskType(event)==243) {
                kept=event;state_.events[static_cast<std::size_t>(i)]=0;break;
            }
        }
    }
    for (std::int32_t i=0;i<state_.count;++i) {
        auto& event=state_.events[static_cast<std::size_t>(i)];
        if (event) { services_.Destroy(event);event=0; }
    }
    state_.count=0;
    if (kept) { state_.events[0]=kept;state_.count=1; }
}
void EventGroupQueue::Remove(GroupEventHandle event) { // 0x4AB5A0
    if (!event) { return; }
    for (std::int32_t i=0;i<state_.count;++i) {
        auto& slot=state_.events[static_cast<std::size_t>(i)];
        if (slot==event) { slot=0;services_.Destroy(event);return; }
    }
}
bool EventGroupQueue::HasEventOfType(GroupEventHandle incoming) const { // 0x4AB5E0
    if (!incoming) { return true; }
    for (std::int32_t i=0;i<state_.count;++i) {
        if (services_.EventType(incoming)==services_.EventType(state_.events[static_cast<std::size_t>(i)])) { return true; }
    }
    return false;
}
GroupEventHandle EventGroupQueue::GetEventOfType(std::int32_t type) const { // 0x4AB650
    for (std::int32_t i=0;i<state_.count;++i) {
        const auto event=state_.events[static_cast<std::size_t>(i)];
        if (services_.EventType(event)==type) { return event; }
    }
    return 0;
}
bool EventGroupQueue::HasEvent(GroupEventHandle event) const { // 0x4AB6A0
    for (std::int32_t i=0;i<state_.count;++i) {
        if (state_.events[static_cast<std::size_t>(i)]==event) { return true; }
    }
    return false;
}
void EventGroupQueue::TickEvents() { // 0x4AB6D0
    for (std::int32_t i=0;i<state_.count;++i) { TickEventTime(services_.TimeActive(state_.events[static_cast<std::size_t>(i)])); }
}
void EventGroupQueue::Reorganise() { // 0x4AB700
    std::int32_t packed=0;
    for (std::int32_t i=0;i<state_.count;++i) {
        auto& slot=state_.events[static_cast<std::size_t>(i)];
        if (slot) { const auto event=slot;slot=0;state_.events[static_cast<std::size_t>(packed++)]=event; }
    }
    state_.count=packed;
}
bool EventGroupQueue::HasScriptCommandOfTaskType(std::int32_t taskType) const { // 0x4AB840
    for (std::int32_t i=0;i<state_.count;++i) {
        const auto event=state_.events[static_cast<std::size_t>(i)];
        if (event && services_.EventType(event)==32 && services_.ScriptTaskType(event)==taskType) { return true; }
    }
    return false;
}
}
