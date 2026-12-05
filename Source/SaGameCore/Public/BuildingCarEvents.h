#pragma once

#include "PedEventHistory.h"

namespace sa {

// Value-owned event summaries. The host resolves live entities for each query;
// uint32 handles use zero for null and own no intrusive CEntity reference.
struct BuildingContactEvent {
    PedBasicEvent base;
    std::uint16_t piece{};
    std::int16_t moveState{};
    float impulse{};
    std::uint32_t building{};
    Vector3 normal{}, position{};
};
SA_CORE_API BuildingContactEvent MakeBuildingContactEvent(std::uint16_t piece, float impulse,
                                                         std::uint32_t building, const Vector3& normal,
                                                         const Vector3& position, std::int32_t move); // 0x4ACF00
struct BuildingContactQuery {
    bool player{}, alive{true}, temporaryBuilding{}, attached{}, climbTask{};
    Vector3 forward{0,1,0};
    std::int32_t currentEventType{-1};
    std::uint32_t currentBuilding{};
};
SA_CORE_API bool BuildingContactAffectsPed(const BuildingContactEvent&, const BuildingContactQuery&); // 0x4AD070
SA_CORE_API bool BuildingContactIsHeadOn(const BuildingContactEvent&, const Vector3& forward); // 0x4AD1E0
SA_CORE_API bool TreatBuildingAsObject(bool temporary, const Vector3& boxMin, const Vector3& boxMax); // 0x4B3120

struct CarUpsideDownEvent {
    PedBasicEvent base;
    std::uint32_t vehicle{};
};
SA_CORE_API CarUpsideDownEvent MakeCarUpsideDownEvent(std::uint32_t vehicle); // 0x4B1CC0
struct CarUpsideDownQuery {
    bool player{}, getOut{}, inVehicle{}, alive{true};
    std::uint8_t createdBy{};
    std::uint32_t currentVehicle{};
    std::int32_t vehicleBaseType{};
};
// The native query ignores the event's vehicle. A current vehicle is required
// when the native branch dereferences it (non-mission peds in particular).
SA_CORE_API bool CarUpsideDownAffectsPed(const CarUpsideDownQuery&); // 0x4B1DB0

struct ChatPartnerEvent {
    PedBasicEvent base;
    bool leader{};
    std::uint32_t other{};
};
SA_CORE_API ChatPartnerEvent MakeChatPartnerEvent(bool leader, std::uint32_t other); // 0x4AECD0
SA_CORE_API std::int32_t ChatPartnerEventType(); // 0x4AED30
SA_CORE_API std::int32_t ChatPartnerEventLifeTime(); // 0x4AED40
SA_CORE_API std::int32_t ChatPartnerEventPriority(); // 0x4AED50
SA_CORE_API bool ChatPartnerAffectsPed(const ChatPartnerEvent&, bool alive); // 0x4AEDC0
SA_CORE_API std::optional<ChatPartnerEvent> CloneChatPartnerEvent(const ChatPartnerEvent&, bool allocated); // 0x4B7210

struct CopCarStolenEvent {
    PedBasicEvent base;
    std::uint32_t criminal{}, vehicle{};
};
SA_CORE_API CopCarStolenEvent MakeCopCarStolenEvent(std::uint32_t criminal, std::uint32_t vehicle); // 0x4B1740
SA_CORE_API bool CopCarStolenAffectsPed(const CopCarStolenEvent&, bool criminalAlive, bool alive,
                                       std::int32_t pedType, bool inVehicle,
                                       std::uint32_t currentVehicle); // 0x4B1860

}
