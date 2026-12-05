#pragma once

#include "PedEventHistory.h"

namespace sa {

// Value-owned event payloads; zero handles mean null. The host resolves current
// entity/task/group state per query. No intrusive CEntity reference list is owned here.
struct PassObjectEvent {
    PedBasicEvent base;
    std::uint32_t ped{};
    std::uint8_t isPasser{};
};
SA_CORE_API PassObjectEvent MakePassObjectEvent(std::uint32_t ped, std::uint8_t isPasser); // 0x65DC70
SA_CORE_API bool PassObjectIsValid(const PassObjectEvent&, bool pedPresent, bool alive); // 0x4B1700

struct PedContactEvent {
    PedBasicEvent base;
    std::uint16_t piece{};
    float impulse{};
    std::uint32_t otherPed{};
    Vector3 normal{}, position{};
    std::int16_t moveState{}, otherMoveState{};
    bool withPlayer{};
};
SA_CORE_API PedContactEvent MakePedContactEvent(std::uint16_t piece, float impulse, std::uint32_t other,
                                               const Vector3& normal, const Vector3& position,
                                               std::int32_t move, std::int32_t otherMove,
                                               bool withPlayer); // 0x4AC990 / 0x5FED40
SA_CORE_API bool PedContactTakesPriority(std::int32_t otherType, std::int32_t otherPriority); // 0x4ACAD0
struct PedContactQuery {
    bool alive{true}, attached{}, inVehicle{}, otherInVehicle{}, threatened{}, otherGroupLeader{};
    std::int32_t otherStaticCounter{};
    Vector3 forward{0,1,0};
    bool deal{}, greet{}, otherDeal{}, otherGreet{};
    std::int32_t activeTaskType{-1};
    std::uint32_t avoidTarget{};
    bool killTask{}, fightControl{};
    std::uint32_t killTarget{};
};
SA_CORE_API bool PedContactAffectsPed(const PedContactEvent&, const PedContactQuery&); // 0x4ACB10

struct EnteredVehicleEvent {
    PedBasicEvent base;
    bool witnessedFirstHand{true};
    std::int16_t task{200}, facialTask{-1};
    std::uint32_t entrant{}, vehicle{};
    std::int32_t door{};
};
SA_CORE_API std::int32_t EnteredVehicleEventType(); // 0x4AEB40
SA_CORE_API std::int32_t EnteredVehicleEventLifeTime(); // 0x4AEB50
SA_CORE_API std::uint32_t EnteredVehicleSource(const EnteredVehicleEvent&); // 0x4AEB60
SA_CORE_API float EnteredVehicleSoundLevel(); // 0x4AEB70
SA_CORE_API bool EnteredVehicleAffectsPed(const EnteredVehicleEvent&, bool alive, bool inVehicle,
                                        std::uint32_t currentVehicle); // 0x4AEC00
SA_CORE_API std::optional<EnteredVehicleEvent> CloneEnteredVehicleEvent(const EnteredVehicleEvent&,
                                                                       bool allocated); // 0x4B7170

}
