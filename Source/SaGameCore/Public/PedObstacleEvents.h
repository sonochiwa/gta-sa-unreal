#pragma once
#include "PedEventHistory.h"
#include <array>

namespace sa {
// Value-owned event summaries; identities are host handles (zero null), resolved before use.
struct ObstacleResponse {
    PedBasicEvent base;
    bool witnessedFirstHand{true};
    std::int16_t task{200}, facialTask{-1};
};
struct PotentialObstacleEvent {
    ObstacleResponse response;
    std::uint32_t entity{};
    Vector3 target{};
    std::int32_t moveState{};
};
struct PotentialFireEvent {
    ObstacleResponse response;
    Vector3 position{};
    float strength{}, radius{};
    std::int32_t moveState{};
};
struct PlayerGroupCommandEvent {
    ObstacleResponse response;
    std::int32_t command{};
    std::uint32_t sourcePed{};
};
struct GroupCommandMember {
    bool present{}, ignoresCommands{};
    std::uint8_t area{};
};
struct GroupAttackQuery {
    bool leaderPresent{}, leaderIsPlayer{};
    std::uint8_t leaderArea{};
    std::array<GroupCommandMember, 7> followers{};
};
SA_CORE_API PlayerGroupCommandEvent MakeGroupAttackEvent(std::uint32_t sourcePed); // 0x5F6340
SA_CORE_API PlayerGroupCommandEvent MakeGroupGatherEvent(std::uint32_t sourcePed); // 0x609250
SA_CORE_API bool GroupAttackAffectsGroup(const GroupAttackQuery& query); // 0x4B2530
SA_CORE_API PotentialObstacleEvent MakePotentialRunOverEvent(std::uint32_t vehicle); // 0x4AE1A0
SA_CORE_API std::int32_t PotentialRunOverType(); // 0x4AE210
SA_CORE_API std::int32_t PotentialRunOverLifeTime(); // 0x4AE220
SA_CORE_API float PotentialRunOverSoundLevel(); // 0x4AE250
SA_CORE_API std::optional<PotentialObstacleEvent> ClonePotentialRunOverEvent(
    const PotentialObstacleEvent& source, bool allocationSucceeded); // 0x4B6F40
SA_CORE_API PotentialFireEvent MakePotentialFireEvent(const Vector3& position, float strength,
                                                     std::int32_t moveState); // 0x4B1E20
// The active leaf's IsGoToTask result and its current target are resolved by the caller.
SA_CORE_API bool PotentialFireAffectsPed(const PotentialFireEvent& event, bool alive, bool isGoToTask,
                                        const Vector3& pedPosition, const Vector3& goToTarget); // 0x4B6890
SA_CORE_API PotentialObstacleEvent MakePotentialObjectEvent(std::uint32_t object, std::int32_t moveState); // 0x4AE5D0
// Native requires a non-null other ped for registration; preserve this caller precondition.
SA_CORE_API PotentialObstacleEvent MakePotentialPedEvent(std::uint32_t ped, const Vector3& target,
                                                        std::int32_t moveState); // 0x4AE6E0
SA_CORE_API PotentialObstacleEvent MakePotentialVehicleEvent(std::uint32_t vehicle, std::int32_t moveState); // 0x4AE320
SA_CORE_API bool PotentialPedTakesPriority(std::int32_t ownPriority, std::int32_t otherType,
                                        std::int32_t otherPriority); // 0x4AE950
} // namespace sa
