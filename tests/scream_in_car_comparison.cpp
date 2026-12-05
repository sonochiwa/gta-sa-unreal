#include "ScreamInCar.h"
#include "LeaveCar.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <vector>

namespace {
using I = std::int64_t;
void Append(std::vector<I>& out, std::initializer_list<I> values) { out.insert(out.end(),values.begin(),values.end()); }
void StateOut(std::vector<I>& out, const sa::ScreamInCarState& s) {
    Append(out,{s.parent,s.child,s.vehicle,s.door,s.timer.start,s.timer.interval,s.timer.started,s.timerStopped});
}
std::vector<I> Run(const sa::oracle::Record& r) {
    std::size_t cursor=0;
    const auto next = [&]() { return r.At(cursor++); };
    const auto mode=next(),flags=next();
    const auto vehicle=static_cast<std::uint32_t>(next());
    const auto door=static_cast<std::int32_t>(next());
    sa::ScreamInCarState state,clone;
    state.vehicle=vehicle; state.door=door;
    state.parent=static_cast<std::uint32_t>(next());
    state.child=static_cast<std::uint32_t>(next());
    state.timer.start=static_cast<std::uint32_t>(next());
    state.timer.interval=static_cast<std::uint32_t>(next());
    state.timer.started=next()!=0; state.timerStopped=next()!=0;
    const auto now=static_cast<std::uint32_t>(next());
    const auto missionMask=next(),roll=next();
    const auto kind=static_cast<std::int32_t>(next());
    const bool abortResult=next()!=0;
    const auto priority=static_cast<std::int32_t>(next());
    const auto subType=static_cast<std::int32_t>(next());
    std::array<sa::JumpOutVehicle,2> vehicles;
    std::array<bool,2> drivers;
    std::array<std::array<float,3>,2> positions;
    float timeStep=1.f;
    for (std::size_t i=0;i<2;++i) {
        auto& v=vehicles[i]; drivers[i]=next()!=0;
        v.vehicleType=static_cast<std::int32_t>(next());
        v.vehicleSubType=static_cast<std::int32_t>(next());
        v.stepOut.boat=v.vehicleType==5;
        v.stepOut.upZ=sa::oracle::FloatFromBits(next());
        v.stepOut.moveSpeed={sa::oracle::FloatFromBits(next()),sa::oracle::FloatFromBits(next()),sa::oracle::FloatFromBits(next())};
        v.stepOut.turnSpeed={sa::oracle::FloatFromBits(next()),sa::oracle::FloatFromBits(next()),sa::oracle::FloatFromBits(next())};
        v.lastCollisionTime=static_cast<std::uint32_t>(next());
        timeStep=sa::oracle::FloatFromBits(next());
        v.bikePassengerIsSomeoneElse=next()==2;
        for (auto& f:positions[i]) f=sa::oracle::FloatFromBits(next());
    }
    if (cursor!=49) throw std::runtime_error("input schema");
    std::vector<I> trace;
    bool allocated=false;
    I allocationSize=0,queries=0;
    const auto allocate = [&](I size) -> std::uint32_t {
        allocationSize=size; Append(trace,{1,size});
        if (flags & 2) { state.vehicle=6; state.door=-123; }
        allocated=(flags & 1)==0;
        return allocated?4u:0u;
    };
    sa::ScreamInCarServices s;
    s.registerVehicle=[&](std::uint32_t v,std::uint32_t owner) {
        Append(trace,{2,v,owner});
        if ((flags & 32) && (owner==1 || allocationSize==32)) {
            auto& target=owner==1?state:clone;
            target.vehicle=6; target.door=-7;
        }
    };
    s.cleanVehicle=[&](std::uint32_t v,std::uint32_t owner) {
        Append(trace,{3,v,owner}); if (flags & 4) state.child=3;
    };
    s.deleteChild=[&](std::uint32_t child) { Append(trace,{6,child,1}); };
    s.childType=[&](std::uint32_t child) {
        Append(trace,{4,child,kind}); if (flags & 8) state.child=3; return kind;
    };
    s.abortChild=[&](std::uint32_t child,std::uint32_t ped,std::int32_t p,std::uint32_t event) {
        Append(trace,{5,child,ped,p,event}); return abortResult;
    };
    s.onMission=[&]() { const auto answer=(missionMask >> std::min<I>(queries++,1)) & 1; Append(trace,{10,answer}); return answer!=0; };
    s.random=[&]() { Append(trace,{7,roll}); return static_cast<std::uint32_t>(roll); };
    s.allocateTask=[&](std::int32_t type) { return allocate(type==708?32:type==709?96:40); };
    s.constructDrive=[&](std::uint32_t task,std::uint32_t v) {
        Append(trace,{11,task,v,0,0}); if (v) s.registerVehicle(v,task);
    };
    s.vehiclePosition=[&](std::uint32_t v) -> const std::array<float,3>& { return positions.at(v-5); };
    s.constructFlee=[&](std::uint32_t task,std::uint32_t v,const std::array<float,3>& point,std::int32_t d,std::int32_t delay,bool wait) {
        Append(trace,{12,task,v,sa::oracle::BitsOfFloat(point[0]),sa::oracle::BitsOfFloat(point[1]),sa::oracle::BitsOfFloat(point[2]),d,delay,wait});
        if (v) s.registerVehicle(v,task);
    };
    s.createWander=[&](std::uint32_t ped) {
        Append(trace,{13,ped}); const auto task=allocate(56); if (task) s.random(); return task;
    };
    s.setDefaultTask=[&](std::uint32_t ped,std::uint32_t task) { Append(trace,{8,ped,task,4,0}); };
    s.vehicleHasDriver=[&](std::uint32_t v) { return drivers.at(v-5); };
    s.canStepOut=[&](std::uint32_t v) { Append(trace,{14,v,0}); return sa::CanPedStepOutCar(vehicles.at(v-5).stepOut,false); };
    s.canJumpOut=[&](std::uint32_t v,std::uint32_t ped) { Append(trace,{15,v,ped}); return sa::CanPedJumpOutCar(vehicles.at(v-5),now,timeStep); };
    s.say=[&](std::uint32_t ped,std::int32_t context) { Append(trace,{9,ped,context,0,sa::oracle::BitsOfFloat(1.f),0,0,0}); if (flags & 16) state.child=3; };
    I result=0;
    switch (mode) {
    case 0: sa::InitialiseScreamInCar(state,1,vehicle,door,s); break;
    case 1: result=sa::ScreamInCarTaskType(); break;
    case 2: sa::DestroyScreamInCar(state,1,s); break;
    case 3: result=sa::AbortScreamInCar(state,7,priority,8,s); break;
    case 4: result=sa::CloneScreamInCar(state,clone,s); break;
    case 5: result=sa::CreateScreamInCarSubTask(state,subType,7,now,s); break;
    case 6: result=sa::NextScreamInCarSubTask(state,7,now,s); break;
    case 7: result=sa::FirstScreamInCarSubTask(state,7,now,s); break;
    case 8: result=sa::ControlScreamInCarSubTask(state,7,now,s); break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> output{result}; StateOut(output,state);
    output.push_back(static_cast<I>(trace.size())); output.insert(output.end(),trace.begin(),trace.end());
    output.push_back(allocated);
    if (mode==4 && allocated) StateOut(output,clone);
    for (const auto& v:vehicles) {
        for (const auto& vec:{v.stepOut.moveSpeed,v.stepOut.turnSpeed})
            Append(output,{sa::oracle::BitsOfFloat(vec.x),sa::oracle::BitsOfFloat(vec.y),sa::oracle::BitsOfFloat(vec.z)});
    }
    return output;
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("scream_in_car");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r); continue; }
            report.Case(); const auto out=Run(r);
            report.Check(r,"output length",r.values.size()-49,out.size());
            for (std::size_t i=0;i<out.size() && i+49<r.values.size();++i) {
                const auto label="output["+std::to_string(i)+"]";
                report.Check(r,label.c_str(),r.At(49+i),out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
