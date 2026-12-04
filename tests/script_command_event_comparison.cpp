#include "ScriptCommandEvent.h"
#include "PedFlagTasks.h"
#include "OracleFixture.h"
#include <memory>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct Allocation:sa::ScriptCommandAllocation {
    bool taskOk{},eventOk{};
    sa::IgnoreWeaponRangeTask source;
    std::unique_ptr<sa::IgnoreWeaponRangeTask> copied;
    Values trace;
    explicit Allocation(std::uint8_t value):source(value) {}
    sa::ScriptCommandTask CloneTask(const sa::ScriptCommandTask& task) override {
        if(task.handle!=1) { throw std::runtime_error("unexpected source handle"); }
        copied=source.Clone([&](std::uint8_t value)->std::unique_ptr<sa::IgnoreWeaponRangeTask> {
            trace.insert(trace.end(),{1,12});return taskOk?std::make_unique<sa::IgnoreWeaponRangeTask>(value):nullptr;
        });
        return copied?sa::ScriptCommandTask{2,copied->GetTaskType(),0}:sa::ScriptCommandTask{};
    }
    bool AllocateEvent() override { trace.insert(trace.end(),{2,0});return eventOk; }
};
void Snapshot(Values& out,const sa::ScriptCommandEvent& event) {
    out.insert(out.end(),{event.timeActive,event.persistent,event.taskPriority,event.task.handle!=0,event.acceptWhenDead});
}
void Trace(Values& out,const Values& trace) {
    out.push_back(static_cast<std::int64_t>(trace.size()));out.insert(out.end(),trace.begin(),trace.end());
}
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("script_command_event");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            ++cases;report.Case();std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };const auto i=[&] { return r.I32(next++); };
            if(r.tag=="Q") {
                const auto present=u();const auto type=i();const auto flags=static_cast<std::uint8_t>(u());
                const auto priority=i();const auto accept=static_cast<std::uint8_t>(u());const auto time=i();
                const auto persistent=static_cast<std::uint8_t>(u());const auto pedPresent=u();const auto state=i();
                const auto otherType=i(),otherPriority=i();
                sa::ScriptCommandTask task{present?1u:0u,type,flags};auto event=sa::MakeScriptCommandEvent(priority,task,accept);
                Snapshot(actual,event);event.timeActive=time;event.persistent=persistent;
                actual.push_back(sa::ScriptCommandEventType());
                actual.push_back(sa::ScriptCommandIsValid(event,pedPresent?std::optional<std::int32_t>{state}:std::nullopt));
                actual.push_back(sa::ScriptCommandAffectsPed(event,state));actual.push_back(sa::ScriptCommandPriority(event));
                actual.push_back(sa::ScriptCommandTakesPriorityOver(event,otherType,otherPriority));
            } else if(r.tag=="L") {
                const auto present=u(),taskOk=u(),eventOk=u();const auto value=static_cast<std::uint8_t>(u());
                const auto priority=i();const auto accept=static_cast<std::uint8_t>(u());Allocation allocation(value);
                allocation.taskOk=taskOk!=0;allocation.eventOk=eventOk!=0;
                auto source=sa::MakeScriptCommandEvent(priority,{present?1u:0u,1033,0},accept);
                source.timeActive=12345;source.persistent=255;
                const auto direct=sa::CloneScriptTask(source,allocation);
                actual.push_back(direct.handle!=0);actual.push_back(allocation.copied?allocation.copied->value():0);
                Trace(actual,allocation.trace);allocation.trace.clear();
                const auto clone=sa::CloneScriptCommandEvent(source,allocation);
                actual.push_back(clone.event.has_value());if(clone.event) { Snapshot(actual,*clone.event); }
                actual.push_back(clone.clonedTask.handle!=0);actual.push_back(allocation.copied?allocation.copied->value():0);
                Trace(actual,allocation.trace);
                report.Check(r,"source time preserved",12345,source.timeActive);
                report.Check(r,"source persistence preserved",255,source.persistent);
                report.Check(r,"source task unchanged",value,allocation.source.value());
            } else { report.Unknown(r);continue; }
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }
            report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"script_command_event: %s\n",e.what());return 1; }
}
