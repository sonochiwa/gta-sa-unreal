#include "PedDirectiveEvents.h"
#include "OracleFixture.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct References:sa::PedDirectiveReferences {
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
void Basic(Values& out,const sa::PedDirectiveEvent& event) { out.insert(out.end(),{event.timeActive,event.persistent,event.ped()}); }
void Metadata(Values& out,const sa::PedDirectiveEvent& event) { out.insert(out.end(),{event.GetEventType(),event.GetLifeTime(),event.GetEventPriority()}); }
bool Alive(std::int32_t state) { return state!=54 && state!=55; }
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("ped_directive_events");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            ++cases;report.Case();std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };const auto i=[&] { return r.I32(next++); };
            if(r.tag=="D") {
                const auto kind=static_cast<sa::PedDirectiveKind>(u());const auto ped=u(),allow=u(),lost=u(),phase=u(),order=u();
                const auto time=i();const auto persistent=static_cast<std::uint8_t>(u());const auto state=i();References refs;
                auto source=std::make_unique<sa::PedDirectiveEvent>(refs,kind,ped);refs.slots[&source->ped()]=0;Basic(actual,*source);
                source->timeActive=time;source->persistent=persistent;
                if(phase==1 && lost) { refs.Resolve(lost); }Metadata(actual,*source);actual.push_back(source->AffectsPed(Alive(state)));
                int attempts=0;
                auto clone=source->Clone([&](sa::PedDirectiveReferences& registry,sa::PedDirectiveKind k,std::uint32_t p)->std::unique_ptr<sa::PedDirectiveEvent> {
                    ++attempts;return allow?std::make_unique<sa::PedDirectiveEvent>(registry,k,p):nullptr;
                });
                actual.push_back(clone!=nullptr);
                if(clone) {
                    refs.slots[&clone->ped()]=1;Basic(actual,*clone);Metadata(actual,*clone);
                    References separate;sa::PedDirectiveEvent defaultSource(separate,kind,source->ped());defaultSource.timeActive=time;defaultSource.persistent=persistent;
                    const auto normal=defaultSource.Clone();report.Check(r,"default allocation",1,normal!=nullptr);
                    if(normal) {
                        Values expected,got;Basic(expected,*clone);Metadata(expected,*clone);Basic(got,*normal);Metadata(got,*normal);
                        for(std::size_t n=0;n<expected.size();++n) { report.Check(r,"default clone",expected[n],got[n]); }
                    }
                }
                if(phase==2 && lost) { refs.Resolve(lost); }Basic(actual,*source);if(clone) { Basic(actual,*clone); }refs.Active(actual);
                if(order) { source.reset();refs.Active(actual);clone.reset();refs.Active(actual); }
                else { clone.reset();refs.Active(actual);source.reset();refs.Active(actual); }
                actual.push_back(attempts);refs.Trace(actual);
            } else if(r.tag=="G") {
                const auto ped=u(),lost=u();const auto command=i();sa::PlayerCommandGroupAreas group;
                group.leaderPresent=u()!=0;const auto leaderType=i();group.leaderIsPlayer=leaderType==0 || leaderType==1;group.leaderArea=static_cast<std::uint8_t>(u());
                for(auto& area:group.followerAreas) { const auto value=i();if(value>=0) { area=static_cast<std::uint8_t>(value); } }
                References refs;auto event=std::make_unique<sa::PlayerGroupCommandEvent>(refs,command,ped);refs.slots[&event->ped()]=0;
                const auto& response=event->response;
                actual.insert(actual.end(),{response.timeActive,response.persistent,response.witnessedFirstHand,response.task,response.facialTask,event->command(),event->ped(),event->AffectsPedGroup(group)});
                if(lost && ped) { refs.Resolve(ped); }actual.push_back(event->ped());event.reset();refs.Active(actual);refs.Trace(actual);
            } else if(r.tag=="C") {
                const auto ped=u(),lost=u(),piece=u();const auto impulse=r.F32(next++);
                const sa::Vector3 normal{r.F32(next++),r.F32(next++),r.F32(next++)},position{r.F32(next++),r.F32(next++),r.F32(next++)};
                const auto move=i(),otherMove=i();References refs;
                auto event=std::make_unique<sa::PlayerPedCollisionEvent>(refs,static_cast<std::uint16_t>(piece),impulse,ped,normal,position,move,otherMove);
                refs.slots[&event->otherPed()]=0;const auto& data=event->data();
                actual.insert(actual.end(),{event->timeActive,event->persistent,data.pieceType,sa::oracle::BitsOfFloat(data.impulse),event->otherPed(),
                    sa::oracle::BitsOfFloat(data.normal.x),sa::oracle::BitsOfFloat(data.normal.y),sa::oracle::BitsOfFloat(data.normal.z),
                    sa::oracle::BitsOfFloat(data.position.x),sa::oracle::BitsOfFloat(data.position.y),sa::oracle::BitsOfFloat(data.position.z),data.moveState,data.otherMoveState});
                if(lost && ped) { refs.Resolve(ped); }actual.push_back(event->otherPed());event.reset();refs.Active(actual);refs.Trace(actual);
            } else { report.Unknown(r);continue; }
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"ped_directive_events: %s\n",e.what());return 1; }
}
