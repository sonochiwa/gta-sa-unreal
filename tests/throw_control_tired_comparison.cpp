#include "ThrowControlTired.h"
#include "OracleFixture.h"

#include <vector>

using namespace sa;
using namespace sa::oracle;
using Values = std::vector<std::int64_t>;

namespace {
std::int64_t B(float value) { return BitsOfFloat(value) & 0xFFFFFFFFLL; }
Vector3 V(const Record& r, std::size_t offset) { return {r.F32(offset), r.F32(offset + 1), r.F32(offset + 2)}; }
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
Values ThrowState(const ThrowProjectileTask* t) {
    if (!t) return Values(10, -1);
    return {t->aborting, t->finished, t->started, t->anim != nullptr, t->target,
            B(t->position.x), B(t->position.y), B(t->position.z), t->startTime, t->Type()};
}
struct SlotHost : ThrowControlHost {
    explicit SlotHost(int slot, bool aborting = false) : slot(slot) {
        if (slot == 2) { task = std::make_unique<ThrowProjectileTask>(-1, Vector3{9, 8, 7}, 12); task->aborting = aborting; }
    }
    std::int32_t SecondaryType() const override { return slot == 2 ? 1018 : slot == 1 ? 999 : -1; }
    ThrowProjectileTask* GetThrow() override { return slot == 2 ? task.get() : nullptr; }
    void AddThrow(std::unique_ptr<ThrowProjectileTask> value) override { trace.push_back(5); task = std::move(value); slot = 2; }
    bool AbortSecondary(std::int32_t priority, const void* event) override {
        Append(trace, {4, priority, event != nullptr, 1}); return answer;
    }
    Vector3 TargetPosition(std::int32_t) const override { return {-3, 4, 9}; }
    int slot{};
    bool answer{true};
    std::unique_ptr<ThrowProjectileTask> task;
    Values trace;
};
struct FatigueHost : TiredHost {
    FatigueHost() : association({}, hierarchy), other({}, hierarchy) { association.blendDelta = 2.0f; }
    void SetMoveAnimation() override { Append(trace, {1, *moveState, task->timerStart, task->timerStarted}); }
    AnimBlendAssociation* BlendAnimation(std::int32_t group, std::int32_t anim, float blend) override {
        Append(trace, {2, group, anim, B(blend)}); return blendPresent ? &association : nullptr;
    }
    AnimBlendAssociation* FindAnimation(std::int32_t anim) override {
        Append(trace, {3, anim}); return lookup == 1 ? &association : lookup == 2 ? &other : nullptr;
    }
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation association, other;
    TiredTask* task{};
    std::int32_t* moveState{};
    bool blendPresent{true};
    int lookup{};
    Values trace;
};
Values TiredState(const TiredTask& t, std::int32_t move, const FatigueHost& host) {
    return {t.duration, t.timerStart, t.timerInterval, t.timerStarted, t.timerStopped,
            t.anim != nullptr, move, B(host.association.blendDelta)};
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        Mismatches checks("throw_control_tired");
        for (const auto& r : ReadFixture(argv[1])) {
            checks.Case(); Values out; std::size_t offset{};
            if (r.tag == "C") {
                const auto point = V(r, 2);
                ThrowControlTask source(r.I32(0) ? 1 : -1, r.I32(1) ? &point : nullptr);
                source.finished = source.started = true;
                const auto clone = source.Clone();
                out = {clone->Type(), clone->finished, clone->started, clone->target,
                       B(clone->position.x), B(clone->position.y), B(clone->position.z)};
                FatigueHost associations;
                ThrowProjectileTask projectile(r.I32(0) ? 1 : -1, point, r.U32(5));
                projectile.aborting = projectile.finished = projectile.started = true;
                projectile.anim = &associations.association; projectile.startTime = 12;
                const auto copy = projectile.Clone(r.U32(5));
                Append(out, ThrowState(copy.get()));
                Append(out, {source.finished, source.started, projectile.aborting, projectile.finished, projectile.started});
                offset = 6;
            } else if (r.tag == "P") {
                SlotHost host(r.I32(2), r.I32(3) != 0);
                const auto point = V(r, 5);
                ThrowControlTask task(r.I32(4) ? 1 : -1, &point);
                task.finished = r.I32(0) != 0; task.started = r.I32(1) != 0;
                std::int32_t move = 6; float heading = .75f;
                const auto result = task.ProcessPed(host, {1, 2, 3}, move, heading, 100);
                out = {result, task.finished, task.started, move, B(heading), host.SecondaryType()};
                Append(out, ThrowState(host.GetThrow())); Append(out, host.trace);
                offset = 8;
            } else if (r.tag == "A") {
                SlotHost host(r.I32(0)); host.answer = r.I32(3) != 0;
                ThrowControlTask task(-1, nullptr);
                const int event = 42;
                out = {task.MakeAbortable(host, r.I32(1), r.I32(2) ? &event : nullptr)};
                Append(out, host.trace); offset = 4;
            } else if (r.tag == "T") {
                FatigueHost host;
                std::int32_t move = 6;
                {
                    TiredTask task(r.I32(1)); host.task = &task; host.moveState = &move;
                    if (r.I32(0) == 0) out = TiredState(task, move, host);
                    else {
                        task.timerStart = 100; task.timerInterval = static_cast<std::uint32_t>(task.duration);
                        task.timerStarted = r.I32(4) != 0; task.timerStopped = r.I32(5) != 0;
                        task.anim = r.I32(3) == 1 ? &host.association : nullptr;
                        host.blendPresent = r.I32(3) != 2; host.lookup = r.I32(6);
                        TiredInputs in{r.U32(2), r.I32(7) != 0, r.I32(9)};
                        bool result{};
                        if (r.I32(0) == 1) task.StartAnim(host, move, in);
                        else if (r.I32(0) == 2) result = task.ProcessPed(host, move, in);
                        else result = task.MakeAbortable(host, 2);
                        out.push_back(result); Append(out, TiredState(task, move, host)); Append(out, host.trace);
                    }
                }
                out.push_back(B(host.association.blendDelta)); offset = 10;
            } else { checks.Unknown(r); continue; }
            if (r.values.size() != offset + out.size()) throw std::runtime_error("unexpected fixture shape at line " + std::to_string(r.line));
            for (std::size_t i = 0; i < out.size(); ++i)
                checks.Check(r, ("field " + std::to_string(i)).c_str(), r.At(offset + i), out[i]);
        }
        return checks.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 2; }
}
