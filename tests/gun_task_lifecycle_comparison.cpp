#include "UseGun.h"
#include "Source/SaGameCore/Private/SimpleUtilityTasksInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;
namespace {
using Output=std::vector<std::int64_t>;
void Gun(Output& out,const UseGunTask& t) {
    out.insert(out.end(),{t.Type(),t.finished,t.inControl,t.hasMoveControl,t.hasFiredGun,t.losBlocked,
        t.firing,t.skipAim,t.nextCommand,t.lastCommand,BitsOfFloat(t.moveX),BitsOfFloat(t.moveY),
        t.hasTarget ? t.target.id:-1,BitsOfFloat(t.targetPosition.x),BitsOfFloat(t.targetPosition.y),
        BitsOfFloat(t.targetPosition.z),t.anim!=nullptr,t.weaponInfo!=nullptr,t.burstLength,t.burstShots,
        t.countDown,t.armIk,t.lookIk,t.aimImmediate});
}
void Turn(Output& out,const Turn180& t) {
    out.insert(out.end(),{t.Type(),t.parent!=nullptr,t.finished,t.anim!=nullptr});
}
void Association(Output& out,const AnimBlendAssociation& a) {
    out.insert(out.end(),{BitsOfFloat(a.blendAmount),BitsOfFloat(a.blendDelta),a.flags,
        static_cast<std::int32_t>(a.callbackType),bool(a.callback),bool(a.callback)});
}
void Atm(Output& out,const UseAtm& t,const Context& c) {
    out.insert(out.end(),{t.Type(),t.parent!=nullptr,t.group,t.animId,BitsOfFloat(t.blend),
        t.holdLastFrame,t.finished,t.anim!=nullptr,t.IsInterruptable(c)});
}
struct Host final : UseGunHost {
    UseGunTask* task{};
    std::uint32_t active{};
    Output trace;
    void Prepared() { trace.insert(trace.end(),{task->burstLength,task->burstShots,task->countDown,task->losBlocked}); }
    bool IkIsArmPointing(std::int32_t arm) override {
        trace.insert(trace.end(),{1,arm});Prepared();return (active&(1u<<arm))!=0;
    }
    void IkAbortPointArm(std::int32_t arm,std::int32_t blend) override { trace.insert(trace.end(),{2,arm,blend}); }
    bool IkIsLooking() override { trace.push_back(3);Prepared();return (active&4)!=0; }
    void IkAbortLookAt(std::int32_t blend) override { trace.insert(trace.end(),{4,blend}); }
    void PointGunInDirection(float,float,bool,float) override {}
    Vector3 BonePosition(std::int32_t) override { return {}; }
    Vector3 TransformedBonePosition(const Vector3& p,std::int32_t) override { return p; }
    void FireWeapon(const Vector3&,const Vector3&,const Vector3*) override {}
};
struct TurnServices final : Turn180Services {
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation association{std::span<const int>{},hierarchy};
    Output trace;
    TurnServices() { association.blendAmount=0.f; }
    AnimBlendAssociation* Blend(Context&,std::int32_t group,std::int32_t id,float blend) override {
        trace.insert(trace.end(),{5,group,id,BitsOfFloat(blend)});return &association;
    }
};
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("gun_task_lifecycle");
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision,surfaces);
        Context c{ped,player,nullptr,clump,anims,physics,{}};
        PedWeapons weapons;
        PedIk ik;
        UseGunPed gunPed{ped,weapons,ik,clump};
        UseGunEntity one,two;one.id=11;two.id=22;
        const auto entity=[&](std::int32_t n)->const UseGunEntity* { return n==0 ? nullptr:n==1 ? &one:&two; };
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();Output out;std::size_t offset{};
            if (r.tag=="G") {
                offset=31;
                TurnServices storage;
                WeaponInfo info;
                auto task=std::make_unique<UseGunTask>(entity(r.I32(0)),Vector3{r.F32(13),r.F32(14),r.F32(15)},
                    static_cast<std::int8_t>(r.I32(9)),static_cast<std::uint16_t>(r.U32(16)),r.I32(21)!=0);
                task->finished=r.I32(2)!=0;task->inControl=r.I32(3)!=0;task->hasMoveControl=r.I32(4)!=0;
                task->hasFiredGun=r.I32(5)!=0;task->losBlocked=r.I32(6)!=0;
                task->firing=static_cast<std::uint8_t>(r.U32(7));task->skipAim=r.I32(8)!=0;
                task->lastCommand=static_cast<std::int8_t>(r.I32(10));
                task->moveX=r.F32(11);task->moveY=r.F32(12);
                task->burstShots=static_cast<std::int16_t>(r.I32(17));task->countDown=static_cast<std::uint8_t>(r.U32(18));
                task->armIk=r.I32(19)!=0;task->lookIk=r.I32(20)!=0;
                task->anim=r.I32(29) ? &storage.association:nullptr;
                task->weaponInfo=r.I32(30) ? &info:nullptr;
                ik.flags=r.U32(27);
                Host host;host.task=task.get();host.active=r.U32(28);
                task->Reset(gunPed,host,entity(r.I32(1)),{r.F32(22),r.F32(23),r.F32(24)},
                    static_cast<std::int8_t>(r.I32(26)),static_cast<std::uint16_t>(r.U32(25)));
                Gun(out,*task);out.push_back(ik.flags);
                auto clone=task->Clone();Gun(out,*clone);
                clone.reset();task.reset();
                Association(out,storage.association);
                out.push_back(static_cast<std::int64_t>(host.trace.size()));out.insert(out.end(),host.trace.begin(),host.trace.end());
            } else if (r.tag=="T") {
                offset=4;TurnServices services;
                auto task=std::make_unique<Turn180>(services);Turn(out,*task);
                task->finished=r.I32(0)!=0;
                ComplexJump parent(0,false);task->parent=&parent;
                c.headingRateMultiplier=.25f;
                if (r.I32(1)) {
                    task->anim=&services.association;
                    task->anim->SetFinishCallback(Turn180FinishCallback{task.get()});
                }
                out.push_back(task->MakeAbortable(c,r.I32(3),nullptr));out.push_back(task->ProcessPed(c));
                Turn(out,*task);out.push_back(BitsOfFloat(c.headingRateMultiplier));
                c.headingRateMultiplier=.5f;
                out.push_back(task->ProcessPed(c));out.push_back(BitsOfFloat(c.headingRateMultiplier));
                if (r.I32(2) && services.association.callback.target<Turn180FinishCallback>())
                    services.association.callback(services.association);
                auto clone=task->Clone();Turn(out,*task);Turn(out,*clone);
                out.push_back(task->ProcessPed(c));out.push_back(BitsOfFloat(c.headingRateMultiplier));
                clone.reset();task.reset();Association(out,services.association);
                out.push_back(static_cast<std::int64_t>(services.trace.size()));out.insert(out.end(),services.trace.begin(),services.trace.end());
            } else if (r.tag=="A") {
                offset=2;TurnServices storage;
                auto task=std::make_unique<UseAtm>();Atm(out,*task,c);
                ComplexJump parent(0,false);task->parent=&parent;
                task->group=123;task->animId=456;task->blend=8.f;task->finished=true;
                task->anim=&storage.association;
                storage.association.blendAmount=r.F32(0);storage.association.blendDelta=r.F32(1);
                storage.association.SetFinishCallback([](AnimBlendAssociation&){});
                auto clone=task->Clone();Atm(out,*clone,c);clone.reset();task.reset();
                Association(out,storage.association);
            } else if (r.tag=="U") {
                offset=1;Uninterruptable task;
                out={task.parent!=nullptr,task.Type(),task.MakeAbortable(c,r.I32(0),nullptr),task.ProcessPed(c)};
            } else { report.Unknown(r);continue; }
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
            for (std::size_t n=0;n<std::min(out.size(),r.values.size()-offset);++n)
                report.Check(r,("output["+std::to_string(n)+"]").c_str(),r.At(offset+n),out[n]);
        }
        return report.Finish();
    } catch (const std::exception& e) {std::fprintf(stderr,"gun_task_lifecycle: %s\n",e.what());return 1;}
}
