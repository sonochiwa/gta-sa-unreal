#include "GangJoinGetUp.h"
#include "OracleFixture.h"

#include <vector>

using namespace sa;
using namespace sa::oracle;

namespace {
void Append(std::vector<std::int64_t>& out, const ResponseChild& c) {
    out.insert(out.end(), {c.type, c.target, c.group, c.anim, c.duration,
                          BitsOfFloat(c.blend), BitsOfFloat(c.rate), BitsOfFloat(c.tolerance)});
}
std::int32_t Apply(GangAnimAction action, std::int32_t refs) {
    return refs + (action == GangAnimAction::AddRef ? 1 : action == GangAnimAction::RemoveRef ? -1 : 0);
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        Mismatches checks("gang_join_get_up");
        for (const auto& r : ReadFixture(argv[1])) {
            checks.Case();
            std::vector<std::int64_t> out;
            std::size_t offset{};
            if (r.tag == "C") {
                GangJoinResponse state(static_cast<std::uint8_t>(r.U32(0)));
                out = {state.response, state.animsReferenced};
                state.animsReferenced = true; state.attempts = 9;
                const auto clone = state.Clone();
                out.insert(out.end(), {clone.response, clone.animsReferenced});
                const auto first = state.First(1);
                out.push_back(state.attempts);
                Append(out, first);
                offset = 1;
            } else if (r.tag == "N") {
                GangJoinResponse state(static_cast<std::uint8_t>(r.U32(0)));
                state.animsReferenced = r.U32(1) != 0; state.attempts = r.I32(2);
                const auto next = state.Next(r.I32(3));
                out.push_back(state.attempts); Append(out, next);
                offset = 4;
            } else if (r.tag == "A") {
                GangJoinResponse state(1);
                out.push_back(state.MakeAbortable(r.I32(0))); offset = 1;
            } else if (r.tag == "T") {
                GangJoinResponse state(0);
                state.animsReferenced = r.U32(0) != 0;
                GangJoinInputs in;
                in.gangsBlockLoaded = static_cast<std::uint8_t>(r.U32(1));
                in.playerInVehicle = r.U32(2) != 0; in.playerHasVehicle = r.U32(3) != 0;
                in.playerVehicleSpeed = {r.F32(4), r.F32(5), r.F32(6)};
                in.streamingBusy = r.U32(7) != 0 || r.I32(8) > 5;
                in.pedPosition = {r.F32(9), r.F32(10), -100.0f};
                in.playerPosition = {r.F32(11), r.F32(12), 100.0f};
                in.child = r.U32(13);
                const auto result = ControlGangJoin(state, in);
                auto refs = Apply(result.animation, 100);
                checks.CheckFloat(r, "desired heading", r.At(14), result.desiredHeading);
                out = {state.animsReferenced,
                       result.child == in.child, static_cast<int>(result.animation), refs};
                const auto release = state.ReleaseAnimation();
                out.insert(out.end(), {static_cast<int>(release), state.animsReferenced, Apply(release, refs)});
                offset = 15;
            } else if (r.tag == "G") {
                const auto phase = r.I32(0);
                if (phase == 0) {
                    GetUpStandStill state;
                    out = {state.Type(), state.parent == 0, state.child == 0};
                } else {
                    const auto child = phase == 1 ? GetUpStandStillChild(r.I32(1))
                        : phase == 2 ? FirstGetUpStandStill()
                        : NextGetUpStandStill(r.I32(1), static_cast<std::uint8_t>(r.U32(2)));
                    Append(out, child);
                    if (phase == 3) out.push_back(ControlGetUpStandStill(1) == 1);
                }
                offset = 3;
            } else { checks.Unknown(r); continue; }
            if (r.values.size() != offset + out.size()) throw std::runtime_error("unexpected fixture shape");
            for (std::size_t i = 0; i < out.size(); ++i)
                checks.Check(r, ("field " + std::to_string(i)).c_str(), r.At(offset + i), out[i]);
        }
        return checks.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 2; }
}
