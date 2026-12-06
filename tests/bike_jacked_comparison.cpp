// CTaskSimpleBikeJacked against the executable: generated, asset-free state and service traces.
#include "BikeJacked.h"
#include "AudioSpeech.h"
#include "OracleFixture.h"

#include <array>
#include <cstdio>
#include <exception>
#include <vector>

namespace {
using namespace sa;
using namespace sa::bikejacked;
using sa::oracle::BitsOfFloat;
constexpr std::size_t N = 33;
using Values = std::vector<std::int64_t>;

struct Host final : World {
    const sa::oracle::Record& r;
    Task original, copy;
    Task* active{&original};
    Ped ped;
    Vehicle vehicle;
    Animation initial{0.0f, 17.0f, Callback::BikeHit};
    Animation blended{0.0f, 17.0f, Callback::BikeHit};
    std::array<Animation, 3> dragging;
    Values trace;

    explicit Host(const sa::oracle::Record& record) : r(record) {
        initial.callbackTask = &original;
        blended.callbackTask = &original;
        original.vehicle = r.At(0) ? 10 : None;
        original.draggingPed = r.At(1) ? 20 : None;
        original.door = r.I32(2);
        original.downTime = r.I32(3);
        original.wasDriver = static_cast<std::uint8_t>(r.At(4));
        original.finished = r.At(5) != 0;
        original.animation = r.At(6) ? &initial : nullptr;
        original.finishAnimation = r.I32(7);
        if (r.At(8)) {
            LineUpPedWithCar util;
            util.offset = {1.0f, -2.0f, 3.0f};
            util.z = -77.0f;
            util.endTimeMs = 0xFFFFFFFE;
            util.mode = 2;
            util.door = 11;
            original.utility = util;
        }
        ped.handle = 30;
        ped.inVehicle = r.At(9) != 0;
        ped.type = r.U32(10);
        ped.ownVehicle = r.At(11) == 0 ? None : r.At(11) == 1 ? 10 : 11;
        ped.femaleForAudio = r.At(19) != 0;
        vehicle.driver = r.At(12) ? 30 : 20;
        vehicle.rideAnimationGroup = -12345;
        vehicle.audioType = VehicleTypeForAudio(static_cast<std::int8_t>(r.At(18)));
        vehicle.moveSpeed = {r.F32(27), r.F32(28), r.F32(29)};
        vehicle.damageNormal = {r.F32(30), r.F32(31), r.F32(32)};
        for (std::size_t i = 0; i < 3; ++i) dragging[i].currentTime = r.F32(14 + i);
    }

    template<class... T> void Log(T... values) {
        (trace.push_back(static_cast<std::int64_t>(values)), ...);
    }
    void RegisterReference(Handle& handle, Reference slot) override {
        Log(1, slot, handle, active->finishAnimation);
        if (r.U32(24) & (1u << static_cast<std::uint8_t>(slot))) handle = None;
    }
    void CleanUpReference(Handle& handle, Reference slot) override {
        Log(2, slot, handle, active->finishAnimation);
    }
    bool AllocateTask() override { Log(3); return r.At(22) != 0; }
    bool AllocateUtility() override { Log(4); return r.At(23) != 0; }
    static void Utility(Values& out, const LineUpPedWithCar& u) {
        out.insert(out.end(), {BitsOfFloat(u.offset.x), BitsOfFloat(u.offset.y), BitsOfFloat(u.offset.z),
            BitsOfFloat(u.z), u.endTimeMs, static_cast<std::uint32_t>(u.mode), static_cast<std::uint32_t>(u.door)});
    }
    void FreeUtility(const LineUpPedWithCar& utility) override {
        Log(5);
        Utility(trace, utility);
        Log(active->finishAnimation);
    }
    void SetRadioStation(const Ped& p) override { Log(6, p.handle); }
    void AboutToExitAsDriver(Handle handle) override { Log(7, handle); }
    const Animation* FindAnimation(Handle handle, std::int32_t id) override {
        Log(8, handle, id);
        const std::size_t i = id == 0x16D ? 0 : id == 0x16C ? 1 : 2;
        return r.U32(13) & (1u << i) ? &dragging[i] : nullptr;
    }
    std::uint32_t RandomNumber() override { Log(9, r.U32(17)); return r.U32(17); }
    std::int16_t Say(Handle handle, std::int16_t context) override {
        Log(10, handle, context);
        return static_cast<std::int16_t>(r.At(handle == 30 ? 20 : 21));
    }
    Animation& BlendAnimation(std::int32_t group, std::int32_t id, float delta) override {
        Log(11, group, id, BitsOfFloat(delta), active->finishAnimation);
        return blended;
    }
    void PedJackedAudio(const Ped&) override { Log(12); }
    void AddKnockOffEvent(const Ped&, const Event& event) override {
        const auto& e = event.knockOff;
        Log(13, event.vehicle, event.draggingPed, BitsOfFloat(e.moveSpeed.x), BitsOfFloat(e.moveSpeed.y),
            BitsOfFloat(e.moveSpeed.z), BitsOfFloat(e.collisionImpactVelocity.x), BitsOfFloat(e.collisionImpactVelocity.y),
            BitsOfFloat(e.collisionImpactVelocity.z), BitsOfFloat(e.damageIntensity), BitsOfFloat(e.damage), e.time,
            e.direction, e.victimDriver, e.forceKnockOff, e.type, 0, active->finishAnimation);
        if (e.forcedPed != (event.draggingPed != None)) throw std::runtime_error("inconsistent event reference");
    }
    void SetPedPositionInCar(const Ped& p) override { Log(14, p.handle); }

