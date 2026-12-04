#pragma once
#include "PedStats.h"
#include <array>
#include <span>

namespace sa {
class AnimManager;
// Zero is a null host handle. Stable fields and the registry outlive registration.
// Calls must not throw, move the owner or change unrelated fields (ADR 0202).
class SA_CORE_API PedSupportReferences {
public:
    virtual ~PedSupportReferences() = default;
    virtual void Register(std::uint32_t& field) = 0;
    virtual void CleanUp(std::uint32_t& field) = 0;
};
class SA_CORE_API EntityScanner {
public:
    explicit EntityScanner(PedSupportReferences& references); // 0x5FF990
    ~EntityScanner(); // 0x603480
    EntityScanner(const EntityScanner&) = delete;
    EntityScanner& operator=(const EntityScanner&) = delete;
    EntityScanner(EntityScanner&&) = delete;
    EntityScanner& operator=(EntityScanner&&) = delete;
    void Clear(); // 0x5FF9D0: array order, then closest; timer untouched
    std::array<std::uint32_t, 16> entities{};
    std::uint32_t closest{};
    std::int32_t timerStart{}, timerPeriod{16};
private:
    PedSupportReferences& references_;
};
struct CoverPointOccupancy {
    std::int8_t type{};
    std::array<std::uint32_t, 2> peds{};
};
SA_CORE_API bool CanAccommodateAnotherPed(const CoverPointOccupancy&); // 0x698E70
SA_CORE_API void ReserveCoverPointForPed(CoverPointOccupancy&, std::uint32_t ped, PedSupportReferences&); // 0x698EB0
SA_CORE_API void ReleaseCoverPointForPed(CoverPointOccupancy&, std::uint32_t ped, PedSupportReferences&); // 0x698EF0
// Models come from the selected population group (maximum 21); IDs index loadStates.
// A loaded streaming state is exactly 1. cursor is the persistent native ModelToTry,
// shared across gang selections; input cursor is -1 or 0..INT32_MAX-1.
SA_CORE_API bool PedStreamedInForThisGang(std::span<const std::uint16_t> models, std::span<const std::uint8_t> loadStates); // 0x4439D0
SA_CORE_API bool PickStreamedInPedForThisGang(std::span<const std::uint16_t> models, std::span<const std::uint8_t> loadStates,
    std::int32_t& cursor, std::int32_t& model); // 0x443A20
class SA_CORE_API MotionAnimationStreaming {
public:
    virtual ~MotionAnimationStreaming() = default;
    virtual void Request(std::int32_t model, std::uint32_t flags) = 0;
    virtual void MakeDeletable(std::int32_t model) = 0;
};
SA_CORE_API void RequestMotionGroupAnims(float fat, float muscle, const AnimManager&, MotionAnimationStreaming&); // 0x5A8120
}
