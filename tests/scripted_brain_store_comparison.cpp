// Native fixtures: tools/prepare_scripted_brain_store_oracle.py.
#include "ScriptedBrainStore.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
struct Services final:sa::BrainTaskServices {
    sa::ScriptedBrainStore* store{};
    std::array<bool,64> alive{};
    std::vector<std::pair<sa::BrainPed*,std::size_t>> refs;
    std::vector<std::int64_t> trace;
    std::size_t Index(sa::BrainPed& slot) const {
        for (std::size_t i=0;i<48;++i) { if (&store->Entries()[i].ped==&slot) { return i; } }
        throw std::runtime_error("unknown ped slot");
    }
    void RegisterPed(sa::BrainPed& slot) override {
        const auto i=Index(slot);refs.emplace_back(&slot,i);trace.insert(trace.end(),{1,static_cast<std::int64_t>(i),slot});
    }
    void CleanPed(sa::BrainPed& slot) override {
        const auto found=std::find_if(refs.begin(),refs.end(),[&](const auto& r){ return r.first==&slot; });
        if (found==refs.end()) { throw std::runtime_error("unknown reference cleanup"); }
        trace.insert(trace.end(),{2,static_cast<std::int64_t>(found->second),slot});refs.erase(found);
    }
    void DestroyTask(sa::BrainTask task) override {
        if (!task || task>alive.size() || !alive[task-1]) { throw std::runtime_error("double or invalid task destruction"); }
        alive[task-1]=false;trace.insert(trace.end(),{3,task});
    }
    void Forget(sa::BrainPed ped) {
        for (auto i=refs.begin();i!=refs.end();) {
            if (*i->first==ped) { *i->first=0;i=refs.erase(i); } else { ++i; }
        }
    }
};
void Snapshot(std::vector<std::int64_t>& out,const sa::ScriptedBrainStore& store,const Services& services) {
    for (const auto& e:store.Entries()) { out.insert(out.end(),{e.ped,e.task}); }
    for (const bool alive:services.alive) { out.push_back(alive); }
}
struct TypeSource final:sa::TaskTypeSource {
    std::int32_t type{};mutable std::int32_t calls{};
    std::int32_t GetTaskType(sa::BrainTask task) const override {
        if (task!=1) { throw std::runtime_error("null or invalid task type request"); }
        ++calls;return type;
    }
};
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: scripted_brain_store_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("scripted_brain_store");std::size_t stores=0,queries=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            std::size_t cursor=0;std::vector<std::int64_t> actual;
            if (r.tag=="S") {
                ++stores;report.Case();const auto count=r.U32(cursor++),forgotten=r.U32(cursor++),ped=r.U32(cursor++),task=r.U32(cursor++),mode=r.U32(cursor++);
                Services services;services.alive.fill(true);sa::ScriptedBrainStore store(services);services.store=&store;
                for (std::uint32_t i=0;i<count;++i) { store.SetTask(i+1,i+1); }
                if (forgotten) { services.Forget(forgotten); }
                services.trace.clear();actual.push_back(store.SetTask(ped,task));actual.push_back(store.GetTask(ped));actual.push_back(store.GetTask(0));
                Snapshot(actual,store,services);
                if (mode==0) { store.ClearTask(task); }
                else if (mode==1) { store.ClearPed(ped); }
                else if (mode==2) { store.ClearTask(0); }
                else { store.ClearPed(0); }
                Snapshot(actual,store,services);actual.push_back(static_cast<std::int64_t>(services.trace.size()));actual.insert(actual.end(),services.trace.begin(),services.trace.end());
            } else if (r.tag=="Q") {
                ++queries;report.Case();TypeSource source;source.type=r.I32(cursor++);const auto size=r.U32(cursor++),probe=r.U32(cursor++);
                std::vector<sa::TaskPoolSlot> slots;
                for (std::uint32_t i=0;i<size;++i) { const auto flag=r.U32(cursor++);slots.push_back({i+1,(flag&0x80)==0}); }
                const auto kill=sa::IsKillPedTask(1,source);const auto follow=sa::IsFollowPedTask(0);
                actual.insert(actual.end(),{kill.ped,kill.player,follow.ped,follow.player,sa::IsGoToTask(1,source),sa::ComputeTaskCategory(1,source)});
                sa::StopTaskTimer();actual.push_back(source.calls);actual.push_back(sa::IsTaskHandle(probe,slots));actual.push_back(sa::IsTaskHandle(0xFFFFFFFEu,slots));
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (stores!=588 || queries!=176) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"scripted_brain_store_comparison: %s\n",e.what());return 1; }
}
