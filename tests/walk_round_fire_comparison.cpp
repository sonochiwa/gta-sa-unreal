// Original geometry and task transitions, without gameplay stubs. The native wrappers' local
// detour must be written by the route (the oracle observes this); direct geometry keeps an
// explicitly seeded output. docs/notes/walk_round_fire.ru.md.
#include "Source/SaGameCore/Private/WalkRoundFireTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;

Vector3 ReadVector(const sa::oracle::Record& r, std::size_t n) {
    return {r.F32(n), r.F32(n + 1), r.F32(n + 2)};
}
void Vector(Values& out, const Vector3& v) {
    out.insert(out.end(), {sa::oracle::BitsOfFloat(v.x), sa::oracle::BitsOfFloat(v.y),
                           sa::oracle::BitsOfFloat(v.z)});
}
void Recipe(Values& out, const WalkRoundFire& task) {
    out.insert(out.end(), {task.Type(), task.parent != nullptr, task.sub != nullptr, task.moveState});
    Vector(out, task.firePosition);
    out.push_back(sa::oracle::BitsOfFloat(task.fireRadius));
    Vector(out, task.target);
}
void Child(Values& out, const WalkRoundFire& task) {
    if (!task.sub || task.sub->Type() != 900) throw std::runtime_error("expected GoToPoint child");
    const auto& child = static_cast<const GoToPoint&>(*task.sub);
    out.insert(out.end(), {child.Type(), child.parent == &task, child.moveState});
    Vector(out, child.target);
    out.insert(out.end(), {sa::oracle::BitsOfFloat(child.radius), child.circled, child.newTarget,
                          (child.stopRequested ? 2 : 0) | (child.reached ? 4 : 0) | (child.firstFrame ? 16 : 0)});
}
Values Run(const sa::oracle::Record& r, Context& c) {
    WalkRoundFire task(r.I32(0), ReadVector(r, 1), r.F32(4), ReadVector(r, 5));
    c.ped.matrix.position = ReadVector(r, 8);
    Values out;
    if (r.tag == "G") {
        task.startPosition = ReadVector(r, 11);
        Vector3 detour = ReadVector(r, 14);
        task.ComputeDetourTarget(c.ped.matrix.position, detour);
        Vector(out, detour);
        return out;
    }
    Recipe(out, task);
    task.SetSubTask(task.CreateFirstSubTask(c));
    Vector(out, task.startPosition);
    Child(out, task);
    auto& child = static_cast<GoToPoint&>(*task.sub);
    child.circled = static_cast<std::uint8_t>(r.U32(15));
    child.newTarget = r.U32(16) != 0;
    const auto mode = r.I32(17);
    if (mode == 1) child.target.x += 1.0f;
    else if (mode == 2) child.radius = std::nextafter(0.5f, 1.0f);
    else if (mode == 3) child.target.x = sa::oracle::FloatFromBits(0x7FC12345);
    child.stopRequested = true;
    child.reached = true;
    c.ped.matrix.position = ReadVector(r, 11);
    auto* original = task.sub.get();
    auto next = task.ControlSubTask(c);
    out.push_back(!next && !task.dropSubTask && task.sub.get() == original);
    Vector(out, task.startPosition);
    Child(out, task);
    auto& currentChild = static_cast<GoToPoint&>(*task.sub);
    currentChild.circled = 15;
    currentChild.newTarget = false;
    next = task.ControlSubTask(c);
    out.push_back(!next && !task.dropSubTask && task.sub.get() == original);
    Child(out, task);
    const auto clone = task.Clone();
    if (!clone) throw std::runtime_error("unexpected allocation failure");
    Recipe(out, *clone);
    out.push_back(task.CreateNextSubTask(c) == nullptr);
    return out; // Complex owns and destroys its actual GoToPoint child.
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("walk_round_fire");
        sa::CollisionWorld collision;
        sa::SurfaceInfos surfaces;
        sa::PedPhysicsWorld physics(collision, surfaces);
        sa::PedPhysicsState ped;
        sa::PlayerPedState player;
        sa::AnimBlendClump clump;
        sa::AnimManager anims;
        sa::PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            if (record.tag != "G" && record.tag != "L") { report.Unknown(record); continue; }
            report.Case();
            const auto actual = Run(record, context);
            constexpr std::size_t offset = 18;
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "walk_round_fire_comparison: %s\n", error.what());
        return 1;
    }
}
