#include "EnterCarDriverTimed.h"
#include "PedReactions.h"
#include "OracleFixture.h"
#include <vector>
namespace {
using I=std::int64_t;
void Append(std::vector<I>& o,std::initializer_list<I> v) { o.insert(o.end(),v.begin(),v.end()); }
void StateOut(std::vector<I>& o,const sa::EnterCarDriverTimedState& s) {
    Append(o,{s.parent,s.child,s.vehicle,s.maximumTime,s.moveState,s.timer.start,s.timer.interval,s.timer.started,s.timerStopped});
}
std::vector<I> Run(const sa::oracle::Record& r) {
    const auto mode=r.I32(0),flags=r.I32(1);
    const auto vehicle=r.U32(2);const auto maximum=r.I32(3),movement=r.I32(4);
    sa::EnterCarDriverTimedState state,clone;
    state.parent=r.U32(5);state.child=r.U32(6);state.vehicle=vehicle;state.maximumTime=maximum;state.moveState=movement;
    state.timer={r.U32(7),r.U32(8),r.I32(9)!=0};state.timerStopped=r.I32(10)!=0;
    auto clock=r.U32(11);
    const bool abortResult=r.I32(12)!=0;
    const auto priority=r.I32(13);
    const std::uint32_t event=r.I32(14)?8:0;
    const auto eventType=r.I32(15);
    bool inVehicle=r.I32(16)!=0;
    const bool driver=r.I32(17)!=0,otherDriver=r.I32(18)!=0;
    bool allocated=false,warping=false;
    std::uint32_t childVehicle=0;
    std::int32_t childMovement=6;
    std::vector<I> trace;
    sa::EnterCarDriverTimedServices s;
    s.now=[&]() { return clock; };
    s.registerVehicle=[&](std::uint32_t v,std::uint32_t owner) {
        Append(trace,{2,v,owner});
        if (flags & 2) { state.maximumTime=45;state.moveState=33;clock+=17; }
    };
    s.cleanVehicle=[&](std::uint32_t v,std::uint32_t owner) { Append(trace,{4,v,owner});if (flags & 4) state.child=3; };
    s.deleteChild=[&](std::uint32_t child) { Append(trace,{5,child,1}); };
    s.abortChild=[&](std::uint32_t child,std::uint32_t ped,std::int32_t p,std::uint32_t ev) {
        Append(trace,{1,child,ped,p,ev});
        if (flags & 8) state.child=3;
        if (flags & 16) clock+=101;
        if (flags & 32) inVehicle=!inVehicle;
        if (flags & 64) state.vehicle=6;
        return abortResult;
    };
    s.temporaryEvent=[&](std::uint32_t ev) {
        Append(trace,{6,ev,eventType});if (flags & 128) clock+=303;
        return sa::IsTemporaryPedEvent(eventType);
    };
    s.pedInVehicle=[&](std::uint32_t) { return inVehicle; };
    s.vehicleHasDriver=[&](std::uint32_t v) { return v==5?driver:otherDriver; };
    s.allocate=[&](sa::EnterCarDriverAllocation kind) -> std::uint32_t {
        const auto size=kind==sa::EnterCarDriverAllocation::Parent?36:kind==sa::EnterCarDriverAllocation::EnterCar?80:28;
        Append(trace,{3,size});allocated=true;
        if (flags & 1) { state.vehicle=6;state.maximumTime=-123;state.moveState=-7;clock+=71; }
        return 4;
    };
    s.constructEnterCar=[&](std::uint32_t task,std::uint32_t v) { childVehicle=v;if (v) s.registerVehicle(v,task); };
    s.setMoveState=[&](std::uint32_t,std::int32_t move) { childMovement=move; };
    s.constructSetPedInAsDriver=[&](std::uint32_t task,std::uint32_t v) { childVehicle=v;if (v) s.registerVehicle(v,task); };
    s.setWarping=[&](std::uint32_t) { warping=true; };
    I result=0;
    switch (mode) {
    case 0: sa::InitialiseEnterCarDriverTimed(state,1,vehicle,maximum,s);break;
    case 1: result=sa::EnterCarDriverTimedTaskType();break;
    case 2: sa::DestroyEnterCarDriverTimed(state,1,s);break;
    case 3: result=sa::AbortEnterCarDriverTimed(state,7,priority,event,s);break;
    case 4: result=sa::NextEnterCarDriverTimedTask();break;
    case 5: result=sa::ControlEnterCarDriverTimedTask(state,7,s);break;
    case 6: sa::StopEnterCarDriverTimer(state,8,s);break;
    case 7: result=sa::CloneEnterCarDriverTimed(state,clone,s);break;
    case 8: result=sa::FirstEnterCarDriverTimedTask(state,s);break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> o{result};StateOut(o,state);Append(o,{clock,inVehicle,static_cast<I>(trace.size())});
    o.insert(o.end(),trace.begin(),trace.end());o.push_back(allocated);
    if (allocated) {
        if (mode==7) StateOut(o,clone);
        else if (mode==8) Append(o,{0,0,childVehicle,1,0,0,0,0,childMovement,0,0,0,0,0,0,0xBF800000u});
        else Append(o,{0,0,0,childVehicle,0,warping,0,0});
    }
    return o;
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("enter_car_driver_timed");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r);continue; }
            report.Case();const auto o=Run(r);
            report.Check(r,"output length",r.values.size()-19,o.size());
            for (std::size_t i=0;i<o.size() && i+19<r.values.size();++i) {
                const auto label="output["+std::to_string(i)+"]";
                report.Check(r,label.c_str(),r.At(19+i),o[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
