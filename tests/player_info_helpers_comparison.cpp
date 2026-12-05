#include "OracleFixture.h"
#include "PlayerInfoHelpers.h"
#include <array>
#include <exception>
#include <vector>
using namespace sa;
namespace {
using Values=std::vector<std::int64_t>;
struct Result { Values values;std::size_t inputs{}; };
Result Run(const oracle::Record& r) {
    std::size_t p=0;Values out,events;
    const auto u=[&]() { return r.U32(p++); };
    const auto f=[&]() { return r.F32(p++); };
    const auto vector=[&]() { return Vector3{f(),f(),f()}; };
    const auto append=[&](Values& to,const Values& v) { to.insert(to.end(),v.begin(),v.end()); };
    const auto vec=[&](const Vector3& v) { out.insert(out.end(),{oracle::BitsOfFloat(v.x),oracle::BitsOfFloat(v.y),oracle::BitsOfFloat(v.z)}); };
    if (r.tag=="H") {
        PlayerInfoHelpersState info;info.lastTargetVehicle=u();const auto next=u();info.remoteVehicle=u();
        info.afterRemoteExplosion=static_cast<std::uint8_t>(u());const bool clearClean=u()!=0,clearRegister=u()!=0;
        PlayerMotionState ped,vehicle;ped.inVehicle=u()!=0;ped.vehicle=u();
        GameLogic game;game.playerState=static_cast<std::uint8_t>(u());game.state=static_cast<GameLogicState>(u());
        game.timeOfLastEvent=u();const auto now=u(),flags=u();const bool cause=u()!=0,mutateRemote=u()!=0;const auto focus=u();
        ped.position=vector();vehicle.position=vector();ped.speed=vector();vehicle.speed=vector();u(); // original matrix layout
        PlayerInfoHelperServices services;
        const auto snapshot=[&]() -> Values { return {info.lastTargetVehicle,info.remoteVehicle,info.afterRemoteExplosion}; };
        const auto gameState=[&]() -> Values { return {game.playerState,static_cast<std::uint8_t>(game.state),game.timeOfLastEvent}; };
        services.cleanLastTarget=[&](auto& state) { events.push_back(1);append(events,snapshot());if (clearClean) { state.lastTargetVehicle=0; } };
        services.registerLastTarget=[&](auto& state) { events.push_back(2);append(events,snapshot());if (clearRegister) { state.lastTargetVehicle=0; } };
        services.vehicleMotion=[&](std::uint32_t)->const PlayerMotionState& { return vehicle; };
        services.resetDarkel=[&]() { events.push_back(3);append(events,gameState()); };
        services.entityFlags=[&](std::uint32_t) { return flags; };
        services.takeRemoteControl=[&](bool explosion) {
            events.insert(events.end(),{4,explosion});append(events,snapshot());if (mutateRemote) { info.remoteVehicle=2; }
        };
        services.focusedPlayerPed=[&]() { return focus?12u:11u; };
        services.blowUpVehicle=[&](std::uint32_t remote,std::uint32_t player,bool hide) { events.insert(events.end(),{5,remote,player,hide}); };
        SetPlayerLastTargetVehicle(info,next,services);out.push_back(info.lastTargetVehicle);out.push_back(IsPlayerRemoteMode(info));
        vec(PlayerInfoSpeed(ped,services));vec(PlayerInfoPosition(ped,services));
        out.insert(out.end(),{IsPlayerRestartingAfterDeath(game),IsPlayerRestartingAfterArrest(game),IsPlayerRestartingAfterMissionFailed(game)});
        FailPlayerCriticalMission(game,now,services);append(out,gameState());CancelPlayerEnteringCars(next);
        BlowUpPlayerRCBuggy(info,cause,services);append(out,snapshot());
    } else if (r.tag=="S") {
        StealSearchWorld world;world.scanCode=static_cast<std::uint16_t>(u());StealSearchPed ped;
        ped.position=vector();ped.right=vector();ped.forward=vector();const auto count=u();
        std::vector<StealableObject> objects(count);
        for (auto& object:objects) { object.position=vector();object.scanCode=static_cast<std::uint16_t>(u());object.stealable=u()!=0;u(); }
        std::array<std::vector<std::uint32_t>,256> lists;
        const auto listCount=u();
        for (std::uint32_t j=0;j<listCount;++j) {
            const auto x=u(),y=u(),n=u();auto& list=lists.at(y*16+x);
            for (std::uint32_t k=0;k<n;++k) { list.push_back(u()); }
        }
        world.clearScanCodes=[&]() {
            events.insert(events.end(),{7,world.scanCode});
            for (const auto& list:lists) { for (auto handle:list) { objects.at(handle-1).scanCode=0; } }
        };
        world.objects=[&](std::int32_t x,std::int32_t y)->std::span<const std::uint32_t> {
            events.insert(events.end(),{8,x,y});return lists.at(static_cast<std::size_t>(y*16+x));
        };
        world.object=[&](std::uint32_t handle)->const StealableObject& { return objects.at(handle-1); };
        out.push_back(FindPlayerObjectToSteal(ped,world));out.push_back(world.scanCode);
        for (const auto& object:objects) { out.push_back(object.scanCode); }
    } else { throw std::logic_error("unknown case"); }
    out.push_back(static_cast<std::int64_t>(events.size()));append(out,events);return {out,p};
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        oracle::Mismatches check("player_info_helpers");
        for (const auto& r:oracle::ReadFixture(argv[1])) {
            check.Case();const auto result=Run(r);
            check.Check(r,"result count",static_cast<std::int64_t>(r.values.size()-result.inputs),static_cast<std::int64_t>(result.values.size()));
            for (std::size_t j=0;j<result.values.size() && result.inputs+j<r.values.size();++j) {
                check.Check(r,("output "+std::to_string(j)).c_str(),r.At(result.inputs+j),result.values[j]);
            }
        }
        return check.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 2; }
}
