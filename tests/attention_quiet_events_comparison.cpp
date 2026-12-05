#include "AttentionQuietEvents.h"
#include "OracleFixture.h"
#include <array>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::AttentionEventState& e) {
    Values out{static_cast<std::int64_t>(e.kind),e.source,e.accumulatedTime,e.persistent};
    if (e.kind==sa::AttentionEventKind::SexyVehicle) { Append(out,{0,0,0}); }
    else { Append(out,{e.witnessedFirstHand,e.responseTask,e.facialTask}); }
    if (e.kind==sa::AttentionEventKind::QuietSound) {
        Append(out,{sa::oracle::BitsOfFloat(e.volume),e.heardTime,sa::oracle::BitsOfFloat(e.heardPosition.x),
                    sa::oracle::BitsOfFloat(e.heardPosition.y),sa::oracle::BitsOfFloat(e.heardPosition.z)});
    } else { out.insert(out.end(),5,0); }
    return out;
}
sa::Vector3 Vec(const sa::oracle::Record& r,std::size_t n) { return {r.F32(n),r.F32(n+1),r.F32(n+2)}; }
constexpr std::array<std::int32_t,3> kPartnerTypes{0x4B2,0x4BF,0x4B3};
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("attention_quiet_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::array<sa::AttentionEventState,2> originals{};
            sa::AttentionEventState copy;
            auto* initializing=&originals[0];
            sa::AttentionEventFrame frame;
            Values events,actual;
            sa::Vector3 sourcePosition{12,13,-14.5f},actorPosition{};
            std::int32_t actorState=0,sourceState=0,playerType=4;
            bool allocationSuccess=true,looking=false,oldPresent=false;
            std::uint32_t lookTarget=0,actorMask=0,sourceMask=0;
            sa::AttentionEventServices services;
            auto slot=[&](auto& ref) -> std::pair<std::int64_t,sa::AttentionEventState*> {
                for (std::size_t i=0;i<originals.size();++i) { if (&ref==&originals[i].source) { return {static_cast<std::int64_t>(i),&originals[i]}; } }
                if (&ref==&copy.source) { return {100,&copy}; }
                throw std::runtime_error("unstable attention-event reference slot");
            };
            services.registerReference=[&](auto& ref) { const auto [id,e]=slot(ref); initializing=e; Append(events,{1,id}); Append(events,Snapshot(*e)); };
            services.cleanReference=[&](auto& ref) { const auto [id,e]=slot(ref); Append(events,{2,id}); Append(events,Snapshot(*e)); };
            services.allocateEvent=[&](auto) -> sa::AttentionEventState* { events.push_back(3); initializing=&copy; return allocationSuccess?&copy:nullptr; };
            services.position=[&](auto h) {
                Append(events,{4,h});
                if (h==1) { Append(events,Snapshot(*initializing)); return sourcePosition; }
                if (h==2) { return actorPosition; }
                throw std::runtime_error("invalid position query");
            };
            services.isAlive=[&](auto h) { Append(events,{5,h}); const auto state=h==2?actorState:sourceState; return state!=54 && state!=55; };
            services.isPlayer=[&](auto h) { Append(events,{6,h}); return playerType==0 || playerType==1; };
            services.isLooking=[&](auto h) { Append(events,{7,h}); return looking; };
            services.lookTarget=[&](auto h) { Append(events,{8,h}); return lookTarget; };
            services.findActiveTask=[&](auto h,auto type) -> std::uint32_t {
                Append(events,{9,h,type});
                for (std::size_t i=0;i<3;++i) {
                    if (type==kPartnerTypes[i]) { return ((h==2?actorMask:sourceMask)&(1u<<i)) ? static_cast<std::uint32_t>((h==2?10:20)+i):0; }
                }
                throw std::runtime_error("wrong partner type query");
            };
            services.taskType=[&](auto h) { Append(events,{10,h}); return kPartnerTypes.at(h%10); };
            services.currentEvent=[&](auto h) -> const sa::AttentionEventState* { Append(events,{11,h}); return oldPresent?&originals[1]:nullptr; };
            std::size_t offset{};
            auto& e=originals[0];
            if (r.tag=="L") {
                const auto kind=static_cast<sa::AttentionEventKind>(r.At(0)); frame.time=r.U32(3); allocationSuccess=r.At(4)!=0;
                sa::InitializeAttentionEvent(e,kind,r.U32(1),60.0f,r.I32(2),{1,2,3},frame,services);
                Append(actual,Snapshot(e)); e.accumulatedTime=123; e.persistent=true;
                if (kind!=sa::AttentionEventKind::SexyVehicle) { e.witnessedFirstHand=false; e.responseTask=-32768; e.facialTask=32767; }
                frame.time+=5; sourcePosition={22,23,24};
                auto* cloned=sa::CloneAttentionEvent(e,frame,services);
                actual.push_back(cloned!=nullptr); if (cloned) { Append(actual,Snapshot(*cloned)); }
                Append(actual,Snapshot(e));
                if (cloned) { sa::DestroyAttentionEvent(*cloned,services); }
                sa::DestroyAttentionEvent(e,services); offset=5;
            } else if (r.tag=="P") {
                const auto kind=static_cast<sa::AttentionEventKind>(r.At(0));e.kind=kind;e.source=r.U32(1);
                actual={sa::AttentionEventType(kind),sa::AttentionEventLifeTime(),sa::AttentionEventPriority(kind),kind==sa::AttentionEventKind::SexyPed?sa::SexyPedEventSource(e):0};offset=2;
            } else if (r.tag=="A") {
                e.kind=sa::AttentionEventKind::SexyPed;e.source=r.U32(0);actorState=r.I32(1);sourceState=r.I32(2);
                looking=r.At(3)!=0;lookTarget=r.U32(4);actorMask=r.U32(5);sourceMask=r.U32(6);
                actual={sa::SexyPedEventAffectsPed(e,2,services)};offset=7;
            } else if (r.tag=="B") {
                e.kind=sa::AttentionEventKind::SexyVehicle;e.source=r.U32(0);actorState=r.I32(1);playerType=r.I32(2);
                actual={sa::SexyVehicleEventAffectsPed(e,2,services)};offset=3;
            } else if (r.tag=="S") {
                e.kind=sa::AttentionEventKind::QuietSound;e.volume=r.F32(0);e.heardPosition=Vec(r,1);
                actual={sa::oracle::BitsOfFloat(sa::QuietSoundLevelAt(e,Vec(r,4)))};offset=7;
            } else if (r.tag=="Q") {
                e.kind=sa::AttentionEventKind::QuietSound;e.source=r.U32(0);playerType=r.I32(1);actorState=r.I32(2);
                oldPresent=r.I32(3)!=-1;
                auto& old=originals[1];
                if (oldPresent) { old.kind=static_cast<sa::AttentionEventKind>(r.At(3)); }
                old.source=r.U32(4);e.heardTime=r.I32(5);old.heardTime=r.I32(6);
                e.volume=r.F32(7);old.volume=r.F32(8);e.heardPosition=Vec(r,9);old.heardPosition=Vec(r,12);actorPosition=Vec(r,15);
                actual={sa::QuietSoundEventAffectsPed(e,2,services)};offset=18;
            } else { report.Unknown(r);continue; }
            actual.push_back(static_cast<std::int64_t>(events.size()));Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
