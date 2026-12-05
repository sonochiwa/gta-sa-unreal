#include "DangerDeathEvents.h"
#include "OracleFixture.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct References:sa::DangerEventReferences {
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
void Partner(Values& out,const sa::CreatePartnerTaskEvent& event) {
    out.insert(out.end(),{event.timeActive,event.persistent,event.type(),event.partner(),event.isLeader(),sa::oracle::BitsOfFloat(event.meetDistance())});
}
void Death(Values& out,const sa::DeathEventRecord& event) { out.insert(out.end(),{event.timeActive,event.persistent,event.drowned,event.timeOfDeath}); }
bool Alive(std::int32_t state) { return state!=54 && state!=55; }
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("danger_death_events");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            ++cases;report.Case();std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };const auto i=[&] { return r.I32(next++); };
            const auto vector=[&] { const sa::Vector3 v{r.F32(next++),r.F32(next++),r.F32(next++)};return v; };
            if(r.tag=="R") {
                const auto present=u();sa::DangerEntityView view;view.type=static_cast<std::uint8_t>(u());view.driver=u();view.driverType=static_cast<std::uint8_t>(u());
                const auto ownVehicle=u();const auto state=i();const auto leaderPresent=u(),lost=u();const auto radius=r.F32(next++);
                view.position=vector();const auto position=vector(),leaderPosition=vector();References refs;
                auto event=std::make_unique<sa::DangerEvent>(refs,present?1u:0u,radius);refs.slots[&event->entity()]=0;const auto& response=event->response;
                actual.insert(actual.end(),{response.timeActive,response.persistent,response.witnessedFirstHand,response.task,response.facialTask,event->entity(),sa::oracle::BitsOfFloat(event->radius())});
                if(lost) { refs.Resolve(1); }
                actual.insert(actual.end(),{event->GetSourceEntity(view),event->AffectsPed(view,position,ownVehicle,Alive(state)),
                    event->AffectsPedGroup(view,leaderPresent?std::optional<sa::Vector3>{leaderPosition}:std::nullopt),event->entity()});
                event.reset();refs.Active(actual);refs.Trace(actual);
            } else if(r.tag=="P") {
                const auto ped=u(),allow=u(),lost=u(),phase=u(),order=u();const auto type=i();const auto isLeader=static_cast<std::uint8_t>(u());
                const auto meet=r.F32(next++);const auto time=i();const auto persistent=static_cast<std::uint8_t>(u());References refs;
                auto source=std::make_unique<sa::CreatePartnerTaskEvent>(refs,type,ped,isLeader,meet);refs.slots[&source->partner()]=0;Partner(actual,*source);
                source->timeActive=time;source->persistent=persistent;if(phase==1 && lost) { refs.Resolve(lost); }
                actual.insert(actual.end(),{source->GetEventType(),source->GetLifeTime(),source->GetEventPriority(),source->AffectsPed()});
                int attempts=0;
                auto clone=source->Clone([&](sa::DangerEventReferences& registry,std::int32_t t,std::uint32_t p,std::uint8_t leader,float distance)->std::unique_ptr<sa::CreatePartnerTaskEvent> {
                    ++attempts;return allow?std::make_unique<sa::CreatePartnerTaskEvent>(registry,t,p,leader,distance):nullptr;
                });
                actual.push_back(clone!=nullptr);
                if(clone) {
                    refs.slots[&clone->partner()]=1;Partner(actual,*clone);References separate;
                    sa::CreatePartnerTaskEvent normalSource(separate,type,source->partner(),isLeader,meet);normalSource.timeActive=time;normalSource.persistent=persistent;
                    const auto normal=normalSource.Clone();report.Check(r,"default allocation",1,normal!=nullptr);
                    if(normal) {
                        Values expected,got;Partner(expected,*clone);Partner(got,*normal);
                        for(std::size_t n=0;n<expected.size();++n) { report.Check(r,"default clone",expected[n],got[n]); }
                    }
                }
                if(phase==2 && lost) { refs.Resolve(lost); }Partner(actual,*source);if(clone) { Partner(actual,*clone); }refs.Active(actual);
                if(order) { source.reset();refs.Active(actual);clone.reset();refs.Active(actual); }
                else { clone.reset();refs.Active(actual);source.reset();refs.Active(actual); }
                actual.push_back(attempts);refs.Trace(actual);
            } else if(r.tag=="D") {
                const auto drowned=static_cast<std::uint8_t>(u());const auto now=u(),allow=u();const auto time=i();const auto persistent=static_cast<std::uint8_t>(u());
                auto source=sa::MakeDeathEvent(drowned,now);Death(actual,source);source.timeActive=time;source.persistent=persistent;
                actual.insert(actual.end(),{sa::DeathEventType(),sa::DeathEventLifeTime(),sa::DeathEventPriority(),sa::DeathEventAffectsPed()});
                const auto clone=sa::CloneDeathEvent(source,allow!=0);actual.push_back(clone.has_value());if(clone) { Death(actual,*clone); }Death(actual,source);
            } else { report.Unknown(r);continue; }
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"danger_death_events: %s\n",e.what());return 1; }
}
