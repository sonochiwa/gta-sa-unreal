#include "../Source/SaGameCore/Private/TaskManagerSlotsInternal.h"
#include "../Source/SaGameCore/Private/PedReactionInternal.h"
#include "PedFlagTasks.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;
struct State;
State* current{};
void Emit(int op, const Task* task, int priority = 0, bool event = false, Context* context = nullptr);
void Deleted(void* pointer);
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
struct FlagTask : Simple {
    sa::IgnoreWeaponRangeTask flag{1};
    std::int32_t Type() const override { return flag.GetTaskType(); }
    bool MakeAbortable(Context&, int priority, const Event*) override { return flag.MakeAbortable(priority); }
    bool ProcessPed(Context&) override { sa::PedFlagState p; return flag.ProcessPed(p); }
};
template<class Base> struct Tracked : Base {
    using Base::Base;
    std::int32_t Type() const override { Emit(1, this); return Base::Type(); }
    Task* GetSubTask() const override { Emit(2, this); return Base::GetSubTask(); }
    void StopTimer(const Event* e) override { Emit(3, this, 0, e != nullptr); Base::StopTimer(e); }
    bool MakeAbortable(Context& c, int p, const Event* e) override {
        Emit(4, this, p, e != nullptr, &c); return Base::MakeAbortable(c, p, e);
    }
    static void operator delete(void* pointer) noexcept { Deleted(pointer); ::operator delete(pointer); }
};
struct State {
    struct Info { Task* pointer; int kind; bool alive{true}; };
    std::vector<Info> objects;
    Values trace;
    bool active{};
    sa::PedPhysicsState ped;
    sa::PlayerPedState player;
    sa::AnimBlendClump clump;
    sa::AnimManager anims;
    sa::CollisionWorld collision;
    sa::SurfaceInfos surfaces;
    sa::PedPhysicsWorld physics{collision, surfaces};
    Context context{ped, player, nullptr, clump, anims, physics, {}};
    std::unique_ptr<TaskManagerSlots> manager;
    TaskManagerSlots* watch{};
    State() {
        current = this;
        context.in.timeInMilliseconds = 0xFFFFFFFE;
        manager = std::make_unique<TaskManagerSlots>(context);
        watch = manager.get();
    }
    ~State() { active = false; manager.reset(); current = nullptr; }
    int Id(const void* p) const {
        if (!p) return 0;
        for (std::size_t i = 0; i < objects.size(); ++i) if (objects[i].pointer == p) return static_cast<int>(i + 1);
        throw std::runtime_error("unknown task identity");
    }
    std::unique_ptr<Task> Make(int kind, std::int32_t time = 0) {
        std::unique_ptr<Task> task;
        if (kind == 0) task = std::make_unique<Tracked<Pause>>(time);
        else if (kind == 1) task = std::make_unique<Tracked<FlagTask>>();
        else task = std::make_unique<Tracked<Sequence>>();
        objects.push_back({task.get(), kind});
        return task;
    }
    Values Snapshot() const {
        Values out;
        for (const auto& t : watch->primary) out.push_back(Id(t.get()));
        for (const auto& t : watch->secondary) out.push_back(Id(t.get()));
        return out;
    }
    Values States() const {
        Values out;
        for (const auto& info : objects) {
            Append(out, {info.alive, info.kind});
            if (info.alive && info.kind == 0) {
                const auto& t = static_cast<Pause&>(*info.pointer).timer;
                Append(out, {t.start, t.interval, t.started, t.stopped});
            } else Append(out, {0, 0, 0, 0});
        }
        return out;
    }
};
void Emit(int op, const Task* task, int priority, bool event, Context* context) {
    if (!current || !current->active) return;
    Append(current->trace, {op, current->Id(task)});
    if (op == 3) current->trace.push_back(event);
    if (op == 4) Append(current->trace, {priority, event, context && &context->ped == &current->ped});
}
void Deleted(void* pointer) {
    if (!current) return;
    const int id = current->Id(pointer);
    if (current->active) {
        Append(current->trace, {5, id});
        Append(current->trace, current->Snapshot());
    }
    current->objects[static_cast<std::size_t>(id - 1)].alive = false;
}
Values Run(const sa::oracle::Record& r, std::size_t& inputs) {
    State s;
    auto& m = *s.manager;
    Values out;
    if (r.tag == "L") {
        inputs = 4;
        out = s.Snapshot();
        for (int j = 0; j < 11; ++j) if (r.U32(0) & (1u << j)) {
            auto task = s.Make((r.U32(1) >> j) & 1, 100 + j);
            if (j < 5) m.primary[j] = std::move(task);
            else m.secondary[j - 5] = std::move(task);
        }
        const auto op = r.I32(2), slot = r.I32(3);
        auto incoming = op == 3 ? s.Make(0, 999) : nullptr;
        s.active = true;
        if (op == 0) m.Flush();
        else if (op == 1) m.FlushImmediately();
        else if (op == 2) m.ClearTaskEventResponse();
        else if (op == 3) {
            Task* raw = incoming.release();
            m.SetTaskSecondary(raw, slot); m.SetTaskSecondary(raw, slot);
        } else {
            Event event; m.StopTimers(&event);
        }
        Append(out, s.Snapshot()); Append(out, s.States());
        Append(out, {s.Id(m.GetTaskSecondary(slot)), m.HasTaskSecondary(nullptr)});
        s.manager.reset();
        // Observe native fields after destruction without reading a destroyed C++ object.
        Append(out, Values(11, 0));
        out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
    } else if (r.tag == "Q") {
        inputs = 4;
        const auto depth = r.I32(0), priority = r.I32(1);
        std::unique_ptr<Task> root;
        Complex* previous{};
        for (int j = 0; j < depth; ++j) {
            auto task = s.Make(j == depth - 1 ? 0 : 2, 77);
            Task* raw = task.get();
            if (previous) previous->SetSubTask(std::move(task));
            else root = std::move(task);
            if (!raw->IsSimple()) previous = static_cast<Complex*>(raw);
        }
        Task* rawRoot = root.get();
        m.primary[priority] = std::move(root);
        auto other = s.Make(1); Task* rawOther = other.get();
        m.primary[(priority + 1) % 5] = std::move(other);
        auto secondary = s.Make(0, 88); Task* rawSecondary = secondary.get();
        m.secondary[5] = std::move(secondary);
        s.active = true;
        out = {s.Id(m.FindTaskByType(priority, r.I32(2))), s.Id(LastOf(rawRoot)), s.Id(m.GetLastTaskOf(priority)),
               s.Id(m.GetTaskSecondary(5)), m.HasTaskSecondary(rawSecondary), m.HasTaskSecondary(nullptr), m.HasTaskSecondary(rawOther)};
        Event event; m.StopTimers(r.I32(3) ? &event : nullptr);
        Append(out, s.Snapshot()); Append(out, s.States());
        out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
    } else if (r.tag == "S") {
        inputs = 2;
        const auto mode = r.I32(0), slot = r.I32(1);
        m.secondary[slot] = s.Make(0, 111);
        auto root = s.Make(2);
        std::unique_ptr<Task> originalTemplate;
        if (mode) {
            // The existing one-shot core Sequence moves a prepared child. The native
            // sequence clones its stored template. Identities normalize these representations.
            originalTemplate = s.Make(0, 222);
            static_cast<Sequence&>(*root).tasks.push_back(s.Make(0, 222));
        }
        s.active = true;
        m.SetTaskSecondary(root.release(), slot);
        Append(out, s.Snapshot()); Append(out, s.States());
        out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
        s.active = false;
    } else throw std::runtime_error("unknown fixture tag");
    s.active = false;
    return out;
}
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("task_manager_slots");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            std::size_t inputs{};
            const auto out = Run(r, inputs);
            report.Case();
            report.Check(r, "output count", static_cast<std::int64_t>(r.values.size() - inputs), static_cast<std::int64_t>(out.size()));
            for (std::size_t i = 0; i < out.size() && inputs + i < r.values.size(); ++i) {
                const auto label = "field " + std::to_string(i);
                report.Check(r, label.c_str(), r.At(inputs + i), out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
}
