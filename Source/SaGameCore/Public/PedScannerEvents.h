#pragma once

#include "PedEventHistory.h"
#include "PedWalkRoundCar.h"

#include <array>
#include <cstdint>
#include <functional>

namespace sa {

// Value-owned event data, as in PedEventHistory. Entity/effect identities are host handles;
// callers resolve them before supplying a query. No original pointers or reference-pool layout.
struct PerceptionResponse {
    PedBasicEvent base;
    bool witnessedFirstHand{true};
    std::int16_t task{200}, facialTask{-1};
};
struct ScriptedAttractorEvent {
    PerceptionResponse response;
    std::uint32_t effect{};
    std::uint32_t entity{};
    bool forceUse{};
};
struct SeenCopEvent {
    PerceptionResponse response;
    PedThreat acquaintance;
};
struct SeenPanickedEvent {
    PerceptionResponse response;
    PedThreat panickedPed;
};
struct SeenPanickedQuery {
    bool observerIsPlayer{}, samePed{}, hasCurrentEvent{}, currentEventHasSource{};
    Vector3 observerPosition{}, panickedPosition{};
};

SA_CORE_API std::int32_t RevivedEventType(); // 0x4AEC70
SA_CORE_API std::int32_t RevivedEventLifeTime(); // 0x4AEC80
SA_CORE_API std::int32_t RevivedEventPriority(); // 0x4AEC90
SA_CORE_API bool RevivedAffectsPed(std::uint8_t createdBy, bool alive); // 0x4AECB0
SA_CORE_API std::optional<PedBasicEvent> CloneRevivedEvent(const PedBasicEvent& source,
                                                         bool allocationSucceeded); // 0x4B71E0
SA_CORE_API ScriptedAttractorEvent MakeScriptedAttractorEvent(std::uint32_t effect,
                                                             std::uint32_t entity); // 0x5FEF40
SA_CORE_API SeenCopEvent MakeSeenCopEvent(PedThreat acquaintance); // 0x5FF380
SA_CORE_API SeenPanickedEvent MakeSeenPanickedEvent(PedThreat panickedPed); // 0x4B2080
SA_CORE_API bool SeenPanickedAffectsPed(const SeenPanickedEvent& event,
                                      const SeenPanickedQuery& query); // 0x4B53C0

// Only these result arrays are reset by the native attractor clear body. Activation, timers
// and previous effect/entity belong to its caller and remain untouched.
struct AttractorScanResults {
    std::array<std::uint32_t, 10> entities{}, effects{};
    std::array<float, 10> minimumDistanceSquared{};
};
SA_CORE_API void ClearAttractorScanResults(AttractorScanResults& results,
                                          float searchDistance = 15.0f); // 0x5FFF90

// CEventScanner::ScanForEventsNow. The required callback for scan type 0 dispatches the existing
// vehicle scanner with the current ped/nearby vehicles. It receives that scanner's timer and
// the native limit of 16 vehicles. Other scan types make no call. The callback owns the scan's
// world query/event delivery; this wrapper only requests it and changes the timer.
SA_CORE_API void ScanPedEventsNow(VehiclePotentialCollisionScanner& timer, std::int32_t scanType,
                                std::uint32_t now,
                                const std::function<void(VehiclePotentialCollisionScanner&, std::int32_t)>& scan); // 0x6053D0

} // namespace sa
