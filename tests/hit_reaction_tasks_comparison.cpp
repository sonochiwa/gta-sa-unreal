// Native constructor/Clone recipes: tools/prepare_hit_reaction_tasks_oracle.py.
#include "HitReactionTasks.h"
#include "OracleFixture.h"
#include <stdexcept>
#include <vector>

namespace {
void State(std::vector<std::int64_t>& out,const sa::HitReactionTask* task) {
    if (!task) { out.insert(out.end(),8,-999);return; }
    const auto& s=task->State();out.insert(out.end(),{s.animGroup,s.animId,sa::oracle::BitsOfFloat(s.blendDelta),s.taskType,
        s.finished,s.dontInterrupt,s.holdLastFrame,s.association!=0});
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: hit_reaction_tasks_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("hit_reaction_tasks");std::size_t cases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="H") { report.Unknown(r);continue; }
            ++cases;report.Case();std::size_t cursor=0;
            const auto kind=r.I32(cursor++);if (kind<0 || kind>4) { throw std::runtime_error("invalid kind"); }
            const bool fail=r.At(cursor++)!=0;
            sa::HitReactionState mutated;mutated.animGroup=r.I32(cursor++);mutated.animId=r.I32(cursor++);mutated.blendDelta=r.F32(cursor++);
            mutated.taskType=static_cast<std::uint16_t>(r.At(cursor++));const auto flags=r.U32(cursor++);
            mutated.finished=(flags&1)!=0;mutated.dontInterrupt=(flags&2)!=0;mutated.holdLastFrame=(flags&4)!=0;
            mutated.association=r.U32(cursor++);
            sa::HitReactionTask task(static_cast<sa::HitReactionKind>(kind));std::vector<std::int64_t> actual;State(actual,&task);
            task.State()=mutated;actual.push_back(task.IsInterruptable(1));actual.push_back(task.IsInterruptable(0));
            auto clone=task.Clone(!fail);actual.push_back(clone!=nullptr);State(actual,&task);State(actual,clone.get());
            if (clone) { actual.push_back(clone->IsInterruptable(1));actual.push_back(clone->IsInterruptable(0)); }
            else { actual.insert(actual.end(),2,-999); }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (cases!=40) { throw std::runtime_error("expected 40 complete cases"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"hit_reaction_tasks_comparison: %s\n",e.what());return 1; }
}