    Values State(const Task& t) const {
        for (const Animation* a : {&initial, &blended}) {
            if (a->callbackTask != (a->callback == Callback::Default ? nullptr : &original))
                throw std::runtime_error("unexpected animation callback owner");
        }
        Values out{t.vehicle, t.draggingPed, t.door, t.downTime, t.wasDriver, t.finished,
            !t.animation ? 0 : t.animation == &initial ? 1 : 2, t.finishAnimation, t.utility.has_value()};
        if (t.utility) Utility(out, *t.utility);
        else out.insert(out.end(), 7, 0);
        out.insert(out.end(), {BitsOfFloat(initial.blendDelta), static_cast<std::uint8_t>(initial.callback),
                               BitsOfFloat(blended.blendDelta), static_cast<std::uint8_t>(blended.callback)});
        return out;
    }

    Values Run() {
        std::int64_t result = 0;
        Values snapshot;
        const auto& tag = r.tag;
        if (tag == "C") Construct(original, r.At(0) ? 10 : None, r.I32(2), r.I32(3),
            r.At(1) ? 20 : None, static_cast<std::uint8_t>(r.At(4)), *this);
        else if (tag == "K") {
            active = &copy;
            result = Clone(original, copy, *this);
            snapshot = result ? State(copy) : Values(20, -777);
        } else if (tag == "D") Destroy(original, *this);
        else if (tag == "A") result = MakeAbortable(original, r.I32(25));
        else if (tag == "S") result = SetPedPosition(ped, *this);
        else if (tag == "F") FinishAnimBikeHit(original);
        else if (tag == "P") result = ProcessPed(original, ped, vehicle, r.U32(26), *this);
        else if (tag == "T") {
            const auto first = ProcessPed(original, ped, vehicle, r.U32(26), *this);
            Log(20, first);
            FinishAnimBikeHit(original);
            const auto second = ProcessPed(original, ped, vehicle, r.U32(26), *this);
            Log(21, second);
            const auto third = ProcessPed(original, ped, vehicle, r.U32(26), *this);
            Log(22, third);
            Destroy(original, *this);
        } else throw std::runtime_error("unknown case " + tag);
        Values out{result, GetTaskType()};
        const auto state = State(original);
        out.insert(out.end(), state.begin(), state.end());
        out.insert(out.end(), snapshot.begin(), snapshot.end());
        out.push_back(static_cast<std::int64_t>(trace.size()));
        out.insert(out.end(), trace.begin(), trace.end());
        return out;
    }
};
}

int main(int argc, char** argv) {
    if (argc != 2) { std::fprintf(stderr, "usage: bike_jacked_comparison <fixture>\n"); return 2; }
    try {
        sa::oracle::Mismatches report("bike_jacked");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Host host(r);
            const auto actual = host.Run();
            report.Case();
            report.Check(r, "output length", static_cast<std::int64_t>(r.values.size() - N),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t i = 0; i < actual.size() && N + i < r.values.size(); ++i)
                report.Check(r, ("output[" + std::to_string(i) + "]").c_str(), r.At(N + i), actual[i]);
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "bike_jacked: %s\n", e.what()); return 1; }
}
