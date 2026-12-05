#include "Source/SaGameCore/Private/BeHitTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <array>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;

namespace {
struct Services final : BeHitServices {
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation association{std::span<const int>{},hierarchy};
    std::vector<std::uint32_t*> references;
    std::vector<std::int64_t> trace;
    std::uint32_t* original{};
    Vector3 position;
    std::int32_t type{};
    std::optional<BeHitFightState> fight;
    std::array<std::int32_t,124> groups{};
    std::int32_t existingId{};
    std::int16_t speechResult{};
    void RegisterReference(std::uint32_t& attacker) override {
        if (!original) original=&attacker;
        trace.insert(trace.end(),{1,&attacker!=original});
        references.push_back(&attacker);
    }
    void CleanupReference(std::uint32_t& attacker) override {
        trace.insert(trace.end(),{2,&attacker!=original});
        std::erase(references,&attacker);
    }
    Vector3 Position(std::uint32_t) const override { return position; }
    std::int32_t PedType(std::uint32_t) const override { return type; }
    std::optional<BeHitFightState> Fighting(std::uint32_t) const override { return fight; }
    std::span<const std::int32_t> ComboGroups() const override { return groups; }
    AnimBlendAssociation* Blend(Context&,std::int32_t group,std::int32_t id,float blend) override {
        trace.insert(trace.end(),{3,static_cast<std::uint32_t>(group),static_cast<std::uint32_t>(id),BitsOfFloat(blend)});
        return &association;
    }
    AnimBlendAssociation* Find(Context&,std::int32_t id) override {
        trace.insert(trace.end(),{4,static_cast<std::uint32_t>(id)});
        return id==existingId ? &association : nullptr;
    }
    void DisableSpeech(Context&,bool stop) override { trace.insert(trace.end(),{5,stop}); }
    void EnableSpeech(Context&) override { trace.push_back(6); }
    std::int16_t Say(Context&,std::int32_t context,std::uint32_t delay) override {
        trace.insert(trace.end(),{7,context,delay});
        return speechResult;
    }
    void Resolve() {
        for (auto* reference:references) *reference=0;
        references.clear();
    }
};
void Snapshot(std::vector<std::int64_t>& out,const BeHit& t) {
    out.insert(out.end(),{t.Type(),t.parent!=nullptr,t.attacker!=0,t.finished,t.animAdded,
                         t.animId,t.animGroup,t.hitZone,t.power,t.direction,t.anim!=nullptr});
}
void Association(std::vector<std::int64_t>& out,const Services& services,const BeHit* task) {
    const auto& a=services.association;
    const auto* cb=a.callback.target<BeHitFinishCallback>();
    out.insert(out.end(),{BitsOfFloat(a.blendDelta),BitsOfFloat(a.currentTime),a.flags,
                         static_cast<std::int32_t>(a.callbackType),cb!=nullptr,
                         cb ? (cb->task==task ? 1:2) : 0});
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("be_hit");
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision,surfaces);
        Context c{ped,player,nullptr,clump,anims,physics,{}};
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="B") { report.Unknown(r);continue; }
            report.Case();
            Services services;
            services.hierarchy.totalTime=2.f;
            services.type=r.I32(4);
            ped.pedType=r.I32(5);
            if (r.I32(6)==1) services.fight=BeHitFightState{static_cast<std::int8_t>(r.I32(7)),static_cast<std::int8_t>(r.I32(8))};
            if (r.I32(7)>=4) services.groups[static_cast<std::size_t>(r.I32(7)-4)]=r.I32(9);
            services.existingId=r.I32(14);
            services.association.flags=static_cast<std::uint16_t>(r.U32(15));
            services.association.currentTime=r.F32(16);
            services.association.blendDelta=r.F32(17);
            services.speechResult=std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(r.U32(18)));
            services.position={r.F32(25),r.F32(26),0.f};
            ped.matrix.position={r.F32(27),r.F32(28),0.f};
            ped.aimingRotation=.75f;
            player.aimingRotation=.75f;
            auto task=std::make_unique<BeHit>(services,r.I32(0) ? 1u:0u,r.I32(1),r.I32(2),r.I32(3));
            std::vector<std::int64_t> out;
            const auto active=[&]{out.push_back(static_cast<std::int64_t>(services.references.size()));};
            Snapshot(out,*task);active();
            ComplexJump parent(0,false);
            task->parent=&parent;
            task->animId=r.I32(10);task->animGroup=r.I32(11);
            task->animAdded=r.I32(12)!=0;task->finished=r.I32(13)!=0;
            if (r.I32(19)==1) services.Resolve();
            if (r.I32(20)) out.push_back(task->ProcessPed(c));
            else { task->StartAnim(c);out.push_back(-1); }
            Snapshot(out,*task);Association(out,services,task.get());out.push_back(BitsOfFloat(ped.aimingRotation));
            auto clone=task->Clone();
            Snapshot(out,*clone);active();
            if (r.I32(19)==2) services.Resolve();
            out.insert(out.end(),{task->attacker!=0,clone->attacker!=0});active();
            clone.reset();
            Event event{0,r.I32(22)};
            out.push_back(task->MakeAbortable(c,r.I32(21),r.I32(22)==-1 ? nullptr:&event));
            Snapshot(out,*task);Association(out,services,task.get());
            if (r.I32(23) && services.association.callback.target<BeHitFinishCallback>())
                services.association.callback(services.association);
            Snapshot(out,*task);Association(out,services,task.get());
            out.push_back(task->ProcessPed(c));
            // Default callback must replace a task-owned callback before storage is freed.
            const auto* identity=task.get();
            task.reset();
            Association(out,services,identity);active();
            out.push_back(static_cast<std::int64_t>(services.trace.size()));
            out.insert(out.end(),services.trace.begin(),services.trace.end());
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-29),static_cast<std::int64_t>(out.size()));
            for (std::size_t n=0;n<std::min(out.size(),r.values.size()-29);++n)
                report.Check(r,("output["+std::to_string(n)+"]").c_str(),r.At(29+n),out[n]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"be_hit: %s\n",e.what());return 1;
    }
}
