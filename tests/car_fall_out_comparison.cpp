#include "OracleFixture.h"
#include "CarFallOut.h"
#include <array>
#include <exception>
#include <vector>
using namespace sa;
namespace {
using Values=std::vector<std::int64_t>;
struct Harness {
    AnimBlendHierarchy hierarchy;
    AnimBlendClump clump;
    AnimBlendAssociation idle{std::span<const int>{},hierarchy};
    std::array<AnimBlendAssociation*,3> anims{};
    std::array<CarFallOutVehicle,2> vehicles{};
    CarFallOutTask task{},clone{};
    CarFallOutServices services;
    Values events;
    bool clearRegister{},clearClean{},success=true,inside{};
    std::uint32_t mutation{},returnAnim=1;
    std::int32_t motionGroup{};
    Harness() {
        for (auto& anim:anims) { anim=&clump.associations.emplace_back(std::span<const int>{},hierarchy); }
        services.registerReference=[this](auto& t) { Event({2,&t==&clone},t);if (clearRegister) { t.vehicle=0; } };
        services.cleanReference=[this](auto& t) { Event({3,&t==&clone},t);if (clearClean) { t.vehicle=0; } };
        services.allocateTask=[this]() {
            Event({1,28},task);if (mutation&32) { task.vehicle=2;task.door=11;task.utility=2; }return success?&clone:nullptr;
        };
        services.vehicle=[this](std::uint32_t handle)->CarFallOutVehicle& { return vehicles.at(handle-1); };
        services.clump=[this](std::uint32_t)->AnimBlendClump& { return clump; };
        services.motionGroup=[this](std::uint32_t) { return motionGroup; };
        services.inVehicle=[this](std::uint32_t) { return inside; };
        services.positionInCar=[this](std::uint32_t) {
            Event({4},task);if (mutation&1) { task.finished=1;task.vehicle=2; }
        };
        services.lineUp=[this](std::uint32_t utility,std::uint32_t,std::uint32_t vehicle,AnimBlendAssociation* anim) {
            Event({5,utility,vehicle,AnimHandle(anim)},task);if (mutation&1) { task.finished=1;task.vehicle=2; }
        };
        services.blend=[this](std::uint32_t,std::int32_t group,std::int32_t anim,float delta) {
            Event({6,group,anim,oracle::BitsOfFloat(delta)},task);Append(events,Animations());
            if (anim==3) {
                if (mutation&2) { task.vehicle=2;task.door=11;task.utility=2; }return &idle;
            }
            if (mutation&4) { task.finished=128;task.vehicle=2; }
            return anims.at(returnAnim-1);
        };
        services.openDoor=[this](std::uint32_t vehicle,std::uint32_t,std::int32_t door,std::int32_t group,std::int32_t anim,float time) {
            Event({7,vehicle,door,group,anim,oracle::BitsOfFloat(time)},task);
            if (mutation&8) { task.animation=nullptr;task.vehicle=2;task.door=9; }
            if (mutation&16) { inside=!inside; }
        };
    }
    void Append(Values& to,const Values& v) { to.insert(to.end(),v.begin(),v.end()); }
    std::int64_t AnimHandle(const AnimBlendAssociation* p) const {
        if (!p) { return 0; }
        for (std::size_t k=0;k<anims.size();++k) { if (p==anims[k]) { return static_cast<std::int64_t>(k+1); } }
        throw std::logic_error("unexpected animation pointer");
    }
    Values State(const CarFallOutTask& t) const { return {t.parent,t.vehicle,t.door,t.utility,t.finished,AnimHandle(t.animation)}; }
    Values Animations() const {
        Values values;
        for (const auto* a:anims) { values.insert(values.end(),{oracle::BitsOfFloat(a->blendAmount),oracle::BitsOfFloat(a->blendDelta),
            oracle::BitsOfFloat(a->currentTime),a->flags,static_cast<std::int32_t>(a->callbackType),static_cast<bool>(a->callback)}); }
        return values;
    }
    Values Snapshot() {
        auto values=State(task);Append(values,Animations());
        for (const auto& vehicle:vehicles) { for (auto status:vehicle.damage.doorStatus) { values.push_back(status); } }
        values.push_back(inside);return values;
    }
    void Event(Values v,const CarFallOutTask& t) { Append(events,v);Append(events,State(t)); }
};
struct Result { Values output;std::size_t inputs{}; };
Result Run(const oracle::Record& r) {
    Harness h;std::size_t p=0;Values out;
    const auto u=[&]() { return r.U32(p++); };
    const auto i=[&]() { return r.I32(p++); };
    const auto f=[&]() { return r.F32(p++); };
    const auto op=u(),vehicle=u();const auto door=i();const auto utility=u(),finished=u(),anim=u(),parent=u();const auto priority=i();
    h.clearRegister=u()!=0;h.clearClean=u()!=0;h.success=u()!=0;h.mutation=u();h.returnAnim=u();h.inside=u()!=0;h.motionGroup=i();
    for (auto& v:h.vehicles) { v.animationGroup.firstGroup=static_cast<std::uint8_t>(u());v.animationGroup.secondGroup=static_cast<std::uint8_t>(u());v.animationGroup.animationFlags=u(); }
    for (auto& v:h.vehicles) { v.baseType=i(); }
    for (auto& v:h.vehicles) { for (auto& s:v.damage.doorStatus) { s=static_cast<std::uint8_t>(u()); } }
    for (auto* a:h.anims) {
        a->blendAmount=f();a->blendDelta=f();a->currentTime=f();a->flags=static_cast<std::uint16_t>(u());
        a->callbackType=static_cast<AnimCallbackType>(u());a->callback=[](auto&) {};
    }
    if (op==0) {
        InitializeCarFallOut(h.task,vehicle,door,utility,h.services);out=h.State(h.task);out.push_back(CarFallOutType());
        h.task.parent=parent;h.task.finished=static_cast<std::uint8_t>(finished);h.task.animation=anim?h.anims.at(anim-1):nullptr;
        auto* clone=CloneCarFallOut(h.task,h.services);out.push_back(clone!=nullptr);h.Append(out,clone?h.State(*clone):Values(6));
        if (clone) { DestroyCarFallOut(*clone,h.services); }
        DestroyCarFallOut(h.task,h.services);h.Append(out,h.State(h.task));h.Append(out,clone?h.State(*clone):Values(6));h.Append(out,h.Animations());
    } else {
        h.task.parent=parent;h.task.vehicle=vehicle;h.task.door=door;h.task.utility=utility;
        h.task.finished=static_cast<std::uint8_t>(finished);h.task.animation=anim?h.anims.at(anim-1):nullptr;
        if (op==1) { const auto selected=ComputeCarFallOutAnim(h.task,h.services);out={selected.group,selected.id};h.Append(out,h.Snapshot()); }
        else if (op==2) { out.push_back(PositionCarFallOutPed(h.task,1,h.services));h.Append(out,h.Snapshot()); }
        else if (op==3) { FinishCarFallOut(h.task,h.services);out=h.Snapshot(); }
        else if (op==4) { out.push_back(AbortCarFallOut(h.task,1,priority,h.services));h.Append(out,h.Snapshot()); }
        else if (op==5) { StartCarFallOutAnim(h.task,1,h.services);out=h.Snapshot(); }
        else if (op==6) { out.push_back(ProcessCarFallOut(h.task,1,h.services));h.Append(out,h.Snapshot()); }
        else if (op==7) {
            out.push_back(ProcessCarFallOut(h.task,1,h.services));h.Append(out,h.Snapshot());auto* saved=h.anims.at(h.returnAnim-1);
            out.push_back(PositionCarFallOutPed(h.task,1,h.services));h.Append(out,h.Snapshot());
            out.push_back(ProcessCarFallOut(h.task,1,h.services));h.Append(out,h.Snapshot());
            if (!saved->callback) { throw std::logic_error("finish callback missing"); }
            saved->callback(*saved);h.Append(out,h.Snapshot());
            out.push_back(ProcessCarFallOut(h.task,1,h.services));h.Append(out,h.Snapshot());
            DestroyCarFallOut(h.task,h.services);h.Append(out,h.Snapshot());
        } else { throw std::logic_error("unknown case"); }
    }
    out.push_back(static_cast<std::int64_t>(h.events.size()));h.Append(out,h.events);return {out,p};
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        oracle::Mismatches check("car_fall_out");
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
