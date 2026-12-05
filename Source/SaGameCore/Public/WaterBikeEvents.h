#pragma once

#include "KnockOffBike.h"
#include "PedEventHistory.h"
#include "Wanted.h"

namespace sa {

struct InWaterEvent {
    PedBasicEvent base;
    float buoyancyFraction{};
};
SA_CORE_API std::int32_t InWaterEventType(); // 0x4B1390
SA_CORE_API std::int32_t InWaterEventLifeTime(); // 0x4B13A0
SA_CORE_API std::int32_t InWaterEventPriority(); // 0x4B13B0
SA_CORE_API bool InWaterAffectsPed(bool alive, bool player, std::int32_t activeTask); // 0x4B13D0
SA_CORE_API std::optional<InWaterEvent> CloneInWaterEvent(const InWaterEvent&, bool allocated); // 0x4B7810

struct InteriorUseEvent {
    PedBasicEvent base;
    std::uint32_t info{}, interior{}; // handles, zero is null
    std::int32_t duration{};
    std::uint8_t instantly{};
};
SA_CORE_API bool InteriorUseIsValid(const InteriorUseEvent&, bool pedPresent, bool alive); // 0x4B1640
SA_CORE_API std::int32_t InteriorUseEventType(); // 0x674EE0
SA_CORE_API std::int32_t InteriorUseEventLifeTime(); // 0x674EF0
SA_CORE_API std::optional<InteriorUseEvent> CloneInteriorUseEvent(const InteriorUseEvent&, bool allocated); // 0x674F00
SA_CORE_API bool InteriorUseAffectsPed(); // 0x674F80
SA_CORE_API std::int32_t InteriorUseEventPriority(); // 0x674FB0

// 0x4AFC70 leaves both vectors and forceKnockOff unchanged, even in a reused slot.
SA_CORE_API void InitializeKnockOffBikeEvent(KnockOffBikeEvent&);
// 0x4AFDD0 preserves destination forceKnockOff/timeActive/persistent; it is not assignment.
// forcedPed is the legacy presence projection of draggingPed; keep them consistent.
SA_CORE_API void CopyKnockOffBikeEvent(KnockOffBikeEvent& destination, const KnockOffBikeEvent& source);
SA_CORE_API void KnockOffBikeReportCrime(const KnockOffBikeEvent&, std::int32_t draggingPedType,
                                        std::int32_t victimPedType, const Vector3& victimPosition,
                                        std::uint32_t victim, WantedState&, const WantedWorld&); // 0x4B4E80

struct LeaderEnteredCarEvent {
    PedBasicEvent base;
    bool witnessedFirstHand{true};
    std::int16_t task{200}, facialTask{-1};
    std::uint32_t vehicle{};
};
SA_CORE_API LeaderEnteredCarEvent MakeLeaderEnteredCarEvent(std::uint32_t vehicle); // 0x48E1C0 -> 0x156DC10

}
