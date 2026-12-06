// CTaskComplexUseSwatRope: replay executable state and ordered host service traces.
#include "SwatRope.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>

namespace {
using namespace sa;
using namespace sa::swatrope;
using sa::oracle::BitsOfFloat;
using Values = std::vector<std::int64_t>;
constexpr std::size_t N = 42;

struct Host final : World {
    const sa::oracle::Record& r;
    Task original, copy;
    Ped ped;
    Heli heli;
    Values trace;
    std::uint32_t aborts{}, events{};
    std::int32_t createdType{-1}, createdPause{};

    explicit Host(const sa::oracle::Record& record) : r(record) {
        original.ropeId = r.I32(0);
        original.positionAlongRope = r.F32(1);
        original.fromHeli = r.At(2) != 0;
        original.heli = r.At(3) ? 10 : None;
        original.subTask = r.At(4) ? 50 : None;
        ped.health = r.F32(15);
        heli.mission = static_cast<std::uint8_t>(r.At(16));
        heli.health = r.F32(17);
        ped.position = {r.F32(18), r.F32(19), r.F32(20)};
        ped.moveSpeed = {r.F32(21), r.F32(22), r.F32(23)};
        ped.currentHeading = r.F32(24);
        ped.aimingHeading = r.F32(25);
        ped.entityFlags = r.U32(26);
        ped.pedFlags = r.U32(27);
    }

    template<class... T> void Log(T... values) {
        (trace.push_back(static_cast<std::int64_t>(values)), ...);
    }
    void RegisterHeli(Handle& handle) override { Log(1, handle); if (r.At(36)) handle = None; }
    void CleanUpHeli(Handle& handle) override { Log(2, handle); }
    bool AllocateTask() override { Log(3, 108); return r.At(35) != 0; }
    void FreeTask() override { Log(5, original.subTask); }
    void DeleteChild(Handle child) override { Log(8, child, original.subTask); }
    Handle CreateChild(std::int32_t type, std::int32_t pauseMs) override {
        Log(3, type);
        if (!r.At(35)) return None;
        createdType = type;
        createdPause = type == Pause ? pauseMs : 0;
        if (type == Pause) Log(4, pauseMs);
        return 60;
    }
    std::int32_t ChildType(Handle child) override { Log(6, child); return r.I32(5); }
    bool AbortChild(Handle child, Ped& p, std::int32_t priority, Handle event) override {
        Log(7, child, priority, event, p.entityFlags, p.pedFlags);
        p.entityFlags ^= r.U32(39);
        p.pedFlags ^= r.U32(40);
        return ((r.U32(34) >> aborts++) & 1) != 0;
    }
    std::int32_t EventType(Handle event) override {
        const auto result = r.I32(8 + events++);
        Log(9, event, result);
        return result;
    }
    void FindGround(Vector3& position) override {
        Log(10, BitsOfFloat(position.x), BitsOfFloat(position.y), BitsOfFloat(position.z));
        position.z = r.F32(29);
        if (r.At(41)) original.subTask = 51;
    }
    bool FindCoorsAlongRope(std::int32_t rope, float fraction, Vector3& position) override {
        Log(11, rope, BitsOfFloat(fraction));
        if (r.At(30)) position = {r.F32(31), r.F32(32), r.F32(33)};
        return r.At(30) != 0;
    }
    void SayRope(const Ped&) override { Log(12); }

    Values State(const Task& t) const {
        return {t.subTask, t.ropeId, BitsOfFloat(t.positionAlongRope), t.fromHeli, t.heli};
    }
    Values Run() {
        std::int64_t result{};
        Values snapshot;
        if (r.tag == "C") {
            if (r.At(2)) Construct(original, r.I32(0), r.At(3) ? 10 : None, *this);
            else Construct(original, r.I32(0));
        } else if (r.tag == "K") {
            result = Clone(original, copy, *this);
            snapshot = result ? State(copy) : Values(5, -777);
        } else if (r.tag == "D") Destroy(original, static_cast<std::uint8_t>(r.At(37)), *this);
        else if (r.tag == "A") result = MakeAbortable(original, ped, r.I32(6), r.At(7) ? 70 : None, *this);
        else if (r.tag == "Q") result = CreateSubTask(r.I32(38), ped, *this);
        else if (r.tag == "F") result = CreateFirstSubTask(ped, *this);
        else if (r.tag == "N") result = CreateNextSubTask(original, ped, *this);
        else if (r.tag == "P") result = ControlSubTask(original, ped, heli, r.F32(28), *this);
        else throw std::runtime_error("unknown case " + r.tag);
        Values out{result};
        const auto state = State(original);
        out.insert(out.end(), state.begin(), state.end());
        out.insert(out.end(), {BitsOfFloat(ped.position.x), BitsOfFloat(ped.position.y), BitsOfFloat(ped.position.z),
            BitsOfFloat(ped.moveSpeed.x), BitsOfFloat(ped.moveSpeed.y), BitsOfFloat(ped.moveSpeed.z),
            BitsOfFloat(ped.health), BitsOfFloat(ped.currentHeading), BitsOfFloat(ped.aimingHeading),
            ped.entityFlags, ped.pedFlags});
        out.insert(out.end(), snapshot.begin(), snapshot.end());
        out.insert(out.end(), {createdType, createdPause, static_cast<std::int64_t>(trace.size())});
        out.insert(out.end(), trace.begin(), trace.end());
        return out;
    }
};
}

int main(int argc, char** argv) {
    if (argc != 2) { std::fprintf(stderr, "usage: swat_rope_comparison <fixture>\n"); return 2; }
    try {
        sa::oracle::Mismatches report("swat_rope");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Host host(r);
            const auto actual = host.Run();
            report.Case();
            report.Check(r, "length", static_cast<std::int64_t>(r.values.size() - N),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t i = 0; i < actual.size() && N + i < r.values.size(); ++i)
                report.Check(r, ("output[" + std::to_string(i) + "]").c_str(), r.At(N+i), actual[i]);
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "swat_rope: %s\n", e.what()); return 1; }
}
