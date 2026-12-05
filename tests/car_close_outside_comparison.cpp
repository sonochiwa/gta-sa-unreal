#include "CarCloseOutside.h"
#include "CollisionWorld.h"
#include "LeaveCar.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <memory>
#include <vector>
namespace {
using Values=std::array<std::int64_t,6>;
Values State(const sa::CarCloseOutsideTask& t){return {t.targetVehicle.has_value(),t.door,t.lineUpUtility.has_value(),t.finished,t.animation!=nullptr,0};}
}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 try{
  sa::oracle::Mismatches report("car_close_outside");std::array<unsigned,8> counts{};
  auto ground=std::make_unique<sa::CollisionWorld>(),empty=std::make_unique<sa::CollisionWorld>();
  sa::ColModel model;model.boxMin={-50,-50,-100};model.boxMax={50,50,0};model.sphereCentre={0,0,-50};model.sphereRadius=50;model.spheres.push_back({{0,0,-50},50,{}});
  sa::CollisionWorld::Building building;building.model=ground->AddModel(std::move(model));ground->AddBuilding(building);
  sa::AnimBlendHierarchy hierarchy;sa::AnimBlendAssociation association(std::span<const int>{},hierarchy);
  for(const auto& r:sa::oracle::ReadFixture(argv[1])){
   report.Case();if(r.tag!="C"){report.Unknown(r);continue;}
   const auto op=r.I32(0);if(op<0||op>=8)throw std::runtime_error("bad operation");++counts[op];
   sa::CarCloseOutsideTask task,clone;const auto target=r.At(1)?std::optional<std::uint32_t>(42):std::nullopt,utility=r.At(3)?std::optional<std::uint32_t>(99):std::nullopt;
   task={target,r.I32(2),utility,r.At(5)!=0,r.At(4)?&association:nullptr};const auto before=State(task);
   sa::CarCloseOutsidePed ped;ped.handle=100;ped.position={0,0,r.F32(10)};ped.pedType=r.I32(11);ped.pad.disablePlayerControls=static_cast<std::int16_t>(r.I32(16));ped.pad.mode=static_cast<std::int16_t>(r.I32(17));
   auto& b=ped.pad.newState;b.leftStickX=static_cast<std::int16_t>(r.I32(18));b.leftStickY=static_cast<std::int16_t>(r.I32(19));b.leftShoulder1=static_cast<std::int16_t>(r.I32(20));b.rightShoulder1=static_cast<std::int16_t>(r.I32(21));b.dPadUp=static_cast<std::int16_t>(r.I32(22));b.dPadDown=static_cast<std::int16_t>(r.I32(23));b.dPadLeft=static_cast<std::int16_t>(r.I32(24));b.dPadRight=static_cast<std::int16_t>(r.I32(25));
   sa::DamageManager damage;damage.engineStatus=static_cast<std::uint8_t>(r.U32(12));damage.doorStatus.fill(static_cast<std::uint8_t>(r.U32(13)));
   sa::CarCloseOutsideVehicle vehicle;vehicle.damage=&damage;vehicle.baseVehicleType=r.I32(8);vehicle.doorLock=r.I32(14);vehicle.onFire=r.At(15)!=0;
   vehicle.animationGroup.firstGroup=static_cast<std::uint8_t>(r.U32(26));vehicle.animationGroup.secondGroup=static_cast<std::uint8_t>(r.U32(27));vehicle.animationGroup.animationFlags=r.U32(28);vehicle.animationGroup.specialFlags=r.U32(29);
   vehicle.moveSpeed={r.F32(30),r.F32(31),r.F32(32)};vehicle.turnSpeed={r.F32(33),r.F32(34),r.F32(35)};vehicle.staticFrames=static_cast<std::uint8_t>(r.U32(36));
   association.blendDelta=r.F32(37);association.currentTime=r.F32(38);association.SetFinishCallback([](sa::AnimBlendAssociation&){});
   std::vector<std::int64_t> events;std::vector<sa::CarCloseOutsideTask*> references;if(target&&op!=0)references.push_back(&task);
   const auto event=[&](std::int64_t kind,const Values& values){events.push_back(kind);events.insert(events.end(),values.begin(),values.end());};
   const auto speeds=[&](){return Values{sa::oracle::BitsOfFloat(vehicle.moveSpeed.x),sa::oracle::BitsOfFloat(vehicle.moveSpeed.y),sa::oracle::BitsOfFloat(vehicle.moveSpeed.z),sa::oracle::BitsOfFloat(vehicle.turnSpeed.x),sa::oracle::BitsOfFloat(vehicle.turnSpeed.y),sa::oracle::BitsOfFloat(vehicle.turnSpeed.z)};};
   sa::CarCloseOutsideTask* active=&task;
   sa::CarCloseOutsideServices services;
   services.registerReference=[&](sa::CarCloseOutsideTask& t){auto values=State(t);values[4]|=association.callback?2:0;event(1,values);references.push_back(&t);};
   services.unregisterReference=[&](sa::CarCloseOutsideTask& t){auto values=State(t);values[4]|=association.callback?2:0;event(2,values);std::erase(references,&t);};
   services.allocateTask=[&](){event(3,{r.At(6),0,0,0,0,0});return r.At(6)?&clone:nullptr;};
   services.vehicle=[&](std::uint32_t h)->sa::CarCloseOutsideVehicle&{if(h!=42)throw std::runtime_error("vehicle changed");return vehicle;};
   services.findZCoorForPed=[&](sa::Vector3& at){event(7,speeds());const bool found=sa::FindZCoorForPed(r.At(9)?*ground:*empty,at);event(8,{sa::oracle::BitsOfFloat(at.x),sa::oracle::BitsOfFloat(at.y),sa::oracle::BitsOfFloat(at.z),found,0,0});};
   services.addAnimation=[&](std::int32_t group,std::int32_t anim){event(4,{static_cast<std::uint32_t>(group),anim,active->finished,active->animation!=nullptr,0,0});return &association;};
   services.processOpenDoor=[&](std::uint32_t p,std::uint32_t h,std::int32_t door,std::int32_t group,std::int32_t anim,float time){if(p!=100||h!=42)throw std::runtime_error("door handles changed");event(6,{1,door,static_cast<std::uint32_t>(group),anim,sa::oracle::BitsOfFloat(time),active->finished});}; // native model nodes absent: real OpenDoor returns without frame mutation
   std::int64_t result=0;sa::CarCloseOutsideAnim computed;
   if(op==0){sa::InitializeCarCloseOutside(task,target,r.I32(2),utility,services);result=1;}
   else if(op==1){active=sa::CloneCarCloseOutside(task,services);result=active!=nullptr;report.Check(r,"source unchanged",1,State(task)==before);}
   else if(op==2){sa::DestroyCarCloseOutside(task,services);if(r.At(4))event(5,{association.callback?1:0,0,task.finished,task.animation!=nullptr,0,0});}
   else if(op==3)computed=sa::ComputeCarCloseOutsideAnim(task,services);
   else if(op==4)result=sa::MakeCarCloseOutsideAbortable(task,100,r.I32(7),services);
   else if(op==5)sa::StartCarCloseOutsideAnim(task,ped,services);
   else if(op==6)result=sa::ProcessCarCloseOutside(task,ped,services);
   else sa::FinishAnimCarCloseOutside(task);
   if((op==5||(op==6&&!before[3]&&before[0]&&(r.U32(29)&1)==0&&!before[4]))&&events.size()>=7){
    // Setter is native after AddAnimation; record it exactly at that boundary, before any ProcessDoor event.
    for(std::size_t k=0;k<events.size();k+=7)if(events[k]==4){
     const std::array<std::int64_t,7> setter{5,association.callback?1:0,1,task.finished,task.animation!=nullptr,0,0};
     events.insert(events.begin()+static_cast<std::ptrdiff_t>(k+7),setter.begin(),setter.end());break;
    }
   }
   std::size_t n=39;const auto check=[&](std::int64_t value){report.Check(r,"state/trace",r.At(n++),value);};
   check(result);check(sa::CarCloseOutsideTaskType());auto fields=active?State(*active):Values{};for(std::size_t k=0;k<5;++k)check(fields[k]);
   check(static_cast<std::uint32_t>(computed.group));check(computed.anim);for(auto value:speeds())check(value);check(vehicle.staticFrames);check(sa::oracle::BitsOfFloat(association.blendDelta));check(association.callback?1:0);for(auto status:damage.doorStatus)check(status);
   const bool resolve=r.At(n++)!=0;if(resolve){for(auto* ref:references)ref->targetVehicle.reset();references.clear();}
   check(task.targetVehicle.has_value());check(op==1&&active?active->targetVehicle.has_value():0);check(references.size());check(events.size()/7);for(auto value:events)check(value);report.Check(r,"fixture consumed",r.values.size(),n);
  }
  for(std::size_t op=0;op<8;++op)if(counts[op]!=(op==5?768:256))throw std::runtime_error("incomplete coverage");
  return report.Finish();
 }catch(const std::exception& e){std::fprintf(stderr,"car_close_outside: %s\n",e.what());return 1;}
}
