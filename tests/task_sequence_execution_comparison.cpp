#include "TaskSequenceExecution.h"
#include "OracleFixture.h"
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::UseSequenceTask& t) { return {t.parent,t.subTask,t.id,t.progress,t.nestedProgress,t.repeatProgress}; }
Values Snapshot(const sa::SequenceRecord& s) {
    Values out{s.parent,s.subTask,s.progress};
    for (auto h:s.tasks) { out.push_back(h); }
    Append(out,{s.repeatMode,s.repeatProgress,s.flushWhenUnused,s.references}); return out;
}
void Fill(sa::TaskSequencePool& pool,std::size_t index,std::uint32_t mask=255,std::int32_t mode=0,
          std::uint32_t refs=1,bool flush=false) {
    auto& s=pool.sequences[index];
    s.parent=static_cast<std::uint32_t>(100+index); s.subTask=static_cast<std::uint32_t>(600+index); s.progress=7;
    s.repeatMode=mode; s.repeatProgress=5; s.references=refs; s.flushWhenUnused=flush;
    for (std::size_t j=0;j<8;++j) { s.tasks[j]=(mask&(1u<<j))?static_cast<std::uint32_t>(index*8+j+1):0; }
}
void State(sa::UseSequenceTask& t,std::int32_t id=3,std::int32_t progress=0,
           std::int32_t nested=-1,std::int32_t repeat=0) { t={77,700,id,progress,nested,repeat}; }
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("task_sequence_execution");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            sa::TaskSequencePool pool;
            sa::UseSequenceTask task,allocated,child,nestedPayload;
            sa::UseSequenceTask* returnedChild=&child;
            Values events,actual;
            bool cloneSuccess=true,abortResult=false;
            std::int32_t cloneType=77;
            sa::TaskSequenceServices services;
            services.destroyTask=[&](auto h) {
                if (h<=512) {
                    const auto index=(h-1)/8,slot=(h-1)%8;
                    Append(events,{2,h,pool.sequences[index].tasks[slot],pool.opened[index],pool.sequences[index].flushWhenUnused});
                } else { Append(events,{2,h,task.subTask,0,0}); }
            };
            services.cloneTask=[&](auto h) -> std::uint32_t {
                if (cloneType==0x113) {
                    returnedChild=&sa::CloneUseSequence(nestedPayload,pool,services);
                    return 999;
                }
                Append(events,{1,h}); child.progress=4; child.nestedProgress=5; child.repeatProgress=9;
                return cloneSuccess?999:0;
            };
            services.taskType=[&](auto h) { Append(events,{5,h}); return cloneType; };
            services.resolveUseSequence=[&](auto h) -> sa::UseSequenceTask& {
                if (h!=999) { throw std::runtime_error("invalid nested handle"); } return *returnedChild;
            };
            services.allocateUseSequence=[&]() -> sa::UseSequenceTask& { events.push_back(6); return allocated; };
            services.abortTask=[&](auto h,auto priority,const auto& event) {
                Append(events,{3,h,priority,event.present}); return abortResult;
            };
            std::size_t offset{};
            if (r.tag=="I") {
                pool.active=37;
                for (std::size_t i=0;i<64;++i) {
                    constexpr std::uint32_t refs[]{0,1,0xFFFFFFFF};
                    Fill(pool,i,(i+r.U32(1))%3?0x81:0,static_cast<std::int32_t>(i%4),refs[i%3],i%2!=0);
                    pool.opened[i]=true;
                }
                if (r.At(0)) { sa::InitializeTaskSequences(pool,services); }
                else { sa::ShutdownTaskSequences(pool,services); }
                actual.push_back(pool.active);
                for (auto open:pool.opened) { actual.push_back(open); }
                for (const auto& s:pool.sequences) { Append(actual,Snapshot(s)); }
                offset=2;
            } else if (r.tag=="S") {
                const std::uint64_t opened=r.U32(1)|(std::uint64_t{r.U32(2)}<<32);
                const std::uint64_t occupied=r.U32(3)|(std::uint64_t{r.U32(4)}<<32);
                for (std::size_t i=0;i<64;++i) {
                    pool.opened[i]=((opened>>i)&1)!=0;
                    pool.sequences[i].tasks[0]=occupied&(std::uint64_t{1}<<i)?static_cast<std::uint32_t>(i*8+1):0;
                    pool.sequences[i].tasks[1]=static_cast<std::uint32_t>(i*8+2); // tail need not be empty
                }
                actual={sa::AvailableTaskSequenceSlot(pool,r.At(0)!=0)}; offset=5;
            } else if (r.tag=="K") {
                Fill(pool,3,255,0,r.U32(0));
                sa::InitializeUseSequence(task,pool,3); Append(actual,Snapshot(task));
                State(task,3,r.I32(1),r.I32(2),r.I32(3));
                auto& clone=sa::CloneUseSequence(task,pool,services);
                Append(actual,Snapshot(clone)); Append(actual,Snapshot(task));
                actual.push_back(pool.sequences[3].references); offset=4;
            } else if (r.tag=="F") {
                Fill(pool,3,r.U32(2)); Fill(pool,4,0,0,1); State(nestedPayload,4,4,5,9); State(task,r.I32(0),r.I32(1),r.I32(3),6);
                cloneType=r.I32(4); cloneSuccess=r.At(5)!=0;
                child.progress=4; child.nestedProgress=5; child.repeatProgress=9;
                const auto result=sa::FirstUseSequence(task,pool,services);
                const auto& c=result?*returnedChild:child;
                actual={result}; Append(actual,Snapshot(task)); Append(actual,{c.progress,c.nestedProgress,c.repeatProgress,pool.sequences[4].references}); offset=6;
            } else if (r.tag=="N") {
                Fill(pool,3,r.U32(2),r.I32(0)); State(task,3,r.I32(1),-1,r.I32(3)); cloneSuccess=r.At(4)!=0;
                actual={sa::NextUseSequence(task,pool,services)};
                Append(actual,Snapshot(task)); Append(actual,Snapshot(pool.sequences[3])); offset=5;
            } else if (r.tag=="Z") {
                State(task,-1,7,-1,9);
                actual={sa::NextUseSequence(task,pool,services),sa::ControlUseSequence(task)}; Append(actual,Snapshot(task));
            } else if (r.tag=="A") {
                Fill(pool,3,255,0,r.U32(0),r.At(1)!=0); pool.opened[3]=true; State(task,3,4,5,6);
                abortResult=r.At(2)!=0;
                const sa::SequenceAbortEvent event{r.At(3)!=0,r.I32(4),r.At(5)!=0,r.At(6)!=0};
                actual={sa::AbortUseSequence(task,pool,2,event,services)};
                Append(actual,Snapshot(task)); Append(actual,Snapshot(pool.sequences[3])); offset=7;
            } else if (r.tag=="D") {
                Fill(pool,3,255,0,r.U32(1),r.At(2)!=0); pool.opened[3]=true; State(task,r.I32(0),4,5,6); task.subTask=r.U32(3);
                sa::DestroyUseSequence(task,pool,services);
                Append(actual,Snapshot(task)); Append(actual,Snapshot(pool.sequences[3])); offset=4;
            } else { report.Unknown(r); continue; }
            actual.push_back(static_cast<std::int64_t>(events.size())); Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
