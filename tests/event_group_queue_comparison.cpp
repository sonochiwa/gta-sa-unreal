// Native instruction results: tools/prepare_event_group_queue_oracle.py.
#include "EventGroupQueue.h"
#include "OracleFixture.h"
#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
struct Payload { std::int32_t kind{}, age{}; bool alive{true}; };
struct Pool final : sa::EventGroupServices {
    std::array<Payload,18> events{};
    std::vector<std::int64_t> deleted;
    Payload& At(sa::GroupEventHandle h) {
        if (!h || h>events.size() || !events[h-1].alive) { throw std::runtime_error("invalid event access"); }
        return events[h-1];
    }
    const Payload& At(sa::GroupEventHandle h) const { return const_cast<Pool*>(this)->At(h); }
    std::int32_t EventType(sa::GroupEventHandle h) const override { return At(h).kind ? 32 : 10; }
    std::optional<std::int32_t> ScriptTaskType(sa::GroupEventHandle h) const override {
        const auto kind=At(h).kind;
        if (kind==2) { return 243; }
        if (kind==3) { return 1033; }
        return std::nullopt;
    }
    std::int32_t& TimeActive(sa::GroupEventHandle h) override { return At(h).age; }
    void Destroy(sa::GroupEventHandle h) override { At(h).alive=false;deleted.push_back(h); }
};
}
int main(int argc, char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: event_group_queue_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("event_group_queue");
        std::size_t cases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r);continue; }
            ++cases;report.Case();std::size_t cursor=0;
            const auto owner=r.U32(cursor++);const auto count=r.I32(cursor++);
            Pool pool;
            for (auto& p:pool.events) { p.kind=r.I32(cursor++); }
            for (auto& p:pool.events) { p.age=r.I32(cursor++); }
            std::array<sa::GroupEventHandle,16> order{};
            for (auto& h:order) { h=r.U32(cursor++); }
            const auto probe=r.U32(cursor++);const auto query=r.I32(cursor++);const auto taskQuery=r.I32(cursor++);
            const auto remove=r.U32(cursor++);const bool sparse=r.At(cursor++)!=0;const bool keep=r.At(cursor++)!=0;
            std::vector<std::int64_t> actual;
            auto queue=std::make_unique<sa::EventGroupQueue>(pool,owner);
            const auto state=[&] {
                const auto& s=queue->State();actual.push_back(s.ped);actual.push_back(s.count);
                for (auto h:s.events) { actual.push_back(h); }
            };
            const auto payloads=[&] {
                for (const auto& p:pool.events) { actual.push_back(p.alive);actual.push_back(p.alive ? p.age : 0); }
            };
            state();
            queue->State().count=count;
            for (std::int32_t i=0;i<count;++i) { queue->State().events[static_cast<std::size_t>(i)]=order[static_cast<std::size_t>(i)]; }
            if (count<16) { queue->State().events[15]=18; }
            actual.push_back(queue->HasEventOfType(probe));actual.push_back(queue->GetEventOfType(query));
            actual.push_back(queue->HasEvent(probe));actual.push_back(queue->HasScriptCommandOfTaskType(taskQuery));
            queue->TickEvents();state();payloads();
            queue->Remove(remove);
            actual.push_back(queue->HasEvent(0));actual.push_back(queue->HasEvent(remove));
            actual.push_back(queue->HasScriptCommandOfTaskType(taskQuery));state();
            if (sparse) { queue->Flush(false); }
            else {
                queue->Reorganise();state();actual.push_back(queue->HasEventOfType(probe));
                actual.push_back(queue->GetEventOfType(query));queue->Flush(keep);
            }
            state();payloads();
            queue.reset();
            payloads();actual.push_back(static_cast<std::int64_t>(pool.deleted.size()));
            actual.insert(actual.end(),pool.deleted.begin(),pool.deleted.end());
            report.Check(r,"record size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (cases!=512) { throw std::runtime_error("expected 512 complete sequences"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"event_group_queue_comparison: %s\n",e.what());return 1; }
}
