#include "DeadPedEvent.h"
#include "OracleFixture.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct References:sa::DeadPedReferences {
    struct Call { int op;const std::uint32_t* field;std::uint32_t value; };
    std::vector<Call> calls;
    std::map<std::uint32_t*,std::uint32_t> live;
    std::map<const std::uint32_t*,int> slots;
    void Register(std::uint32_t& field) override { calls.push_back({1,&field,field});live[&field]=field; }
    void CleanUp(std::uint32_t& field) override { calls.push_back({2,&field,field});live.erase(&field); }
    void Resolve(std::uint32_t entity) {
        for(auto it=live.begin();it!=live.end();) {
            if(it->second==entity) { *it->first=0;it=live.erase(it); }else { ++it; }
        }
    }
    void Active(Values& out) {
        for(std::uint32_t h=1;h<=2;++h) {
            out.push_back(std::count_if(live.begin(),live.end(),[&](const auto& entry) { return entry.second==h; }));
        }
    }
    void Trace(Values& out) {
        out.push_back(static_cast<std::int64_t>(calls.size()*4));
        for(const auto& call:calls) { out.insert(out.end(),{call.op,call.value,slots.at(call.field),call.value}); }
    }
};
void Snapshot(Values& out,const sa::DeadPedEvent& event) {
    const auto& r=event.response;
    out.insert(out.end(),{r.timeActive,r.persistent,r.witnessedFirstHand,r.task,r.facialTask,event.deadPed(),event.drowned(),event.timeOfDeath()});
}
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("dead_ped_event");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            ++cases;report.Case();std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };const auto i=[&] { return r.I32(next++); };
            const auto vector=[&] { const sa::Vector3 v{r.F32(next++),r.F32(next++),r.F32(next++)};return v; };
            if(r.tag!="C") { report.Unknown(r);continue; }
            const auto present=u();sa::DeadPedObserver observer;observer.handle=u();const auto state=i();const auto lookMode=u();
            observer.alive=state!=54 && state!=55;observer.looking=lookMode>=2;
            observer.lookAtEntity=std::array<std::uint32_t,5>{1,1,0,2,1}.at(lookMode);
            sa::DeadPedSubject subject;subject.inWater=u()!=0;subject.killedByStealth=u()!=0;
            const auto drowned=static_cast<std::uint8_t>(u());const auto timeOfDeath=i();const auto allow=u(),lost=u(),phase=u(),order=u();
            sa::DeadPedResponse response;response.timeActive=i();response.persistent=static_cast<std::uint8_t>(u());response.witnessedFirstHand=static_cast<std::uint8_t>(u());
            response.task=static_cast<std::int16_t>(i());response.facialTask=static_cast<std::int16_t>(i());
            subject.position=vector();observer.position=vector();observer.forward=vector();References refs;
            auto source=std::make_unique<sa::DeadPedEvent>(refs,present?1u:0u,drowned,timeOfDeath);refs.slots[&source->deadPed()]=0;Snapshot(actual,*source);source->response=response;
            actual.insert(actual.end(),{source->GetEventType(),source->GetLifeTime(),source->GetSourceEntity(),sa::oracle::BitsOfFloat(source->GetLocalSoundLevel()),
                source->GetEventPriority(),source->AffectsPed(observer,subject)});
            if(phase==1 && lost) { refs.Resolve(lost); }
            int attempts=0;
            auto clone=source->CloneEditable([&](sa::DeadPedReferences& registry,std::uint32_t ped,std::uint8_t d,std::int32_t time)->std::unique_ptr<sa::DeadPedEvent> {
                ++attempts;return allow?std::make_unique<sa::DeadPedEvent>(registry,ped,d,time):nullptr;
            });
            actual.push_back(clone!=nullptr);
            if(clone) {
                refs.slots[&clone->deadPed()]=1;Snapshot(actual,*clone);actual.push_back(clone->AffectsPed(observer,subject));References separate;
                sa::DeadPedEvent normalSource(separate,source->deadPed(),drowned,timeOfDeath);normalSource.response=response;
                const auto normal=normalSource.CloneEditable();report.Check(r,"default allocation",1,normal!=nullptr);
                if(normal) {
                    Values expected,got;Snapshot(expected,*clone);Snapshot(got,*normal);
                    for(std::size_t n=0;n<expected.size();++n) { report.Check(r,"default clone",expected[n],got[n]); }
                }
            }
            if(phase==2 && lost) { refs.Resolve(lost); }Snapshot(actual,*source);if(clone) { Snapshot(actual,*clone); }refs.Active(actual);
            if(order) { source.reset();refs.Active(actual);clone.reset();refs.Active(actual); }
            else { clone.reset();refs.Active(actual);source.reset();refs.Active(actual); }
            actual.push_back(attempts);refs.Trace(actual);
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"dead_ped_event: %s\n",e.what());return 1; }
}
