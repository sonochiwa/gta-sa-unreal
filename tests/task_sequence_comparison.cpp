#include "TaskSequence.h"
#include "ScriptPedTasks.h"
#include "PedFlagTasks.h"
#include "../Source/SaGameCore/Private/PedReactionInternal.h"
#include "OracleFixture.h"

#include <memory>
#include <stdexcept>

namespace {
using Values = std::vector<std::int64_t>;
using Handle = sa::SequenceTaskHandle;
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
Values Snapshot(const sa::TaskSequence& s) {
    Values out{s.progress, s.repeatMode, s.repeatProgress, s.canBeEmptied, s.refCount, s.child};
    for (auto h : s.tasks) out.push_back(h);
    return out;
}
struct Services final : sa::TaskSequenceServices {
    std::vector<std::unique_ptr<sa::jumptask::Pause>> pool;
    sa::TaskSequence* watch{};
    Values trace;
    int allocations{}, failAt{};
    std::unique_ptr<sa::IgnoreWeaponRangeTask> flag;
    Handle flagHandle{};
    sa::PedPhysicsState ped;
    sa::PlayerPedState player;
    sa::AnimBlendClump clump;
    sa::AnimManager anims;
    sa::CollisionWorld collision;
    sa::SurfaceInfos surfaces;
    sa::PedPhysicsWorld physics{collision, surfaces};
    sa::jumptask::Context context{ped, player, nullptr, clump, anims, physics, {}};
    Services() { pool.emplace_back(); }
    Handle Pause(std::int32_t time) {
        pool.push_back(std::make_unique<sa::jumptask::Pause>(time));
        return static_cast<Handle>(pool.size() - 1);
    }
    sa::jumptask::Pause& Get(Handle h) {
        if (!h || h >= pool.size() || !pool[h]) throw std::runtime_error("invalid task handle");
        return *pool[h];
    }
    Handle CloneTask(Handle h) override {
        trace.push_back(1); trace.push_back(h);
        ++allocations;
        const bool ok = allocations != failAt;
        Append(trace, {2, 24, ok});
        if (!ok) return 0;
        pool.push_back(Get(h).Clone());
        return static_cast<Handle>(pool.size() - 1);
    }
    void DestroyTask(Handle h) override {
        if (h != flagHandle) (void)Get(h);
        Append(trace, {3, h});
        Append(trace, Snapshot(*watch));
        if (h == flagHandle) flag.reset();
        else pool[h].reset();
    }
    std::int32_t TaskType(Handle h) override {
        Append(trace, {4, h});
        return Get(h).Type();
    }
    bool AbortTask(Handle h, std::uint32_t pedId, std::int32_t priority, std::uint32_t eventId) override {
        Append(trace, {5, h, pedId, priority, eventId});
        if (h == flagHandle) return flag->MakeAbortable(priority);
        return Get(h).MakeAbortable(context, priority, nullptr);
    }
    Values PauseState(Handle h) {
        if (!h) return {};
        auto& p = Get(h);
        return {p.time, p.timer.start, p.timer.interval, p.timer.started, p.timer.stopped, p.parent != nullptr};
    }
};
std::unique_ptr<sa::TaskSequence> Setup(Services& s, std::uint32_t mask) {
    auto t = std::make_unique<sa::TaskSequence>(s);
    s.watch = t.get();
    for (std::int32_t i = 0; i < 8; ++i) if (mask & (1u << i)) t->AddTask(i, s.Pause(100 + i));
    s.trace.clear();
    return t;
}
void Configure(sa::TaskSequence& t, std::int32_t progress, std::int32_t mode,
               std::int32_t repeats, std::uint8_t can, std::int32_t refs) {
    t.progress = progress; t.repeatMode = mode; t.repeatProgress = repeats;
    t.canBeEmptied = can; t.refCount = refs;
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("task_sequence");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values out;
            std::size_t inputs{};
            Services s;
            if (r.tag == "L") {
                inputs = 7;
                auto t = Setup(s, r.U32(0));
                Configure(*t, 5, -3, 0x7FFFFFFF, 2, r.I32(3));
                t->child = s.Pause(777);
                if (r.I32(1) == 0) {
                    const auto h = r.I32(5) ? s.Pause(-99) : 0;
                    out.push_back(t->AddTask(h));
                    t->AddTask(r.I32(4), r.I32(5) ? s.Pause(-88) : 0);
                } else if (r.I32(1) == 1) {
                    t->SetCanBeEmptied(static_cast<std::uint8_t>(r.U32(2)));
                    Append(out, Snapshot(*t));
                    t->DeRegister();
                } else if (r.I32(1) == 2) {
                    out.push_back(t->Contains(202));
                    out.push_back(t->Contains(999));
                    t->Flush();
                } else {
                    s.context.in.timeInMilliseconds = r.U32(6);
                    out.push_back(t->MakeAbortable(42, -7, 77));
                    out.push_back(t->ControlSubTask(42));
                    Append(out, s.PauseState(t->child));
                }
                Append(out, Snapshot(*t));
                t.reset();
                out.push_back(static_cast<std::int64_t>(s.trace.size()));
                Append(out, s.trace);
            } else if (r.tag == "P") {
                inputs = 7;
                auto t = Setup(s, r.U32(0));
                Configure(*t, r.I32(2), r.I32(1), r.I32(3), 7, 3);
                s.failAt = r.I32(6) ? 1 : 0;
                auto progress = r.I32(2), repeats = r.I32(3);
                Handle child;
                if (r.I32(4)) {
                    child = t->CreateNextSubTask(42);
                    progress = t->progress; repeats = t->repeatProgress;
                } else {
                    child = t->CreateNextSubTask(42, progress, r.I32(5) ? progress : repeats);
                    if (r.I32(5)) repeats = progress;
                }
                out = {progress, repeats};
                Append(out, Snapshot(*t));
                out.push_back(child);
                Append(out, s.PauseState(child));
                if (child) s.DestroyTask(child);
                out.push_back(static_cast<std::int64_t>(s.trace.size()));
                Append(out, s.trace);
            } else if (r.tag == "C") {
                inputs = 4;
                auto t = Setup(s, r.U32(0));
                Configure(*t, r.I32(2), r.I32(1), 99, 255, -7);
                t->child = s.Pause(777);
                for (auto h : t->tasks) if (h) s.Get(h).timer = {0xFFFFFFFF, -5, true, true};
                s.failAt = r.I32(3);
                auto clone = t->Clone();
                out = Snapshot(*clone);
                for (auto h : clone->tasks) if (h) Append(out, s.PauseState(h));
                Append(out, Snapshot(*t));
                s.watch = clone.get();
                clone.reset();
                out.push_back(static_cast<std::int64_t>(s.trace.size()));
                Append(out, s.trace);
                s.watch = t.get();
            } else if (r.tag == "F") {
                inputs = 3;
                auto t = Setup(s, r.U32(0));
                Configure(*t, r.I32(1), 2, 9, 0, 0);
                s.failAt = r.I32(2) ? 1 : 0;
                const auto child = t->CreateFirstSubTask(42);
                out = Snapshot(*t);
                out.push_back(child);
                Append(out, s.PauseState(child));
                if (child) s.DestroyTask(child);
                out.push_back(static_cast<std::int64_t>(s.trace.size()));
                Append(out, s.trace);
            } else if (r.tag == "B") {
                inputs = 2;
                auto t = Setup(s, r.U32(0));
                s.flag = std::make_unique<sa::IgnoreWeaponRangeTask>(1);
                s.pool.emplace_back();
                s.flagHandle = static_cast<Handle>(s.pool.size() - 1);
                t->child = s.flagHandle;
                out = {t->MakeAbortable(42, r.I32(1), 77), t->ControlSubTask(42)};
                Append(out, Snapshot(*t));
                t.reset();
                out.push_back(static_cast<std::int64_t>(s.trace.size()));
                Append(out, s.trace);
            } else if (r.tag == "H") {
                inputs = 2;
                const auto length = r.I32(0);
                sa::ScriptTaskSequences::Sequence sequence;
                sequence.used = true; sequence.repeat = r.I32(1) != 0;
                for (std::int32_t i = 0; i < length; ++i) {
                    sa::ScriptPedTask task;
                    task.command = 100 + i;
                    sequence.tasks.push_back(task);
                }
                sa::ScriptPedTaskState state;
                state.GiveSequence(sequence, 100);
                for (std::int32_t step = 0; step < 3 * length + 2; ++step) {
                    if (step) state.Finish(100 + step * 17);
                    const auto* current = state.Current();
                    Append(out, {state.SequenceProgress(), current ? current->command : -1, state.CurrentStart()});
                }
            } else { report.Unknown(r); continue; }
            report.Case();
            report.Check(r, "output count", static_cast<std::int64_t>(r.values.size() - inputs), static_cast<std::int64_t>(out.size()));
            for (std::size_t i = 0; i < out.size(); ++i) {
                const auto label = "field " + std::to_string(i);
                report.Check(r, label.c_str(), r.At(inputs + i), out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what()); return 1;
    }
}
