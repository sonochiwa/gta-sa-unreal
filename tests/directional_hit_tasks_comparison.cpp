#include "../Source/SaGameCore/Private/DirectionalHitTasksInternal.h"
#include "OracleFixture.h"

#include <new>

static bool failAllocation{};
static int allocations{};
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    ++allocations;
    if (failAllocation) { failAllocation = false; return nullptr; }
    try { return ::operator new(n); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }

using Values = std::vector<std::int64_t>;
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
Values State(const sa::jumptask::DirectionalHit* t) {
    if (!t) return Values(9, -999);
    return {t->parent != nullptr, t->anim != nullptr, t->finished, t->dontInterrupt, t->holdLastFrame,
            t->group, t->animId, sa::oracle::BitsOfFloat(t->blend), t->Type()};
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("directional_hit_tasks");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values out;
            std::size_t inputs{};
            if (r.tag == "C") {
                inputs = 3;
                sa::AnimBlendHierarchy hierarchy;
                sa::AnimBlendAssociation association(std::span<const int>{}, hierarchy);
                sa::jumptask::Sequence parent;
                sa::jumptask::DirectionalHit t(static_cast<sa::jumptask::DirectionalHitKind>(r.I32(0)));
                out = State(&t);
                const auto dirty = r.I32(1);
                t.parent = dirty & 1 ? &parent : nullptr;
                t.anim = dirty & 2 ? &association : nullptr;
                const auto flags = (dirty * 3) & 7;
                t.finished = (flags & 1) != 0; t.dontInterrupt = (flags & 2) != 0; t.holdLastFrame = (flags & 4) != 0;
                t.group = -12; t.animId = 777; t.blend = -7; t.type = 65535;
                allocations = 0; failAllocation = r.I32(2) != 0;
                auto clone = t.Clone();
                out.push_back(t.IsInterruptable()); out.push_back(bool(clone));
                Append(out, State(clone.get())); out.push_back(allocations); Append(out, State(&t));
                // No inherited destructor/playback behavior is part of this comparison.
                t.anim = nullptr;
            } else if (r.tag == "H") {
                inputs = 1;
                sa::jumptask::HitHead t;
                out = {t.parent != nullptr, t.finished, t.anim != nullptr};
            } else { report.Unknown(r); continue; }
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
