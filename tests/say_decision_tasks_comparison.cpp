// Fixture from native instructions, tools/prepare_say_decision_tasks_oracle.py.
#include "SayDecisionTasks.h"
#include "OracleFixture.h"
#include <vector>
#include <stdexcept>

namespace {
struct Audio final:sa::SayTaskServices {
    std::uint32_t now{},after{};
    std::vector<std::int64_t> trace;
    std::uint32_t TimeInMilliseconds() const override { return now; }
    void Say(std::uint32_t ped,std::uint16_t context) override {
        if (ped!=17) { throw std::runtime_error("wrong ped"); }
        trace.insert(trace.end(),{context,0,0x3F800000,0,0,0});now=after;
    }
};
void SayState(std::vector<std::int64_t>& out,const sa::SayTask* task) {
    if (!task) { out.insert(out.end(),7,-999);return; }
    const auto& t=task->Timer();out.insert(out.end(),{task->Id(),task->Duration(),t.start,t.duration,t.active,t.stopped,task->GetTaskType()});
}
void Tick(std::vector<std::int64_t>& out,sa::SayTask* task,Audio& audio,std::uint32_t before,std::uint32_t after) {
    if (!task) { out.insert(out.end(),5,-999);return; }
    audio.now=before;audio.after=after;out.push_back(task->ProcessPed(17,audio));const auto& t=task->Timer();
    out.insert(out.end(),{t.start,t.duration,t.active,t.stopped});
}
void Decision(std::vector<std::int64_t>& out,const sa::PedDecisionMakerState& state) {
    out.insert(out.end(),{state.type,state.inGroup,state.respectedFriendCount,sa::oracle::BitsOfFloat(state.respectedFriendRange)});
}
void Scratch(std::vector<std::int64_t>& out,const sa::ScratchHeadTask* task) {
    if (!task) { out.insert(out.end(),8,-999);return; }
    const auto& r=task->Recipe();out.insert(out.end(),{r.animGroup,r.animId,sa::oracle::BitsOfFloat(r.blendDelta),r.taskType,
        static_cast<int>(r.finished)|(static_cast<int>(r.dontInterrupt)<<1)|(static_cast<int>(r.holdLastFrame)<<2),0,
        task->IsInterruptable(17),task->IsInterruptable(0)});
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: say_decision_tasks_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("say_decision_tasks");std::size_t sayCases=0,decisionCases=0,scratchCases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            std::size_t cursor=0;std::vector<std::int64_t> actual;
            if (r.tag=="S") {
                ++sayCases;report.Case();const auto id=r.I32(cursor++),duration=r.I32(cursor++);const bool fail=r.At(cursor++)!=0;
                const auto start=r.U32(cursor++),interval=r.U32(cursor++);const auto active=static_cast<std::uint8_t>(r.At(cursor++));
                const auto stopped=static_cast<std::uint8_t>(r.At(cursor++));const auto before=r.U32(cursor++),post=r.U32(cursor++);
                auto task=std::make_unique<sa::SayTask>(id,duration);Audio audio;SayState(actual,task.get());
                task->Timer()={start,interval,active,stopped};Tick(actual,task.get(),audio,before,post);
                auto clone=task->Clone(!fail);actual.push_back(clone!=nullptr);SayState(actual,task.get());SayState(actual,clone.get());
                actual.push_back(task->MakeAbortable(id));Tick(actual,task.get(),audio,post,post+1u);Tick(actual,clone.get(),audio,0xFFFFFFFEu,1);
                clone.reset();task.reset();actual.push_back(static_cast<std::int64_t>(audio.trace.size()));actual.insert(actual.end(),audio.trace.begin(),audio.trace.end());
            } else if (r.tag=="D") {
                ++decisionCases;report.Case();sa::PedDecisionMakerState state;state.type=r.I32(cursor++);const auto incoming=r.I32(cursor++);
                state.inGroup=r.I32(cursor++);state.respectedFriendCount=r.I32(cursor++);state.respectedFriendRange=r.F32(cursor++);
                const bool fail=r.At(cursor++)!=0;auto task=std::make_unique<sa::SetCharDecisionMakerTask>(incoming);
                actual.insert(actual.end(),{task->Type(),task->GetTaskType(),task->MakeAbortable(state.type),task->ProcessPed(state)});Decision(actual,state);
                auto clone=task->Clone(!fail);actual.push_back(clone!=nullptr);
                if (clone) { actual.push_back(clone->Type());actual.push_back(clone->ProcessPed(state));Decision(actual,state); }
                else { actual.insert(actual.end(),6,-999); }
                clone.reset();task.reset();
            } else if (r.tag=="H") {
                ++scratchCases;report.Case();const bool fail=r.At(cursor++)!=0;sa::ScratchHeadTask task;Scratch(actual,&task);
                auto clone=task.Clone(!fail);actual.push_back(clone!=nullptr);Scratch(actual,clone.get());
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (sayCases!=512 || decisionCases!=256 || scratchCases!=64) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"say_decision_tasks_comparison: %s\n",e.what());return 1; }
}
