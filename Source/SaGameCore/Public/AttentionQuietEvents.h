#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include <cstdint>
#include <functional>

namespace sa {
enum class AttentionEventKind : std::uint8_t { SexyPed, SexyVehicle, QuietSound };
struct AttentionEventState {
    AttentionEventKind kind{};
    std::uint32_t source{}; // host handle, 0=null; registered slot must stay stable
    std::int32_t accumulatedTime{};
    bool persistent{}, witnessedFirstHand{true};
    std::int16_t responseTask{200}, facialTask{-1}; // not meaningful for SexyVehicle
    float volume{}; // quiet-only fields below
    std::int32_t heardTime{};
    Vector3 heardPosition{};
};
struct AttentionEventFrame { std::uint32_t time{}; };
struct AttentionEventServices {
    std::function<void(std::uint32_t&)> registerReference;
    std::function<void(std::uint32_t&)> cleanReference;
    std::function<AttentionEventState*(AttentionEventKind)> allocateEvent;
    std::function<Vector3(std::uint32_t)> position;
    std::function<bool(std::uint32_t)> isAlive;
    std::function<bool(std::uint32_t)> isPlayer;
    std::function<bool(std::uint32_t)> isLooking;
    std::function<std::uint32_t(std::uint32_t)> lookTarget;
    std::function<std::uint32_t(std::uint32_t, std::int32_t)> findActiveTask;
    std::function<std::int32_t(std::uint32_t)> taskType;
    std::function<const AttentionEventState*(std::uint32_t)> currentEvent;
};
// Initialize fresh stable storage. Quiet time -1 requires a live source: registration
// precedes replacing time/position with current world values. Destroy once before freeing.
SA_CORE_API void InitializeAttentionEvent(AttentionEventState&, AttentionEventKind, std::uint32_t source,
                                         float volume, std::int32_t heardTime, const Vector3& heardPosition,
                                         const AttentionEventFrame&, const AttentionEventServices&); // 0x4AEDF0, 0x4AF010, 0x5E05B0
SA_CORE_API void DestroyAttentionEvent(AttentionEventState&, const AttentionEventServices&); // 0x4AEEA0, 0x4AF0A0, 0x5DEA00
// SexyPed/QuietSound use CloneEditable and rebuild response fields; SexyVehicle uses Clone.
SA_CORE_API AttentionEventState* CloneAttentionEvent(const AttentionEventState&, const AttentionEventFrame&,
                                                     const AttentionEventServices&); // 0x4B7280, 0x4B72F0, 0x5E0670
SA_CORE_API std::int32_t AttentionEventType(AttentionEventKind); // 0x4AEE60, 0x4AF070, 0x5DEA60
SA_CORE_API std::int32_t AttentionEventLifeTime(); // 0x4AEE70, 0x4AF080, 0x5DEA70
SA_CORE_API std::int32_t AttentionEventPriority(AttentionEventKind); // 0x4AEE90, 0x4AF090, 0x5DEAD0
SA_CORE_API std::uint32_t SexyPedEventSource(const AttentionEventState&); // 0x4AEE80
SA_CORE_API bool SexyPedEventAffectsPed(const AttentionEventState&, std::uint32_t actor,
                                       const AttentionEventServices&); // 0x4AEF00
SA_CORE_API bool SexyVehicleEventAffectsPed(const AttentionEventState&, std::uint32_t actor,
                                           const AttentionEventServices&); // 0x4AF100
// CEvent::GetSoundLevel (0x4B2850), specialised to quiet events, no source filter.
SA_CORE_API float QuietSoundLevelAt(const AttentionEventState&, const Vector3& microphone);
SA_CORE_API bool QuietSoundEventAffectsPed(const AttentionEventState&, std::uint32_t actor,
                                          const AttentionEventServices&); // 0x4B5240
} // namespace sa
