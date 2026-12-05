#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {
enum class GunshotEventKind : std::uint8_t { GunShot, WhizzedBy, KnockedOver };
struct GunshotEventResponse {
    std::int32_t accumulatedTime{};
    bool persistent{}, witnessedFirstHand{true};
    std::int16_t taskType{200}, facialTaskType{-1};
};
struct GunshotEventState {
    GunshotEventKind kind{};
    GunshotEventResponse response;
    std::uint32_t source{}; // firing entity, or the vehicle for KnockedOver; null=0
    Vector3 origin{}, target{};
    bool silent{};
};
struct GunshotEventServices {
    std::function<void(std::uint32_t&)> registerReference;
    std::function<void(std::uint32_t&)> cleanReference;
    std::function<GunshotEventState*(GunshotEventKind)> allocateEvent;
    std::function<std::uint32_t(std::uint32_t)> vehicleDriver;
};
// Initialize fresh stable storage; Destroy once before freeing it. Registered source slots
// must not move or be copied. Host invalidation may set source=0 (ADR 0202).
SA_CORE_API void InitializeGunshotEvent(GunshotEventState&, GunshotEventKind, std::uint32_t source,
                                       const Vector3& origin, const Vector3& target, bool silent,
                                       const GunshotEventServices&); // 0x4AC610, 0x4B1FD0, 0x4B1B60
SA_CORE_API void DestroyGunshotEvent(GunshotEventState&, const GunshotEventServices&); // 0x4AC720, 0x4B1C10
SA_CORE_API GunshotEventState* CloneGunshotEditable(const GunshotEventState&, const GunshotEventServices&); // 0x4B6B20, 0x4B7960, 0x4B7AC0
// Full editable Clone requires a successful allocation (native 0x420ED0 dereferences null).
SA_CORE_API GunshotEventState& CloneGunshotEvent(const GunshotEventState&, const GunshotEventServices&); // 0x420ED0
SA_CORE_API std::int32_t KnockedOverEventType(); // 0x4B1BD0
SA_CORE_API std::int32_t KnockedOverEventLifeTime(); // 0x4B1BE0
SA_CORE_API float KnockedOverEventSoundLevel(); // 0x4B1BF0
SA_CORE_API std::int32_t KnockedOverEventPriority(); // 0x4B1C00
SA_CORE_API std::uint32_t KnockedOverEventSource(const GunshotEventState&, const GunshotEventServices&); // 0x4B1CA0
SA_CORE_API bool GunshotIsCriminalEvent(const GunshotEventState&, std::uint8_t entityType,
                                      std::int32_t pedType); // 0x4AC810
SA_CORE_API bool GunshotWhizzedByAffectsPed(const GunshotEventState&, bool isPlayer, bool alive,
                                          const Vector3& pedPosition); // 0x4B5120

struct GlobalGunshotEventGroup {
    std::int32_t count{}; // at most 16 valid handles
    std::array<std::uint32_t, 16> events{};
};
struct GlobalGunshotEventServices {
    std::function<std::uint32_t(std::uint32_t)> cloneEvent;
    std::function<void(std::uint32_t group, std::uint32_t event)> addToGroup;
    std::function<void(std::uint32_t ped, std::uint32_t event, bool valid)> addToPed;
    std::function<void(std::uint32_t)> destroyEvent;
};
// Generic event handles: the host dispatches concrete Clone/destruction. Count is reread
// after delivery; a queue callback may change it within the group's capacity.
SA_CORE_API void AddGlobalEventsToGroup(GlobalGunshotEventGroup&, std::uint32_t group,
                                        const GlobalGunshotEventServices&); // 0x4AB8A0
SA_CORE_API void AddGlobalEventsToPed(GlobalGunshotEventGroup&, std::uint32_t ped,
                                      const GlobalGunshotEventServices&); // 0x4AB9C0
} // namespace sa
