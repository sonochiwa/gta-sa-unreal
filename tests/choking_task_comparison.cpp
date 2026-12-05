#include "ChokingTask.h"
#include "OracleFixture.h"

#include <algorithm>
#include <array>
#include <new>

using Values = std::vector<std::int64_t>;
static bool failAllocation{};
static Values* allocationTrace{};
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    if (allocationTrace) { allocationTrace->push_back(6); allocationTrace->push_back(!failAllocation); }
    if (failAllocation) { failAllocation = false; return nullptr; }
    try { return ::operator new(n); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }

namespace {
using sa::oracle::BitsOfFloat;
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
struct Services final : sa::ChokingServices {
    sa::AnimBlendHierarchy hierarchy;
    sa::AnimBlendAssociation a1{std::span<const int>{}, hierarchy}, a2{std::span<const int>{}, hierarchy};
    sa::CrtRandom random;
    std::uint32_t now{};
    sa::Vector3 source;
    sa::ChokingTask* watch{};
    std::uint32_t* sourceRef{};
    std::vector<std::pair<std::uint32_t*, int>> refs;
    Values trace;
    int role{};
    Services(std::uint32_t seed, std::uint32_t time) : random(seed), now(time) {
        a1.animId = 21; a2.animId = 10;
        a1.flags = a2.flags = 0x12;
        a1.blendDelta = a2.blendDelta = 2;
        a1.speed = a2.speed = 1;
    }
    void RegisterReference(std::uint32_t& e) override {
        Append(trace, {1, role, e});
        if (!role) sourceRef = &e;
        refs.emplace_back(&e, role);
    }
    void CleanUpReference(std::uint32_t& e) override {
        Append(trace, {2, &e == sourceRef ? 0 : 1, e});
        std::erase_if(refs, [&](const auto& r) { return r.first == &e; });
    }
    void Resolve(std::uint32_t entity) {
        std::erase_if(refs, [&](const auto& r) {
            if (*r.first != entity) return false;
            *r.first = 0;
            return true;
        });
    }
    sa::Vector3 Position(std::uint32_t) override { return source; }
    std::uint32_t Now() override { return now; }
    sa::AnimBlendAssociation& Blend(std::uint32_t, std::int32_t id, float blend) override {
        Append(trace, {4, id, BitsOfFloat(blend), random.State(), watch->remaining, watch->started, watch->teargas, watch->finished});
        now += 13;
        auto& a = id == 21 ? a1 : a2;
        a.animId = id;
        return a;
    }
    void SayCough(std::uint32_t) override {
        Append(trace, {5, watch->remaining, watch->started, watch->finished, random.State()});
    }
    Values Anim(const sa::AnimBlendAssociation& a) const {
        return {static_cast<std::int16_t>(a.animId), a.flags, BitsOfFloat(a.blendDelta), BitsOfFloat(a.speed),
                static_cast<int>(a.callbackType), bool(a.callback), bool(a.callback)};
    }
    Values Output() const {
        const auto count = [&](std::uint32_t h) {
            return std::count_if(refs.begin(), refs.end(), [&](const auto& r) { return *r.first == h; });
        };
        Values out{random.State(), now, count(1), count(2)};
        Append(out, Anim(a1)); Append(out, Anim(a2));
        return out;
    }
};
Values Snapshot(const sa::ChokingTask* t, const Services& s) {
    if (!t) return Values(6, -999);
    return {t->attacker, t->anim == &s.a1 ? 1 : t->anim == &s.a2 ? 2 : 0,
            t->remaining, t->started, t->teargas, t->finished};
}
std::unique_ptr<sa::ChokingTask> Make(Services& s, std::uint32_t attacker, std::uint8_t gas) {
    auto t = std::make_unique<sa::ChokingTask>(s, s.random, attacker, gas);
    s.watch = t.get();
    return t;
}
void Dirty(sa::ChokingTask& t, Services& s, std::uint32_t remaining, std::uint32_t started,
           std::uint8_t finished, std::int32_t anim) {
    t.remaining = remaining; t.started = started; t.finished = finished;
    t.anim = anim == 1 ? &s.a1 : anim == 2 ? &s.a2 : nullptr;
    if (t.anim) t.anim->SetFinishCallback([&t](auto&) { t.DeleteAnimChoke(); });
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("choking_task");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values out;
            std::size_t inputs{};
            if (r.tag == "L") {
                inputs = 7;
                Services s(r.U32(0), r.U32(1));
                auto t = Make(s, r.U32(2), static_cast<std::uint8_t>(r.U32(3)));
                out.push_back(t->Type()); Append(out, Snapshot(t.get(), s));
                Dirty(*t, s, 0xFFFFFFFE, 1, 7, r.I32(6));
                if (r.I32(5) == 1) s.Resolve(1);
                s.role = 1;
                failAllocation = r.I32(4) != 0; allocationTrace = &s.trace;
                auto clone = t->Clone();
                allocationTrace = nullptr; s.role = 0;
                Append(out, Snapshot(t.get(), s)); out.push_back(bool(clone)); Append(out, Snapshot(clone.get(), s));
                if (r.I32(5) == 2) s.Resolve(1);
                Append(out, Snapshot(t.get(), s)); Append(out, Snapshot(clone.get(), s)); Append(out, s.Output());
                t.reset(); clone.reset();
                Append(out, s.Output()); out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
            } else if (r.tag == "P") {
                inputs = 20;
                Services s(r.U32(0), r.U32(1));
                auto t = Make(s, r.U32(2), static_cast<std::uint8_t>(r.U32(3)));
                Dirty(*t, s, r.U32(5), r.U32(6), static_cast<std::uint8_t>(r.U32(7)), r.I32(8));
                sa::ChokingPed ped;
                ped.pedType = r.I32(4); ped.desiredHeading = 0.125f;
                ped.position = {r.F32(10), r.F32(11), r.F32(12)};
                s.source = {r.F32(13), r.F32(14), r.F32(15)};
                ped.forward = {r.F32(16), r.F32(17), r.F32(18)};
                s.trace.clear();
                out.push_back(t->ProcessPed(3, ped, r.F32(9)));
                Append(out, Snapshot(t.get(), s)); out.push_back(BitsOfFloat(ped.desiredHeading)); Append(out, s.Output());
                if (r.I32(19) && t->anim && t->anim->callback) {
                    auto callback = t->anim->callback;
                    callback(*t->anim);
                }
                Append(out, Snapshot(t.get(), s)); t.reset();
                Append(out, s.Output()); out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
            } else if (r.tag == "U") {
                inputs = 9;
                Services s(r.U32(0), r.U32(1));
                auto t = Make(s, r.U32(2), 2);
                Dirty(*t, s, r.U32(6), r.U32(7), static_cast<std::uint8_t>(r.U32(8)), r.I32(5));
                s.trace.clear();
                t->UpdateChoke(3, r.U32(3), static_cast<std::uint8_t>(r.U32(4)));
                Append(out, Snapshot(t.get(), s)); Append(out, s.Output()); t.reset();
                Append(out, s.Output()); out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
            } else if (r.tag == "A") {
                inputs = 4;
                Services s(1, 77);
                auto t = Make(s, 1, 1);
                Dirty(*t, s, 123, 456, static_cast<std::uint8_t>(r.U32(3)), r.I32(2));
                const std::array<std::optional<std::int32_t>, 4> priorities{std::nullopt, 56, 57, 58};
                s.trace.clear();
                out.push_back(t->MakeAbortable(r.I32(0), priorities[r.U32(1)]));
                Append(out, Snapshot(t.get(), s)); Append(out, s.Output()); t.reset();
                Append(out, s.Output()); out.push_back(static_cast<std::int64_t>(s.trace.size())); Append(out, s.trace);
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
