#include "PedSupportPrimitives.h"
#include "AnimManager.h"
#include "Clothes.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// Game/Peds/PedType.cpp, PedIntelligence.cpp, Game/Task/cover.cpp,
// Game/Control/gangwars.cpp and Game/Clothes/clothes.cpp (GPL-3.0).
// Like the native row methods, kind must identify one of the five masks.
void PedAcquaintances::SetAcquaintances(AcquaintanceKind kind, std::uint32_t mask) { // 0x608960
    masks[static_cast<std::size_t>(kind)] = mask;
}
std::uint32_t PedAcquaintances::GetAcquaintances(AcquaintanceKind kind) const { // 0x608970
    return masks[static_cast<std::size_t>(kind)];
}
void PedAcquaintances::ClearAsAcquaintance(AcquaintanceKind kind, std::uint32_t mask) { // 0x608980
    masks[static_cast<std::size_t>(kind)] &= ~mask;
}
void PedAcquaintances::ClearAcquaintances(AcquaintanceKind kind) { // 0x6089A0
    SetAcquaintances(kind, 0);
}
EntityScanner::EntityScanner(PedSupportReferences& references):references_(references) {} // 0x5FF990
EntityScanner::~EntityScanner() { Clear(); } // 0x603480
void EntityScanner::Clear() { // 0x5FF9D0
    for (auto& entity : entities) {
        if (entity) { references_.CleanUp(entity); entity = 0; }
    }
    if (closest) { references_.CleanUp(closest); closest = 0; }
}
bool CanAccommodateAnotherPed(const CoverPointOccupancy& cover) { // 0x698E70
    if (cover.type == 0) { return false; }
    if (cover.type == 2) { return cover.peds[0] == 0 || cover.peds[1] != 0; }
    return cover.peds[0] == 0;
}
void ReserveCoverPointForPed(CoverPointOccupancy& cover, std::uint32_t ped, PedSupportReferences& references) { // 0x698EB0
    for (auto& slot : cover.peds) {
        if (slot == ped) { return; }
        if (slot == 0) { slot = ped; references.Register(slot); return; }
    }
}
void ReleaseCoverPointForPed(CoverPointOccupancy& cover, std::uint32_t ped, PedSupportReferences& references) { // 0x698EF0
    for (auto& slot : cover.peds) {
        if (slot == ped) {
            if (slot) { references.CleanUp(slot); }
            slot = 0;
        }
    }
}
bool PedStreamedInForThisGang(std::span<const std::uint16_t> models, std::span<const std::uint8_t> loadStates) { // 0x4439D0
    for (auto model : models) { if (loadStates[model] == 1) { return true; } }
    return false;
}
bool PickStreamedInPedForThisGang(std::span<const std::uint16_t> models, std::span<const std::uint8_t> loadStates,
    std::int32_t& cursor, std::int32_t& model) { // 0x443A20
    const auto count = static_cast<std::int32_t>(models.size());
    for (std::int32_t i = 0; i < count; ++i) {
        cursor = (cursor + 1) % count;
        model = models[static_cast<std::size_t>(cursor)];
        if (loadStates[static_cast<std::size_t>(model)] == 1) { return true; }
    }
    return false;
}
void RequestMotionGroupAnims(float fat, float muscle, const AnimManager& anims, MotionAnimationStreaming& streaming) { // 0x5A8120
    const auto group = GetPlayerMotionGroupToLoad(fat, muscle);
    const auto blockIndex = [&](const char* name) {
        const auto* found = anims.GetAnimationBlock(name);
        std::int32_t index = 0;
        for (const auto& block : anims.Blocks()) { if (&block == found) { return index; } ++index; }
        return std::int32_t{-1};
    };
    const auto fatModel = blockIndex("fat") + 25575;
    const auto muscleModel = blockIndex("muscular") + 25575;
    if (group == kAnimGroupFat) {
        streaming.Request(fatModel, 0x12); streaming.MakeDeletable(muscleModel);
    } else if (group == kAnimGroupMuscular) {
        streaming.Request(muscleModel, 0x12); streaming.MakeDeletable(fatModel);
    } else {
        streaming.MakeDeletable(muscleModel); streaming.MakeDeletable(fatModel);
    }
}
}
