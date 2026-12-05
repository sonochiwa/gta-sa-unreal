#include "Source/SaGameCore/Private/MoveBackJumpTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;
namespace {
using Output=std::vector<std::int64_t>;
void Snapshot(Output& out,const MoveBackAndJump& t) { out.insert(out.end(),{t.Type(),t.parent!=nullptr,t.sub!=nullptr}); }
void Child(Output& out,const Task* task) {
    if (!task) {out.insert(out.end(),10,0);return;}
    out.insert(out.end(),{1,task->Type(),task->IsSimple(),task->parent!=nullptr});
    if (task->Type()==411) {
        const auto& t=static_cast<const RunAnim&>(*task);
        out.insert(out.end(),{t.group,t.animId,BitsOfFloat(t.blend),t.holdLastFrame,t.finished,t.anim!=nullptr});
    } else if (task->Type()==task_type::ComplexJump) {
        const auto& t=static_cast<const ComplexJump&>(*task);
        out.insert(out.end(),{t.sub!=nullptr,t.forceClimb,t.usePlayerLaunchForce,0,0,0});
    } else {
        const auto& t=static_cast<const Pause&>(*task);
        out.insert(out.end(),{t.time,0,0,0,0,0});
    }
}
void Association(Output& out,const AnimBlendAssociation& a) {
    out.insert(out.end(),{BitsOfFloat(a.blendAmount),BitsOfFloat(a.blendDelta),a.flags,
                         static_cast<std::int32_t>(a.callbackType),bool(a.callback),bool(a.callback)});
}
void Attach(Task& task,AnimBlendAssociation& a,const sa::oracle::Record& r) {
    static_cast<RunAnim&>(task).anim=&a;
    a.blendAmount=r.F32(1);a.blendDelta=r.F32(2);a.flags=static_cast<std::uint16_t>(r.U32(3));
    a.SetFinishCallback([](AnimBlendAssociation&){});
}
}
int main(int argc,char** argv) {
    if (argc!=2)return 2;
    try {
        sa::oracle::Mismatches report("move_back_jump");
        PedPhysicsState ped;PlayerPedState player;AnimBlendClump clump;AnimManager anims;
        CollisionWorld collision;SurfaceInfos surfaces;PedPhysicsWorld physics(collision,surfaces);
        Context c{ped,player,nullptr,clump,anims,physics,{}};
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();Output out;std::size_t offset{};
            auto task=std::make_unique<MoveBackAndJump>();
            if (r.tag=="R") {
                offset=2;Snapshot(out,*task);
                auto made=task->CreateSubTask(r.I32(1));Child(out,made.get());
            } else if (r.tag=="L") {
                offset=4;AnimBlendHierarchy hierarchy;
                AnimBlendAssociation one{std::span<const int>{},hierarchy},two{std::span<const int>{},hierarchy};
                one.blendAmount=0.f;two.blendAmount=0.f;
                auto first=task->CreateFirstSubTask(c);Child(out,first.get());
                task->SetSubTask(std::move(first));
                Attach(*task->sub,one,r);
                if (r.I32(0)==1) {
                    task->SetSubTask(task->CreateNextSubTask(c));
                    if (task->sub->Type()==task_type::ComplexJump) {
                        auto& jump=static_cast<ComplexJump&>(*task->sub);
                        jump.SetSubTask(task->CreateSubTask(411));Attach(*jump.sub,two,r);
                    }
                } else if (r.I32(0)==2)task->SetSubTask(std::make_unique<Pause>(123));
                Child(out,task->sub.get());Association(out,one);
                ComplexJump parent(0,false);task->parent=&parent;
                auto clone=task->Clone();Snapshot(out,*clone);clone.reset();
                auto* before=task->sub.get();auto replacement=task->ControlSubTask(c);
                out.push_back(!replacement && task->sub.get()==before);
                auto following=task->CreateNextSubTask(c);Child(out,following.get());following.reset();
                task.reset();Association(out,one);Association(out,two);
            } else {report.Unknown(r);continue;}
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
            for (std::size_t n=0;n<std::min(out.size(),r.values.size()-offset);++n)
                report.Check(r,("output["+std::to_string(n)+"]").c_str(),r.At(offset+n),out[n]);
        }
        return report.Finish();
    } catch (const std::exception& e){std::fprintf(stderr,"move_back_jump: %s\n",e.what());return 1;}
}
