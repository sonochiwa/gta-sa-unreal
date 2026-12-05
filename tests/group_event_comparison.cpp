// CEventGroupEvent against executable instructions; docs/notes/group_event.ru.md.
#include "GroupEvent.h"
#include "OracleFixture.h"
#include <array>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
struct Payload { bool alive{};std::int32_t age{};bool persistent{},drowned{};std::int32_t deathTime{}; };
struct Services final:sa::GroupEventServices {
    std::int32_t ped{};
    int fail{};
    bool cloning{};
    std::array<Payload,2> payload{};
    std::array<std::int32_t,2> types{},priorities{};
    std::vector<std::pair<std::int32_t*,int>> refs;
    mutable std::vector<std::int64_t> trace;
    void RegisterPedReference(std::int32_t& slot) override {
        const int role=cloning ? 1 : 0;
        trace.insert(trace.end(),{1,role,slot});refs.emplace_back(&slot,role);
    }
    void CleanPedReference(std::int32_t& slot) override {
        const auto found=std::find_if(refs.begin(),refs.end(),[&](const auto& r){ return r.first==&slot; });
        if (found==refs.end()) { throw std::runtime_error("unregistered reference cleanup"); }
        trace.insert(trace.end(),{2,found->second,slot});refs.erase(found);
    }
    void Forget() { for (const auto& r:refs) { *r.first=-1; }refs.clear(); }
    void DestroyBaseEvent(sa::GroupBaseEventHandle h) override {
        if (h<1 || h>2 || !payload[h-1].alive) { throw std::runtime_error("invalid base destruction"); }
        payload[h-1].alive=false;trace.insert(trace.end(),{5,h});
    }
    sa::GroupBaseEventHandle CloneBaseEvent(sa::GroupBaseEventHandle h) override {
        trace.insert(trace.end(),{4,h,6});
        if (fail==2) { return 0; }
        auto& dst=payload[1];dst=payload.at(h-1);dst.alive=true;dst.age=0;dst.persistent=false;
        return 2;
    }
    std::int32_t BaseEventType(sa::GroupBaseEventHandle h) const override { return types.at(h-1); }
    bool BaseTakesPriority(sa::GroupBaseEventHandle a,sa::GroupBaseEventHandle b) const override {
        trace.insert(trace.end(),{7,a,b});return priorities.at(a-1)>=priorities.at(b-1);
    }
    std::unique_ptr<sa::GroupEvent> AllocateGroupEvent() override {
        trace.push_back(3);cloning=true;
        return fail==1 ? nullptr : std::make_unique<sa::GroupEvent>(*this);
    }
};
void Snapshot(std::vector<std::int64_t>& out,const sa::GroupEvent* event) {
    if (!event) { out.insert(out.end(),4,-999);return; }
    out.insert(out.end(),{event->timeActive,event->persistent,event->DistressedPed(),event->BaseEvent()});
}
void Payloads(std::vector<std::int64_t>& out,const Services& services) {
    for (const auto& p:services.payload) {
        out.push_back(p.alive);
        if (p.alive) { out.insert(out.end(),{p.age,p.persistent,p.drowned,p.deathTime}); }
        else { out.insert(out.end(),4,0); }
    }
}
void Queries(std::vector<std::int64_t>& out,const sa::GroupEvent* event,const sa::PedGroups& groups,std::int32_t ped) {
    if (!event) { out.insert(out.end(),7,-999);return; }
    out.insert(out.end(),{event->GetEventType(),event->GetLifeTime(),sa::oracle::BitsOfFloat(event->GetLocalSoundLevel()),
        event->GetEventPriority(),event->AffectsPed(ped),event->AffectsPedGroup(groups,0),event->AffectsPed(-1)});
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: group_event_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("group_event");std::size_t lifeCases=0,priorityCases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            Services services;std::vector<std::int64_t> actual;std::size_t cursor=0;
            if (r.tag=="P") {
                ++priorityCases;report.Case();
                for (std::size_t i=0;i<2;++i) { services.types[i]=r.I32(cursor++);services.priorities[i]=r.I32(cursor++);services.payload[i].alive=true; }
                sa::GroupEvent left(services,-1,1),right(services,-1,2);
                actual.push_back(left.BaseEventTakesPriorityOverBaseEvent(right));
                actual.push_back(right.BaseEventTakesPriorityOverBaseEvent(left));
                actual.push_back(static_cast<std::int64_t>(services.trace.size()));
                actual.insert(actual.end(),services.trace.begin(),services.trace.end());
            } else if (r.tag=="E") {
                ++lifeCases;report.Case();
                services.ped=r.I32(cursor++);const bool present=r.At(cursor++)!=0;
                services.fail=r.I32(cursor++);const auto phase=r.I32(cursor++);const auto order=r.I32(cursor++);const auto slot=r.I32(cursor++);
                const auto age=r.I32(cursor++);const bool persistent=r.At(cursor++)!=0;
                auto& base=services.payload[0];base.alive=true;base.age=r.I32(cursor++);base.persistent=r.At(cursor++)!=0;
                base.drowned=r.At(cursor++)!=0;base.deathTime=r.I32(cursor++);
                sa::PedGroups groups;if (slot<8) { groups.groups[0].members[static_cast<std::size_t>(slot)]=services.ped; }
                auto event=std::make_unique<sa::GroupEvent>(services,present ? services.ped : -1,1);
                const auto active=[&]{ actual.push_back(static_cast<std::int64_t>(services.refs.size())); };
                Snapshot(actual,event.get());active();event->timeActive=age;event->persistent=persistent;
                if (phase==1) { services.Forget(); }
                Snapshot(actual,event.get());active();Queries(actual,event.get(),groups,services.ped);
                auto clone=event->Clone();actual.push_back(clone!=nullptr);
                Snapshot(actual,event.get());Snapshot(actual,clone.get());active();Payloads(actual,services);Queries(actual,clone.get(),groups,services.ped);
                if (phase==2) { services.Forget(); }
                Snapshot(actual,event.get());Snapshot(actual,clone.get());active();Queries(actual,event.get(),groups,services.ped);Queries(actual,clone.get(),groups,services.ped);
                if (order) { event.reset();active();clone.reset();active(); }
                else { clone.reset();active();event.reset();active(); }
                Payloads(actual,services);actual.push_back(static_cast<std::int64_t>(services.trace.size()));
                actual.insert(actual.end(),services.trace.begin(),services.trace.end());
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (lifeCases!=512 || priorityCases!=100) { throw std::runtime_error("incomplete fixture: expected 512 E and 100 P"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"group_event_comparison: %s\n",e.what());return 1; }
}
