#pragma once
#include "Weather.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace sa {
// Zero is null. The registry and entities outlive registrations, fields stay at
// stable addresses, and callbacks do not throw or change unrelated state (ADR 0202).
class SA_CORE_API PedContextReferences {
public:
    virtual ~PedContextReferences() = default;
    virtual void Register(std::uint32_t& field) = 0;
    virtual void CleanUp(std::uint32_t& field) = 0;
};
struct PedContextResponse {
    std::int32_t timeActive{};
    std::uint8_t persistent{}, witnessedFirstHand{1};
    std::int16_t task{200}, facialTask{-1};
};
class SA_CORE_API DontJoinPlayerGroupEvent {
public:
    DontJoinPlayerGroupEvent(PedContextReferences&, std::uint32_t ped); // 0x6090E0
    ~DontJoinPlayerGroupEvent(); // 0x609140
    DontJoinPlayerGroupEvent(const DontJoinPlayerGroupEvent&) = delete;
    DontJoinPlayerGroupEvent& operator=(const DontJoinPlayerGroupEvent&) = delete;
    DontJoinPlayerGroupEvent(DontJoinPlayerGroupEvent&&) = delete;
    DontJoinPlayerGroupEvent& operator=(DontJoinPlayerGroupEvent&&) = delete;
    const std::uint32_t& ped() const { return ped_; }
    std::int32_t timeActive{};
    std::uint8_t persistent{};
private:
    PedContextReferences& references_;
    std::uint32_t ped_{};
};
class SA_CORE_API DraggedOutCarEvent {
public:
    DraggedOutCarEvent(PedContextReferences&, std::uint32_t vehicle, std::uint32_t draggingPed, std::uint8_t wasDriver); // 0x4AD250
    ~DraggedOutCarEvent(); // 0x4AD330
    DraggedOutCarEvent(const DraggedOutCarEvent&) = delete;
    DraggedOutCarEvent& operator=(const DraggedOutCarEvent&) = delete;
    DraggedOutCarEvent(DraggedOutCarEvent&&) = delete;
    DraggedOutCarEvent& operator=(DraggedOutCarEvent&&) = delete;
    using Allocator=std::function<std::unique_ptr<DraggedOutCarEvent>(PedContextReferences&, std::uint32_t, std::uint32_t, std::uint8_t)>;
    std::unique_ptr<DraggedOutCarEvent> CloneEditable(const Allocator& allocate={}) const; // 0x4B6DC0
    std::int32_t GetEventType() const; // 0x4AD2E0
    std::int32_t GetLifeTime() const; // 0x4AD2F0
    std::uint32_t GetSourceEntity() const; // 0x4AD300
    float GetLocalSoundLevel() const; // 0x4AD310
    bool AffectsPed(bool alive) const; // 0x4AD3A0
    bool AffectsPedGroup(std::uint32_t leader, std::uint32_t player) const; // 0x4AD3C0
    const std::uint32_t& vehicle() const { return vehicle_; }
    const std::uint32_t& draggingPed() const { return draggingPed_; }
    std::uint8_t wasDriver() const { return wasDriver_; }
    PedContextResponse response;
private:
    PedContextReferences& references_;
    std::uint32_t vehicle_{}, draggingPed_{};
    std::uint8_t wasDriver_{};
};
SA_CORE_API std::int32_t DraggedOutCarEventPriority(); // 0x4AD320
// MOVSX entity model is compared against MOVZX model globals; negative models
// do not equal an unsigned global with the same low 16 bits.
SA_CORE_API bool EscalatorEventAffectsPed(bool alive, bool player, std::optional<std::int16_t> standingModel,
    std::uint16_t stepModel, std::uint16_t stepModel8); // 0x4B2580
struct FireNearbyEvent {
    PedContextResponse response;
    Vector3 position;
};
SA_CORE_API FireNearbyEvent MakeFireNearbyEvent(const Vector3& position); // 0x4B1F10
SA_CORE_API std::int32_t FireNearbyEventType(); // 0x4B1F50
SA_CORE_API std::int32_t FireNearbyEventLifeTime(); // 0x4B1F60
SA_CORE_API std::int32_t FireNearbyEventPriority(); // 0x4B1F70
SA_CORE_API bool FireNearbyEventAffectsPed(bool alive, bool activeExtinguishFiresTask); // 0x4B1F90
SA_CORE_API bool FireNearbyEventTakesPriorityOver(); // 0x4B1FC0: other event ignored
SA_CORE_API std::optional<FireNearbyEvent> CloneFireNearbyEvent(const FireNearbyEvent&, bool allocationSucceeded); // 0x4B7A70
}
