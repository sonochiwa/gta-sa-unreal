#include "OracleFixture.h"
#include "UseEffectTask.h"
#include <array>
#include <exception>
#include <vector>
using namespace sa;
namespace {
using Values=std::vector<std::int64_t>;
struct Harness {
    UseEffectTask task{},clone{};
    UseEffectTask* owner=&task;
    UseEffectServices services;
    std::array<UseEffectPed,4> peds{};
    std::array<Vector3,2> points{};
    WantedState wanted;
    Values events;
    bool capture=true,clearRegister=false,clearClean=false,success=true,accept=true;
    bool registered=false,registeredB=false,validEffect=true,taskPresent=true;
    std::uint32_t managerEffect=1,managerEntity=0,backendTask=7;
    std::int32_t childType=915,eventType=2;
    std::uint32_t collision=2,mutation=0,wantedCalls=0;
    static Values State(const UseEffectTask& t) { return {t.parent,t.subTask,t.effect,t.entity,t.attractor,t.ped,t.moveState,t.abort}; }
    void Append(Values& to,const Values& v) { to.insert(to.end(),v.begin(),v.end()); }
    void Event(Values v,const UseEffectTask& t) { Append(events,v);Append(events,State(t)); }
    void Allocate(std::int32_t size) {
        Event({12,size},*owner);
        if (mutation&32) { task.effect=3;task.entity=0; }
    }
    Harness() {
        const auto ref=[this](UseEffectTask& t,bool ped,bool clean) {
            auto& handle=ped?t.ped:t.entity;
            if (capture) { Event({clean?2:1,&t==&clone,ped,handle},t); }
            if (clean?clearClean:clearRegister) { handle=0; }
        };
        services.registerReference=[ref](auto& t,bool p) { ref(t,p,false); };
        services.cleanReference=[ref](auto& t,bool p) { ref(t,p,true); };
        services.allocateTask=[this]() { Allocate(36);return success?&clone:nullptr; };
        services.createNoneTask=[this]() { Allocate(8);return success?10u:0u; };
        services.destroyChild=[this](auto& t) { Event({13,t.subTask},t); };
        services.deregisterPed=[this](std::uint32_t ped,std::uint32_t attractor) {
            Event({3,ped,attractor},*owner);
            if (mutation&1) { task.entity=0;task.attractor=9;task.ped=2; }
            if (ped==1 && attractor==8 && registered) { registered=false;backendTask=0; }
        };
        services.registerPed=[this](std::uint32_t ped,std::uint32_t effect,std::uint32_t entity,std::int32_t move) {
            Event({4,ped,effect,entity,move},task);
            if (mutation&2) { task.attractor=9;task.ped=0; }
            // A pre-existing seat and synthetic model without non-scripted active effects.
            // Its original manager bodies execute in the oracle; this adapter supplies the
            // corresponding backend response while the test checks the wrapper's protocol.
            if ((effect!=1 && effect!=3) || !validEffect || effect!=managerEffect || entity!=managerEntity || registered) { return 0u; }
            registered=true;backendTask=success?11u:0u;return 8u;
        };
        services.relevantAttractor=[this](std::uint32_t ped,std::uint32_t effect,std::uint32_t entity) {
            Event({5,ped,effect,entity},task);
            if (mutation&4) { task.attractor=9; }
            return ped==1 && registered && effect==managerEffect && entity==managerEntity?8u:0u;
        };
        services.taskForPed=[this](std::uint32_t attractor,std::uint32_t ped) {
            Event({6,attractor,ped},task);
            if (ped!=1) { return 0u; }
            return attractor==8?(registered?backendTask:0u):attractor==9 && registeredB && taskPresent?7u:0u;
        };
        services.scriptedEffectIndex=[this](std::uint32_t effect) {
            Event({7,effect},task);return effect==1?0:effect==3?63:-1;
        };
        services.abortChild=[this](std::uint32_t child,std::uint32_t ped,std::int32_t priority,std::uint32_t event) {
            Event({9,child,ped,priority,event!=0},task);if (mutation&8) { task.subTask=12; }return accept;
        };
        services.childType=[this](std::uint32_t child) { Event({10,child},task);return childType; };
        services.attractPosition=[this](std::uint32_t child)->const Vector3& { return points.at(child==12?1:0); };
        services.eventType=[this](std::uint32_t) { Event({11},task);if (mutation&16) { task.subTask=12; }return eventType; };
        services.collisionPed=[this](std::uint32_t) { return collision; };
        services.ped=[this](std::uint32_t handle)->const UseEffectPed& { return peds.at(handle); };
        services.wanted=[this]()->WantedState& { Event({8,++wantedCalls},task);return wanted; };
    }
};
struct Result { Values output;std::size_t inputs{}; };
Result Run(const oracle::Record& r) {
    Harness h;Values out;std::size_t p=0;
    const auto u=[&]() { return r.U32(p++); };
    const auto i=[&]() { return r.I32(p++); };
    const auto f=[&]() { return r.F32(p++); };
    const auto vector=[&]() { return Vector3{f(),f(),f()}; };
    if (r.tag=="L") {
        const auto effect=u(),entity=u();h.clearRegister=u()!=0;h.clearClean=u()!=0;h.success=u()!=0;h.mutation=u();
        const auto parent=u(),sub=u(),attr=u(),ped=u();const auto move=i(),ab=i();h.registered=u()!=0;
        InitializeUseEffect(h.task,effect,entity,h.services);out=Harness::State(h.task);out.push_back(UseEffectType());
        h.task.parent=parent;h.task.subTask=sub;h.task.attractor=attr;h.task.ped=ped;h.task.moveState=move;h.task.abort=static_cast<std::uint8_t>(ab);
        auto* clone=CloneUseEffect(h.task,h.services);out.push_back(clone!=nullptr);h.Append(out,clone?Harness::State(*clone):Values(8));
        if (clone) { h.owner=clone;DestroyUseEffect(*clone,h.services); }
        h.owner=&h.task;DestroyUseEffect(h.task,h.services);
        h.Append(out,Harness::State(h.task));h.Append(out,clone?Harness::State(*clone):Values(8));
    } else if (r.tag=="S") {
        const auto op=u(),effect=u(),entity=u();h.registered=u()!=0;h.registeredB=h.registered;h.taskPresent=u()!=0;
        h.backendTask=h.taskPresent?7:0;h.validEffect=u()!=0;const bool mismatch=u()!=0;
        h.managerEffect=mismatch?2:effect;h.managerEntity=entity;h.clearRegister=u()!=0;h.clearClean=u()!=0;
        h.success=u()!=0;h.accept=u()!=0;h.mutation=u();h.childType=i();h.eventType=i();
        const auto parent=u(),sub=u(),attr=u(),ped=u();const auto move=i(),ab=i(),priority=i();const auto event=u();h.collision=u();
        h.peds[1].type=i();h.wanted.wantedLevel=i();h.wanted.policeBackOff=u()!=0;h.wanted.maxCopsInPursuit=static_cast<std::uint8_t>(u());
        const auto otherMove=i();h.peds[1].moveState=otherMove;h.peds[2].moveState=otherMove;u();const bool overrideFirst=u()!=0;
        h.points[0]=vector();h.points[1]={h.points[0].x+5.f,h.points[0].y-5.f,h.points[0].z};
        h.peds[1].position=vector();h.peds[2].position=vector();
        h.capture=false;InitializeUseEffect(h.task,effect,entity,h.services);h.capture=true;
        h.task.parent=parent;h.task.subTask=sub;h.task.attractor=attr;h.task.ped=ped;h.task.moveState=move;h.task.abort=static_cast<std::uint8_t>(ab);
        if (overrideFirst) { h.services.firstSubTask=[&](auto& task,std::uint32_t actor) { h.Event({14,actor},task);return 10u; }; }
        std::uint32_t result{};
        if (op==0) { result=MakeUseEffectAbortable(h.task,1,priority,event,h.services); }
        else if (op==1) { result=NextUseEffect(h.task,1,h.services); }
        else if (op==2) { result=FirstUseEffect(h.task,1,h.services); }
        else { result=ControlUseEffect(h.task,1,h.services); }
        out.push_back(result);h.Append(out,Harness::State(h.task));
    } else { throw std::logic_error("unknown case"); }
    out.push_back(static_cast<std::int64_t>(h.events.size()));h.Append(out,h.events);return {out,p};
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        oracle::Mismatches check("use_effect_task");
        for (const auto& r:oracle::ReadFixture(argv[1])) {
            check.Case();const auto result=Run(r);
            check.Check(r,"result count",static_cast<std::int64_t>(r.values.size()-result.inputs),static_cast<std::int64_t>(result.output.size()));
            for (std::size_t j=0;j<result.output.size() && result.inputs+j<r.values.size();++j) {
                check.Check(r,("output "+std::to_string(j)).c_str(),r.At(result.inputs+j),result.output[j]);
            }
        }
        return check.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 2; }
}
