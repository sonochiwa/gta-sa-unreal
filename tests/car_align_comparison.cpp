#include "CarAlign.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <vector>

namespace {
using Values=std::array<std::int64_t,8>;
Values State(const sa::CarAlignTask& t){return {t.targetVehicle.has_value(),sa::oracle::BitsOfFloat(t.targetDoorPosition.x),sa::oracle::BitsOfFloat(t.targetDoorPosition.y),sa::oracle::BitsOfFloat(t.targetDoorPosition.z),t.door,t.lineUpUtility.has_value(),t.finished,t.animation!=nullptr};}
}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 try{
  sa::oracle::Mismatches report("car_align");std::array<unsigned,6> counts{};unsigned headingCases=0;
  sa::AnimBlendHierarchy hierarchy;sa::AnimBlendAssociation association(std::span<const int>{},hierarchy);
  for(const auto& r:sa::oracle::ReadFixture(argv[1])){
   report.Case();sa::CarAlignTask task,clone;sa::CarAlignPed ped;sa::CarAlignVehicle vehicle;
   sa::CarAlignServices services;services.vehicle=[&](std::uint32_t handle)->const sa::CarAlignVehicle&{if(handle!=42)throw std::runtime_error("handle changed");return vehicle;};
   if(r.tag=="H"){
    ++headingCases;task.targetVehicle=r.At(0)?std::optional<std::uint32_t>(42):std::nullopt;task.door=r.I32(2);
    vehicle.doorVehicle.vehicleType=r.I32(1);vehicle.doorVehicle.matrix.right={r.F32(3),r.F32(4),r.F32(5)};
    ped.forward={r.F32(6),r.F32(7),r.F32(8)};ped.currentRotation=r.F32(9);ped.aimingRotation=r.F32(10);
    sa::FixCarAlignHeading(task,ped,services);
    report.CheckFloat(r,"current",r.At(11),ped.currentRotation);report.CheckFloat(r,"desired",r.At(12),ped.aimingRotation);continue;
   }
   if(r.tag!="L"){report.Unknown(r);continue;}
   const auto op=r.I32(0);if(op<0||op>=6)throw std::runtime_error("bad operation");++counts[op];
   const auto target=r.At(1)?std::optional<std::uint32_t>(42):std::nullopt,utility=r.At(3)?std::optional<std::uint32_t>(99):std::nullopt;
   const sa::Vector3 position{r.F32(14),r.F32(15),r.F32(16)};
   task={target,position,r.I32(2),utility,r.At(5)!=0,r.At(4)?&association:nullptr};
   const auto before=State(task);
   ped.forward={0.05f,1,0};ped.currentRotation=r.F32(17);ped.aimingRotation=r.F32(18);
   vehicle.doorVehicle.vehicleType=r.I32(9);vehicle.doorVehicle.frontSeat={1,2,r.F32(13)};vehicle.doorVehicle.backSeat=vehicle.doorVehicle.frontSeat;
   vehicle.doorVehicle.doorOffsets.fill({0.25f,0.5f,0.75f});
   vehicle.animationGroup.firstGroup=static_cast<std::uint8_t>(r.U32(10));vehicle.animationGroup.secondGroup=static_cast<std::uint8_t>(r.U32(11));vehicle.animationGroup.animationFlags=r.U32(12);
   association.blendDelta=r.F32(8);association.SetFinishCallback([](sa::AnimBlendAssociation&){});
   std::vector<std::int64_t> events;std::vector<sa::CarAlignTask*> references;if(target&&op!=0)references.push_back(&task);
   const auto event=[&](std::int64_t kind,const Values& values){events.push_back(kind);events.insert(events.end(),values.begin(),values.end());};
   services.registerReference=[&](sa::CarAlignTask& t){auto values=State(t);values[7]|=association.callback?2:0;event(1,values);references.push_back(&t);};
   services.unregisterReference=[&](sa::CarAlignTask& t){auto values=State(t);values[7]|=association.callback?2:0;event(2,values);std::erase(references,&t);};
   services.allocateTask=[&](){event(3,{r.At(6),0,0,0,0,0,0,0});return r.At(6)?&clone:nullptr;};
   services.blend=[&](std::int32_t group,std::int32_t anim,float delta){event(4,{static_cast<std::uint32_t>(group),anim,sa::oracle::BitsOfFloat(delta),sa::oracle::BitsOfFloat(ped.currentRotation),sa::oracle::BitsOfFloat(ped.aimingRotation),0,0,0});return &association;};
   sa::CarAlignTask* active=&task;std::int64_t result=0;
   if(op==0){sa::InitializeCarAlign(task,target,position,r.I32(2),utility,services);result=1;}
   else if(op==1){active=sa::CloneCarAlign(task,services);result=active!=nullptr;report.Check(r,"source unchanged",1,State(task)==before);}
   else if(op==2){sa::DestroyCarAlign(task,services);if(r.At(4))event(5,{association.callback?1:0,0,sa::oracle::BitsOfFloat(ped.currentRotation),sa::oracle::BitsOfFloat(ped.aimingRotation),task.finished,task.animation!=nullptr,0,0});}
   else if(op==3)result=sa::MakeCarAlignAbortable(task,r.I32(7));
   else if(op==4)sa::FinishAnimCarAlign(task);
   else{
    result=sa::ProcessCarAlign(task,ped,services);
    if(!before[6]&&before[0]&&!before[7])event(5,{association.callback?1:0,1,sa::oracle::BitsOfFloat(ped.currentRotation),sa::oracle::BitsOfFloat(ped.aimingRotation),task.finished,task.animation!=nullptr,0,0});
   }
   std::size_t n=19;const auto check=[&](std::int64_t value){report.Check(r,"state/trace",r.At(n++),value);};
   check(result);check(sa::CarAlignTaskType());for(auto value:active?State(*active):Values{})check(value);
   check(sa::oracle::BitsOfFloat(ped.currentRotation));check(sa::oracle::BitsOfFloat(ped.aimingRotation));check(sa::oracle::BitsOfFloat(association.blendDelta));check(association.callback?1:0);
   const bool resolve=r.At(n++)!=0;if(resolve){for(auto* ref:references)ref->targetVehicle.reset();references.clear();}
   check(task.targetVehicle.has_value());check(op==1&&active?active->targetVehicle.has_value():0);check(references.size());check(events.size()/9);for(auto value:events)check(value);
   report.Check(r,"fixture consumed",r.values.size(),n);
  }
  if(headingCases!=4096||std::any_of(counts.begin(),counts.end(),[](auto n){return n!=256;}))throw std::runtime_error("incomplete coverage");
  return report.Finish();
 }catch(const std::exception& e){std::fprintf(stderr,"car_align: %s\n",e.what());return 1;}
}
