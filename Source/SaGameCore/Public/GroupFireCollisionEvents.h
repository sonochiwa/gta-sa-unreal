#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>

namespace sa {
enum class GroupFireEventKind : std::uint8_t {
    AreaCodes, LeaderEntryExit, LeaderExitedCar, LeaderQuitEnteringCar, LeanOnVehicle, LowAnger, NewGangMember, ObjectCollision
};
struct GroupFireEventPayload {
    std::uint32_t source{};
    std::int32_t time{}, moveState{};
    std::uint16_t pieceType{};
    float impulse{};
    Vector3 normal{}, position{};
};
struct GroupFireEventState {
    GroupFireEventKind kind{};
    std::int32_t accumulatedTime{};
    bool persistent{}, witnessedFirstHand{true};
    std::int16_t responseTask{200}, facialTask{-1}; // only LeaderExitedCar/LowAnger
    GroupFireEventPayload payload{};
};
struct GroupExitMember {
    std::uint32_t ped{}, vehicle{};
    bool inVehicle{};
};
struct GroupExitQuery {
    std::array<GroupExitMember,7> followers{};
    std::uint32_t leaderVehicle{}; // leader must exist when a follower is in a vehicle
};
struct GroupFireEventServices {
    std::function<void(std::uint32_t&)> registerReference, cleanReference;
    std::function<GroupFireEventState*()> allocateLowAnger;
    std::function<bool(std::uint32_t,std::int32_t)> findTask;
    std::function<std::optional<std::int32_t>(std::uint32_t)> activeTaskType, secondaryPartialAnimTaskType;
    std::function<bool(std::uint32_t)> isAlive;
};
// Fresh stable storage; destroy once before freeing. Reference slots must not move.
// EntryExit registration occurs during its AreaCodes base construction.
SA_CORE_API void InitializeGroupFireEvent(GroupFireEventState&, GroupFireEventKind, const GroupFireEventPayload&,
                                         const GroupFireEventServices&); // 0x43E1C0, 0x4B8300, 0x63A110, 0x65DAF0, 0x608F70, 0x4ACCF0
SA_CORE_API void DestroyGroupFireEvent(GroupFireEventState&, const GroupFireEventServices&); // 0x4B2210, 0x65DC10, 0x609080, 0x4ACDD0
SA_CORE_API GroupFireEventState* CloneLowAngerEvent(const GroupFireEventServices&); // 0x5FF610: fresh editable fields, nullable allocation
SA_CORE_API std::int32_t LowAngerEventType(); // 0x5FF5F0
SA_CORE_API std::int32_t LowAngerEventLifeTime(); // 0x5FF600
SA_CORE_API std::int32_t LowAngerEventPriority(); // 0x5FF910
SA_CORE_API bool LowAngerEventAffectsPed(std::uint32_t, const GroupFireEventServices&); // 0x4B0EA0
SA_CORE_API bool LeaderExitedCarAffectsGroup(const GroupExitQuery&, const GroupFireEventServices&); // 0x4B0F80
// nullopt means there is no current group event; a present event must have a base event.
SA_CORE_API bool LeaderQuitEnteringCarAffectsGroup(std::optional<std::int32_t> currentBaseEventType); // 0x4B1010
SA_CORE_API bool LeanOnVehicleEventIsValid(const GroupFireEventState&, std::uint32_t ped,
                                          const GroupFireEventServices&); // 0x4B16C0
SA_CORE_API bool OnFireEventAffectsPed(std::uint32_t ped, bool hasFire, bool flameImmune,
                                      const GroupFireEventServices&); // 0x4B1050
} // namespace sa
