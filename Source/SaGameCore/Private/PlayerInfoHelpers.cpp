// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), src/Game/Core/player.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495. Native proof: player_info_helpers.ru.md.
#include "PlayerInfoHelpers.h"
#include <algorithm>
#include <cmath>

namespace sa {
void SetPlayerLastTargetVehicle(PlayerInfoHelpersState& info,std::uint32_t vehicle,
    const PlayerInfoHelperServices& services) { // 0x56DA80
    if (info.lastTargetVehicle) { services.cleanLastTarget(info); }
    info.lastTargetVehicle=vehicle;
    if (vehicle) { services.registerLastTarget(info); }
}
bool IsPlayerRemoteMode(const PlayerInfoHelpersState& info) { // 0x56DAB0
    return info.remoteVehicle!=0 || info.afterRemoteExplosion!=0;
}
Vector3 PlayerInfoSpeed(const PlayerMotionState& ped,const PlayerInfoHelperServices& services) { // 0x56DF50
    return ped.inVehicle && ped.vehicle?services.vehicleMotion(ped.vehicle).speed:ped.speed;
}
Vector3 PlayerInfoPosition(const PlayerMotionState& ped,const PlayerInfoHelperServices& services) { // 0x56DFB0
    return ped.inVehicle && ped.vehicle?services.vehicleMotion(ped.vehicle).position:ped.position;
}
bool IsPlayerRestartingAfterDeath(const GameLogic& game) { return game.playerState==1; } // 0x56E550
bool IsPlayerRestartingAfterArrest(const GameLogic& game) { return game.playerState==2; } // 0x56E560
bool IsPlayerRestartingAfterMissionFailed(const GameLogic& game) { return game.playerState==3; } // 0x56E570
void FailPlayerCriticalMission(GameLogic& game,std::uint32_t now,const PlayerInfoHelperServices& services) { // 0x56E830
    if (game.playerState!=0) { return; }
    game.playerState=3;game.state=GameLogicState::MissionFailed;game.timeOfLastEvent=now;
    services.resetDarkel();
}
void CancelPlayerEnteringCars(std::uint32_t) {} // 0x56E860: intentionally empty in 1.0 US
void BlowUpPlayerRCBuggy(PlayerInfoHelpersState& info,bool causeExplosion,
    const PlayerInfoHelperServices& services) { // 0x56EA30
    if (!info.remoteVehicle || (services.entityFlags(info.remoteVehicle)&0x800u)) { return; }
    services.takeRemoteControl(causeExplosion);
    if (causeExplosion) {
        const auto vehicle=info.remoteVehicle;
        const auto player=services.focusedPlayerPed();
        services.blowUpVehicle(vehicle,player,false);
    }
}
namespace {
float DotZyx(const Vector3& a,const Vector3& b) { return (a.z*b.z+a.y*b.y)+a.x*b.x; }
std::int32_t Sector(float coordinate) {
    const float scaled=coordinate*0.02f+60.f;
    return static_cast<std::int32_t>(std::floor(scaled));
}
}
std::uint32_t FindPlayerObjectToSteal(const StealSearchPed& ped,StealSearchWorld& world) { // 0x56DBD0
    const Vector3 target{ped.position.x+(ped.forward.x*0.5f)*3.f,
        ped.position.y+(ped.forward.y*0.5f)*3.f,ped.position.z+(ped.forward.z*0.5f)*3.f};
    const auto left=std::max(Sector(target.x-3.f),0),bottom=std::max(Sector(target.y-3.f),0);
    const auto right=std::min(Sector(target.x+3.f),119),top=std::min(Sector(target.y+3.f),119);
    if (world.scanCode==65535) { world.clearScanCodes();world.scanCode=1; }
    else { ++world.scanCode; }
    std::uint32_t result=0;
    for (auto y=bottom;y<=top;++y) {
        for (auto x=left;x<=right;++x) {
            for (const auto handle:world.objects(x&15,y&15)) {
                const auto& object=world.object(handle);
                const Vector3 offset{object.position.x-target.x,object.position.y-target.y,object.position.z-target.z};
                if (!object.stealable || object.scanCode==world.scanCode || !(DotZyx(offset,offset)<4.5f)) { continue; }
                const float side=std::fabs(DotZyx(offset,ped.right))*3.f;
                const float forward=DotZyx(offset,ped.forward);
                const float value=side+(forward<0.f?10.f-forward:forward);
                // The executable never updates the initial best value (1000), nor stamps the object.
                if (value<1000.f) { result=handle; }
            }
        }
    }
    return result;
}
}
