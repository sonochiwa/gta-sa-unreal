// Adapted from Almamu/gtasa-pc-matching, Event/Events.cpp/.h, GPL-3.0,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "PedObstacleEvents.h"
#include "PedAvoidOtherPed.h"

namespace sa {
PlayerGroupCommandEvent MakeGroupAttackEvent(std::uint32_t sourcePed) { return {{}, 0, sourcePed}; }
PlayerGroupCommandEvent MakeGroupGatherEvent(std::uint32_t sourcePed) { return {{}, 2, sourcePed}; }
bool GroupAttackAffectsGroup(const GroupAttackQuery& query) {
    if (!query.leaderPresent || !query.leaderIsPlayer) return false;
    for (const auto& member : query.followers)
        if (member.present && member.area != query.leaderArea) return false;
    for (const auto& member : query.followers)
        if (member.present && !member.ignoresCommands) return true;
    return false;
}
PotentialObstacleEvent MakePotentialRunOverEvent(std::uint32_t vehicle) { return {{}, vehicle, {}, 0}; }
std::int32_t PotentialRunOverType() { return 12; }
std::int32_t PotentialRunOverLifeTime() { return 0; }
float PotentialRunOverSoundLevel() { return 100.0f; }
std::optional<PotentialObstacleEvent> ClonePotentialRunOverEvent(const PotentialObstacleEvent& source,
                                                               bool allocationSucceeded) {
    if (!allocationSucceeded) return std::nullopt;
    return MakePotentialRunOverEvent(source.entity);
}
PotentialFireEvent MakePotentialFireEvent(const Vector3& position, float strength, std::int32_t moveState) {
    const float base = strength < 1.0f ? 0.7f : strength < 2.0f ? 1.0f : 1.5f;
    return {{}, position, strength, base + 0.35f, moveState};
}
bool PotentialFireAffectsPed(const PotentialFireEvent& event, bool alive, bool isGoToTask,
                              const Vector3& pedPosition, const Vector3& goToTarget) {
    if (!alive || event.moveState == 1 || !isGoToTask) return false;
    Vector3 entry{}, exit{};
    return pedgeometry::SphereIntersectEdge({event.position, event.radius}, pedPosition, goToTarget, entry, exit);
}
PotentialObstacleEvent MakePotentialObjectEvent(std::uint32_t object, std::int32_t moveState) {
    return {{}, object, {}, moveState};
}
PotentialObstacleEvent MakePotentialPedEvent(std::uint32_t ped, const Vector3& target, std::int32_t moveState) {
    return {{}, ped, target, moveState};
}
PotentialObstacleEvent MakePotentialVehicleEvent(std::uint32_t vehicle, std::int32_t moveState) {
    return {{}, vehicle, {}, moveState};
}
bool PotentialPedTakesPriority(std::int32_t ownPriority, std::int32_t otherType, std::int32_t otherPriority) {
    return IsTemporaryPedEvent(otherType) || ownPriority >= otherPriority;
}
} // namespace sa
