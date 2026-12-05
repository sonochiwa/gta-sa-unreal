#include "BuildingCarEvents.h"
#include "OracleFixture.h"

#include <iostream>

namespace {
using namespace sa;
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) {a.insert(a.end(),b.begin(),b.end());}
Values Snapshot(const ChatPartnerEvent& e) {return {e.base.timeActive,e.base.valid,e.leader,e.other};}
Values Run(const oracle::Record& r) {
    if (r.tag=="C") {
        const auto e=MakeBuildingContactEvent(static_cast<std::uint16_t>(r.U32(1)),r.F32(3),r.I32(0) ? 5u : 0u,
                                              {r.F32(3),r.F32(4),r.F32(5)},{r.F32(6),r.F32(7),r.F32(8)},r.I32(2));
        return {e.base.timeActive,e.base.valid,e.piece,e.moveState,oracle::BitsOfFloat(e.impulse),e.building,
                oracle::BitsOfFloat(e.normal.x),oracle::BitsOfFloat(e.normal.y),oracle::BitsOfFloat(e.normal.z),
                oracle::BitsOfFloat(e.position.x),oracle::BitsOfFloat(e.position.y),oracle::BitsOfFloat(e.position.z)};
    }
    if (r.tag=="U") {
        const auto e=MakeCarUpsideDownEvent(r.I32(0) ? 3u : 0u);
        CarUpsideDownQuery q{r.I32(1)==0 || r.I32(1)==1,r.I32(3)!=0,r.I32(4)!=0,r.I32(2)!=54 && r.I32(2)!=55,
                             static_cast<std::uint8_t>(r.U32(5)),r.I32(7) ? 4u : 0u,r.I32(6)};
        return {e.base.timeActive,e.base.valid,e.vehicle,CarUpsideDownAffectsPed(q)};
    }
    if (r.tag=="H") {
        auto e=MakeChatPartnerEvent(r.I32(0)!=0,r.I32(1) ? 2u : 0u);Values out=Snapshot(e);
        Append(out,{ChatPartnerEventType(),ChatPartnerEventLifeTime(),ChatPartnerEventPriority(),
                    ChatPartnerAffectsPed(e,r.I32(3)!=54 && r.I32(3)!=55)});
        e.base={1234,true};const auto clone=CloneChatPartnerEvent(e,r.I32(2)!=0);out.push_back(clone.has_value());
        if (clone) Append(out,Snapshot(*clone));Append(out,Snapshot(e));return out;
    }
    if (r.tag=="S") {
        const auto e=MakeCopCarStolenEvent(r.I32(0) ? 2u : 0u,r.I32(1) ? 3u : 0u);
        return {e.base.timeActive,e.base.valid,e.criminal,e.vehicle,
                CopCarStolenAffectsPed(e,r.I32(2)!=54 && r.I32(2)!=55,r.I32(3)!=54 && r.I32(3)!=55,
                                      r.I32(4),r.I32(5)!=0,r.I32(6) ? (r.I32(6)==1 ? 3u : 4u) : 0u)};
    }
    if (r.tag=="B") return {TreatBuildingAsObject(r.I32(0)!=0,{r.F32(1),r.F32(2),r.F32(3)},
                                                                             {r.F32(4),r.F32(5),r.F32(6)})};
    if (r.tag=="A") {
        const auto flags=r.U32(0);
        const auto e=MakeBuildingContactEvent(0,0,5,{r.F32(5),r.F32(6),r.F32(7)},{},r.I32(2));
        BuildingContactQuery q{(flags&1)!=0,(flags&2)==0,r.I32(1)!=0,(flags&4)!=0,(flags&8)!=0,
                               {r.F32(8),r.F32(9),r.F32(10)},r.I32(3),r.I32(4) ? 5u : 6u};
        return {BuildingContactAffectsPed(e,q),BuildingContactIsHeadOn(e,q.forward)};
    }
    throw std::runtime_error("unknown fixture tag");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches check("building_car_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            check.Case();const auto out=Run(r);
            const std::size_t offset=r.tag=="C" ? 9 : r.tag=="U" ? 8 : r.tag=="H" ? 4 : r.tag=="A" ? 11 : 7;
            check.Check(r,"length",r.values.size()-offset,out.size());
            for (std::size_t i=0;i<out.size();++i) check.Check(r,("field "+std::to_string(i)).c_str(),r.At(offset+i),out[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
