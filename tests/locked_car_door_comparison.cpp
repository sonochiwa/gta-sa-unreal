// Task state and service trace against the executable. Geometry is an explicit wrapper boundary;
// see prepare_locked_car_door_oracle.py and docs/notes/locked_car_door.ru.md.
#include "Source/SaGameCore/Private/LockedCarDoorTaskInternal.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using namespace sa::jumptask;
using Values = std::vector<std::int64_t>;

struct Services final : LockedCarDoorServices {
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation association{std::span<const int>{}, hierarchy};
    VehicleAnimationGroup group;
    LineUpPedWithCar utility;
    std::vector<std::uint32_t*> refs;
    Values trace;
    LockedCarDoor* owner{};
    std::int64_t callbackOwner{};

    std::int64_t CallbackKind() const {
        return association.callback ? 1 : association.callbackType == AnimCallbackType::Finish ? 2 : 0;
    }
    void RegisterVehicle(std::uint32_t& slot) override {
        trace.insert(trace.end(), {1, owner ? 2 : 1});
        refs.push_back(&slot);
    }
    void CleanupVehicle(std::uint32_t& slot) override {
        trace.insert(trace.end(), {2, owner && &slot == &owner->vehicle ? 1 : 2, CallbackKind()});
        std::erase(refs, &slot);
    }
    const VehicleAnimationGroup& AnimationGroup(std::uint32_t) override { return group; }
    AnimBlendAssociation& Blend(Context&, std::int32_t selected, std::int32_t id, float delta) override {
        trace.insert(trace.end(), {3, 1, selected, id, sa::oracle::BitsOfFloat(delta)});
        callbackOwner = 1;
        return association;
    }
    void LineUp(Context&, LineUpPedWithCar* supplied, std::uint32_t vehicle, AnimBlendAssociation* anim) override {
        trace.insert(trace.end(), {4, supplied == &utility, 1, vehicle != 0, anim != nullptr});
    }
    Values AnimState() const {
        return {sa::oracle::BitsOfFloat(association.blendDelta), static_cast<int>(association.callbackType),
                CallbackKind(), association.callback ? callbackOwner : 0};
    }
    Values Snapshot(const LockedCarDoor& task) const {
        Values values{task.Type(), task.IsSimple(), task.parent != nullptr, task.finished,
                      task.anim != nullptr, task.vehicle != 0, task.door, task.utility == &utility};
        const auto state = AnimState();
        values.insert(values.end(), state.begin(), state.end());
        values.push_back(static_cast<std::int64_t>(refs.size()));
        return values;
    }
};

void Append(Values& out, const Values& values) { out.insert(out.end(), values.begin(), values.end()); }

Values Run(const sa::oracle::Record& r, Context& c) {
    Services services;
    services.group.firstGroup = static_cast<std::uint8_t>(r.U32(1));
    services.group.secondGroup = static_cast<std::uint8_t>(r.U32(2));
    services.group.animationFlags = r.U32(3);
    services.association.blendDelta = r.F32(5);
    auto task = std::make_unique<LockedCarDoor>(services, r.U32(4), r.I32(0), &services.utility);
    services.owner = task.get();
    Values out = services.Snapshot(*task);
    for (std::size_t n = 0; n < r.U32(6); ++n) {
        const auto action = r.I32(7 + n);
        std::int64_t result = -1;
        if (action == 0) result = task->ProcessPed(c);
        else if (action >= 1 && action <= 3) result = task->MakeAbortable(c, action - 1, nullptr);
        else if (action == 4) {
            // Invoke the registered callback when live; direct callback entry is also covered
            // before animation creation, just as the executable fixture calls that entry.
            if (task->anim) services.association.callback(services.association);
            else task->FinishAnim();
        } else if (action == 5) {
            for (auto* slot : services.refs) *slot = 0;
            services.refs.clear();
        } else if (action == 6) {
            const auto clone = task->Clone();
            if (!clone) throw std::runtime_error("unexpected allocation failure");
            Append(out, services.Snapshot(*clone));
        } else if (action == 7) result = task->SetPedPosition(c);
        else if (action == 8) task->StartAnim(c);
        else throw std::runtime_error("unknown action");
        out.push_back(result);
        Append(out, services.Snapshot(*task));
    }
    task.reset();
    Append(out, services.AnimState());
    out.push_back(static_cast<std::int64_t>(services.refs.size()));
    out.push_back(static_cast<std::int64_t>(services.trace.size()));
    Append(out, services.trace);
    return out;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("locked_car_door");
        sa::CollisionWorld collision;
        sa::SurfaceInfos surfaces;
        sa::PedPhysicsWorld physics(collision, surfaces);
        sa::PedPhysicsState ped;
        sa::PlayerPedState player;
        sa::AnimBlendClump clump;
        sa::AnimManager anims;
        sa::PedJumpContext context{ped, player, nullptr, clump, anims, physics, {}};
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            if (record.tag != "L") { report.Unknown(record); continue; }
            report.Case();
            const auto actual = Run(record, context);
            const std::size_t offset = 7 + record.U32(6);
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state/trace", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "locked_car_door_comparison: %s\n", error.what());
        return 1;
    }
}
