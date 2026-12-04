#include "PedContextEvents.h"
#include "OracleFixture.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct References:sa::PedContextReferences {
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
void Response(Values& out,const sa::PedContextResponse& response) {
    out.insert(out.end(),{response.timeActive,response.persistent,response.witnessedFirstHand,response.task,response.facialTask});
}
void Dragged(Values& out,const sa::DraggedOutCarEvent& event) {
    Response(out,event.response);out.insert(out.end(),{event.vehicle(),event.draggingPed(),event.wasDriver()});
}
void Fire(Values& out,const sa::FireNearbyEvent& event) {
    Response(out,event.response);
    out.insert(out.end(),{sa::oracle::BitsOfFloat(event.position.x),sa::oracle::BitsOfFloat(event.position.y),sa::oracle::BitsOfFloat(event.position.z)});
}
bool Alive(std::int32_t state) { return state!=54 && state!=55; }
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("ped_context_events");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            ++cases;report.Case();std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };const auto i=[&] { return r.I32(next++); };
            const auto mutation=[&] {
                sa::PedContextResponse response;response.timeActive=i();response.persistent=static_cast<std::uint8_t>(u());
                response.witnessedFirstHand=static_cast<std::uint8_t>(u());response.task=static_cast<std::int16_t>(i());response.facialTask=static_cast<std::int16_t>(i());return response;
            };
            if(r.tag=="D") {
                const auto vehicle=u(),dragging=u();const auto driver=static_cast<std::uint8_t>(u());const auto allow=u(),lost=u(),phase=u(),order=u();
                const auto state=i();const auto leader=u(),player=u();const auto response=mutation();References refs;
                auto source=std::make_unique<sa::DraggedOutCarEvent>(refs,vehicle,dragging,driver);
                refs.slots[&source->vehicle()]=0;refs.slots[&source->draggingPed()]=1;Dragged(actual,*source);source->response=response;
                if(phase==1 && lost) { refs.Resolve(lost); }
                actual.insert(actual.end(),{source->GetEventType(),source->GetLifeTime(),source->GetSourceEntity(),sa::oracle::BitsOfFloat(source->GetLocalSoundLevel()),
                    source->AffectsPed(Alive(state)),source->AffectsPedGroup(leader,player),sa::DraggedOutCarEventPriority()});
                int attempts=0;
                auto clone=source->CloneEditable([&](sa::PedContextReferences& registry,std::uint32_t v,std::uint32_t p,std::uint8_t d)->std::unique_ptr<sa::DraggedOutCarEvent> {
                    ++attempts;return allow?std::make_unique<sa::DraggedOutCarEvent>(registry,v,p,d):nullptr;
                });
                actual.push_back(clone!=nullptr);
                if(clone) {
                    refs.slots[&clone->vehicle()]=2;refs.slots[&clone->draggingPed()]=3;Dragged(actual,*clone);
                    References separate;
                    sa::DraggedOutCarEvent defaultSource(separate,source->vehicle(),source->draggingPed(),source->wasDriver());defaultSource.response=response;
                    const auto normal=defaultSource.CloneEditable();report.Check(r,"default allocation",1,normal!=nullptr);
                    if(normal) {
                        Values expected,got;Dragged(expected,*clone);Dragged(got,*normal);
                        for(std::size_t n=0;n<expected.size();++n) { report.Check(r,"default clone",expected[n],got[n]); }
                    }
                }
                if(phase==2 && lost) { refs.Resolve(lost); }
                Dragged(actual,*source);if(clone) { Dragged(actual,*clone); }refs.Active(actual);
                if(order) { source.reset();refs.Active(actual);clone.reset();refs.Active(actual); }
                else { clone.reset();refs.Active(actual);source.reset();refs.Active(actual); }
                actual.push_back(attempts);refs.Trace(actual);
            } else if(r.tag=="N") {
                const auto ped=u(),lost=u();References refs;auto event=std::make_unique<sa::DontJoinPlayerGroupEvent>(refs,ped);
                refs.slots[&event->ped()]=0;actual.insert(actual.end(),{event->timeActive,event->persistent,event->ped()});
                if(lost && ped) { refs.Resolve(ped); }actual.push_back(event->ped());event.reset();refs.Active(actual);refs.Trace(actual);
            } else if(r.tag=="F") {
                const auto state=i();const auto active=u(),allow=u();
                const sa::Vector3 position{r.F32(next++),r.F32(next++),r.F32(next++)};const auto response=mutation();
                auto event=sa::MakeFireNearbyEvent(position);event.response=response;
                actual.insert(actual.end(),{sa::FireNearbyEventType(),sa::FireNearbyEventLifeTime(),sa::FireNearbyEventPriority(),
                    sa::FireNearbyEventAffectsPed(Alive(state),active!=0),sa::FireNearbyEventTakesPriorityOver()});
                const auto clone=sa::CloneFireNearbyEvent(event,allow!=0);actual.push_back(clone.has_value());if(clone) { Fire(actual,*clone); }Fire(actual,event);
            } else if(r.tag=="E") {
                const auto state=i(),pedType=i();const auto present=u();const auto model=static_cast<std::int16_t>(i());
                const auto step=static_cast<std::uint16_t>(u()),step8=static_cast<std::uint16_t>(u());
                actual.push_back(sa::EscalatorEventAffectsPed(Alive(state),pedType==0 || pedType==1,present?std::optional<std::int16_t>{model}:std::nullopt,step,step8));
            } else { report.Unknown(r);continue; }
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"ped_context_events: %s\n",e.what());return 1; }
}
