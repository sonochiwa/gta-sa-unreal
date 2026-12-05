#include "GunHitResponseInternal.h"
#include "OracleFixture.h"

#include <vector>

using namespace sa;
using namespace sa::jumptask;
using namespace sa::oracle;

namespace {
struct Scene {
    CollisionWorld world;
    SurfaceInfos surfaces;
    PedPhysicsWorld physics{world, surfaces};
    PedPhysicsState ped;
    PlayerPedState player;
    AnimBlendClump clump;
    AnimManager anims;
    Context context{ped, player, nullptr, clump, anims, physics, {}};
};

struct Probe : Simple {
    Probe(Context& expected, const Event* event, bool answer, std::vector<std::int64_t>& out)
        : expected(expected), event(event), answer(answer), out(out) {}
    ~Probe() override { ++out[5]; }
    std::int32_t Type() const override { return 408; }
    bool MakeAbortable(Context& c, int priority, const Event* e) override {
        ++out[1]; out[2] = priority; out[3] = e == event ? (e ? e->type : 0) : -1;
        out[4] = &c == &expected;
        return answer;
    }
    bool ProcessPed(Context&) override { return false; }
    Context& expected;
    const Event* event;
    bool answer;
    std::vector<std::int64_t>& out;
};

std::vector<std::int64_t> Construction(const Record& r, Scene& s) {
    GunHitResponse task(r.I32(0));
    std::vector<std::int64_t> out{task.Type(), task.parent == nullptr, task.sub == nullptr, task.hitSide};
    auto child = task.CreateFirstSubTask(s.context);
    out.push_back(child != nullptr);
    if (child) {
        auto& anim = static_cast<RunAnim&>(*child);
        out.insert(out.end(), {anim.Type(), anim.group, anim.animId, BitsOfFloat(anim.blend),
                              anim.anim != nullptr, static_cast<int>(anim.finished) | (anim.holdLastFrame << 2)});
    } else out.insert(out.end(), 6, 0);
    // Dirty source: Clone must not copy parent, owned child or scheduler state.
    GunHitResponse parent(1);
    task.parent = &parent;
    task.SetSubTask(std::move(child));
    const auto* original = task.sub.get();
    auto clone = task.Clone();
    out.insert(out.end(), {clone != nullptr, clone->Type(), clone->hitSide,
                          clone->parent == nullptr, clone->sub == nullptr});
    auto controlled = task.ControlSubTask(s.context);
    out.insert(out.end(), {controlled == nullptr && task.sub.get() == original,
                          task.CreateNextSubTask(s.context) == nullptr, task.parent == &parent,
                          task.sub.get() == original});
    return out;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        Scene scene;
        Mismatches checks("gun_hit_response");
        for (const auto& r : ReadFixture(argv[1])) {
            checks.Case();
            std::vector<std::int64_t> out;
            std::size_t offset{};
            if (r.tag == "C") { out = Construction(r, scene); offset = 1; }
            else if (r.tag == "A") {
                out = {0, 0, -99, -99, 0, 0};
                Event event{r.I32(2), 65};
                const Event* input = r.I32(2) ? &event : nullptr;
                {
                    GunHitResponse task(2);
                    task.SetSubTask(std::make_unique<Probe>(scene.context, input, r.I32(1) != 0, out));
                    out[0] = task.MakeAbortable(scene.context, r.I32(0), input);
                }
                offset = 3;
            } else if (r.tag == "D") {
                AnimBlendHierarchy hierarchy;
                AnimBlendAssociation association({}, hierarchy);
                association.blendAmount = r.F32(3); association.blendDelta = r.F32(4);
                association.flags = static_cast<std::uint16_t>(r.U32(5));
                association.SetFinishCallback([](AnimBlendAssociation&) {});
                {
                    GunHitResponse task(r.I32(0));
                    auto child = task.CreateFirstSubTask(scene.context);
                    auto& anim = static_cast<RunAnim&>(*child);
                    anim.anim = r.I32(1) ? &association : nullptr;
                    anim.holdLastFrame = r.I32(2) != 0;
                    task.SetSubTask(std::move(child));
                }
                out = {association.flags, BitsOfFloat(association.blendDelta),
                       static_cast<bool>(association.callback)};
                offset = 6;
            } else { checks.Unknown(r); continue; }
            if (r.values.size() != offset + out.size()) throw std::runtime_error("unexpected fixture shape");
            for (std::size_t i = 0; i < out.size(); ++i)
                checks.Check(r, ("field " + std::to_string(i)).c_str(), r.At(offset + i), out[i]);
        }
        return checks.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 2; }
}
