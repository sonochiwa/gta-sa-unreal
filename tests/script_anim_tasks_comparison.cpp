#include "ScriptAnimTasks.h"
#include "OracleFixture.h"

#include <array>
#include <memory>
#include <new>

// Fail only the next nothrow task allocation; normal STL allocations are unaffected.
static bool failTaskAllocation{};
static int taskAllocations{};
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    ++taskAllocations;
    if (failTaskAllocation) {
        failTaskAllocation = false;
        return nullptr;
    }
    try { return ::operator new(size); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }

namespace {
using Values = std::vector<std::int64_t>;
using sa::oracle::BitsOfFloat;

void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
Values Base(const sa::ScriptAnimTask& t) {
    return {t.anim != nullptr, int(t.finished) | (t.dontInterrupt << 1) | (t.holdLastFrame << 2),
            t.timer.start, t.timer.interval, t.timer.started, t.timer.stopped};
}
Values Named(const sa::NamedAnimTask& t) {
    Values a{t.Type()};
    Append(a, Base(t));
    Append(a, {BitsOfFloat(t.blend), t.hierarchy != nullptr, t.time,
               BitsOfFloat(t.offset.x), BitsOfFloat(t.offset.y), BitsOfFloat(t.offset.z), t.flags,
               (t.runInSequence << 4) | (t.offsetAtEnd << 5) | (t.offsetAvailable << 6),
               t.name == "clip", t.block == "block"});
    return a;
}
Values Timed(const sa::TimedAnimTask& t) {
    Values a{t.Type()};
    Append(a, Base(t));
    Append(a, {t.group, t.animId, BitsOfFloat(t.blend), BitsOfFloat(t.blendOut), t.duration});
    return a;
}
struct Services final : sa::ScriptAnimServices {
    sa::AnimBlendHierarchy hierarchy;
    sa::AnimBlendAssociation association;
    Values trace;
    int found{1}, lookups{};
    sa::NamedAnimTask* task{};
    sa::AnimRwMatrix* matrix{};
    bool* hierarchyFlag{};
    explicit Services(int found = 1) : association(std::array{1}, hierarchy), found(found) {
        association.animId = -123;
        association.blendAmount = 1;
    }
    const sa::AnimBlendHierarchy* FindHierarchy(std::string_view block, std::string_view name) override {
        ++lookups;
        return found == 1 && block == "block" && name == "clip" ? &hierarchy : nullptr;
    }
    sa::AnimBlendAssociation& BlendNamed(const sa::AnimBlendHierarchy* h, std::uint32_t flags, float blend) override {
        trace = {2, h == &hierarchy, flags, BitsOfFloat(blend), task->timer.start, task->timer.started};
        return association;
    }
    void UpdateRpHAnim() override {
        trace = {3, *hierarchyFlag ? 0x800000 : 0, task->offsetAvailable ? 0x40 : 0};
        matrix->right.x = 2;
    }
};
Values Association(const Services& s, int kind) {
    const auto& a = s.association;
    return {a.flags, static_cast<int>(a.callbackType), kind, bool(a.callback), BitsOfFloat(a.blendDelta)};
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("script_anim_tasks");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values out;
            std::size_t inputs{};
            if (r.tag == "N") {
                inputs = 6;
                Services s(r.I32(4));
                const auto options = r.U32(3);
                sa::NamedAnimTask t(s, "clip", "block", r.U32(0), r.F32(1), r.I32(2), (options & 1) != 0,
                                   (options & 2) != 0, (options & 4) != 0, (options & 8) != 0);
                out = Named(t);
                t.anim = &s.association; t.finished = true; t.offsetAvailable = true;
                t.timer = {0xFFFFFFFE, -7, true, true}; t.offset = {9, -2, 8};
                taskAllocations = 0;
                failTaskAllocation = r.I32(5) != 0;
                auto clone = t.Clone(s);
                out.push_back(bool(clone));
                if (clone) Append(out, Named(*clone));
                Append(out, {s.lookups, taskAllocations});
            } else if (r.tag == "T") {
                inputs = 9;
                Services s;
                std::unique_ptr<sa::TimedAnimTask> t;
                if (r.I32(5)) t = std::make_unique<sa::TimedAnimTask>(r.I32(0), r.I32(1), r.F32(2), r.F32(3), r.I32(4), r.I32(6), r.I32(7) != 0);
                else t = std::make_unique<sa::TimedAnimTask>(r.I32(0), r.I32(1), r.F32(2), r.F32(3), r.I32(4), r.I32(7) != 0);
                out = Timed(*t);
                t->anim = &s.association; t->finished = true; t->dontInterrupt = true;
                t->timer = {0xFFFFFFF0, -9, true, true};
                taskAllocations = 0;
                failTaskAllocation = r.I32(8) != 0;
                auto clone = t->Clone();
                out.push_back(bool(clone));
                if (clone) Append(out, Timed(*clone));
                Append(out, {taskAllocations});
                t.reset();
                Append(out, Association(s, 0));
            } else if (r.tag == "S") {
                inputs = 5;
                Services s;
                const auto options = r.U32(1);
                auto t = std::make_unique<sa::NamedAnimTask>(s, "clip", "block", r.U32(0), 4.0f, r.I32(2),
                                                           (options & 1) != 0, (options & 2) != 0, (options & 4) != 0, (options & 8) != 0);
                s.task = t.get();
                t->timer = {123, 321, true, r.I32(4) != 0};
                t->StartAnim(s, r.U32(3));
                out = Named(*t);
                out.push_back(t->animId);
                Append(out, Association(s, options & 4 ? 2 : 1));
                Append(out, s.trace);
                t.reset();
                Append(out, Association(s, 0));
            } else if (r.tag == "F") {
                inputs = 4;
                Services s;
                auto& h = s.hierarchy;
                sa::AnimBlendSequence sequence;
                sequence.hasTranslation = true; sequence.boneId = 1;
                sequence.frames = {{{0,0,0,1}, 1, {-4,2,8}}, {{0,0,0,1}, 1, {8,-6,4}}};
                h.sequences.push_back(std::move(sequence));
                s.association.nodes.resize(1);
                auto& node = s.association.nodes.front();
                node.sequence = &h.sequences.front(); node.association = &s.association;
                node.current = 1; node.previous = 0; node.remainingTime = r.F32(3);
                s.association.flags = static_cast<std::uint16_t>(r.U32(0));
                s.association.blendAmount = r.F32(2);
                s.association.callbackType = static_cast<sa::AnimCallbackType>(r.I32(1));
                sa::NamedAnimTask t;
                t.anim = &s.association;
                s.association.callback = [&t](auto& a) { t.FinishMovePed(a); };
                t.FinishMovePed(s.association);
                out = Base(t);
                Append(out, {t.offsetAvailable ? 0x40 : 0, BitsOfFloat(t.offset.x), BitsOfFloat(t.offset.y), BitsOfFloat(t.offset.z)});
                Append(out, Association(s, s.association.callbackType == sa::AnimCallbackType::Delete && !t.finished ? 1 : 2));
                // Copy it before invocation: it may replace itself with the delete callback.
                auto callback = s.association.callback;
                callback(s.association);
                Append(out, Base(t));
            } else if (r.tag == "O") {
                inputs = 15;
                Services s;
                sa::NamedAnimTask t;
                t.offsetAvailable = true;
                t.offset = {r.F32(0), r.F32(1), r.F32(2)};
                sa::AnimRwMatrix m;
                m.right = {r.F32(3), r.F32(4), r.F32(5)};
                m.up = {r.F32(6), r.F32(7), r.F32(8)};
                m.at = {r.F32(9), r.F32(10), r.F32(11)};
                m.pos = {r.F32(12), r.F32(13), r.F32(14)};
                bool flag{};
                s.task = &t; s.matrix = &m; s.hierarchyFlag = &flag;
                t.OffsetPedPosition(s, m, flag);
                out = {BitsOfFloat(m.pos.x), BitsOfFloat(m.pos.y), BitsOfFloat(m.pos.z), t.offsetAvailable ? 0x40 : 0, flag};
                Append(out, s.trace);
            } else if (r.tag == "D") {
                sa::NamedAnimTask t;
                out = Base(t); out.push_back(t.Type());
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
