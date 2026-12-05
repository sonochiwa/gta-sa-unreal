// Task-manager/duck interactions and fresh evasive clones against the executable.
// This fixture has no playing duck clips or gun secondary: docs/notes/duck_toggle.ru.md.
#include "Source/SaGameCore/Private/DuckToggleTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;
struct Host final : DuckHost {
    std::int64_t clears{};
    void ClearGunAnimation() override { ++clears; } // the optional gun is absent in this scene
    std::uint32_t Random() override { throw std::runtime_error("unexpected random call"); }
};
void State(Values& out, const DuckTask* task) {
    if (!task) { out.push_back(0); return; }
    out.insert(out.end(), {1, task->startTime, task->length, task->shotWhizzing, task->finished,
                          task->aborting, task->needDuckFlag, task->inControl,
                          sa::oracle::BitsOfFloat(task->moveX), sa::oracle::BitsOfFloat(task->moveY),
                          task->controlType, task->countDown, task->duckAnim != nullptr, task->moveAnim != nullptr});
}
std::unique_ptr<DuckTask> Duck(std::uint8_t control, std::uint32_t flags, std::uint32_t now) {
    auto task = std::make_unique<DuckTask>(control, 123, -1, now);
    task->startTime = now ^ 0x10203040;
    task->finished = (flags & 1) != 0;
    task->aborting = (flags & 2) != 0;
    task->needDuckFlag = (flags & 4) != 0;
    task->inControl = (flags & 8) != 0;
    task->moveX = .5f;
    task->moveY = -1;
    task->countDown = 6;
    return task;
}
Values Toggle(const sa::oracle::Record& r, Context& c) {
    Host host;
    PedWeapons weapons;
    PedIk ik;
    UseGunPed ped{c.ped, weapons, ik, c.clump};
    ped.physics.pedFlags[0] = r.U32(7);
    DuckInputs inputs;
    inputs.timeMs = r.U32(6);
    auto primary = r.U32(1) ? Duck(2, r.U32(4), inputs.timeMs) : nullptr;
    auto secondary = r.U32(2) ? Duck(static_cast<std::uint8_t>(r.U32(3)), r.U32(5), inputs.timeMs) : nullptr;
    auto* original = secondary.get();
    DuckToggleView view{ped, inputs, host, primary.get(), secondary};
    c.duckToggle = &view;
    DuckToggle task(r.I32(0));
    Values out{task.Type(), task.mode, task.parent != nullptr};
    for (const int priority : {-1, 0, 1, 2, 0x7FFFFFFF}) out.push_back(task.MakeAbortable(c, priority, nullptr));
    for (int n = 0; n < 3; ++n) {
        const bool result = task.ProcessPed(c);
        out.insert(out.end(), {result, host.clears, ped.physics.pedFlags[0],
                              secondary ? secondary.get() == original ? 1 : 2 : 0});
        State(out, primary.get());
        State(out, secondary.get());
    }
    ComplexEvasiveStep owner({}, {});
    task.parent = &owner;
    const auto clone = task.Clone();
    if (!clone) throw std::runtime_error("unexpected allocation failure");
    out.insert(out.end(), {clone->Type(), clone->mode, clone->parent != nullptr});
    c.duckToggle = nullptr;
    return out;
}

template<class T>
void EvasiveState(Values& out, const T& task, const PedThreat& target) {
    out.insert(out.end(), {task.Type(), target.id, task.finished, task.anim != nullptr, task.parent != nullptr});
}
Values Evasive(const sa::oracle::Record& r) {
    const PedThreat target = r.U32(1) ? PedThreat{PedThreat::Kind::Vehicle, 7} : PedThreat{};
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation anim(std::span<const int>{}, hierarchy);
    ComplexEvasiveStep owner({}, {});
    Values out;
    if (r.U32(0)) {
        EvasiveDive task(target);
        EvasiveState(out, task, task.vehicle);
        task.parent = &owner; task.finished = true; task.anim = &anim;
        const auto clone = task.Clone();
        if (!clone) throw std::runtime_error("unexpected allocation failure");
        EvasiveState(out, *clone, clone->vehicle);
        EvasiveState(out, task, task.vehicle);
    } else {
        EvasiveStep task(target);
        EvasiveState(out, task, task.entity);
        task.parent = &owner; task.finished = true; task.anim = &anim;
        const auto clone = task.Clone();
        if (!clone) throw std::runtime_error("unexpected allocation failure");
        EvasiveState(out, *clone, clone->entity);
        EvasiveState(out, task, task.entity);
    }
    return out;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("duck_toggle");
        CollisionWorld collision;
        SurfaceInfos surfaces;
        PedPhysicsWorld physics(collision, surfaces);
        PedPhysicsState ped;
        PlayerPedState player;
        AnimBlendClump clump;
        AnimManager anims;
        PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            if (record.tag != "D" && record.tag != "E") { report.Unknown(record); continue; }
            report.Case();
            const auto actual = record.tag == "D" ? Toggle(record, context) : Evasive(record);
            const std::size_t offset = record.tag == "D" ? 8 : 2;
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "duck_toggle_comparison: %s\n", error.what()); return 1;
    }
}
