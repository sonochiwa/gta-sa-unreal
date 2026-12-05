#include "AttractorQueueTasks.h"
#include "OracleFixture.h"
#include <vector>
namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::AttractorQueueState& state,const sa::AttractorPendingTasks& pending) {
    Values out{state.entity,static_cast<std::int64_t>(state.attracted.size())};
    for (auto v:state.attracted) { out.push_back(v); }out.push_back(static_cast<std::int64_t>(state.arrived.size()));
    for (auto v:state.arrived) { out.push_back(v); }out.push_back(static_cast<std::int64_t>(state.pairs.size()));
    for (const auto& p:state.pairs) { Append(out,{p.ped,p.task,p.slot,p.matchId,p.usedTask}); }
    out.push_back(static_cast<std::int64_t>(pending.tasks.size()));for (auto v:pending.tasks) { out.push_back(v); }return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("attractor_queue_tasks");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();Values actual,events,created;sa::AttractorQueueState state;sa::AttractorPendingTasks pending;
            const auto ped=r.I32(0);state.entity=r.U32(2);const auto type=r.I32(3),fail=r.I32(4);
            sa::CrtRandom random(r.U32(7));sa::ped_attractor::Parameters params;
            params.hasEffect=true;params.position={r.F32(8),r.F32(9),r.F32(10)};params.queueDirection={r.F32(11),r.F32(12),r.F32(13)};
            params.useDirection={r.F32(14),r.F32(15),r.F32(16)};params.spacing=r.F32(17);params.queueTime=r.F32(18);params.shuffleTime=r.F32(19);
            params.deltaPosition=r.F32(20);params.deltaHeading=r.F32(21);state.queueTime=params.queueTime;
            std::size_t n=22,count=static_cast<std::size_t>(r.At(n++));
            for (std::size_t i=0;i<count;++i) { state.attracted.push_back(r.I32(n++)); }
            count=static_cast<std::size_t>(r.At(n++));for (std::size_t i=0;i<count;++i) { state.arrived.push_back(r.I32(n++)); }
            count=static_cast<std::size_t>(r.At(n++));for (std::size_t i=0;i<count;++i) {
                state.pairs.push_back({r.U32(n),r.U32(n+1),r.I32(n+2),r.I32(n+3),r.At(n+4)!=0});n+=5;
            }
            count=static_cast<std::size_t>(r.At(n++));for (std::size_t i=0;i<count;++i) { pending.tasks.push_back(r.U32(n++)); }
            const auto offset=n;std::uint32_t next=100;std::int64_t createdCount=0;sa::AttractorQueueServices s;
            s.cleanEntityReference=[&](auto& ref) { if (&ref!=&state.entity) { throw std::runtime_error("unstable entity reference slot"); }events.push_back(1);Append(events,Snapshot(state,pending)); };
            s.deleteTask=[&](auto task,auto& pair) {
                std::size_t index=0;while (&state.pairs.at(index)!=&pair) { ++index; }
                Append(events,{2,task,static_cast<std::int64_t>(index)});Append(events,Snapshot(state,pending));
                if (r.At(6)) { pair={77,0,321,0x1234,true}; }
            };
            s.departure=[&](auto p) { Append(events,{5,p});Append(events,Snapshot(state,pending));return r.At(5)!=0; };
            s.isHead=[&](auto p) { Append(events,{6,p});return type==4 || sa::ped_attractor::IsAtHeadOfQueue(state.arrived,p); };
            s.type=[&] { events.push_back(9);return type; };
            s.position=[&](auto slot,auto& output) { Append(events,{7,slot});sa::ped_attractor::ComputeAttractPos(params,slot,output,random); };
            s.heading=[&](auto slot,auto& output) { Append(events,{8,slot});sa::ped_attractor::ComputeAttractHeading(params,slot,output,random); };
            s.allocateTask=[&](auto kind) -> std::uint32_t {
                const auto k=static_cast<std::uint32_t>(kind),h=next++;Append(events,{3,k,h});return (static_cast<std::uint32_t>(fail)&(1u<<k))?0:h;
            };
            s.initializeTask=[&](auto h,const auto& request) {
                using K=sa::AttractorQueueTaskKind;const auto k=static_cast<std::int64_t>(request.kind);
                const bool go=request.kind==K::GoTo,wait=request.kind==K::Wait;
                const auto slot=(go || wait)?request.slot:0,move=go?request.moveState:0;
                Values position=go?Values{sa::oracle::BitsOfFloat(request.position.x),sa::oracle::BitsOfFloat(request.position.y),sa::oracle::BitsOfFloat(request.position.z)}:Values(3,0);
                Append(events,{4,h,k,slot,move});Append(events,position);Append(events,{go?sa::oracle::BitsOfFloat(request.heading):0,go?sa::oracle::BitsOfFloat(request.time):0});
                ++createdCount;Append(created,{h,k,0,0});Append(created,position);Append(created,{go?sa::oracle::BitsOfFloat(request.heading):0,go?sa::oracle::BitsOfFloat(request.time):0,static_cast<std::uint32_t>(slot),static_cast<std::uint32_t>(move)});
            };
            std::int64_t value=0;
            if (r.tag=="T") { value=sa::AttractorQueueTail(state); }
            else if (r.tag=="G") { value=sa::GetAttractorTaskForPed(state,pending,ped); }
            else if (r.tag=="S") { sa::SetAttractorTaskForPed(state,pending,ped,r.U32(1),s); }
            else if (r.tag=="R") { value=sa::DeregisterAttractorPed(state,ped,s); }
            else if (r.tag=="A") { value=sa::BroadcastAttractorArrival(state,pending,ped,s); }
            else if (r.tag=="D") { sa::DestroyAttractorQueue(state,s); }
            else { report.Unknown(r);continue; }
            actual.push_back(value);Append(actual,Snapshot(state,pending));Append(actual,{random.State(),createdCount});Append(actual,created);
            actual.push_back(static_cast<std::int64_t>(events.size()));Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            if (r.values.size()-offset==actual.size()) { for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); } }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
