#include "CarShuffleDrag.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <vector>

int main(int argc,char** argv) {
    if(argc!=2)return 2;
    try {
        sa::oracle::Mismatches report("car_shuffle_drag");
        std::array<unsigned,11> counts{};
        sa::AnimBlendHierarchy hierarchy;
        sa::AnimBlendAssociation association(std::span<const int>{},hierarchy);
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();if(r.tag!="C"){report.Unknown(r);continue;}
            const auto op=r.I32(0);if(op<0||op>=11)throw std::runtime_error("bad operation");++counts[op];
            const bool slow=op==1||op==3||op==5||op==7||op==9;
            sa::CarShuffleTask shuffle,shuffleClone;
            sa::CarSlowDragPedOutTask drag,dragClone;
            sa::CarEntryAnimationState* active=slow?static_cast<sa::CarEntryAnimationState*>(&drag):&shuffle;
            const auto target=r.At(1)?std::optional<std::uint32_t>(42):std::nullopt;
            const auto utility=r.At(3)?std::optional<std::uint32_t>(99):std::nullopt;
            *active={target,r.I32(2),utility,r.At(5)!=0,r.At(4)?&association:nullptr};
            drag.quitAfterDragging=r.At(6)!=0;
            association.blendDelta=r.F32(11);
            association.SetFinishCallback([](sa::AnimBlendAssociation&){});
            sa::DamageManager damage;damage.doorStatus.fill(static_cast<std::uint8_t>(r.U32(10)));
            sa::CarEntryTaskVehicle vehicle;vehicle.damage=&damage;vehicle.baseVehicleType=r.I32(9);
            vehicle.animationGroup.firstGroup=static_cast<std::uint8_t>(r.U32(12));
            vehicle.animationGroup.secondGroup=static_cast<std::uint8_t>(r.U32(13));vehicle.animationGroup.animationFlags=r.U32(14);
            std::vector<std::int64_t> events;
            std::vector<sa::CarEntryAnimationState*> references;
            if(target&&op!=0&&op!=1)references.push_back(active);
            const auto state=[](const sa::CarEntryAnimationState& task){return std::array<std::int64_t,5>{
                task.targetVehicle.has_value(),task.door,task.lineUpUtility.has_value(),task.finished,task.animation!=nullptr};};
            const auto event=[&](std::int64_t kind,const std::array<std::int64_t,5>& values){events.push_back(kind);events.insert(events.end(),values.begin(),values.end());};
            sa::CarShuffleDragServices services;
            services.registerReference=[&](sa::CarEntryAnimationState& task){
                auto values=state(task);values[4]|=association.callback?2:0;event(1,values);references.push_back(&task);
            };
            services.unregisterReference=[&](sa::CarEntryAnimationState& task){
                auto values=state(task);values[4]|=association.callback?2:0;event(2,values);
                std::erase(references,&task);
            };
            services.allocateShuffle=[&](){event(3,{r.At(7),0,0,0,0});return r.At(7)?&shuffleClone:nullptr;};
            services.allocateSlowDrag=[&](){event(3,{r.At(7),0,0,0,0});return r.At(7)?&dragClone:nullptr;};
            services.vehicle=[&](std::uint32_t handle)->sa::CarEntryTaskVehicle&{
                if(handle!=42)throw std::runtime_error("vehicle handle changed");return vehicle;
            };
            services.blend=[&](std::int32_t group,std::int32_t anim,float delta){
                event(4,{group,anim,sa::oracle::BitsOfFloat(delta),0,0});return &association;
            };
            services.processOpenDoor=[&](std::optional<std::uint32_t> ped,std::uint32_t handle,std::int32_t door,
                std::int32_t group,std::int32_t anim,float time){
                if(handle!=42)throw std::runtime_error("door vehicle handle changed");
                event(6,{ped.has_value(),door,group,anim,sa::oracle::BitsOfFloat(time)});event(7,state(*active));
                // The native fixture has no model frames: real OpenDoor returns without rotating a frame.
            };
            const auto before=state(*active);
            const auto source=*active;
            std::int64_t result=0;
            bool present=true;
            if(op==0){sa::InitializeCarShuffle(shuffle,target,r.I32(2),utility,services);result=1;}
            if(op==1){sa::InitializeCarSlowDragPedOut(drag,target,r.I32(2),utility,r.At(6)!=0,services);result=1;}
            if(op==2){auto* copy=sa::CloneCarShuffle(shuffle,services);present=copy!=nullptr;active=copy;result=present;}
            if(op==3){auto* copy=sa::CloneCarSlowDragPedOut(drag,services);present=copy!=nullptr;active=copy;result=present;}
            if(op==4)sa::DestroyCarShuffle(shuffle,services);
            if(op==5)sa::DestroyCarSlowDragPedOut(drag,services);
            if((op==4||op==5)&&r.At(4))event(5,{association.callback?1:0,0,active->finished,active->animation!=nullptr,0});
            if(op==6)result=sa::MakeCarShuffleAbortable(shuffle,r.I32(8));
            if(op==7)result=sa::MakeCarSlowDragPedOutAbortable(drag,100,r.I32(8),services);
            if(op==8)sa::FinishAnimCarShuffle(shuffle);
            if(op==9)sa::FinishAnimCarSlowDragPedOut(drag,services);
            if(op==10){
                result=sa::ProcessCarShuffle(shuffle,services);
                if(!before[3]&&before[0]&&!before[4])event(5,{association.callback?1:0,1,shuffle.finished,shuffle.animation!=nullptr,0});
            }
            std::size_t n=15;
            const auto check=[&](std::int64_t value){report.Check(r,"state/trace",r.At(n++),value);};
            check(result);check(slow?sa::CarSlowDragPedOutTaskType():sa::CarShuffleTaskType());
            for(auto value:present?state(*active):std::array<std::int64_t,5>{})check(value);
            check(slow&&present?(op==3?dragClone.quitAfterDragging:drag.quitAfterDragging):0);
            check(sa::oracle::BitsOfFloat(association.blendDelta));check(association.callback?1:0);
            for(auto status:damage.doorStatus)check(status);
            const bool resolve=r.At(n++)!=0;
            if(op==2||op==3){const auto& original=slow?static_cast<const sa::CarEntryAnimationState&>(drag):shuffle;
                report.Check(r,"source unchanged",1,state(original)==before);
                report.Check(r,"source handle unchanged",1,original.targetVehicle==source.targetVehicle&&original.lineUpUtility==source.lineUpUtility);
            }
            if(resolve){for(auto* reference:references)reference->targetVehicle.reset();references.clear();}
            check((slow?static_cast<sa::CarEntryAnimationState&>(drag):shuffle).targetVehicle.has_value());
            check((op==2||op==3)&&present?active->targetVehicle.has_value():0);check(references.size());
            check(events.size()/6);
            for(auto value:events)check(value);
            report.Check(r,"fixture consumed",r.values.size(),n);
        }
        if(std::any_of(counts.begin(),counts.end(),[](auto n){return n!=256;}))throw std::runtime_error("incomplete coverage");
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"car_shuffle_drag: %s\n",e.what());return 1;}
}
