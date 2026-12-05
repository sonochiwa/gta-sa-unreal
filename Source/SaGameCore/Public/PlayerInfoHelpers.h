#pragma once
#include "GameLogic.h"
#include <array>
#include <functional>
#include <span>

namespace sa {
struct PlayerInfoHelpersState {
    std::uint32_t lastTargetVehicle{}, remoteVehicle{};
    std::uint8_t afterRemoteExplosion{};
};
struct PlayerMotionState {
    bool inVehicle{};
    std::uint32_t vehicle{};
    Vector3 position{}, speed{};
};
struct PlayerInfoHelperServices {
    std::function<void(PlayerInfoHelpersState&)> cleanLastTarget, registerLastTarget;
    std::function<const PlayerMotionState&(std::uint32_t)> vehicleMotion;
    std::function<void()> resetDarkel;
    std::function<std::uint32_t(std::uint32_t)> entityFlags;
    std::function<void(bool)> takeRemoteControl;
    std::function<std::uint32_t()> focusedPlayerPed;
    std::function<void(std::uint32_t,std::uint32_t,bool)> blowUpVehicle;
};
SA_CORE_API void SetPlayerLastTargetVehicle(PlayerInfoHelpersState&,std::uint32_t,const PlayerInfoHelperServices&);
SA_CORE_API bool IsPlayerRemoteMode(const PlayerInfoHelpersState&);
SA_CORE_API Vector3 PlayerInfoSpeed(const PlayerMotionState&,const PlayerInfoHelperServices&);
SA_CORE_API Vector3 PlayerInfoPosition(const PlayerMotionState&,const PlayerInfoHelperServices&);
SA_CORE_API bool IsPlayerRestartingAfterDeath(const GameLogic&);
SA_CORE_API bool IsPlayerRestartingAfterArrest(const GameLogic&);
SA_CORE_API bool IsPlayerRestartingAfterMissionFailed(const GameLogic&);
SA_CORE_API void FailPlayerCriticalMission(GameLogic&,std::uint32_t now,const PlayerInfoHelperServices&);
SA_CORE_API void CancelPlayerEnteringCars(std::uint32_t specificCar);
// A successful takeRemoteControl callback must leave a valid remote handle when exploding;
// the handle is re-read afterwards, as in the executable.
SA_CORE_API void BlowUpPlayerRCBuggy(PlayerInfoHelpersState&,bool causeExplosion,const PlayerInfoHelperServices&);
struct StealSearchPed { Vector3 position{}, right{}, forward{}; };
struct StealableObject { Vector3 position{}; std::uint16_t scanCode{}; bool stealable{}; };
struct StealSearchWorld {
    std::uint16_t scanCode{};
    std::function<void()> clearScanCodes; // clear all world entities, before assigning the new code 1
    // Repeat-sector coordinates are already reduced to [0,16); preserve list order and duplicates.
    std::function<std::span<const std::uint32_t>(std::int32_t,std::int32_t)> objects;
    std::function<const StealableObject&(std::uint32_t)> object;
};
SA_CORE_API std::uint32_t FindPlayerObjectToSteal(const StealSearchPed&,StealSearchWorld&);
}
