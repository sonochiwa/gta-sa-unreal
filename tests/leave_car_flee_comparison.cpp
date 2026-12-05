#include "LeaveCarFlee.h"
#include "OracleFixture.h"
#include <vector>
namespace {
using Values=std::vector<std::int64_t>;
void Add(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Vec(const sa::Vector3& p) { return {sa::oracle::BitsOfFloat(p.x),sa::oracle::BitsOfFloat(p.y),sa::oracle::BitsOfFloat(p.z)}; }
Values Snap(const sa::LeaveCarFleeState& s) { Values out{s.parent,s.subTask,s.config.vehicle,s.config.door,s.config.delay,s.config.waitUntilSlowed};Add(out,Vec(s.config.point));return out; }
}
int main(int argc,char** argv) {
 if (argc!=2) { return 2; }
 try {
  sa::oracle::Mismatches report("leave_car_flee");
  for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
   report.Case();Values out,events;sa::LeaveCarFleeState state,copy;sa::LeaveCarFleeServices s;bool ok=true,wander=true;std::int32_t sub=704;
   const sa::LeaveCarFleeTuning tuning{60,0.5f,-1};
   auto ref=[&](auto& h,std::int64_t code) { const bool root=&h==&state.config.vehicle;if (!root && &h!=&copy.config.vehicle) { throw std::runtime_error("unstable vehicle reference"); }Add(events,{code,root?0:1});Add(events,Snap(root?state:copy)); };
   s.registerReference=[&](auto& h) { ref(h,1); };s.cleanReference=[&](auto& h) { ref(h,2); };
   s.deleteTask=[&](auto h) { Add(events,{4,h});Add(events,Snap(state)); };
   s.allocateSelf=[&]() -> sa::LeaveCarFleeState* { Add(events,{3,40});return ok?&copy:nullptr; };
   s.allocateTask=[&](auto kind) -> std::uint32_t { Add(events,{3,kind==sa::LeaveCarFleeKind::Leave?52:kind==sa::LeaveCarFleeKind::SmartFlee?68:48});return ok?100:0; };
   s.initializeLeave=[&](auto,const auto& c,bool force) { Add(events,{8,0,c.vehicle,c.door,c.delay,c.waitUntilSlowed,force});if (c.vehicle) { Add(events,{1,100,c.vehicle}); } };
   s.initializeFlee=[&](auto,const auto& p,bool scream,float safe,std::int32_t time) { Add(events,{8,1});Add(events,Vec(p));Add(events,{scream,sa::oracle::BitsOfFloat(safe),time}); };
   s.initializeGoTo=[&](auto,std::int32_t move,const auto& p,float radius,bool slow,bool overshoot) { Add(events,{8,2,move});Add(events,Vec(p));Add(events,{sa::oracle::BitsOfFloat(radius),slow,overshoot}); };
   s.position=[&](auto h) -> sa::Vector3 { Add(events,{9,h});if (h!=1) { throw std::runtime_error("null target vehicle"); }return {11,12,13}; };
   s.taskType=[&](auto h) { Add(events,{5,h});return sub; };
   s.createWander=[&](auto ped) -> std::uint32_t { if (ped!=1) { throw std::runtime_error("wrong ped"); }events.push_back(6);return wander?7:0; };
   s.setDefault=[&](auto ped,auto task,auto slot,bool force) { if (ped!=1) { throw std::runtime_error("wrong default ped"); }Add(events,{7,task,slot,force}); };
   auto reset=[&](bool wait,std::int32_t door=8,std::int32_t delay=2000) { sa::InitializeLeaveCarFlee(state,{1,{1,2,3},door,delay,wait},s);state.parent=9;state.subTask=3;events.clear(); };
   std::size_t offset=0;
   if (r.tag=="L") {
    ok=r.At(4)!=0;sa::InitializeLeaveCarFlee(state,{r.U32(0),{r.F32(5),r.F32(6),r.F32(7)},r.I32(1),r.I32(2),r.At(3)!=0},s);Add(out,Snap(state));state.parent=9;state.subTask=3;
    auto* cloned=sa::CloneLeaveCarFlee(state,s);out.push_back(cloned!=nullptr);if (cloned) { Add(out,Snap(*cloned));sa::DestroyLeaveCarFlee(*cloned,s); }sa::DestroyLeaveCarFlee(state,s);Add(out,Snap(state));offset=8;
   } else if (r.tag=="S") {
    ok=r.At(2)!=0;reset(r.At(1)!=0,-2147483647-1,2147483647);out={sa::CreateLeaveCarFleeSubTask(state,r.I32(0),tuning,s)};Add(out,Snap(state));offset=3;
   } else if (r.tag=="F") {
    ok=r.At(2)!=0;reset(r.At(1)!=0);out={sa::FirstLeaveCarFleeSubTask(state,r.At(0)!=0,tuning,s)};Add(out,Snap(state));offset=3;
   } else if (r.tag=="N") {
    reset(r.At(3)!=0);sub=r.I32(0);ok=r.At(4)!=0;wander=r.At(5)!=0;
    const sa::LeaveCarFleeVehicle v{r.At(1)!=0,r.I32(2),{r.F32(6),r.F32(7),r.F32(8)},{r.F32(9),r.F32(10),r.F32(11)},r.F32(12)};
    out={sa::NextLeaveCarFleeSubTask(state,1,v,tuning,s)};Add(out,Snap(state));offset=13;
   } else if (r.tag=="C") { state.subTask=r.U32(0);report.Check(r,"control",r.At(1),sa::ControlLeaveCarFlee(state));continue; }
   else if (r.tag=="T") { report.Check(r,"type",r.At(0),sa::LeaveCarFleeType());continue; }
   else { report.Unknown(r);continue; }
   out.push_back(static_cast<std::int64_t>(events.size()));Add(out,events);report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
   if (r.values.size()-offset==out.size()) { for (std::size_t i=0;i<out.size();++i) { report.Check(r,"state/trace",r.At(offset+i),out[i]); } }
  }return report.Finish();
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
