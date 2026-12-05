#include "Source/SaGameCore/Private/HitResponseTasksInternal.h"
#include "OracleFixture.h"
#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;
void Root(Values& out, const Task& task) {
    out.insert(out.end(), {task.Type(), task.parent != nullptr,
                          static_cast<const Complex&>(task).sub != nullptr});
}
void Child(Values& out, const Task* task) {
    if (!task) { out.push_back(0); return; }
    if (task->Type() < 403 || task->Type() > 406) throw std::runtime_error("unexpected hit child");
    const auto& child = static_cast<const RunAnim&>(*task);
    out.push_back(1);
    out.insert(out.end(), {child.Type(), child.parent != nullptr, 0, child.group, child.animId,
                          sa::oracle::BitsOfFloat(child.blend), (child.finished ? 1 : 0) | (child.holdLastFrame ? 4 : 0),
                          child.anim != nullptr});
}
Values Run(const sa::oracle::Record& record, Context& context, std::size_t& offset) {
    Values out;
    if (record.tag == "H") {
        offset = 1;
        HitResponse task(record.I32(0));
        Root(out, task);
        out.push_back(task.side);
        auto child = task.CreateFirstSubTask(context);
        Child(out, child.get());
        if (child) task.SetSubTask(std::move(child));
        auto* original = task.sub.get();
        const auto control = task.ControlSubTask(context);
        out.push_back(!control && !task.dropSubTask && task.sub.get() == original);
        out.push_back(task.CreateNextSubTask(context) == nullptr);
        HitResponse owner(0);
        task.parent = &owner;
        const auto copy = task.Clone();
        if (!copy) throw std::runtime_error("unexpected allocation failure");
        Root(out, *copy);
        out.push_back(copy->side);
    } else if (record.tag == "C") {
        offset = 3;
        HitResponse owner(0);
        if (record.U32(0) == 0) {
            ComplexInWater task;
            Root(out, task);
            task.SetSubTask(std::make_unique<RunAnim>(400, 0, 10, 4.0f, false, 0));
            task.parent = &owner;
            auto* original = task.sub.get();
            const auto control = task.ControlSubTask(context);
            out.push_back(!control && !task.dropSubTask && task.sub.get() == original);
            const auto copy = task.Clone();
            if (!copy) throw std::runtime_error("unexpected allocation failure");
            Root(out, *copy);
        } else {
            ComplexJump task(record.I32(1), record.U32(2) != 0);
            Root(out, task);
            task.SetSubTask(std::make_unique<RunAnim>(400, 0, 10, 4.0f, false, 0));
            task.parent = &owner;
            const auto copy = task.Clone();
            if (!copy) throw std::runtime_error("unexpected allocation failure");
            Root(out, *copy);
            out.insert(out.end(), {copy->forceClimb, copy->usePlayerLaunchForce});
        }
    } else throw std::runtime_error("unknown tag");
    return out;
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("hit_response_clones");
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision, surfaces);
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::size_t offset{};
            const auto actual = Run(record, context, offset);
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state/recipe", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "hit_response_clones_comparison: %s\n", error.what()); return 1;
    }
}
