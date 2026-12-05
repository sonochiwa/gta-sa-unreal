#include "LeaveCarWander.h"
#include "OracleFixture.h"
#include <vector>
namespace {
using Values=std::vector<std::int64_t>;
void Add(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snap(const sa::LeaveCarWanderState& s) { return {s.parent,s.subTask,s.config.vehicle,s.config.door,s.config.delay,s.config.sensible}; }
}
int main(int argc,char** argv) {
 if (argc!=2) { return 2; }
 try {
  sa::oracle::Mismatches report("leave_car_wander");
  for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
   report.Case();Values out,events;sa::LeaveCarWanderState state,copy;sa::LeaveCarWanderServices s;bool ok=true,wander=true;std::int32_t sub=704,def=912;
   auto ref=[&](auto& h,std::int64_t code) { const bool root=&h==&state.config.vehicle;if (!root && &h!=&copy.config.vehicle) { throw std::runtime_error("unstable vehicle reference"); }Add(events,{code,root?0:1});Add(events,Snap(root?state:copy));events.push_back(0); };
   s.registerReference=[&](auto& h) { ref(h,1); };s.cleanReference=[&](auto& h) { ref(h,2); };
   s.deleteTask=[&](auto h) { Add(events,{4,h});Add(events,Snap(state)); };
   s.allocateSelf=[&]() -> sa::LeaveCarWanderState* { Add(events,{3,28});return ok?&copy:nullptr; };
   s.createLeave=[&](const auto& c,bool force) -> std::uint32_t { Add(events,{3,52});if (!ok) { return 0; }Add(events,{8,c.vehicle,c.door,c.delay,c.sensible,force});if (c.vehicle) { Add(events,{1,100,0,0,c.vehicle,c.door,c.delay,c.sensible,force}); }return 100; };
   s.createNone=[&]() -> std::uint32_t { Add(events,{3,8});return ok?100:0; };
   s.taskType=[&](auto h) { Add(events,{5,h});return h==3?sub:def; };
   s.createWander=[&](auto ped) -> std::uint32_t { if (ped!=1) { throw std::runtime_error("wrong ped"); }events.push_back(6);return wander?7:0; };
   s.setDefault=[&](auto ped,auto task,auto slot,bool force) { if (ped!=1) { throw std::runtime_error("wrong default ped"); }Add(events,{7,task,slot,force}); };
   std::size_t offset=0;
   auto reset=[&](sa::LeaveCarWanderConfig c) { sa::InitializeLeaveCarWander(state,c,s);state.parent=9;state.subTask=3;events.clear(); };
   if (r.tag=="L") {
    ok=r.At(4)!=0;sa::InitializeLeaveCarWander(state,{r.U32(0),r.I32(1),r.I32(2),r.At(3)!=0},s);Add(out,Snap(state));state.parent=9;state.subTask=3;
    auto* cloned=sa::CloneLeaveCarWander(state,s);out.push_back(cloned!=nullptr);if (cloned) { Add(out,Snap(*cloned));sa::DestroyLeaveCarWander(*cloned,s); }sa::DestroyLeaveCarWander(state,s);Add(out,Snap(state));offset=5;
   } else if (r.tag=="S") {
    ok=r.At(5)!=0;reset({r.U32(1),r.I32(2),r.I32(3),r.At(4)!=0});out={sa::CreateLeaveCarWanderSubTask(state,r.I32(0),s)};Add(out,Snap(state));offset=6;
   } else if (r.tag=="F") {
    ok=r.At(1)!=0;reset({1,8,2000,true});out={sa::FirstLeaveCarWanderSubTask(state,r.At(0)!=0,s)};Add(out,Snap(state));offset=2;
   } else if (r.tag=="N") {
    reset({1,8,2000,true});sub=r.I32(0);def=r.I32(1);wander=r.At(2)!=0;out={sa::NextLeaveCarWanderSubTask(state,1,def==-1?0u:4u,s)};Add(out,Snap(state));offset=3;
   } else if (r.tag=="C") { state.subTask=r.U32(0);out={sa::ControlLeaveCarWander(state)};offset=1; }
   else if (r.tag=="T") { report.Check(r,"type",r.At(0),sa::LeaveCarWanderType());continue; }
   else { report.Unknown(r);continue; }
   out.push_back(static_cast<std::int64_t>(events.size()));Add(out,events);report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
   if (r.values.size()-offset==out.size()) { for (std::size_t i=0;i<out.size();++i) { report.Check(r,"state/trace",r.At(offset+i),out[i]); } }
  }return report.Finish();
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
