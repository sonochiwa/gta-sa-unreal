// Boat-seat construction, live handling choice, references and real RunAnim abort/destruction.
#include "Source/SaGameCore/Private/BoatSeatTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;
struct World final : BoatSeatServices {
    std::uint32_t flags{};
    BoatSeat* root{};
    BoatSeat* clone{};
    std::vector<std::uint32_t*> refs;
    Values trace;
    void RegisterVehicle(std::uint32_t& slot) override {
        trace.insert(trace.end(), {1, root ? 2 : 1});
        refs.push_back(&slot);
    }
    void CleanupVehicle(std::uint32_t& slot) override {
        const bool original = root && &slot == &root->vehicle;
        const auto* owner = original ? root : clone;
        trace.insert(trace.end(), {2, original ? 1 : 2, owner && owner->sub != nullptr});
        std::erase(refs, &slot);
    }
    std::uint32_t ModelFlags(std::uint32_t vehicle) const override {
        if (!vehicle) throw std::runtime_error("vehicle required for seat selection");
        return flags;
    }
    void Resolve() {
        trace.insert(trace.end(), {3, static_cast<std::int64_t>(refs.size())});
        for (auto* slot : refs) *slot = 0;
        refs.clear();
    }
};
void Root(Values& out, const BoatSeat& task, const World& world) {
    out.insert(out.end(), {task.Type(), task.IsSimple(), task.vehicle != 0, task.parent != nullptr,
                          task.sub != nullptr, static_cast<std::int64_t>(world.refs.size())});
}
void Anim(Values& out, const AnimBlendAssociation& anim) {
    out.insert(out.end(), {sa::oracle::BitsOfFloat(anim.blendDelta), anim.flags, static_cast<int>(anim.callbackType),
                          anim.callbackType == AnimCallbackType::Finish && !anim.callback, bool(anim.callback)});
}
void Child(Values& out, const BoatSeat& task, const AnimBlendAssociation& anim) {
    if (!task.sub || task.sub->Type() != 400) throw std::runtime_error("expected RunAnim child");
    const auto& child = static_cast<const RunAnim&>(*task.sub);
    out.insert(out.end(), {child.Type(), child.parent == &task, child.group, child.animId,
                          sa::oracle::BitsOfFloat(child.blend), child.finished, child.holdLastFrame,
                          child.anim != nullptr});
    Anim(out, anim);
}
Values Run(const sa::oracle::Record& r, Context& c) {
    World world;
    world.flags = r.U32(0);
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation anim(std::span<const int>{}, hierarchy);
    anim.blendAmount = r.F32(5);
    anim.blendDelta = r.F32(6);
    anim.flags = 0x11;
    ComplexEvasiveStep parent({}, {});
    auto task = std::make_unique<BoatSeat>(world, r.U32(4));
    world.root = task.get();
    Values out;
    Root(out, *task, world);
    if (r.U32(4)) {
        task->SetSubTask(task->CreateFirstSubTask(c));
        if (!task->sub || task->sub->Type() != 400) throw std::runtime_error("expected RunAnim child");
        if (r.U32(1)) static_cast<RunAnim&>(*task->sub).anim = &anim;
        Child(out, *task, anim);
        for (const int priority : {0, 1, -1, r.U32(3) ? 2 : 0}) {
            out.push_back(task->MakeAbortable(c, priority, nullptr));
            Child(out, *task, anim);
        }
        auto* child = task->sub.get();
        const auto next = task->ControlSubTask(c);
        out.push_back(!next && !task->dropSubTask && task->sub.get() == child);
        world.flags ^= 0x400;
        task->SetSubTask(task->CreateFirstSubTask(c));
        Child(out, *task, anim);
    } else {
        out.push_back(task->MakeAbortable(c, 1, nullptr));
        const auto next = task->ControlSubTask(c);
        out.push_back(!next && !task->sub);
    }
    task->parent = &parent;
    auto clone = task->Clone();
    if (!clone) throw std::runtime_error("unexpected allocation failure");
    world.clone = clone.get();
    Root(out, *clone, world);
    if (r.U32(2)) world.Resolve();
    Root(out, *task, world);
    Root(out, *clone, world);
    clone.reset();
    out.push_back(task->CreateNextSubTask(c) == nullptr);
    task.reset();
    Anim(out, anim);
    out.push_back(static_cast<std::int64_t>(world.refs.size()));
    out.push_back(static_cast<std::int64_t>(world.trace.size()));
    out.insert(out.end(), world.trace.begin(), world.trace.end());
    return out;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("boat_seat");
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision, surfaces);
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            if (record.tag != "B") { report.Unknown(record); continue; }
            report.Case();
            const auto actual = Run(record, context);
            constexpr std::size_t offset = 7;
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state/reference order", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "boat_seat_comparison: %s\n", error.what()); return 1;
    }
}
