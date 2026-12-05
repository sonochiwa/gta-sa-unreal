// Native turn-to-face constructors, math, references, cloning and child control.
#include "Source/SaGameCore/Private/TurnToFaceTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;

namespace {
struct Services final : TurnToFaceServices {
    Vector3 position{};
    std::vector<std::uint32_t*> references;
    mutable std::vector<std::int64_t> trace;
    std::uint32_t* original{};
    void RegisterReference(std::uint32_t& entity) override {
        if (!original) original = &entity;
        trace.insert(trace.end(), {1, &entity != original});
        references.push_back(&entity);
    }
    void CleanupReference(std::uint32_t& entity) override {
        trace.insert(trace.end(), {2, &entity != original});
        std::erase(references, &entity);
    }
    Vector3 Position(std::uint32_t) const override {
        trace.push_back(3);
        return position;
    }
    void Resolve() {
        for (auto* reference : references) *reference = 0;
        references.clear();
    }
};

void Snapshot(std::vector<std::int64_t>& out, const TurnToFace& t) {
    out.insert(out.end(), {t.Type(), t.parent != nullptr, t.sub != nullptr, t.entity != 0,
                          t.facingEntity, BitsOfFloat(t.rate), BitsOfFloat(t.tolerance),
                          t.facingEntity ? 0 : BitsOfFloat(t.target.x),
                          t.facingEntity ? 0 : BitsOfFloat(t.target.y),
                          t.facingEntity ? 0 : BitsOfFloat(t.target.z)});
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("turn_to_face");
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision, surfaces);
        Context context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            Services services;
            if (r.tag == "H") {
                ped.matrix.position = {r.F32(2),r.F32(3),r.F32(4)};
                const Vector3 target{r.F32(5),r.F32(6),r.F32(7)};
                services.position = target;
                std::unique_ptr<TurnToFace> task;
                if (r.I32(0)) task = std::make_unique<TurnToFace>(services,1u,.5f,.2f);
                else task = std::make_unique<TurnToFace>(services,target,.5f,.2f);
                report.CheckFloat(r,"heading",r.At(8),task->ComputeTargetHeading(context));
                continue;
            }
            if (r.tag != "L") { report.Unknown(r); continue; }
            const auto mode = r.I32(0), phase = r.I32(1);
            ped.matrix.position = {1.f,-2.f,3.f};
            ped.currentRotation = r.F32(5);
            services.position = {5.f,7.f,-4.f};
            std::unique_ptr<TurnToFace> task;
            if (mode == 0) task = std::make_unique<TurnToFace>(services,services.position,r.F32(3),r.F32(4));
            else task = std::make_unique<TurnToFace>(services,mode == 1 ? 1u : 0u,r.F32(3),r.F32(4));
            std::vector<std::int64_t> out;
            const auto active = [&] { out.push_back(static_cast<std::int64_t>(services.references.size())); };
            Snapshot(out,*task); active();
            ComplexJump parent(0,false);
            task->parent = &parent;
            task->SetSubTask(std::make_unique<AchieveHeading>(9.f));
            if (phase == 1) services.Resolve();
            auto clone = task->Clone();
            Snapshot(out,*clone); active();
            task->SetSubTask(nullptr);
            if (phase == 2) services.Resolve();
            out.insert(out.end(), {task->entity != 0,clone->entity != 0}); active();
            auto first = task->CreateFirstSubTask(context);
            out.push_back(first != nullptr);
            if (first) {
                const auto& child = static_cast<const AchieveHeading&>(*first);
                out.insert(out.end(), {child.Type(),child.IsSimple(),child.parent != nullptr,
                                      BitsOfFloat(child.heading),BitsOfFloat(child.rate),BitsOfFloat(child.tolerance)});
            } else {
                out.insert(out.end(), {0,0,0,0,0,0});
                first = std::make_unique<AchieveHeading>(r.F32(6),r.F32(7),r.F32(8));
            }
            task->SetSubTask(std::move(first));
            auto& child = static_cast<AchieveHeading&>(*task->sub);
            child.heading=r.F32(6); child.rate=r.F32(7); child.tolerance=r.F32(8);
            services.position={-9.f,2.f,11.f};
            auto* before = task->sub.get();
            auto replacement = task->ControlSubTask(context);
            out.insert(out.end(), {!replacement && task->sub.get() == before,
                BitsOfFloat(child.heading),BitsOfFloat(child.rate),BitsOfFloat(child.tolerance),
                child.parent == task.get(), task->CreateNextSubTask(context) != nullptr});
            clone.reset(); active();
            task.reset(); active();
            out.push_back(static_cast<std::int64_t>(services.trace.size()));
            out.insert(out.end(),services.trace.begin(),services.trace.end());
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-9),static_cast<std::int64_t>(out.size()));
            for (std::size_t n=0;n<std::min(out.size(),r.values.size()-9);++n)
                report.Check(r,("output["+std::to_string(n)+"]").c_str(),r.At(9+n),out[n]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"turn_to_face: %s\n",e.what());
        return 1;
    }
}
