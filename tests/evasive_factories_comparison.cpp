// Oracle of actual task construction, transitions and fresh cloning; no ProcessPed.
#include "Source/SaGameCore/Private/PedReactionInternal.h"
#include "OracleFixture.h"

#include <iostream>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;

void Append(Values& to, const Values& from) { to.insert(to.end(), from.begin(), from.end()); }

Values Root(const Complex& task, int kind) {
    Values out{task.Type(), task.parent != nullptr, task.sub != nullptr};
    if (kind == 0) {
        const auto& c = static_cast<const EvasiveCower&>(task);
        Append(out, {c.entity.id, oracle::BitsOfFloat(c.direction.x),
                     oracle::BitsOfFloat(c.direction.y), oracle::BitsOfFloat(c.direction.z)});
    } else {
        const auto& c = static_cast<const EvasiveDiveAndGetUp&>(task);
        Append(out, {c.vehicle.id, oracle::BitsOfFloat(c.direction.x),
                     oracle::BitsOfFloat(c.direction.y), oracle::BitsOfFloat(c.direction.z),
                     c.unconsciousTime, c.achieveHeading});
    }
    return out;
}

Values Child(const Task* task) {
    if (!task) return {0};
    Values out{1, task->Type(), task->parent != nullptr};
    switch (task->Type()) {
    case ped_task::AchieveHeading: {
        const auto& t = static_cast<const AchieveHeading&>(*task);
        Append(out, {oracle::BitsOfFloat(t.heading), oracle::BitsOfFloat(t.rate), oracle::BitsOfFloat(t.tolerance)});
        break;
    }
    case ped_task::Cower: {
        const auto& t = static_cast<const RunAnim&>(*task);
        Append(out, {t.group, t.animId, oracle::BitsOfFloat(t.blend),
                     (t.finished ? 1 : 0) | (t.holdLastFrame ? 4 : 0), t.anim != nullptr});
        break;
    }
    case ped_task::EvasiveDive: {
        const auto& t = static_cast<const EvasiveDive&>(*task);
        Append(out, {t.vehicle.id, t.finished, t.anim != nullptr});
        break;
    }
    case ped_task::Pause: {
        const auto& t = static_cast<const Pause&>(*task);
        Append(out, {t.time, t.timer.start, t.timer.interval, t.timer.started, t.timer.stopped});
        break;
    }
    case task_type::SimpleGetUp: {
        const auto& t = static_cast<const GetUp&>(*task);
        Append(out, {t.gotUp, t.finished, t.anim != nullptr});
        break;
    }
    default: throw std::runtime_error("unexpected child type");
    }
    return out;
}

Values Run(const oracle::Record& r, Context& context) {
    const int kind = r.I32(0);
    PedThreat target = r.I32(1) ? PedThreat{PedThreat::Kind::Vehicle, 7} : PedThreat{};
    const Vector3 dir{r.F32(4), r.F32(5), r.F32(6)};
    std::unique_ptr<Complex> root;
    if (kind == 0) root = std::make_unique<EvasiveCower>(target, dir);
    else root = std::make_unique<EvasiveDiveAndGetUp>(target, r.I32(2), dir, r.I32(3) != 0);
    if (r.tag == "C") {
        auto first = root->CreateFirstSubTask(context);
        Values out = Child(first.get());
        root->SetSubTask(std::move(first));
        EvasiveCower parent({}, {});
        root->parent = &parent;
        std::unique_ptr<Complex> clone;
        if (kind == 0) clone = static_cast<EvasiveCower&>(*root).Clone();
        else clone = static_cast<EvasiveDiveAndGetUp&>(*root).Clone();
        Append(out, Root(*clone, kind));
        Append(out, Root(*root, kind));
        return out;
    }
    const auto requested = r.I32(7);
    auto child = kind == 0 ? static_cast<EvasiveCower&>(*root).CreateSubTask(requested)
                           : static_cast<EvasiveDiveAndGetUp&>(*root).CreateSubTask(requested);
    Values out = Root(*root, kind);
    Append(out, Child(child.get()));
    root->SetSubTask(std::move(child));
    // nullptr from ControlSubTask means keep the same child in this hierarchy.
    auto replacement = root->ControlSubTask(context);
    out.push_back(!replacement && !root->dropSubTask);
    if (kind == 0 && root->sub) Append(out, Child(root->CreateNextSubTask(context).get()));
    return out;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::CollisionWorld world;
        sa::SurfaceInfos surfaces;
        sa::PedPhysicsWorld physics(world, surfaces);
        sa::PedPhysicsState ped;
        sa::PlayerPedState player;
        sa::AnimBlendClump clump;
        sa::AnimManager anims;
        sa::PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        sa::oracle::Mismatches check("evasive_factories");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            check.Case();
            if (r.tag != "F" && r.tag != "C") { check.Unknown(r); continue; }
            const auto actual = Run(r, context);
            const std::size_t offset = r.tag == "F" ? 8 : 7;
            check.Check(r, "length", r.values.size() - offset, actual.size());
            for (std::size_t i = 0; i < actual.size(); ++i)
                check.Check(r, ("field " + std::to_string(i)).c_str(), r.At(offset + i), actual[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
