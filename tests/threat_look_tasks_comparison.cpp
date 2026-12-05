// Native fixture: tools/prepare_threat_look_tasks_oracle.py.
#include "ThreatLookTasks.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
struct Services final:sa::TriggerLookAtServices {
    bool cloning{};
    std::vector<std::pair<std::uint32_t*,int>> refs;
    std::vector<std::int64_t> trace;
    void RegisterReference(std::uint32_t& slot) override {
        const int role=cloning ? 1 : 0;refs.emplace_back(&slot,role);trace.insert(trace.end(),{1,role,slot});
    }
    void CleanUpReference(std::uint32_t& slot) override {
        const auto found=std::find_if(refs.begin(),refs.end(),[&](const auto& r){ return r.first==&slot; });
        if (found==refs.end()) { throw std::runtime_error("unknown reference"); }
        trace.insert(trace.end(),{2,found->second,slot});refs.erase(found);
    }
    void Forget() { for (const auto& r:refs) { *r.first=0; }refs.clear(); }
    void LookAt(std::uint32_t ped,const sa::TriggerLookAtInfo& info) override {
        if (ped!=17) { throw std::runtime_error("wrong ped"); }
        trace.insert(trace.end(),{3,info.entity,info.time,info.offsetBone,sa::oracle::BitsOfFloat(info.offset.x),
            sa::oracle::BitsOfFloat(info.offset.y),sa::oracle::BitsOfFloat(info.offset.z),info.useTorso,
            sa::oracle::BitsOfFloat(info.speed),info.blendTime,info.priority});
    }
};
void Snapshot(std::vector<std::int64_t>& out,const sa::TriggerLookAtTask* task) {
    if (!task) { out.insert(out.end(),13,-999);return; }
    const auto& i=task->Info();
    out.insert(out.end(),{i.entity,i.time,i.offsetBone,sa::oracle::BitsOfFloat(i.offset.x),sa::oracle::BitsOfFloat(i.offset.y),
        sa::oracle::BitsOfFloat(i.offset.z),i.useTorso,sa::oracle::BitsOfFloat(i.speed),i.blendTime,
        task->EntityExisted(),i.priority,0,task->GetTaskType()});
}
std::int64_t Process(const sa::TriggerLookAtTask* task) { return task ? task->ProcessPed(17) : -999; }
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: threat_look_tasks_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("threat_look_tasks");std::size_t toggleCases=0,lookCases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            std::size_t cursor=0;std::vector<std::int64_t> actual;
            if (r.tag=="T") {
                ++toggleCases;report.Case();
                sa::ThreatScannerActivation flags{},initial{};
                flags.everywhere=static_cast<std::uint8_t>(r.At(cursor++));flags.inVehicle=static_cast<std::uint8_t>(r.At(cursor++));
                flags.duringScriptCommands=static_cast<std::uint8_t>(r.At(cursor++));
                initial.everywhere=static_cast<std::uint8_t>(r.At(cursor++));initial.inVehicle=static_cast<std::uint8_t>(r.At(cursor++));
                initial.duringScriptCommands=static_cast<std::uint8_t>(r.At(cursor++));
                const bool fail=r.At(cursor++)!=0;const auto priority=r.I32(cursor++);
                sa::ToggleThreatScannerTask task(flags);const auto& state=task.Activation();
                actual.insert(actual.end(),{state.everywhere,state.inVehicle,state.duringScriptCommands,0,task.GetTaskType(),task.MakeAbortable(priority)});
                auto scanner=initial;actual.push_back(task.ProcessPed(scanner));
                actual.insert(actual.end(),{scanner.everywhere,scanner.inVehicle,scanner.duringScriptCommands});
                auto clone=task.Clone(!fail);actual.push_back(clone!=nullptr);
                if (clone) {
                    const auto& copy=clone->Activation();actual.insert(actual.end(),{copy.everywhere,copy.inVehicle,copy.duringScriptCommands,0,clone->GetTaskType()});
                    scanner=initial;actual.push_back(clone->ProcessPed(scanner));actual.insert(actual.end(),{scanner.everywhere,scanner.inVehicle,scanner.duringScriptCommands});
                } else { actual.insert(actual.end(),9,-999); }
            } else if (r.tag=="L") {
                ++lookCases;report.Case();Services services;
                const auto entity=r.U32(cursor++);const bool present=r.At(cursor++)!=0;const bool fail=r.At(cursor++)!=0;
                const auto phase=r.I32(cursor++),order=r.I32(cursor++);
                sa::TriggerLookAtInfo info;info.entity=present ? entity : 0;info.time=r.I32(cursor++);info.offsetBone=r.I32(cursor++);
                info.offset.x=r.F32(cursor++);info.offset.y=r.F32(cursor++);info.offset.z=r.F32(cursor++);
                info.useTorso=static_cast<std::uint8_t>(r.At(cursor++));info.speed=r.F32(cursor++);info.blendTime=r.I32(cursor++);info.priority=r.I32(cursor++);
                auto task=std::make_unique<sa::TriggerLookAtTask>(services,info);
                const auto active=[&]{ actual.push_back(static_cast<std::int64_t>(services.refs.size())); };
                Snapshot(actual,task.get());active();actual.push_back(task->MakeAbortable(info.priority));actual.push_back(Process(task.get()));
                if (phase==1) { services.Forget(); }
                Snapshot(actual,task.get());active();actual.push_back(Process(task.get()));
                services.cloning=true;auto clone=task->Clone(!fail);actual.push_back(clone!=nullptr);
                Snapshot(actual,clone.get());active();actual.push_back(Process(clone.get()));
                if (phase==2) { services.Forget(); }
                Snapshot(actual,task.get());Snapshot(actual,clone.get());active();actual.push_back(Process(task.get()));actual.push_back(Process(clone.get()));
                if (order) { task.reset();active();clone.reset();active(); }
                else { clone.reset();active();task.reset();active(); }
                actual.push_back(static_cast<std::int64_t>(services.trace.size()));actual.insert(actual.end(),services.trace.begin(),services.trace.end());
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (toggleCases!=256 || lookCases!=864) { throw std::runtime_error("incomplete fixture: expected 256 T and 864 L"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"threat_look_tasks_comparison: %s\n",e.what());return 1; }
}
