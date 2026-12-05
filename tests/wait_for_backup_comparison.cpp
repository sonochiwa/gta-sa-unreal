#include "OracleFixture.h"
#include "WaitForBackup.h"
#include <array>
#include <exception>
#include <vector>
using namespace sa;
namespace {
using Values=std::vector<std::int64_t>;
struct Harness {
    WaitForBackupTask task{},clone{};
    BackupWaitActor actor{};
    BackupWaitInputs input{};
    std::array<BackupWaitPed,4> peds{};
    CrtRandom random;
    WaitForBackupServices services;
    Values events;
    bool success=true,mutate=false,clearRegister=false,clearCleanup=false;
    static Values State(const WaitForBackupTask& t) {
        return {t.parent,t.subTask,t.aggressor,t.backup,oracle::BitsOfFloat(t.waitDistance),
            t.timer.start,t.timer.duration,t.timer.active,t.timer.stopped};
    }
    void Append(Values& to,const Values& from) { to.insert(to.end(),from.begin(),from.end()); }
    Values ActorState() const {
        return {actor.vehicle,oracle::BitsOfFloat(actor.aimingRotation),random.State(),
            oracle::BitsOfFloat(input.headingRate),oracle::BitsOfFloat(input.headingTolerance)};
    }
    void Allocation(std::int32_t size) {
        events.insert(events.end(),{3,size});Append(events,State(task));Append(events,ActorState());
        if (mutate) { task.aggressor=0;actor.vehicle=5;input.headingRate=1.25f;input.headingTolerance=0.03f; }
    }
    Harness() {
        const auto reference=[this](WaitForBackupTask& t,bool backup,bool cleanup) {
            auto& target=backup?t.backup:t.aggressor;
            events.insert(events.end(),{cleanup?2:1,&t==&clone,backup,target});Append(events,State(t));
            if (cleanup?clearCleanup:clearRegister) { target=0;t.backup=0; }
        };
        services.registerReference=[reference](auto& t,bool b) { reference(t,b,false); };
        services.unregisterReference=[reference](auto& t,bool b) { reference(t,b,true); };
        services.destroyChild=[this](auto& t) { events.push_back(4);Append(events,State(t)); };
        services.allocateTask=[this]() { Allocation(36);return success?&clone:nullptr; };
        services.ped=[this](std::uint32_t handle)->const BackupWaitPed& { return peds.at(handle); };
        services.allocateChild=[this](BackupWaitChild kind) {
            const std::int32_t size=kind==BackupWaitChild::LeaveCar?52:kind==BackupWaitChild::GunControl?60:24;
            Allocation(size);return success?9u:0u;
        };
        services.initializeChild=[this](std::uint32_t child,const BackupWaitChildRequest& r) {
            if (child!=9) { throw std::logic_error("unexpected child handle"); }
            const std::int32_t type=r.kind==BackupWaitChild::Pause?202:r.kind==BackupWaitChild::LeaveCar?704:
                r.kind==BackupWaitChild::Heading?902:1020;
            events.insert(events.end(),{5,type,r.target,r.duration,oracle::BitsOfFloat(r.heading),
                oracle::BitsOfFloat(r.headingRate),oracle::BitsOfFloat(r.headingTolerance),r.door,r.delay,
                r.sensible,r.force,r.firingTask,r.burstLength});
            if (r.target) { events.insert(events.end(),{6,type,r.target}); }
        };
    }
};
Values Run(const oracle::Record& r) {
    Harness h;std::size_t p=0;
    const auto u=[&]() { return r.U32(p++); };
    const auto i=[&]() { return r.I32(p++); };
    const auto f=[&]() { return r.F32(p++); };
    Values out;
    if (r.tag=="L") {
        const auto aggressor=u(),backup=u();const float distance=f();
        const auto parent=u(),child=u(),start=u(),duration=u();const bool active=u()!=0,stopped=u()!=0;
        h.clearRegister=u()!=0;h.clearCleanup=u()!=0;h.success=u()!=0;
        InitializeWaitForBackup(h.task,aggressor,backup,distance,h.services);
        out=Harness::State(h.task);out.push_back(WaitForBackupType());
        h.task.parent=parent;h.task.subTask=child;h.task.timer={start,duration,active,stopped};
        out.push_back(ControlWaitForBackup(h.task));
        auto* clone=CloneWaitForBackup(h.task,h.services);
        out.push_back(clone!=nullptr);h.Append(out,clone?Harness::State(*clone):Values(9));
        if (clone) { DestroyWaitForBackup(*clone,h.services); }
        DestroyWaitForBackup(h.task,h.services);
        h.Append(out,Harness::State(h.task));h.Append(out,clone?Harness::State(*clone):Values(9));
    } else if (r.tag=="S") {
        const auto op=u();const auto type=i();h.task.aggressor=u();h.task.backup=u();h.task.waitDistance=f();
        h.actor.vehicle=u();h.actor.inVehicle=u()!=0;h.task.parent=u();h.task.subTask=u();
        h.task.timer.start=u();h.task.timer.duration=u();h.task.timer.active=u()!=0;h.task.timer.stopped=u()!=0;
        h.input.now=u();h.actor.weaponFireType=i();h.peds[2].state=i();h.success=u()!=0;h.mutate=u()!=0;h.random.Seed(u());
        h.actor.position={f(),f(),f()};h.peds[1].position={f(),f(),f()};h.peds[2].position={f(),f(),f()};
        h.actor.aimingRotation=f();h.input.headingRate=f();h.input.headingTolerance=f();u(); // matrix layout is host-side
        std::uint32_t child{};
        if (op==0) { child=CreateWaitForBackupChild(h.task,type,h.actor,h.input,h.random,h.services); }
        else if (op==1) { child=FirstWaitForBackup(h.task,h.actor,h.input,h.random,h.services); }
        else { child=NextWaitForBackup(h.task,type,h.actor,h.input,h.random,h.services); }
        out.push_back(child);h.Append(out,Harness::State(h.task));h.Append(out,h.ActorState());
    } else { throw std::logic_error("unknown case"); }
    out.push_back(static_cast<std::int64_t>(h.events.size()));h.Append(out,h.events);
    // Compare every result and the entire ordered service trace, including state at callbacks.
    Values expected(r.values.begin()+static_cast<std::ptrdiff_t>(p),r.values.end());
    if (out!=expected) {
        std::printf("line %zu: inputs %zu, output size %zu, expected %zu\n",r.line,p,out.size(),expected.size());
    }
    return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        oracle::Mismatches check("wait_for_backup");
        for (const auto& r:oracle::ReadFixture(argv[1])) {
            check.Case();const auto result=Run(r);const std::size_t offset=r.tag=="L"?12:32;
            check.Check(r,"result count",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(result.size()));
            for (std::size_t j=0;j<result.size() && offset+j<r.values.size();++j) {
                check.Check(r,("output "+std::to_string(j)).c_str(),r.At(offset+j),result[j]);
            }
        }
        return check.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 2; }
}
