#include "Source/SaGameCore/Private/CrossRoadLookTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;

namespace {
using Output=std::vector<std::int64_t>;
void Snapshot(Output& out,const CrossRoadLook& task) {
    out.insert(out.end(),{task.Type(),task.parent!=nullptr,task.sub!=nullptr,
                         task.duration,BitsOfFloat(task.targetHeading)});
}
void Child(Output& out,const Task* task) {
    if (!task) { out.insert(out.end(),10,0);return; }
    out.insert(out.end(),{1,task->Type(),task->IsSimple(),task->parent!=nullptr});
    if (task->Type()==ped_task::AchieveHeading) {
        const auto& t=static_cast<const AchieveHeading&>(*task);
        out.insert(out.end(),{BitsOfFloat(t.heading),BitsOfFloat(t.rate),BitsOfFloat(t.tolerance),0,0,0});
    } else if (task->Type()==400) {
        const auto& t=static_cast<const RunAnim&>(*task);
        out.insert(out.end(),{t.group,t.animId,BitsOfFloat(t.blend),t.holdLastFrame,t.finished,t.anim!=nullptr});
    } else {
        const auto& t=static_cast<const Pause&>(*task);
        out.insert(out.end(),{t.time,0,0,0,0,0});
    }
}
void Association(Output& out,const AnimBlendAssociation& a) {
    out.insert(out.end(),{BitsOfFloat(a.blendAmount),BitsOfFloat(a.blendDelta),a.flags,
                         static_cast<std::int32_t>(a.callbackType),bool(a.callback),bool(a.callback)});
}
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("cross_road_look");
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision,surfaces);
        Context c{ped,player,nullptr,clump,anims,physics,{}};
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            CrossRoadLookInputs inputs;
            auto task=std::make_unique<CrossRoadLook>(inputs,r.I32(0),r.F32(1));
            Output out;
            if (r.tag=="R") {
                Snapshot(out,*task);
                inputs={r.I32(2),r.F32(3),r.F32(4)};
                auto made=task->CreateSubTask(r.I32(5));
                Child(out,made.get());
            } else if (r.tag=="L") {
                ped.currentRotation=.7f;
                ped.aimingRotation=1.3f;
                player.aimingRotation=1.3f;
                c.headingRateMultiplier=.25f;
                inputs={r.I32(2),r.F32(3),r.F32(4)};
                auto first=task->CreateFirstSubTask(c);
                Child(out,first.get());
                task->SetSubTask(std::move(first));
                inputs.motionAnimGroup=std::bit_cast<std::int32_t>(r.U32(2)^0x1234u);
                const auto phase=r.I32(5);
                if (phase==1) task->SetSubTask(task->CreateNextSubTask(c));
                else if (phase==2) task->SetSubTask(std::make_unique<Pause>(123));
                Child(out,task->sub.get());
                ComplexJump parent(0,false);
                task->parent=&parent;
                auto clone=task->Clone();
                Snapshot(out,*clone);
                clone.reset();
                auto* before=task->sub.get();
                auto replacement=task->ControlSubTask(c);
                out.push_back(!replacement && task->sub.get()==before);
                auto next=task->CreateNextSubTask(c);
                Child(out,next.get());
                next.reset();
                AnimBlendHierarchy hierarchy;
                AnimBlendAssociation association{std::span<const int>{},hierarchy};
                association.blendAmount=0.f; // native synthetic association is zeroed
                association.speed=0.f;
                if (phase==1 && task->sub->Type()==400) {
                    auto& anim=static_cast<RunAnim&>(*task->sub);
                    anim.anim=&association;
                    association.blendAmount=r.F32(7);
                    association.blendDelta=r.F32(8);
                    association.flags=0x11;
                    association.SetFinishCallback([](AnimBlendAssociation&) {});
                }
                out.push_back(task->MakeAbortable(c,r.I32(6),nullptr));
                Child(out,task->sub.get());
                out.push_back(BitsOfFloat(ped.aimingRotation));
                out.push_back(BitsOfFloat(c.headingRateMultiplier));
                Association(out,association);
                task.reset(); // association storage stays alive during the owned child's destructor
                Association(out,association);
            } else { report.Unknown(r);continue; }
            const std::size_t offset=r.tag=="R" ? 6:9;
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
            for (std::size_t n=0;n<std::min(out.size(),r.values.size()-offset);++n)
                report.Check(r,("output["+std::to_string(n)+"]").c_str(),r.At(offset+n),out[n]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"cross_road_look: %s\n",e.what());return 1;
    }
}
