#include "SlowDraggedTask.h"
#include "CarJack.h"
#include "OracleFixture.h"

#include <algorithm>
#include <iostream>

namespace {
using namespace sa;
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) {a.insert(a.end(),b.begin(),b.end());}
struct Host : SlowDraggedHost {
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation association{std::span<const int>{},hierarchy};
    LineUpPedWithCar utility;
    LineUpPed ped;
    LineUpVehicle car;
    Values trace;
    std::vector<std::uint32_t*> references;
    bool found{};
    explicit Host(int door,int mask=0,int front=0) {
        hierarchy.totalTime=1;association.blendAmount=0.5f;association.blendDelta=2.5f;
        association.currentTime=0.5f;association.flags=front ? 0x800 : 0;
        association.animId=SlowBeDraggedOutAnim(door);
        car.animGroup.firstGroup=3;car.animGroup.secondGroup=7;car.animGroup.animationFlags=mask ? UINT32_MAX : 0;
        car.animGroup.generalTiming.fill(0.5f);
        car.doorOffsets.fill({0.1f,0.2f,0.3f});car.seatOffsetDistance=0.25f;car.heightAboveRoad=0.5f;
        car.frontSeat={0.5f,0.2f,0.3f};car.backSeat={0.5f,-1,0.3f};car.modelIndex=400;
        car.matrix.position={10,20,5};ped.matrix.position={1,2,3};utility.endTimeMs=100;utility.door=door;
    }
    void Register(std::uint32_t& vehicle) override {
        const auto role=references.size();references.push_back(&vehicle);Append(trace,{1,static_cast<std::int64_t>(role),static_cast<bool>(association.callback)});
    }
    void CleanUp(std::uint32_t& vehicle) override {
        const auto it=std::find(references.begin(),references.end(),&vehicle);
        Append(trace,{2,static_cast<std::int64_t>(it-references.begin()),static_cast<bool>(association.callback)});
    }
    const VehicleAnimationGroup& AnimationGroup(std::uint32_t) const override {return car.animGroup;}
    void RemoveCarSitAnim() override {trace.push_back(4);}
    AnimBlendAssociation* BlendAnimation(std::int32_t group,std::int32_t id,float blend) override {
        Append(trace,{5,group,id,oracle::BitsOfFloat(blend)});association.animId=id;return &association;
    }
    AnimBlendAssociation* FindAnimation(std::int32_t id) override {
        Append(trace,{8,id});return found && id==association.animId ? &association : nullptr;
    }
    void OpenDoor(std::uint32_t vehicle,std::int32_t door,std::int32_t group,std::int32_t id,float time) override {
        Append(trace,{3,vehicle,door,group,id,oracle::BitsOfFloat(time)});
    }
    void PutPedInCar() override {trace.push_back(6);} // Native fixture's replay branch is a no-op.
    void LineUp(LineUpPedWithCar* value,std::uint32_t vehicle,AnimBlendAssociation& anim) override {
        Append(trace,{7,value==&utility,vehicle,anim.animId});
        const LineUpAnim state{anim.animId,anim.currentTime,1.0f,anim.blendAmount};
        ProcessLineUpPedWithCar(*value,ped,car,&state,100,1.0f,[](Vector3& p){p.z=4.0f;});
    }
};
Values State(const SlowDraggedTask& t) {return {t.Type(),t.finished,t.anim!=nullptr,t.vehicle(),t.door(),t.draggedBySelf(),t.frontAnim,t.utility()!=nullptr};}
Values Assoc(const Host& h) {return {oracle::BitsOfFloat(h.association.blendDelta),h.association.flags,static_cast<int>(h.association.callbackType),static_cast<bool>(h.association.callback)};}
Values Pose(const Host& h) {
    Values out;
    for (auto v:{h.ped.matrix.right,h.ped.matrix.forward,h.ped.matrix.up,h.ped.matrix.position,h.ped.moveSpeed})
        Append(out,{oracle::BitsOfFloat(v.x),oracle::BitsOfFloat(v.y),oracle::BitsOfFloat(v.z)});
    Append(out,{oracle::BitsOfFloat(h.ped.currentRotation),oracle::BitsOfFloat(h.ped.aimingRotation),
                oracle::BitsOfFloat(h.utility.offset.x),oracle::BitsOfFloat(h.utility.offset.y),oracle::BitsOfFloat(h.utility.offset.z),oracle::BitsOfFloat(h.utility.z)});
    return out;
}
void Seed(SlowDraggedTask& t,Host& h) {t.anim=&h.association;h.association.SetFinishCallback([](AnimBlendAssociation&){});}
Values Run(const oracle::Record& r) {
    if (r.tag=="C") {
        Host h(r.I32(1));Values out;
        {
            SlowDraggedTask t(h,r.I32(0) ? 3u : 0u,r.I32(1),r.I32(2) ? &h.utility : nullptr,r.I32(3)!=0);
            out=State(t);Seed(t,h);t.finished=true;t.frontAnim=true;
            {const auto copy=t.Clone();Append(out,State(*copy));}
        }
        Append(out,Assoc(h));out.push_back(h.trace.size());Append(out,h.trace);return out;
    }
    if (r.tag=="A") {
        Host h(r.I32(1),r.I32(4));Values out;
        {
            SlowDraggedTask t(h,r.I32(0) ? 3u : 0u,r.I32(1),&h.utility,false);
            if (r.I32(2)) Seed(t,h);
            out={t.MakeAbortable(r.I32(3))};Append(out,State(t));Append(out,Assoc(h));
        }
        Append(out,Assoc(h));out.push_back(h.trace.size());Append(out,h.trace);return out;
    }
    if (r.tag=="B") {
        Host h(r.I32(0),r.I32(1),r.I32(2));Values out;
        {
            SlowDraggedTask t(h,3,r.I32(0),&h.utility,true);t.StartAnim();out=State(t);Append(out,Assoc(h));
            if (r.I32(3)) {auto callback=h.association.callback;callback(h.association);}
            Append(out,State(t));
        }
        Append(out,Assoc(h));out.push_back(h.trace.size());Append(out,h.trace);return out;
    }
    if (r.tag=="P") {
        Host h(r.I32(1));h.found=r.I32(4)!=0;Values out;
        {
            SlowDraggedTask t(h,r.I32(0) ? 3u : 0u,r.I32(1),&h.utility,false);t.finished=r.I32(2)!=0;
            if (r.I32(3)) {Seed(t,h);h.association.blendAmount=r.I32(3)==1 ? 0.0f : r.I32(3)==2 ? 0.5f : oracle::FloatFromBits(0x7FC00001);}
            out={t.SetPedPosition()};Append(out,State(t));Append(out,Pose(h));
        }
        out.push_back(h.trace.size());Append(out,h.trace);return out;
    }
    throw std::runtime_error("unknown fixture tag");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches check("slow_dragged_task");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            check.Case();const auto out=Run(r);const std::size_t offset=r.tag=="C" || r.tag=="B" ? 4 : 5;
            check.Check(r,"length",r.values.size()-offset,out.size());
            for (std::size_t i=0;i<out.size();++i) check.Check(r,("field "+std::to_string(i)).c_str(),r.At(offset+i),out[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
