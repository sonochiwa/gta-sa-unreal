#include "PedVehicleEvents.h"
#include "OracleFixture.h"

#include <iostream>

namespace {
using namespace sa;
using Values = std::vector<std::int64_t>;

void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
std::int8_t Byte(std::int32_t v) { return std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(v)); }
Values Collision(const VehicleCollisionEvent& e) {
    return {e.timeActive,e.valid,e.pieceType,e.evadeType,oracle::BitsOfFloat(e.damageIntensity),e.vehicle,
            oracle::BitsOfFloat(e.impactNormal.x),oracle::BitsOfFloat(e.impactNormal.y),oracle::BitsOfFloat(e.impactNormal.z),
            oracle::BitsOfFloat(e.impactPosition.x),oracle::BitsOfFloat(e.impactPosition.y),oracle::BitsOfFloat(e.impactPosition.z),
            e.moveState,e.walkRoundDirection};
}
Values Queue(const WantedState& wanted) {
    Values out;
    for (const auto& c : wanted.crimes)
        Append(out,{c.type,c.id,c.startTime,oracle::BitsOfFloat(c.position[0]),oracle::BitsOfFloat(c.position[1]),
                    oracle::BitsOfFloat(c.position[2]),c.alreadyReported,c.policeDontReallyCare});
    return out;
}
Values Run(const oracle::Record& r) {
    if (r.tag == "S") {
        SpecialEvent source{{1234,true},false,999,300};
        auto clone = CloneSpecialEvent(source,r.I32(0)!=0);
        Values out{SpecialEventType(),SpecialEventLifeTime(),SpecialAffectsPed(),SpecialEventPriority(),clone.has_value()};
        if (clone) Append(out,{clone->base.timeActive,clone->base.valid,clone->witnessedFirstHand,clone->task,clone->facialTask});
        return out;
    }
    if (r.tag == "A") {
        StuckInAirQuery query;
        query.standing=r.I32(0)!=0; query.stuckState=static_cast<std::uint16_t>(r.U32(1));
        return {StuckInAirAffectsPed(query)};
    }
    if (r.tag == "T") {
        auto e=MakeStuckInAirEvent(r.I32(0) ? 7u : 0u);
        StuckInAirQuery q; q.currentEventType=r.I32(1); q.queuedEvents=r.I32(2);
        return {e.base.timeActive,e.base.valid,e.ped,StuckInAirPriority(e,q),StuckInAirTakesPriority(e,q,r.I32(3),r.I32(4))};
    }
    if (r.tag == "V") {
        VehicleDamageEvent e{r.I32(0) ? 3u : 0u,r.I32(1) ? 5u : 0u};
        const auto state=r.I32(2);
        VehicleDamagePed p{state!=54 && state!=55,r.I32(3)!=0,r.I32(5)!=0,
                           r.I32(4) ? (r.I32(4)==1 ? 3u : 4u) : 0u,r.I32(6) ? 2u : 0u};
        return {VehicleDamageAffectsPed(e,p)};
    }
    if (r.tag == "C") {
        VehicleCollisionEvent e;
        e.pieceType=static_cast<std::uint16_t>(r.U32(1)); e.moveState=Byte(r.I32(2));
        e.evadeType=static_cast<std::int16_t>(r.I32(3)); e.walkRoundDirection=Byte(r.I32(4));
        e.vehicle=r.I32(5) ? 3u : 0u; e.damageIntensity=r.F32(6);
        e.impactNormal={r.F32(6),r.F32(7),r.F32(8)};
        e.impactPosition={r.F32(9),r.F32(10),r.F32(11)};
        e.timeActive=1234; e.valid=true;
        auto clone=CloneVehicleCollisionEvent(e,r.I32(0)!=0);
        Values out{clone.has_value()};
        if (clone) Append(out,Collision(*clone));
        Append(out,Collision(e));
        return out;
    }
    if (r.tag == "D") {
        const std::uint32_t drivers[]{0,1,2};
        VehicleDamageEvent e{3,r.I32(0) ? 5u : 0u};
        const auto seed=r.U32(8);
        VehicleDamageInflictor inf{static_cast<std::uint8_t>(r.U32(1)),r.I32(2),drivers[r.U32(3)],
                                   {static_cast<float>(seed)+0.125f,-static_cast<float>(seed)-0.25f,-0.0f}};
        const std::uint32_t player=r.I32(4) ? 1u : 0u;
        WantedState wanted;
        if (r.I32(6)==1) wanted.crimes[0]={8,7,1,{0,0,0},true,true};
        else if (r.I32(6)==2) {
            for (std::uint32_t i=0;i<16;++i) wanted.crimes[i]={1,100+i,1,{0,0,0},false,false};
        }
        WantedWorld world; world.timeInMs=seed+100;
        Values out{VehicleDamageSource(e,inf),VehicleDamageIsCriminal(e,inf,player)};
        VehicleDamageReportCrime(e,inf,player,r.I32(5),7,wanted,world);
        Append(out,Queue(wanted));
        return out;
    }
    throw std::runtime_error("unknown fixture tag");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches check("ped_vehicle_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            const std::size_t offset = r.tag=="S" ? 1 : r.tag=="A" ? 2 : r.tag=="T" ? 5 : r.tag=="V" ? 7 : r.tag=="C" ? 12 : 9;
            check.Case(); const auto out=Run(r);
            check.Check(r,"length",r.values.size()-offset,out.size());
            for (std::size_t i=0;i<out.size();++i)
                check.Check(r,("field "+std::to_string(i)).c_str(),r.At(offset+i),out[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
