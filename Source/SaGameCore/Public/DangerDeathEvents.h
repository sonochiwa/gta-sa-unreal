#pragma once
#include "Weather.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace sa {
// Opaque handles, zero is null. Stable fields and registry/entity lifetime follow
// ADR 0202; callbacks do not throw, move owners or modify unrelated fields.
class SA_CORE_API DangerEventReferences {
public:
    virtual ~DangerEventReferences() = default;
    virtual void Register(std::uint32_t& field) = 0;
    virtual void CleanUp(std::uint32_t& field) = 0;
};
class SA_CORE_API CreatePartnerTaskEvent {
public:
    CreatePartnerTaskEvent(DangerEventReferences&, std::int32_t type, std::uint32_t partner, std::uint8_t isLeader, float meetDistance); // 0x5F6190
    ~CreatePartnerTaskEvent(); // 0x5F6200
    CreatePartnerTaskEvent(const CreatePartnerTaskEvent&) = delete;
    CreatePartnerTaskEvent& operator=(const CreatePartnerTaskEvent&) = delete;
    CreatePartnerTaskEvent(CreatePartnerTaskEvent&&) = delete;
    CreatePartnerTaskEvent& operator=(CreatePartnerTaskEvent&&) = delete;
    using Allocator=std::function<std::unique_ptr<CreatePartnerTaskEvent>(DangerEventReferences&, std::int32_t, std::uint32_t, std::uint8_t, float)>;
    std::unique_ptr<CreatePartnerTaskEvent> Clone(const Allocator& allocate={}) const; // 0x5F6280
    std::int32_t GetEventType() const; // 0x5F6260
    std::int32_t GetLifeTime() const; // 0x5F6270
    std::int32_t GetEventPriority() const; // 0x5F6410
    bool AffectsPed() const; // 0x5F62F0: ped ignored
    const std::uint32_t& partner() const { return partner_; }
    std::int32_t type() const { return type_; }
    std::uint8_t isLeader() const { return isLeader_; }
    float meetDistance() const { return meetDistance_; }
    std::int32_t timeActive{};
    std::uint8_t persistent{};
private:
    DangerEventReferences& references_;
    std::int32_t type_{};
    std::uint32_t partner_{};
    std::uint8_t isLeader_{};
    float meetDistance_{};
};
struct DangerResponse {
    std::int32_t timeActive{};
    std::uint8_t persistent{}, witnessedFirstHand{1};
    std::int16_t task{200}, facialTask{-1};
};
// Snapshot of the referenced entity; type uses CEntity's low three type bits.
// A vehicle driver can be null, a ped, another entity type, or the same handle.
struct DangerEntityView {
    std::uint8_t type{};
    std::uint32_t driver{};
    std::uint8_t driverType{};
    Vector3 position;
};
class SA_CORE_API DangerEvent {
public:
    DangerEvent(DangerEventReferences&, std::uint32_t entity, float radius); // 0x4B2600
    ~DangerEvent(); // 0x4B26A0
    DangerEvent(const DangerEvent&) = delete;
    DangerEvent& operator=(const DangerEvent&) = delete;
    DangerEvent(DangerEvent&&) = delete;
    DangerEvent& operator=(DangerEvent&&) = delete;
    std::uint32_t GetSourceEntity(const DangerEntityView&) const; // 0x4B2700
    bool AffectsPed(const DangerEntityView&, const Vector3& position, std::uint32_t ownVehicle, bool alive) const; // 0x4B5470
    // Group range uses the dangerous entity's position, not its driver's.
    bool AffectsPedGroup(const DangerEntityView&, const std::optional<Vector3>& leaderPosition) const; // 0x4B54E0
    const std::uint32_t& entity() const { return entity_; }
    float radius() const { return radius_; }
    DangerResponse response;
private:
    DangerEventReferences& references_;
    std::uint32_t entity_{};
    float radius_{};
};
struct DeathEventRecord {
    std::int32_t timeActive{}, timeOfDeath{};
    std::uint8_t persistent{}, drowned{};
};
SA_CORE_API DeathEventRecord MakeDeathEvent(std::uint8_t drowned, std::uint32_t currentTime); // 0x4ADDF0
SA_CORE_API std::int32_t DeathEventType(); // 0x4ADE20
SA_CORE_API std::int32_t DeathEventLifeTime(); // 0x4ADE30
SA_CORE_API std::int32_t DeathEventPriority(); // 0x4ADE40
SA_CORE_API bool DeathEventAffectsPed(); // 0x4ADE80: ped ignored
SA_CORE_API std::optional<DeathEventRecord> CloneDeathEvent(const DeathEventRecord&, bool allocationSucceeded); // 0x4B6E30
}
