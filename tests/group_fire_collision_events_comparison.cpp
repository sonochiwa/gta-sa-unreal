#include "GroupFireCollisionEvents.h"
#include "OracleFixture.h"
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::GroupFireEventState& e) {
    using K=sa::GroupFireEventKind;
    Values out{static_cast<std::int64_t>(e.kind),e.accumulatedTime,e.persistent};
    if (e.kind==K::LeaderExitedCar || e.kind==K::LowAnger) { Append(out,{e.witnessedFirstHand,e.responseTask,e.facialTask}); }
    else { Append(out,{0,0,0}); }
    const bool reference=e.kind==K::AreaCodes || e.kind==K::LeaderEntryExit || e.kind==K::LeanOnVehicle || e.kind==K::NewGangMember || e.kind==K::ObjectCollision;
    Append(out,{reference?e.payload.source:0,e.kind==K::LeanOnVehicle?e.payload.time:0});
    if (e.kind==K::ObjectCollision) {
        const auto& p=e.payload;
        Append(out,{p.pieceType,p.moveState,sa::oracle::BitsOfFloat(p.impulse),sa::oracle::BitsOfFloat(p.normal.x),
                    sa::oracle::BitsOfFloat(p.normal.y),sa::oracle::BitsOfFloat(p.normal.z),sa::oracle::BitsOfFloat(p.position.x),
                    sa::oracle::BitsOfFloat(p.position.y),sa::oracle::BitsOfFloat(p.position.z)});
    } else { out.insert(out.end(),9,0); }
    return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("group_fire_collision_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();Values actual,events;sa::GroupFireEventState event,copy;
            sa::GroupFireEventServices s;std::int32_t state=0,active=-1,secondary=-1;
            std::array<std::uint32_t,7> masks{};bool allocate=true;
            s.registerReference=[&](auto& ref) { if (&ref!=&event.payload.source) { throw std::runtime_error("unstable reference slot"); } events.push_back(1);Append(events,Snapshot(event)); };
            s.cleanReference=[&](auto& ref) { if (&ref!=&event.payload.source) { throw std::runtime_error("unstable reference slot"); } events.push_back(2);Append(events,Snapshot(event)); };
            s.allocateLowAnger=[&]() -> sa::GroupFireEventState* { events.push_back(3);return allocate?&copy:nullptr; };
            s.isAlive=[&](auto ped) { Append(events,{8,ped});return state!=54 && state!=55; };
            s.findTask=[&](auto ped,auto type) { Append(events,{4,ped,type});return (masks.at(ped-1)&(type==0x2BC?1u:2u))!=0; };
            auto task=[&](std::int32_t value,std::int64_t query) -> std::optional<std::int32_t> {
                events.push_back(query);if (value==-1) { return std::nullopt; } Append(events,{7,value});return value;
            };
            s.activeTaskType=[&](auto) { return task(active,5); };
            s.secondaryPartialAnimTaskType=[&](auto) { return task(secondary,6); };
            std::size_t offset=0;
            if (r.tag=="C") {
                const auto kind=static_cast<sa::GroupFireEventKind>(r.At(0));
                sa::GroupFireEventPayload p;p.source=r.U32(1);p.time=r.I32(2);p.moveState=r.I32(3);p.pieceType=static_cast<std::uint16_t>(r.U32(4));p.impulse=r.F32(5);
                p.normal={r.F32(6),r.F32(7),r.F32(8)};p.position={r.F32(9),r.F32(10),r.F32(11)};
                sa::InitializeGroupFireEvent(event,kind,p,s);actual=Snapshot(event);
                if (kind==sa::GroupFireEventKind::LeaderEntryExit || kind==sa::GroupFireEventKind::LeanOnVehicle || kind==sa::GroupFireEventKind::NewGangMember || kind==sa::GroupFireEventKind::ObjectCollision) { sa::DestroyGroupFireEvent(event,s); }
                offset=12;
            } else if (r.tag=="L") {
                event.kind=sa::GroupFireEventKind::LowAnger;event.accumulatedTime=123;event.persistent=true;
                event.witnessedFirstHand=false;event.responseTask=-32768;event.facialTask=32767;allocate=r.At(0)!=0;
                auto* cloned=sa::CloneLowAngerEvent(s);actual.push_back(cloned!=nullptr);if (cloned) { Append(actual,Snapshot(*cloned)); }Append(actual,Snapshot(event));offset=1;
            } else if (r.tag=="P") {
                actual={sa::LowAngerEventType(),sa::LowAngerEventLifeTime(),sa::LowAngerEventPriority()};
            } else if (r.tag=="A") {
                state=r.I32(0);actual={sa::LowAngerEventAffectsPed(1,s)};offset=1;
            } else if (r.tag=="V") {
                event.kind=sa::GroupFireEventKind::LeanOnVehicle;event.persistent=r.At(1)!=0;event.accumulatedTime=r.I32(2);state=r.I32(3);
                actual={sa::LeanOnVehicleEventIsValid(event,r.At(0)?1u:0u,s)};offset=4;
            } else if (r.tag=="F") {
                state=r.I32(2);active=r.I32(3);secondary=r.I32(4);
                actual={sa::OnFireEventAffectsPed(1,r.At(0)!=0,r.At(1)!=0,s)};offset=5;
            } else if (r.tag=="Q") {
                const auto type=r.I32(0);actual={sa::LeaderQuitEnteringCarAffectsGroup(type==-1?std::nullopt:std::optional<std::int32_t>(type))};offset=1;
            } else if (r.tag=="G") {
                sa::GroupExitQuery q;q.leaderVehicle=r.U32(0);
                for (std::size_t i=0;i<7;++i) {
                    const auto n=1+i*4;q.followers[i]={r.At(n)?static_cast<std::uint32_t>(i+1):0,r.U32(n+1),r.At(n+2)!=0};masks[i]=r.U32(n+3);
                }
                actual={sa::LeaderExitedCarAffectsGroup(q,s)};offset=29;
            } else { report.Unknown(r);continue; }
            actual.push_back(static_cast<std::int64_t>(events.size()));Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            if (r.values.size()-offset==actual.size()) { for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); } }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
