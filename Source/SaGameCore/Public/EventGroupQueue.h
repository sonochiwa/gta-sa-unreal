#pragma once
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <optional>

namespace sa {
using GroupEventHandle=std::uint32_t; // zero is null, never a process pointer
struct EventGroupQueueState {
    std::uint32_t ped{};
    std::int32_t count{};
    std::array<GroupEventHandle,16> events{};
};
// The pool outlives the queue; handles in the counted prefix are unique and owned
// by this queue. Getters are pure, callbacks do not throw or modify queue state.
class SA_CORE_API EventGroupServices {
public:
    virtual ~EventGroupServices() = default;
    virtual std::int32_t EventType(GroupEventHandle) const = 0;
    virtual std::optional<std::int32_t> ScriptTaskType(GroupEventHandle) const = 0;
    virtual std::int32_t& TimeActive(GroupEventHandle) = 0;
    virtual void Destroy(GroupEventHandle) = 0;
};
// Native INC dword: signed storage with modulo-2^32 increment, no C++ signed overflow.
SA_CORE_API void TickEventTime(std::int32_t& time); // 0x4AB6E2, in TickEvents 0x4AB6D0
class SA_CORE_API EventGroupQueue {
public:
    EventGroupQueue(EventGroupServices&, std::uint32_t ped); // 0x4AB340
    ~EventGroupQueue(); // 0x4AB980: Flush(false)
    EventGroupQueue(const EventGroupQueue&) = delete;
    EventGroupQueue& operator=(const EventGroupQueue&) = delete;
    EventGroupQueue(EventGroupQueue&&) = delete;
    EventGroupQueue& operator=(EventGroupQueue&&) = delete;
    // Host insertion/loading must keep count in 0..16 and preserve unique ownership.
    EventGroupQueueState& State() { return state_; }
    const EventGroupQueueState& State() const { return state_; }
    void Flush(bool keepJoinGroupScriptCommands); // 0x4AB370
    void Remove(GroupEventHandle); // 0x4AB5A0: leaves a hole and keeps count
    bool HasEventOfType(GroupEventHandle incoming) const; // 0x4AB5E0: null incoming is true
    GroupEventHandle GetEventOfType(std::int32_t type) const; // 0x4AB650: first match
    bool HasEvent(GroupEventHandle) const; // 0x4AB6A0: null may match a hole
    void TickEvents(); // 0x4AB6D0
    void Reorganise(); // 0x4AB700: stable compaction
    bool HasScriptCommandOfTaskType(std::int32_t taskType) const; // 0x4AB840: null slots allowed
    // Typed event queries, TickEvents and Flush(true) require a compact prefix,
    // just as their native dereferences do. Reorganise after removing an event.
private:
    EventGroupServices& services_;
    EventGroupQueueState state_;
};
}
