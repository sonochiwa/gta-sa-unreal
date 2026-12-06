#include "StealCarTask.h"
#include "OracleFixture.h"
#include <array>
#include <vector>
namespace {
using I=std::int64_t;
void Append(std::vector<I>& o,std::initializer_list<I> v) { o.insert(o.end(),v.begin(),v.end()); }
void StateOut(std::vector<I>& o,const sa::StealCarTaskState& s) {
    Append(o,{s.parent,s.child,s.vehicle,s.originalDriver,s.timer.start,s.timer.interval,s.timer.started,s.timerStopped});
}
std::vector<I> Run(const sa::oracle::Record& r) {
    std::size_t cursor=0;const auto next=[&]() { return r.At(cursor++); };
    const auto mode=next(),flags=next();const auto initialVehicle=static_cast<std::uint32_t>(next());
    sa::StealCarTaskState state,clone;
    state.vehicle=initialVehicle;state.originalDriver=static_cast<std::uint32_t>(next());
    state.parent=static_cast<std::uint32_t>(next());state.child=static_cast<std::uint32_t>(next());
    state.timer.start=static_cast<std::uint32_t>(next());state.timer.interval=static_cast<std::uint32_t>(next());
    state.timer.started=next()!=0;state.timerStopped=next()!=0;
    auto clock=static_cast<std::uint32_t>(next());
    const auto requested=static_cast<std::int32_t>(next()),childKind=static_cast<std::int32_t>(next());
    const bool abortResult=next()!=0;const auto pedArgument=static_cast<std::uint32_t>(next());
    std::array<sa::StealCarPed,11> peds{};
    for (std::uint32_t i=7;i<=9;++i) {
        auto& p=peds[i];p.type=static_cast<std::int32_t>(next());p.vehicle=static_cast<std::uint32_t>(next());
        p.inVehicle=next()!=0;p.usesCollision=next()!=0;p.wantedByPolice=next()!=0;
    }
    std::array<sa::StealCarVehicle,7> cars{};
    for (std::uint32_t i=5;i<=6;++i) {
        auto& v=cars[i];v.driver=static_cast<std::uint32_t>(next());v.madDriver=next()!=0;
        v.mission=static_cast<std::uint8_t>(next());v.cruiseSpeed=static_cast<std::uint8_t>(next());
    }
    if (cursor!=38) throw std::runtime_error("input schema");
    std::vector<I> trace;
    bool allocated=false;
    std::int32_t allocatedKind=0;
    std::uint32_t childVehicle=0;
    const auto reference=[&](std::uint32_t entity,std::uint32_t owner,sa::StealCarReference ref,bool reg) {
        const auto slot=ref==sa::StealCarReference::OriginalDriver?1:0;
        Append(trace,{reg?2:4,entity,owner,slot});
        if (!reg && (flags & 8)) { state.child=3;state.vehicle=6;if (slot==0) state.originalDriver=9; }
        if (flags & (reg?64:128)) {
            if (owner==1) { if (slot==0) state.vehicle=0;else state.originalDriver=0; }
            else if (allocatedKind==702) clone.vehicle=0;
            else childVehicle=0;
        }
    };
    sa::StealCarTaskServices s;
    s.ped=[&](std::uint32_t p) -> sa::StealCarPed& { if (!p) throw std::runtime_error("null ped");return peds.at(p); };
    s.vehicle=[&](std::uint32_t v) -> sa::StealCarVehicle& { if (!v) throw std::runtime_error("null vehicle");return cars.at(v); };
    s.now=[&]() { return clock; };
    s.registerReference=[&](std::uint32_t e,std::uint32_t owner,sa::StealCarReference ref) { reference(e,owner,ref,true); };
    s.cleanReference=[&](std::uint32_t e,std::uint32_t owner,sa::StealCarReference ref) { reference(e,owner,ref,false); };
    s.deleteChild=[&](std::uint32_t child) { Append(trace,{5,child,1}); };
    s.childType=[&](std::uint32_t child) {
        Append(trace,{1,child,childKind});if (flags & 4) { state.child=3;clock+=31; }return childKind;
    };
    s.abortChild=[&](std::uint32_t child,std::uint32_t p,std::int32_t priority,std::uint32_t event) {
        Append(trace,{8,child,p,priority,event});if (flags & 16) { state.child=3;clock+=101; }return abortResult;
    };
    s.allocate=[&](std::int32_t kind) -> std::uint32_t {
        allocatedKind=kind;const auto size=kind==702?32:kind==701?80:kind==827?12:kind==726?44:24;
        Append(trace,{3,size});allocated=(flags & 1)==0;
        if (flags & 2) { state.vehicle=6;state.originalDriver=9;peds[7].vehicle=6;peds[7].type=20;clock+=71; }
        return allocated?4u:0u;
    };
    s.constructChild=[&](std::uint32_t task,std::int32_t kind,std::uint32_t v) {
        Append(trace,{6,kind,task,v,0});childVehicle=v;
        if (v) s.registerReference(v,task,sa::StealCarReference::Vehicle);
    };
    s.say=[&](std::uint32_t p,std::int32_t context) {
        Append(trace,{7,p,context,0,0x3F800000u,0,0,0});
        if (flags & 32) { state.originalDriver=9;peds[7].vehicle=6;peds[7].type=20; }
    };
    I result=0;
    switch (mode) {
    case 0: sa::InitialiseStealCarTask(state,1,initialVehicle,s);break;
    case 1: result=sa::StealCarTaskType();break;
    case 2: sa::DestroyStealCarTask(state,1,s);break;
    case 3: result=sa::CloneStealCarTask(state,clone,s);break;
    case 4: result=sa::CreateStealCarSubTask(state,1,requested,pedArgument,s);break;
    case 5: result=sa::NextStealCarSubTask(state,1,7,s);break;
    case 6: result=sa::FirstStealCarSubTask(state,1,s);break;
    case 7: result=sa::ControlStealCarSubTask(state,1,7,s);break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> o{result};StateOut(o,state);Append(o,{clock,static_cast<I>(trace.size())});
    o.insert(o.end(),trace.begin(),trace.end());o.push_back(allocated);
    if (allocated) {
        if (mode==3) StateOut(o,clone);
        else if (allocatedKind==701) Append(o,{701,0,0,childVehicle,1,6});
        else if (allocatedKind==827) Append(o,{827,0,childVehicle});
        else if (allocatedKind==202) Append(o,{202,0,0,0,0,0,0});
        else if (allocatedKind==726) Append(o,{726,0,0,childVehicle,0x42200000u,-1,2,1,0,0,1});
        else throw std::runtime_error("child kind");
    }
    for (std::uint32_t i=7;i<=9;++i) {
        const auto& p=peds[i];Append(o,{p.type,p.vehicle,p.inVehicle,p.usesCollision,p.wantedByPolice});
    }
    for (std::uint32_t i=5;i<=6;++i) {
        const auto& v=cars[i];Append(o,{v.driver,v.madDriver,v.mission,v.cruiseSpeed});
    }
    return o;
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("steal_car_task");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r);continue; }
            report.Case();const auto o=Run(r);
            report.Check(r,"output length",r.values.size()-38,o.size());
            for (std::size_t i=0;i<o.size() && i+38<r.values.size();++i) {
                const auto label="output["+std::to_string(i)+"]";
                report.Check(r,label.c_str(),r.At(38+i),o[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
