// Native fixtures: tools/prepare_in_car_death_hand_signal_oracle.py.
#include "InCarDeathHandSignal.h"
#include "../Source/SaGameCore/Private/PedJumpInternal.h"
#include "OracleFixture.h"
#include "AnimManager.h"
#include "PlayerControl.h"
#include <array>
#include <stdexcept>
#include <vector>

namespace {
struct HandServices final:sa::DoHandSignalServices {
    bool visible{},fail{};int kind{};sa::HandSignalTaskHandle partial{};mutable std::vector<std::int64_t> trace;
    bool OnScreen(std::uint32_t) const override { trace.push_back(1);return visible; }
    sa::HandSignalTaskHandle PartialTask(std::uint32_t) const override { trace.push_back(2);return partial; }
    std::int32_t TaskType(sa::HandSignalTaskHandle) const override {
        const auto type=kind==1 ? 426 : kind==2 ? 301 : 1301;trace.insert(trace.end(),{3,type});return type;
    }
    void AbortUrgent(std::uint32_t,sa::HandSignalTaskHandle) override { trace.push_back(4); }
    sa::HandSignalTaskHandle CreateHandSignal() override { trace.push_back(5);return fail ? 0u : 2u; }
    void SetPartialTask(std::uint32_t,sa::HandSignalTaskHandle task) override { trace.insert(trace.end(),{6,task!=0});partial=task; }
};
struct DrownServices final:sa::DrownInCarServices {
    bool focus{};std::int32_t stat{},dying{};std::uint32_t now{};std::array<std::int64_t,3> event{};
    void PreparePedDying(std::uint32_t ped) override { if (ped!=17) { throw std::runtime_error("wrong ped"); }++dying; }
    std::uint32_t FocusPed() const override { return focus ? 17u : 0u; }
    void IncrementTimesDrowned() override { ++stat; }
    std::uint32_t TimeInMilliseconds() const override { return now; }
    void AddDeathEvent(std::uint32_t ped,std::uint32_t time,bool drowned,bool force) override {
        if (ped!=17 || force) { throw std::runtime_error("invalid death event request"); }
        event={1,drowned,time};
    }
};
void DieState(std::vector<std::int64_t>& out,const sa::jumptask::SimpleDieInCar* task) {
    if (!task) { out.insert(out.end(),9,-999);return; }
    out.insert(out.end(),{task->animGroup,task->animId,0,0,sa::oracle::BitsOfFloat(task->blendDelta),
        sa::oracle::BitsOfFloat(task->speed),task->anim!=nullptr,task->animFinished,task->alreadyDead});
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: in_car_death_hand_signal_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("in_car_death_hand_signal");std::size_t dies=0,hands=0,drowns=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            std::size_t cursor=0;std::vector<std::int64_t> actual;
            if (r.tag=="H") {
                ++hands;report.Case();HandServices services;services.visible=r.At(cursor++)!=0;
                const auto initial=static_cast<std::uint8_t>(r.At(cursor++));services.kind=r.I32(cursor++);services.partial=services.kind ? 1u : 0u;
                services.fail=r.At(cursor++)!=0;const bool cloneFail=r.At(cursor++)!=0;
                sa::DoHandSignalTask task;actual.insert(actual.end(),{task.GetTaskType(),task.initialised,task.MakeAbortable(2)});
                task.initialised=initial;actual.push_back(task.ProcessPed(17,services));actual.push_back(task.initialised);actual.push_back(services.partial);
                actual.push_back(static_cast<std::int64_t>(services.trace.size()));actual.insert(actual.end(),services.trace.begin(),services.trace.end());
                auto clone=task.Clone(!cloneFail);actual.push_back(clone!=nullptr);actual.push_back(clone ? clone->initialised : -999);
            } else if (r.tag=="W") {
                ++drowns;report.Case();DrownServices services;services.focus=r.At(cursor++)!=0;
                sa::PedPhysicsState state;state.pedFlags[0]=r.U32(cursor++);auto vehicle=static_cast<std::uint8_t>(r.At(cursor++));services.now=r.U32(cursor++);services.stat=r.I32(cursor++);
                actual.push_back(sa::ProcessDrownInCar(state,17,vehicle,services));actual.insert(actual.end(),{state.pedState,state.pedFlags[0],vehicle,services.stat});
                actual.insert(actual.end(),services.event.begin(),services.event.end());actual.push_back(services.dying);
            } else if (r.tag=="D") {
                ++dies;report.Case();const auto group=r.I32(cursor++),anim=r.I32(cursor++);const bool fail=r.At(cursor++)!=0,already=r.At(cursor++)!=0;
                const auto now=r.U32(cursor++),flags=r.U32(cursor++);
                sa::jumptask::SimpleDieInCar task(group,anim);actual.push_back(task.Type());DieState(actual,&task);
                task.animFinished=true;task.alreadyDead=already;task.blendDelta=1.5f;task.speed=2.0f;
                auto clone=task.Clone(!fail);actual.push_back(clone!=nullptr);DieState(actual,clone.get());
                sa::PedPhysicsState ped;ped.entityFlags=0;ped.physicalFlags=0;ped.pedFlags.fill(0);ped.pedFlags[3]=flags;
                sa::PlayerPedState player;sa::AnimBlendClump clump;sa::AnimManager anims;sa::CollisionWorld collision;sa::SurfaceInfos surfaces;
                sa::PedPhysicsWorld physics(collision,surfaces);sa::PedJumpContext context{ped,player,nullptr,clump,anims,physics,{}};context.in.timeInMilliseconds=now;
                actual.push_back(task.ProcessPed(context));actual.push_back(context.slopePitch ? 8 : 0);actual.push_back(ped.pedFlags[3]);DieState(actual,&task);
                // The existing SimpleDie exposes the death request; its queue adapter uses
                // this task's animation to construct CEventDeath, as native code does.
                std::array<std::int64_t,3> event{};
                if (context.deathEvent) { event={1,anim==140,now}; }
                actual.insert(actual.end(),event.begin(),event.end());context.deathEvent=false;actual.push_back(task.ProcessPed(context));
                actual.insert(actual.end(),event.begin(),event.end());
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (dies!=64 || drowns!=64 || hands!=128) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"in_car_death_hand_signal_comparison: %s\n",e.what());return 1; }
}
