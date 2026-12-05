#include "PedContactEvents.h"
#include "OracleFixture.h"

#include <iostream>

namespace {
using namespace sa;
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) {a.insert(a.end(),b.begin(),b.end());}
Values Snapshot(const EnteredVehicleEvent& e) {
    return {e.base.timeActive,e.base.valid,e.witnessedFirstHand,e.task,e.facialTask,e.entrant,e.vehicle,e.door};
}
Values Run(const oracle::Record& r) {
    if (r.tag=="C") {
        const auto e=MakePedContactEvent(static_cast<std::uint16_t>(r.U32(2)),r.F32(5),r.I32(1) ? 2u : 0u,
                                         {r.F32(5),r.F32(6),r.F32(7)},{r.F32(8),r.F32(9),r.F32(10)},
                                         r.I32(3),r.I32(4),r.I32(0)!=0);
        return {e.withPlayer ? 3 : 2,e.base.timeActive,e.base.valid,e.piece,oracle::BitsOfFloat(e.impulse),e.otherPed,
                oracle::BitsOfFloat(e.normal.x),oracle::BitsOfFloat(e.normal.y),oracle::BitsOfFloat(e.normal.z),
                oracle::BitsOfFloat(e.position.x),oracle::BitsOfFloat(e.position.y),oracle::BitsOfFloat(e.position.z),
                e.moveState,e.otherMoveState};
    }
    if (r.tag=="P") {
        auto e=MakePassObjectEvent(r.I32(0) ? 2u : 0u,static_cast<std::uint8_t>(r.U32(1)));
        Values out{e.base.timeActive,e.base.valid,e.ped,e.isPasser};
        e.base.timeActive=r.I32(4);e.base.valid=r.I32(5)!=0;
        Append(out,{PassObjectIsValid(e,r.I32(2)!=0,r.I32(3)!=54 && r.I32(3)!=55)});
        return out;
    }
    if (r.tag=="T") return {PedContactTakesPriority(r.I32(0),r.I32(1))};
    if (r.tag=="E") {
        EnteredVehicleEvent e;e.entrant=r.I32(0) ? 2u : 0u;e.vehicle=r.I32(1) ? 3u : 0u;
        return {EnteredVehicleEventType(),EnteredVehicleEventLifeTime(),EnteredVehicleSource(e),
                oracle::BitsOfFloat(EnteredVehicleSoundLevel()),
                EnteredVehicleAffectsPed(e,r.I32(2)!=54 && r.I32(2)!=55,r.I32(3)!=0,
                                         r.I32(4) ? (r.I32(4)==1 ? 3u : 4u) : 0u)};
    }
    if (r.tag=="K") {
        EnteredVehicleEvent e{{1234,true},false,777,999,2,3,r.I32(1)};
        const auto clone=CloneEnteredVehicleEvent(e,r.I32(0)!=0);
        Values out{clone.has_value()};if (clone) Append(out,Snapshot(*clone));
        Append(out,Snapshot(e));return out;
    }
    if (r.tag=="A") {
        const auto flags=r.U32(0);
        auto e=MakePedContactEvent(1,0,flags&4 ? 0u : 2u,{r.F32(11),r.F32(12),r.F32(13)},{},r.I32(4),4,false);
        PedContactQuery q;
        q.alive=(flags&1)==0;q.attached=(flags&2)!=0;q.inVehicle=(flags&8)!=0;q.otherInVehicle=(flags&16)!=0;
        q.otherStaticCounter=r.I32(1);q.threatened=r.I32(2)!=0;q.otherGroupLeader=r.I32(3)==2;
        const auto partners=r.U32(5);
        q.deal=(partners&1)!=0;q.greet=(partners&2)!=0;q.otherDeal=(partners&4)!=0;q.otherGreet=(partners&8)!=0;
        q.activeTaskType=r.I32(6);q.avoidTarget=r.U32(7);q.killTask=r.I32(8)!=0;
        q.killTarget=r.U32(9);q.fightControl=r.I32(10)!=0;
        q.forward={r.F32(14),r.F32(15),r.F32(16)};
        return {PedContactAffectsPed(e,q)};
    }
    throw std::runtime_error("unknown fixture tag");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches check("ped_contact_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            check.Case();const auto out=Run(r);
            const std::size_t offset=r.tag=="C" ? 11 : r.tag=="P" ? 6 : r.tag=="E" ? 5 : r.tag=="A" ? 17 : 2;
            check.Check(r,"length",r.values.size()-offset,out.size());
            for (std::size_t i=0;i<out.size();++i)
                check.Check(r,("field "+std::to_string(i)).c_str(),r.At(offset+i),out[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
