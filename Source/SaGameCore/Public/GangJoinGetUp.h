#pragma once

#include "TimeCycle.h"
#include "SaCoreExport.h"

#include <cstdint>

namespace sa {

// Value requests, like ScriptPedTasks: the scheduler owns/materialises children.
// Fields not used by a request's type remain zero. No native pointers or ABI layout.
// StandStill is non-looped/no idle stance; RunAnim is non-timed/no held last frame.
struct ResponseChild {
    std::int32_t type{1318}; // TASK_FINISHED
    std::uint32_t target{}; // TurnToFaceEntity: stable player handle, null=0
    std::int32_t group{}, anim{}, duration{};
    float blend{}, rate{}, tolerance{};
};

// Apply immediately to the gangs block; Request uses force-load flag 8.
enum class GangAnimAction { None, Request, AddRef, RemoveRef };

struct SA_CORE_API GangJoinResponse {
    explicit GangJoinResponse(std::uint8_t response) : response(response) {} // 0x6616F0
    GangJoinResponse Clone() const; // 0x662290: no animation reference or progress copied.
    bool MakeAbortable(std::int32_t) const { return true; } // 0x661790
    ResponseChild First(std::uint32_t player); // 0x6618D0
    ResponseChild Next(std::int32_t childType); // 0x6617A0, after First initialises attempts.
    // 0x661720: release animation before the scheduler destroys the owned child.
    GangAnimAction ReleaseAnimation();
    std::uint8_t response{};
    bool animsReferenced{};
    std::int32_t attempts{}; // original constructor leaves this undefined until First.
};

struct GangJoinInputs {
    Vector3 pedPosition{}, playerPosition{}, playerVehicleSpeed{};
    bool playerInVehicle{}, playerHasVehicle{};
    bool streamingBusy{}; // CStreaming::IsVeryBusy: loading big model or requests > 5.
    std::uint8_t gangsBlockLoaded{}; // original compares exactly to 1.
    std::uint32_t child{};
};
struct GangJoinControl {
    float desiredHeading{};
    GangAnimAction animation{};
    std::uint32_t child{};
};
SA_CORE_API bool ShouldLoadGangAnimations(const GangJoinInputs&); // 0x65E7F0
SA_CORE_API GangJoinControl ControlGangJoin(GangJoinResponse&, const GangJoinInputs&); // 0x661950

struct GetUpStandStill {
    GetUpStandStill() = default; // 0x678130: no additional state beyond scheduler-owned child.
    std::uint32_t parent{}, child{}; // scheduler handles, not owning pointers.
    std::int32_t Type() const { return 206; } // 0x678150
};
SA_CORE_API ResponseChild GetUpStandStillChild(std::int32_t type); // 0x678170
SA_CORE_API ResponseChild FirstGetUpStandStill(); // 0x6782A0
SA_CORE_API ResponseChild NextGetUpStandStill(std::int32_t childType, std::uint8_t gotUp); // 0x678240
SA_CORE_API std::uint32_t ControlGetUpStandStill(std::uint32_t child); // 0x6782B0

} // namespace sa
