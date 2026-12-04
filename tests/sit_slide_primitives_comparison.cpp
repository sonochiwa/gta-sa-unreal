// Generated with tools/new_oracle.py; shared native fixture reader/report.
#include "PedSitIdle.h"
#include "PedSlideToCoord.h"
#include "../Private/PedReactionInternal.h"
#include "OracleFixture.h"
#include "SurfaceInfos.h"
#include <array>
#include <new>

namespace {
bool failAllocation{};
struct Failure {
    explicit Failure(bool fail) { failAllocation = fail; }
    ~Failure() { failAllocation = false; }
};
std::uint32_t Hash(const std::string& text) {
    std::uint32_t value=2166136261u;
    for (unsigned char ch : text) value=(value^ch)*16777619u;
    return value;
}
}
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    if (failAllocation) return nullptr;
    try { return ::operator new(n); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }

int main(int argc, char** argv) {
    if(argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("sit_slide_primitives");
        std::array<unsigned,3> counts{};
        sa::CollisionWorld collision;
        sa::SurfaceInfos surfaces;
        sa::PedPhysicsWorld physics(collision,surfaces);
        sa::PedPhysicsState ped;
        sa::PlayerPedState player;
        sa::AnimBlendClump clump;
        sa::AnimManager anims;
        sa::PedJumpContext context{ped,player,nullptr,clump,anims,physics,{}};
        sa::AnimBlendHierarchy hierarchy;
        sa::AnimBlendAssociation association(std::span<const int>{},hierarchy);
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            if(r.tag=="S") {
                ++counts[0];
                sa::PedSitIdleState source(r.I32(2),r.At(3)!=0);
                source.animation=r.At(5)?&association:nullptr;
                source.timer={r.U32(6),r.U32(7),r.At(8)!=0};
                std::unique_ptr<sa::PedSitIdleState> task;
                if(r.At(0)) { Failure fail(!r.At(1)); task=source.Clone(); }
                else task=std::make_unique<sa::PedSitIdleState>(r.I32(2),r.At(3)!=0);
                report.Check(r,"allocated",r.At(10),task!=nullptr);
                std::size_t n=11;
                const auto check=[&](std::int64_t value){report.Check(r,"sit state",r.At(n++),value);};
                check(task?task->GetTaskType():0);check(0); // no parent link exists in this state projection
                check(task&&task->sitOnStep);check(task?task->duration:0);check(task&&task->animation);
                check(task?task->timer.start:0);check(task?task->timer.interval:0);check(task&&task->timer.started);
                check(0); // native stopped resets; existing portable TaskTimer has no stopped member
                report.Check(r,"source animation",r.At(5),source.animation!=nullptr);
                report.Check(r,"source timer",r.At(6),source.timer.start);
            } else if(r.tag=="L") {
                ++counts[1];
                const bool clone=r.At(0)>=2,named=(r.At(0)&1)!=0;
                const sa::Vector3 at{r.F32(3),r.F32(4),r.F32(5)};
                const auto index=std::to_string(r.At(2));
                sa::SlideNamedClip clip{"clip_"+std::string(4-index.size(),'0')+index+"_"+((r.U32(2)&8)?std::string(13,'x'):""),"block_"+std::to_string(r.At(2)%17),
                    r.U32(8),r.F32(9),r.I32(10),r.At(11)!=0};
                auto source=named?sa::PedSlideToCoordState(at,r.F32(6),r.F32(7),clip)
                                 :sa::PedSlideToCoordState(at,r.F32(6),r.F32(7),r.U32(12));
                source.firstTime=r.At(14)!=0;source.endTime=r.U32(12);
                std::unique_ptr<sa::PedSlideToCoordState> task;
                if(clone) { Failure fail(!r.At(1)); task=source.Clone(r.U32(13)); }
                else task=named?std::make_unique<sa::PedSlideToCoordState>(at,r.F32(6),r.F32(7),clip)
                               :std::make_unique<sa::PedSlideToCoordState>(at,r.F32(6),r.F32(7),r.U32(12));
                report.Check(r,"allocated",r.At(15),task!=nullptr);
                std::size_t n=16;
                const auto check=[&](std::int64_t value){report.Check(r,"slide state",r.At(n++),value);};
                const auto fp=[&](float value){report.CheckFloat(r,"slide float",r.At(n++),value);};
                check(task?task->GetTaskType():0);check(0);
                fp(task?task->position.x:0);fp(task?task->position.y:0);fp(task?task->position.z:0);
                fp(task?task->heading:0);fp(task?task->speed:0);
                check(task&&task->firstTime);check(task&&task->runningAnimation);check(task?task->endTime:0);
                check(task&&named?Hash(task->clip.name):0);check(task&&named?Hash(task->clip.block):0);
                check(task&&named?task->clip.flags:0);fp(task&&named?task->clip.blend:0);
                check(task&&named?task->clip.time:0);check(task&&named&&task->clip.runInSequence);
                report.Check(r,"source first",r.At(14),source.firstTime);
                report.Check(r,"source end",r.At(12),source.endTime);
            } else if(r.tag=="A") {
                ++counts[2];
                sa::PedSlideToCoordState slide({},0,0,0u);
                slide.runningAnimation=r.At(0)!=0;
                sa::jumptask::RunAnim anim(0,0,0,0,false,0);
                anim.anim=r.At(1)?&association:nullptr;
                anim.holdLastFrame=r.At(2)!=0;anim.finished=r.At(3)!=0;
                association.blendDelta=r.F32(5);association.flags=static_cast<std::uint16_t>(r.U32(6));
                unsigned calls=0;
                const bool result=slide.MakeAbortable(r.I32(4),nullptr,[&](std::int32_t priority,const void* event){
                    ++calls;
                    report.Check(r,"priority passthrough",r.At(4),priority);
                    report.Check(r,"event passthrough",0,event!=nullptr);
                    return anim.MakeAbortable(context,priority,nullptr);
                });
                report.Check(r,"abort result",r.At(7),result);report.Check(r,"delegate calls",r.At(8),calls);
                report.Check(r,"animation",r.At(9),anim.anim!=nullptr);
                report.Check(r,"finished",r.At(10),anim.finished);report.Check(r,"hold",r.At(11),anim.holdLastFrame);
                report.CheckFloat(r,"blend delta",r.At(12),association.blendDelta);
                report.Check(r,"association flags",r.At(13),association.flags);
                anim.anim=nullptr; // fixture owns the association; prevent unrelated destructor behavior
            } else report.Unknown(r);
        }
        if(counts!=std::array<unsigned,3>{512,1024,512}) throw std::runtime_error("incomplete coverage");
        // Non-null event identity belongs to forwarding, independent of the base's event-specific behavior.
        sa::PedSlideToCoordState forwarding({},0,0,sa::SlideNamedClip{});
        int event;
        bool passed=false;
        const bool returned=forwarding.MakeAbortable(INT32_MIN,&event,[&](std::int32_t priority,const void* pointer){
            passed=priority==INT32_MIN&&pointer==&event;return false;
        });
        if(!passed||returned) throw std::runtime_error("event/return passthrough");
        return report.Finish();
    } catch(const std::exception& e) {std::fprintf(stderr,"sit_slide_primitives: %s\n",e.what());return 1;}
}
