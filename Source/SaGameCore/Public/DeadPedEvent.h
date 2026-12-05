#pragma once
#include "Weather.h"
#include <cstdint>
#include <functional>
#include <memory>

namespace sa {
// Zero is null. Stable reference fields, registry/entity lifetime and nonthrowing
// callbacks follow ADR 0202. The registry clears fields when their entity disappears.
class SA_CORE_API DeadPedReferences {
public:
    virtual ~DeadPedReferences() = default;
    virtual void Register(std::uint32_t& field) = 0;
    virtual void CleanUp(std::uint32_t& field) = 0;
};
struct DeadPedResponse {
    std::int32_t timeActive{};
    std::uint8_t persistent{}, witnessedFirstHand{1};
    std::int16_t task{200}, facialTask{-1};
};
struct DeadPedSubject {
    Vector3 position;
    bool inWater{}, killedByStealth{};
};
struct DeadPedObserver {
    std::uint32_t handle{};
    Vector3 position, forward;
    bool alive{}, looking{};
    std::uint32_t lookAtEntity{}; // ignored when looking is false
};
class SA_CORE_API DeadPedEvent {
public:
    DeadPedEvent(DeadPedReferences&, std::uint32_t deadPed, std::uint8_t drowned, std::int32_t timeOfDeath); // 0x4ADEA0
    ~DeadPedEvent(); // 0x4ADF70
    DeadPedEvent(const DeadPedEvent&) = delete;
    DeadPedEvent& operator=(const DeadPedEvent&) = delete;
    DeadPedEvent(DeadPedEvent&&) = delete;
    DeadPedEvent& operator=(DeadPedEvent&&) = delete;
    using Allocator=std::function<std::unique_ptr<DeadPedEvent>(DeadPedReferences&, std::uint32_t, std::uint8_t, std::int32_t)>;
    std::unique_ptr<DeadPedEvent> CloneEditable(const Allocator& allocate={}) const; // 0x4B6E70
    std::int32_t GetEventType() const; // 0x4ADF20
    std::int32_t GetLifeTime() const; // 0x4ADF30
    std::uint32_t GetSourceEntity() const; // 0x4ADF40
    float GetLocalSoundLevel() const; // 0x4ADF50
    std::int32_t GetEventPriority() const; // 0x4ADF60
    bool AffectsPed(const DeadPedObserver&, const DeadPedSubject&) const; // 0x4B4830
    const std::uint32_t& deadPed() const { return deadPed_; }
    std::uint8_t drowned() const { return drowned_; }
    std::int32_t timeOfDeath() const { return timeOfDeath_; }
    DeadPedResponse response;
private:
    DeadPedReferences& references_;
    std::uint32_t deadPed_{};
    std::uint8_t drowned_{};
    std::int32_t timeOfDeath_{};
};
}
