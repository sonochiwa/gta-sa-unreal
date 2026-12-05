#include "UseScriptedBrain.h"
#include "OracleFixture.h"
#include <bit>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::ScriptedBrainTaskState& s) {
    Values out{s.parent,s.subTask,s.aborting};
    bool ended=false;for (char c:s.name) { ended=ended || c==0;out.push_back(ended?0:static_cast<unsigned char>(c)); }
    out.push_back(s.performedTask);return out;
}
Values Store(const sa::ScriptedBrainTaskStore& s) {
    Values out;for (const auto& e:s.entries) {
        std::uint32_t a=0,b=0;for (std::size_t i=0;i<4;++i) {
            a|=static_cast<std::uint32_t>(static_cast<unsigned char>(e.name[i]))<<(8*i);
            b|=static_cast<std::uint32_t>(static_cast<unsigned char>(e.name[i+4]))<<(8*i);
        }
        Append(out,{e.ped,e.task,a,b});
    }return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("use_scripted_brain");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();Values actual,events,pause(6,0);sa::ScriptedBrainTaskState state,copy;
            sa::ScriptedBrainTaskStore store;sa::ScriptedBrainTaskServices s;
            bool allocation=true,abort=true;std::int32_t subType=202,commandType=233;
            auto reset=[&](std::uint32_t old,std::uint32_t sub,std::uint32_t flag,std::uint32_t slot,std::uint32_t next,bool duplicate) {
                sa::InitializeScriptedBrainTask(state,"BRAIN");state.parent=9;state.subTask=sub;state.aborting=flag!=0;state.performedTask=old;
                for (std::size_t i=0;i<48;++i) {
                    auto& e=store.entries[i];e={};const std::uint32_t a=0x41410000u+static_cast<std::uint32_t>(i),b=0x89890000u+static_cast<std::uint32_t>(i);
                    for (std::size_t j=0;j<4;++j) { e.name[j]=std::bit_cast<char>(static_cast<unsigned char>(a>>(j*8)));e.name[j+4]=std::bit_cast<char>(static_cast<unsigned char>(b>>(j*8))); }
                }
                if (slot<48) { store.entries[slot].ped=1;store.entries[slot].task=next; }
                if (duplicate) { store.entries[47].ped=1;store.entries[47].task=next!=2?2:1; }
            };
            auto allocate=[&](std::int32_t size) { Append(events,{3,size,state.performedTask});return allocation; };
            s.allocateBrain=[&]() -> sa::ScriptedBrainTaskState* { return allocate(28)?&copy:nullptr; };
            s.createPause=[&](auto duration) -> std::uint32_t { if (!allocate(24)) { return 0; }pause={0,0,0,0,0,duration};return 100; };
            s.cloneTask=[&](auto task) -> std::uint32_t { Append(events,{4,task,state.performedTask});return s.createPause(task==1?123:-2147483647-1); };
            s.taskType=[&](auto task) { Append(events,{5,task});return task==4?commandType:subType; };
            s.abortTask=[&](auto task,auto ped,auto priority,auto event) { Append(events,{6,task,ped,priority,event,state.performedTask});return abort; };
            s.deleteTask=[&](auto task) {
                std::int64_t index=-1;for (std::size_t i=0;i<48;++i) { if (store.entries[i].task==task) { index=static_cast<std::int64_t>(i);break; } }
                Append(events,{1,task,state.performedTask,index,index==-1?0:store.entries[static_cast<std::size_t>(index)].ped,index==-1?0:store.entries[static_cast<std::size_t>(index)].task});
            };
            s.cleanPedReference=[&](auto& ref) {
                for (std::size_t i=0;i<48;++i) { auto& e=store.entries[i];if (&e.ped==&ref) { Append(events,{2,static_cast<std::int64_t>(i),e.ped,e.task,state.performedTask});return; } }
                throw std::runtime_error("unstable scripted brain reference slot");
            };
            std::size_t offset=0;
            if (r.tag=="C") {
                std::array<char,8> name{};for (std::size_t i=0;i<8;++i) { name[i]=std::bit_cast<char>(static_cast<unsigned char>(r.At(i))); }
                allocation=r.At(8)!=0;sa::InitializeScriptedBrainTask(state,name.data());Append(actual,Snapshot(state));
                state.parent=9;state.subTask=3;state.aborting=true;state.performedTask=1;
                auto* cloned=sa::CloneScriptedBrainTask(state,s);Append(actual,Snapshot(state));actual.push_back(cloned!=nullptr);if (cloned) { Append(actual,Snapshot(*cloned)); }offset=9;
            } else if (r.tag=="A") {
                reset(1,3,r.U32(5),0,0,false);commandType=r.I32(2);abort=r.At(4)!=0;
                const auto type=r.I32(0);sa::ScriptedBrainAbortEvent e{type==-1?0u:1u,type,r.U32(1)};
                actual={sa::MakeScriptedBrainTaskAbortable(state,1,r.I32(3),e,s)};Append(actual,Snapshot(state));offset=6;
            } else if (r.tag=="F" || r.tag=="N" || r.tag=="K") {
                reset(r.U32(2),3,r.U32(6),r.U32(0),r.U32(1),r.At(7)!=0);allocation=r.At(3)!=0;abort=r.At(4)!=0;subType=r.At(5)?1801:202;
                const auto value=r.tag=="F"?sa::FirstScriptedBrainSubTask(state,1,store,s):r.tag=="N"?sa::NextScriptedBrainSubTask(state,1,store,s):sa::ControlScriptedBrainSubTask(state,1,store,s);
                actual={value};Append(actual,Snapshot(state));Append(actual,Store(store));Append(actual,value==100?pause:Values(6,0));offset=8;
            } else if (r.tag=="D") {
                reset(r.U32(0),r.U32(1),0,r.U32(2),r.U32(3),false);sa::DestroyScriptedBrainTask(state,store,s);
                Append(actual,Snapshot(state));Append(actual,Store(store));Append(actual,Values(6,0));offset=4;
            } else if (r.tag=="T") {
                actual={sa::ScriptedBrainTaskType()};
                report.Check(r,"task type",r.At(0),actual[0]);continue;
            } else { report.Unknown(r);continue; }
            actual.push_back(static_cast<std::int64_t>(events.size()));Append(actual,events);
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            if (r.values.size()-offset==actual.size()) { for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); } }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
