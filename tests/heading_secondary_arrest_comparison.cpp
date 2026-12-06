#include "HeadingSecondaryArrest.h"
#include "PedReactionInternal.h"
#include "OracleFixture.h"

#include <vector>
using namespace sa;
using namespace sa::jumptask;
using namespace sa::oracle;
using Values = std::vector<std::int64_t>;

namespace {
std::int64_t B(float v) { return BitsOfFloat(v) & 0xFFFFFFFFLL; }
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
struct Parent : Complex {
    explicit Parent(std::int32_t type) : type(type) {}
    std::int32_t Type() const override { return type; }
    std::unique_ptr<Task> CreateFirstSubTask(Context&) override { return nullptr; }
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; }
    std::int32_t type;
};
struct IkHost : HeadingIkHost {
    void LookAt(const IkLookAtInfo& i, std::int32_t priority) override {
        Append(trace, {6, i.entity, i.duration, i.offsetBone, B(i.offset.x), B(i.offset.y), B(i.offset.z),
                       i.useTorso, B(i.speed), i.blendDuration, priority});
    }
    void AbortLookAt(std::uint32_t blendMs) override { Append(trace, {7, blendMs}); }
    Values trace;
};
struct SecondaryHost : SecondaryBehaviourHost {
    SecondaryTaskToken Current(std::int32_t) override { return current; }
    bool Abort(SecondaryTaskToken task, std::int32_t priority) override { Append(trace, {1, task, priority}); return answer; }
    SecondaryTaskToken CloneTask(SecondaryTaskToken task) override { Append(trace, {2, task}); return 2; }
    void Install(SecondaryTaskToken task, std::int32_t slot) override {
        Append(trace, {4, task, slot}); if (current) DestroyTask(current); current = task;
    }
    void DestroyTask(SecondaryTaskToken task) noexcept override { Append(trace, {3, task}); }
    SecondaryTaskToken current{};
    bool answer{};
    Values trace;
};
struct ArrestHost : ArrestCleanupHost {
    ArrestHost(AnimBlendAssociation& anim, ArrestLifecycleTarget& target) : anim(anim), target(target) {}
    void CleanUpTargetReference() override { Append(trace, {5, static_cast<bool>(anim.callback), target.pedState}); }
    AnimBlendAssociation& anim;
    ArrestLifecycleTarget& target;
    Values trace;
};
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        Mismatches checks("heading_secondary_arrest");
        for (const auto& r : ReadFixture(argv[1])) {
            checks.Case(); Values out; std::size_t offset{};
            if (r.tag == "H") {
                Parent parent(r.I32(5)); AchieveHeading task(r.F32(6)); IkHost host;
                task.doingIk = r.I32(0) != 0; task.parent = r.I32(5) >= 0 ? &parent : nullptr;
                HeadingIkInputs in;
                in.position = {1, 2, 3}; in.isFocusPlayer = r.I32(1) != 0;
                in.playerControlsDisabled = r.I32(2) != 0; in.onScreen = r.I32(3) != 0;
                in.hasLookAtEntity = r.I32(4) == 3; in.hasSecondaryIk = r.I32(4) != 0;
                task.SetUpIK(in, host); out.push_back(task.doingIk); Append(out, host.trace); offset = 7;
            } else if (r.tag == "Q") {
                AchieveHeading task(0); task.doingIk = r.I32(0) != 0; IkHost host;
                task.QuitIK(r.I32(1) >= 2, host); out.push_back(task.doingIk); Append(out, host.trace); offset = 2;
            } else if (r.tag == "C") {
                Parent parent(999); AchieveHeading task(r.F32(0), r.F32(1), r.F32(2));
                task.doingIk = true; task.parent = &parent;
                const auto clone = task.Clone();
                out = {clone->Type(), clone->parent == nullptr, clone->doingIk, B(clone->heading), B(clone->rate), B(clone->tolerance),
                       task.parent == &parent, task.doingIk}; offset = 3;
            } else if (r.tag == "S") {
                SimpleAnimationState state(static_cast<std::uint8_t>(r.U32(0)));
                out = {state.anim != nullptr, static_cast<int>(state.finished) | (static_cast<int>(state.dontInterrupt) << 1)
                    | (static_cast<int>(state.holdLastFrame) << 2)}; offset = 2;
            } else if (r.tag == "B") {
                SecondaryHost host; host.current = r.I32(4) ? 3 : 0; host.answer = r.I32(5) != 0;
                {
                    AffectSecondaryBehaviour task(host, static_cast<std::uint8_t>(r.U32(1)), r.I32(2), r.I32(3) ? 1 : 0);
                    if (r.I32(0) == 0) {
                        const auto clone = task.Clone();
                        out = {clone->Type(), clone->add(), clone->slot(), clone->prototype(), task.prototype()};
                    } else {
                        const auto result = task.ProcessPed(); out = {result, host.current, task.prototype()};
                    }
                }
                Append(out, host.trace); offset = 6;
            } else if (r.tag == "X") {
                SecondaryHost host; AffectSecondaryBehaviour task(host, 0, 0, 0);
                out.push_back(task.MakeAbortable(r.I32(0))); offset = 1;
            } else if (r.tag == "A") {
                AnimBlendHierarchy hierarchy; AnimBlendAssociation association({}, hierarchy);
                association.blendDelta = 2.0f; association.SetDeleteCallback([](AnimBlendAssociation&) {});
                auto* anim = r.I32(1) ? &association : nullptr;
                ArrestLifecycleTarget target{r.I32(2) != 0, r.I32(3) == 0 || r.I32(3) == 1, r.I32(4) != 0, true, r.I32(5)};
                ArrestHost host(association, target);
                if (r.I32(0) == 0) ReleaseArrestPed(anim, target, host);
                else {
                    ArrestAbortEvent event{r.I32(7), r.I32(8) != 0, r.I32(9) != 0};
                    const auto result = AbortArrestPed(anim, target, r.I32(6), event);
                    out = {result, anim != nullptr};
                }
                Append(out, {target.pedState, target.beingArrested, static_cast<bool>(association.callback),
                             static_cast<int>(association.callbackType), B(association.blendDelta)});
                Append(out, host.trace); offset = 10;
            } else { checks.Unknown(r); continue; }
            if (r.values.size() != offset + out.size()) throw std::runtime_error("unexpected fixture shape at line " + std::to_string(r.line));
            for (std::size_t i = 0; i < out.size(); ++i)
                checks.Check(r, ("field " + std::to_string(i)).c_str(), r.At(offset + i), out[i]);
        }
        return checks.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 2; }
}
