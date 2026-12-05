// Adapted from Almamu/gtasa-pc-matching, Events.cpp/.h and PedIntelligence.cpp,
// GPL-3.0, revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "PedScannerEvents.h"

namespace sa {

std::int32_t RevivedEventType() { return 18; }
std::int32_t RevivedEventLifeTime() { return 0; }
std::int32_t RevivedEventPriority() { return 74; }
bool RevivedAffectsPed(std::uint8_t createdBy, bool alive) { return createdBy != 2 && !alive; }
std::optional<PedBasicEvent> CloneRevivedEvent(const PedBasicEvent&, bool allocationSucceeded) {
    if (!allocationSucceeded) return std::nullopt;
    return PedBasicEvent{};
}
ScriptedAttractorEvent MakeScriptedAttractorEvent(std::uint32_t effect, std::uint32_t entity) {
    return {{}, effect, entity, false};
}
SeenCopEvent MakeSeenCopEvent(PedThreat acquaintance) { return {{}, acquaintance}; }
SeenPanickedEvent MakeSeenPanickedEvent(PedThreat panickedPed) { return {{}, panickedPed}; }
bool SeenPanickedAffectsPed(const SeenPanickedEvent& event, const SeenPanickedQuery& query) {
    if (query.observerIsPlayer || !event.panickedPed || query.samePed || !query.hasCurrentEvent ||
        !query.currentEventHasSource) return false;
    const float dx = query.observerPosition.x - query.panickedPosition.x;
    const float dy = query.observerPosition.y - query.panickedPosition.y;
    const float dz = query.observerPosition.z - query.panickedPosition.z;
    return (dx * dx + dy * dy) + dz * dz < 100.0f;
}
void ClearAttractorScanResults(AttractorScanResults& results, float searchDistance) {
    for (std::size_t i = 0; i < results.entities.size(); ++i) {
        results.entities[i] = 0;
        results.effects[i] = 0;
        results.minimumDistanceSquared[i] = i == 4 || i == 7 ? searchDistance * searchDistance : 25.0f;
    }
}
void ScanPedEventsNow(VehiclePotentialCollisionScanner& timer, std::int32_t scanType, std::uint32_t now,
                     const std::function<void(VehiclePotentialCollisionScanner&, std::int32_t)>& scan) {
    if (scanType != 0) return;
    if (timer.started) {
        timer.start = now;
        timer.interval = 0xFFFFFFFFu;
        timer.started = true;
    }
    scan(timer, 16);
}

} // namespace sa
