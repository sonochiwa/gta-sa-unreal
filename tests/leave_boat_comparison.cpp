#include "LeaveBoat.h"
#include "OracleFixture.h"
#include <vector>

namespace {
using I=std::int64_t;
void Append(std::vector<I>& out,std::initializer_list<I> values) { out.insert(out.end(),values.begin(),values.end()); }
void StateOut(std::vector<I>& out,const sa::LeaveBoatState& s) { Append(out,{s.parent,s.child,s.vehicle,s.delay}); }
std::vector<I> Run(const sa::oracle::Record& r) {
    const auto mode=r.I32(0),flags=r.I32(1);
    const auto vehicle=r.U32(2); const auto delay=r.I32(3);
    sa::LeaveBoatState state{r.U32(4),r.U32(5),vehicle,delay},clone;
    std::vector<I> trace;
    bool allocated=false;
    sa::LeaveBoatAllocation allocation{};
    std::uint32_t childVehicle=0;
    std::int32_t childDoor=0;
    bool switchOff=false;
    sa::LeaveBoatServices s;
    s.registerVehicle=[&](std::uint32_t v,std::uint32_t owner) {
        Append(trace,{2,v,owner});
        if ((flags & 8) && (owner==1 || allocation==sa::LeaveBoatAllocation::Parent)) {
            auto& target=owner==1?state:clone; target.vehicle=6; target.delay=-7;
        }
    };
    s.cleanVehicle=[&](std::uint32_t v,std::uint32_t owner) { Append(trace,{3,v,owner}); if (flags & 4) state.child=3; };
    s.deleteChild=[&](std::uint32_t child) { Append(trace,{4,child,1}); };
    s.allocate=[&](sa::LeaveBoatAllocation kind) -> std::uint32_t {
        allocation=kind; Append(trace,{1,kind==sa::LeaveBoatAllocation::Parent?20:24});
        if (flags & 2) { state.vehicle=6; state.delay=-123; }
        allocated=(flags & 1)==0; return allocated?4u:0u;
    };
    s.constructSetPedOut=[&](std::uint32_t task,std::uint32_t v,std::int32_t door,bool off) {
        childVehicle=v; childDoor=door; switchOff=off;
        if (v) s.registerVehicle(v,task);
    };
    I result=0;
    switch (mode) {
    case 0: sa::InitialiseLeaveBoat(state,1,vehicle,delay,s); break;
    case 1: result=sa::LeaveBoatTaskType(); break;
    case 2: sa::DestroyLeaveBoat(state,1,s); break;
    case 3: result=sa::CreateLeaveBoatSubTask(state,r.I32(6),s); break;
    case 4: result=sa::NextLeaveBoatSubTask(); break;
    case 5: result=sa::ControlLeaveBoatSubTask(state); break;
    case 6: result=sa::CloneLeaveBoat(state,clone,s); break;
    case 7: result=sa::FirstLeaveBoatSubTask(state,s); break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> out{result}; StateOut(out,state);
    out.push_back(static_cast<I>(trace.size())); out.insert(out.end(),trace.begin(),trace.end()); out.push_back(allocated);
    if (allocated) {
        if (mode==6) StateOut(out,clone);
        else Append(out,{0,childVehicle,childDoor,switchOff,0,0,0,0,0});
    }
    return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("leave_boat");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r); continue; }
            report.Case(); const auto out=Run(r);
            report.Check(r,"output length",r.values.size()-7,out.size());
            for (std::size_t i=0;i<out.size() && i+7<r.values.size();++i) {
                const auto label="output["+std::to_string(i)+"]";
                report.Check(r,label.c_str(),r.At(7+i),out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
