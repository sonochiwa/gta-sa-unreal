#include "GunshotGlobalEvents.h"
#include "../Source/SaGameCore/Private/GunshotGlobalEventsInternal.h"
#include "OracleFixture.h"
#include <array>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::GunshotEventState& e) {
    Values out{static_cast<std::int64_t>(e.kind),e.source,e.response.accumulatedTime,e.response.persistent,
               e.response.witnessedFirstHand,e.response.taskType,e.response.facialTaskType};
    if (e.kind==sa::GunshotEventKind::KnockedOver) { out.insert(out.end(),7,0); }
    else { for (float v:{e.origin.x,e.origin.y,e.origin.z,e.target.x,e.target.y,e.target.z}) { out.push_back(sa::oracle::BitsOfFloat(v)); } out.push_back(e.silent); }
    return out;
}
sa::Vector3 Vec(const sa::oracle::Record& r,std::size_t offset) { return {r.F32(offset),r.F32(offset+1),r.F32(offset+2)}; }
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("gunshot_global_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::array<sa::GunshotEventState,16> originals{},copies{};
            Values events,actual;
            std::size_t allocation=0,offset{};
            bool allocationSuccess=true;
            sa::GunshotEventServices services;
            auto slot=[&](const std::uint32_t& ref) -> std::pair<std::int64_t,sa::GunshotEventState*> {
                for (std::size_t i=0;i<16;++i) {
                    if (&ref==&originals[i].source) { return {static_cast<std::int64_t>(i),&originals[i]}; }
                    if (&ref==&copies[i].source) { return {100+static_cast<std::int64_t>(i),&copies[i]}; }
                }
                throw std::runtime_error("unstable event reference slot");
            };
            services.registerReference=[&](auto& ref) { const auto [id,event]=slot(ref); Append(events,{2,id}); Append(events,Snapshot(*event)); };
            services.cleanReference=[&](auto& ref) { const auto [id,event]=slot(ref); Append(events,{3,id}); Append(events,Snapshot(*event)); };
            services.allocateEvent=[&](auto) -> sa::GunshotEventState* {
                const auto index=allocation++; Append(events,{1,static_cast<std::int64_t>(index)});
                return allocationSuccess?&copies.at(index):nullptr;
            };
            services.vehicleDriver=[&](auto car) -> std::uint32_t { Append(events,{6,car}); return r.At(1)?2:0; };
            const sa::Vector3 origin{1.25f,-0.0f,std::bit_cast<float>(std::uint32_t{0x7FC01234})},target{-9.0f,12.5f,1000.0f};
            if (r.tag=="L") {
                auto& e=originals[0];
                const auto kind=static_cast<sa::GunshotEventKind>(r.At(0)); allocationSuccess=r.At(4)!=0;
                sa::InitializeGunshotEvent(e,kind,r.U32(1),origin,target,r.At(2)!=0,services);
                Append(actual,Snapshot(e)); e.response={123,true,false,-32768,32767};
                auto* copy=r.At(3)?&sa::CloneGunshotEvent(e,services):sa::CloneGunshotEditable(e,services);
                actual.push_back(copy!=nullptr); if (copy) { Append(actual,Snapshot(*copy)); }
                Append(actual,Snapshot(e));
                if (copy) { sa::DestroyGunshotEvent(*copy,services); }
                sa::DestroyGunshotEvent(e,services); offset=5;
            } else if (r.tag=="C") {
                originals[0].source=r.U32(0);
                actual={sa::GunshotIsCriminalEvent(originals[0],static_cast<std::uint8_t>(r.U32(1)),r.I32(2))}; offset=3;
            } else if (r.tag=="K") {
                originals[0].source=r.U32(0);
                actual={sa::KnockedOverEventType(),sa::KnockedOverEventLifeTime(),sa::oracle::BitsOfFloat(sa::KnockedOverEventSoundLevel()),
                        sa::KnockedOverEventPriority(),sa::KnockedOverEventSource(originals[0],services)}; offset=2;
            } else if (r.tag=="V") {
                const auto v=sa::gunshot_detail::Normalize(Vec(r,0));
                actual={sa::oracle::BitsOfFloat(v.x),sa::oracle::BitsOfFloat(v.y),sa::oracle::BitsOfFloat(v.z)}; offset=3;
            } else if (r.tag=="W") {
                originals[0].origin=Vec(r,3); originals[0].target=Vec(r,6);
                const bool player=r.I32(0)==0 || r.I32(0)==1;
                const bool alive=r.I32(1)!=54 && r.I32(1)!=55;
                actual={sa::GunshotWhizzedByAffectsPed(originals[0],player,alive,Vec(r,9))}; offset=12;
            } else if (r.tag=="G") {
                const bool ped=r.At(0)!=0;
                sa::GlobalGunshotEventGroup global;
                global.count=r.I32(1);
                for (std::size_t i=0;i<3;++i) {
                    sa::InitializeGunshotEvent(originals[i],static_cast<sa::GunshotEventKind>(i),1,origin,target,i%2!=0,services);
                    originals[i].response.taskType=static_cast<std::int16_t>(100+i);
                    originals[i].response.facialTaskType=static_cast<std::int16_t>(-10-static_cast<int>(i));
                    originals[i].response.witnessedFirstHand=i%2!=0;
                    global.events[i]=static_cast<std::uint32_t>(i);
                }
                events.clear();
                std::size_t delivered=0;
                sa::GlobalGunshotEventServices delivery;
                delivery.cloneEvent=[&](auto source) -> std::uint32_t {
                    auto& copy=sa::CloneGunshotEvent(originals.at(source),services);
                    for (std::size_t i=0;i<copies.size();++i) { if (&copy==&copies[i]) { return static_cast<std::uint32_t>(100+i); } }
                    throw std::runtime_error("unowned clone");
                };
                auto add=[&](auto receiver,auto id,bool toPed) {
                    if (receiver!=(toPed?2u:1u)) { throw std::runtime_error("wrong receiver"); }
                    Append(events,{5,toPed,id}); Append(events,Snapshot(copies.at(id-100)));
                    if (++delivered==1 && r.At(2)) { global.count=r.I32(2); }
                };
                delivery.addToGroup=[&](auto receiver,auto id) { add(receiver,id,false); };
                delivery.addToPed=[&](auto receiver,auto id,bool valid) { if (valid) { throw std::runtime_error("wrong add flag"); } add(receiver,id,true); };
                delivery.destroyEvent=[&](auto id) { sa::DestroyGunshotEvent(copies.at(id-100),services); Append(events,{4,id}); };
                if (ped) { sa::AddGlobalEventsToPed(global,2,delivery); }
                else { sa::AddGlobalEventsToGroup(global,1,delivery); }
                actual={global.count,static_cast<std::int64_t>(allocation)}; offset=3;
            } else { report.Unknown(r); continue; }
            actual.push_back(static_cast<std::int64_t>(events.size())); Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
