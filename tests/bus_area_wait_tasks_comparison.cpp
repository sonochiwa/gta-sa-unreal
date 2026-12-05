// Native fixtures: tools/prepare_bus_area_wait_tasks_oracle.py.
#include "BusAreaWaitTasks.h"
#include "../Source/SaGameCore/Private/AreaCodesWaitInternal.h"
#include "OracleFixture.h"
#include "AnimManager.h"
#include "PlayerControl.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
struct References final:sa::AreaWaitReferences {
    bool cloning{};std::vector<std::pair<std::uint32_t*,int>> refs;Values trace;
    void Register(std::uint32_t& slot) override { const int role=cloning ? 1 : 0;refs.emplace_back(&slot,role);trace.insert(trace.end(),{1,role,1}); }
    void Clean(std::uint32_t& slot) override {
        const auto i=std::find_if(refs.begin(),refs.end(),[&](const auto& r){ return r.first==&slot; });
        if (i==refs.end()) { throw std::runtime_error("unknown reference"); }
        trace.insert(trace.end(),{2,i->second,1});refs.erase(i);
    }
    void Forget() { for (const auto& r:refs) { *r.first=0; }refs.clear(); }
};
void State(Values& out,const sa::jumptask::AreaCodesWait* task) {
    if (!task) { out.insert(out.end(),9,-999);return; }
    const auto& s=task->standStill;
    out.insert(out.end(),{task->Target(),s.time,s.timer.start,static_cast<std::uint32_t>(s.timer.interval),s.timer.started,s.timer.stopped,s.looped,s.useIdleStance,sa::oracle::BitsOfFloat(s.blend)});
}
void Process(Values& out,sa::jumptask::AreaCodesWait* task,sa::PedJumpContext& context,std::uint8_t own,std::uint8_t target,std::int32_t enter) {
    if (!task) { out.insert(out.end(),11,-999);return; }
    context.ped.moveState=4;out.push_back(task->ProcessPed(context,own,target,enter));out.push_back(context.ped.moveState);State(out,task);
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: bus_area_wait_tasks_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("bus_area_wait_tasks");std::size_t buses=0,areas=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            std::size_t cursor=0;Values actual;
            if (r.tag=="B") {
                ++buses;report.Case();const bool fail=r.At(cursor++)!=0;const auto old=r.U32(cursor++);std::array<sa::BusWaitVehicle,16> nearby{};
                for (std::size_t i=0;i<nearby.size();++i) {
                    auto& v=nearby[i];v.handle=r.At(cursor++) ? static_cast<std::uint32_t>(i+1) : 0;v.isBus=r.At(cursor++)!=0;
                    v.speed.x=r.F32(cursor++);v.speed.y=r.F32(cursor++);v.speed.z=r.F32(cursor++);
                    v.passengers=static_cast<std::uint8_t>(r.At(cursor++));v.capacity=static_cast<std::uint8_t>(r.At(cursor++));
                }
                sa::WaitForBusTask task;actual.insert(actual.end(),{task.GetTaskType(),task.bus,task.MakeAbortable(2)});task.bus=old;
                actual.push_back(task.ProcessPed(nearby));actual.push_back(task.bus);auto clone=task.Clone(!fail);
                actual.push_back(clone!=nullptr);actual.push_back(task.bus);actual.push_back(clone ? static_cast<std::int64_t>(clone->bus) : -999);
                if (clone) { actual.push_back(clone->ProcessPed(nearby));actual.push_back(clone->bus); }
                else { actual.insert(actual.end(),2,-999); }
            } else if (r.tag=="A") {
                ++areas;report.Case();const bool present=r.At(cursor++)!=0;const auto own=static_cast<std::uint8_t>(r.At(cursor++)),targetArea=static_cast<std::uint8_t>(r.At(cursor++));
                const auto enter=r.I32(cursor++);const bool inVehicle=r.At(cursor++)!=0;const auto phase=r.I32(cursor++);const bool fail=r.At(cursor++)!=0;
                const auto start=r.U32(cursor++);const auto interval=r.I32(cursor++);const bool started=r.At(cursor++)!=0,stopped=r.At(cursor++)!=0;
                const auto now=r.U32(cursor++);const auto priority=r.I32(cursor++);References refs;
                auto task=std::make_unique<sa::jumptask::AreaCodesWait>(refs,present ? 1u : 0u);
                actual.push_back(task->Type());State(actual,task.get());actual.push_back(static_cast<std::int64_t>(refs.refs.size()));actual.push_back(task->MakeAbortable(priority));
                task->standStill.timer={start,interval,started,stopped};
                sa::PedPhysicsState ped;ped.pedType=7;ped.pedFlags.fill(0);if (inVehicle) { ped.pedFlags[0]|=sa::PedFlag::kInVehicle; }
                sa::PlayerPedState player;sa::AnimBlendClump clump;sa::AnimManager anims;sa::CollisionWorld collision;sa::SurfaceInfos surfaces;
                sa::PedPhysicsWorld physics(collision,surfaces);sa::PedJumpContext context{ped,player,nullptr,clump,anims,physics,{}};context.in.timeInMilliseconds=now;
                if (phase==1) { refs.Forget(); }
                Process(actual,task.get(),context,own,targetArea,enter);refs.cloning=true;auto clone=task->Clone(!fail);
                actual.push_back(clone!=nullptr);State(actual,clone.get());actual.push_back(static_cast<std::int64_t>(refs.refs.size()));
                if (phase==2) { refs.Forget(); }
                Process(actual,task.get(),context,own,targetArea,enter);Process(actual,clone.get(),context,own,targetArea,enter);actual.push_back(static_cast<std::int64_t>(refs.refs.size()));
                clone.reset();task.reset();actual.push_back(static_cast<std::int64_t>(refs.refs.size()));actual.push_back(static_cast<std::int64_t>(refs.trace.size()));actual.insert(actual.end(),refs.trace.begin(),refs.trace.end());
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (buses!=512 || areas!=576) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"bus_area_wait_tasks_comparison: %s\n",e.what());return 1; }
}
