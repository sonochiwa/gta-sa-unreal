#include "PedTaskAnimations.h"
#include "OracleFixture.h"
#include <array>
#include <bit>
#include <cstdio>
#include <exception>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("ground_kick_close_door");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            const auto check = [&](const char* name, std::size_t column, auto actual) { report.Check(r, name, r.At(column), actual); };
            if (r.tag == "G") {
                std::array<sa::VehicleAnimationGroup, 1> groups{};
                groups[0].firstGroup = static_cast<std::uint8_t>(r.U32(2));
                groups[0].secondGroup = static_cast<std::uint8_t>(r.U32(3)); groups[0].animationFlags = r.U32(4);
                std::int32_t group = -777, anim = r.I32(1);
                if (r.I32(5)) {
                    group = anim; sa::ComputeCloseDoorInsideAnimation(groups, 0, r.I32(0), group, group); anim = group;
                } else sa::ComputeCloseDoorInsideAnimation(groups, 0, r.I32(0), group, anim);
                check("group", 6, group); check("animation", 7, anim); continue;
            }
            sa::KickedOnGroundTask kick, kickClone;
            sa::CloseDoorInsideTask close, closeClone;
            sa::AnimBlendHierarchy hierarchy; hierarchy.totalTime = 2.0f;
            sa::AnimBlendAssociation association(std::span<const int>{}, hierarchy);
            sa::AnimBlendClump clump;
            std::array<sa::VehicleAnimationGroup, 1> groups{};
            std::vector<std::int64_t> trace;
            std::int32_t refs = 0;
            const auto optional = [](bool present, std::uint32_t handle) -> std::optional<std::uint32_t> {
                return present ? std::optional{handle} : std::nullopt;
            };
            const auto blend = [&](std::int32_t group, std::int32_t anim, float delta) {
                trace.insert(trace.end(), {2, group, anim, std::bit_cast<std::uint32_t>(delta)});
                association.animId = anim; association.groupId = group; return &association;
            };
            sa::KickedOnGroundServices ks;
            ks.blend = blend; ks.observeHeadPosition = [&]() { trace.push_back(3); };
            ks.allocate = [&]() { trace.insert(trace.end(), {6, 16}); return r.I32(8) ? &kickClone : nullptr; };
            sa::CloseDoorInsideServices cs;
            cs.blend = blend;
            cs.registerReference = [&](auto&) { trace.push_back(4); ++refs; };
            cs.unregisterReference = [&](auto&) { trace.push_back(5); --refs; };
            cs.allocate = [&]() { trace.insert(trace.end(), {6, 28}); return r.I32(15) ? &closeClone : nullptr; };
            cs.processDoor = [&](std::uint32_t vehicle, std::int32_t door, std::int32_t group, std::int32_t anim, float time, bool ped) {
                report.Check(r, "vehicle handle", 73, vehicle);
                trace.insert(trace.end(), {7, door, group, anim, std::bit_cast<std::uint32_t>(time), ped});
            };
            const auto checkTrace = [&](std::size_t column) {
                check("trace length", column, trace.size());
                for (std::size_t i = 0; i < trace.size(); ++i) check("call order/arguments", column + 1 + i, trace[i]);
            };
            const auto checkAnimation = [&](std::size_t column, std::int32_t callbackKind) {
                check("blend delta bits", column, std::bit_cast<std::uint32_t>(association.blendDelta));
                check("time bits", column + 1, std::bit_cast<std::uint32_t>(association.currentTime));
                check("flags", column + 2, association.flags);
                check("callback type", column + 3, static_cast<std::int32_t>(association.callbackType));
                const auto kind = association.callbackType == sa::AnimCallbackType::None ? 0 : association.callback ? callbackKind : 1;
                check("callback identity", column + 4, kind); check("callback context", column + 5, bool(association.callback));
            };
            if (r.tag == "K") {
                association.flags = static_cast<std::uint16_t>(r.U32(5)); association.blendDelta = r.F32(6); association.currentTime = r.F32(7);
                kick.finished = r.I32(1) != 0; kick.animation = r.I32(2) ? &association : nullptr;
                if (kick.animation) association.SetFinishCallback([&](auto&) { sa::FinishKickedOnGround(kick); });
                if (r.I32(3)) { auto& front = clump.associations.emplace_back(std::span<const int>{}, hierarchy); front.flags = 0x800; }
                bool result = false; sa::KickedOnGroundTask* copy = nullptr;
                switch (r.I32(0)) {
                case 0: sa::StartKickedOnGround(kick, clump, ks); break;
                case 1: result = sa::ProcessKickedOnGround(kick, clump, ks); break;
                case 2: result = sa::MakeKickedOnGroundAbortable(kick, r.I32(4)); break;
                case 3: sa::FinishKickedOnGround(kick); break;
                case 4: sa::DestroyKickedOnGround(kick); break;
                case 5: kick.parentTask = 17; kickClone = {17, true, &association}; copy = sa::CloneKickedOnGround(ks); result = copy != nullptr; break;
                }
                check("result", 9, result); check("finished", 10, kick.finished); check("association", 11, kick.animation != nullptr);
                checkAnimation(12, 2); check("clone", 18, copy != nullptr);
                if (copy) { check("clone parent", 19, copy->parentTask.has_value()); check("clone completion", 20, copy->finished); check("clone association", 21, copy->animation != nullptr); }
                check("task type", 22, sa::KickedOnGroundTaskType()); checkTrace(23);
            } else if (r.tag == "C") {
                groups[0].firstGroup = static_cast<std::uint8_t>(r.U32(10)); groups[0].secondGroup = static_cast<std::uint8_t>(r.U32(11));
                groups[0].animationFlags = r.U32(9); groups[0].specialFlags = r.U32(8) * 2;
                association.flags = static_cast<std::uint16_t>(r.U32(14)); association.currentTime = r.F32(12); association.blendDelta = r.F32(13); association.animId = 367;
                sa::InitializeCloseDoorInside(close, optional(r.I32(1), 73), r.I32(2), optional(r.I32(3), 91), cs);
                close.finished = r.I32(4) != 0; close.animation = r.I32(5) ? &association : nullptr;
                if (close.animation) association.SetFinishCallback([&](auto&) { sa::FinishCloseDoorInside(close, groups, 0, cs); });
                bool result = false; sa::CloseDoorInsideTask* copy = nullptr;
                switch (r.I32(0)) {
                case 0: close.parentTask = 17; copy = sa::CloneCloseDoorInside(close, cs); result = copy != nullptr; if (copy) sa::DestroyCloseDoorInside(*copy, cs); break;
                case 1: result = sa::ProcessCloseDoorInside(close, r.I32(7), groups, 0, cs); break;
                case 2: result = sa::MakeCloseDoorInsideAbortable(close, r.I32(6), groups, 0, cs); break;
                case 3: sa::FinishCloseDoorInside(close, groups, 0, cs); break;
                case 4: sa::DestroyCloseDoorInside(close, cs); break;
                }
                check("result", 16, result); check("finished", 17, close.finished); check("association", 18, close.animation != nullptr);
                check("vehicle", 19, close.vehicle.has_value()); check("line-up", 20, close.lineUp.has_value()); checkAnimation(21, 3);
                check("clone", 27, copy != nullptr);
                if (copy) {
                    check("clone parent", 28, copy->parentTask.has_value()); check("clone completion", 29, copy->finished); check("clone association", 30, copy->animation != nullptr);
                    check("clone vehicle", 31, copy->vehicle.has_value()); check("clone line-up", 32, copy->lineUp.has_value()); check("clone door", 33, copy->door);
                }
                check("task type", 34, sa::CloseDoorInsideTaskType()); check("references", 35, refs); checkTrace(36);
            } else if (r.tag == "R") {
                association.flags = 0xFFFF; association.blendDelta = 2.f; association.currentTime = .75f;
                if (r.I32(0) == 0) {
                    auto& front = clump.associations.emplace_back(std::span<const int>{}, hierarchy); front.flags = 0x800;
                    check("first process", 1, sa::ProcessKickedOnGround(kick, clump, ks)); association.callback(association);
                    check("callback finished", 2, kick.finished); check("callback detached", 3, kick.animation != nullptr);
                    check("next process", 4, sa::ProcessKickedOnGround(kick, clump, ks)); checkAnimation(5, 2);
                } else {
                    sa::InitializeCloseDoorInside(close, 73, 10, std::nullopt, cs);
                    check("first process", 1, sa::ProcessCloseDoorInside(close, 0, groups, 0, cs)); association.callback(association);
                    check("callback finished", 2, close.finished); check("callback detached", 3, close.animation != nullptr);
                    check("next process", 4, sa::ProcessCloseDoorInside(close, 0, groups, 0, cs)); checkAnimation(5, 3);
                }
                checkTrace(11);
            } else if (r.tag == "W") {
                groups[0].firstGroup = 12; groups[0].secondGroup = 25; groups[0].animationFlags = 0xFFFFFFFFu;
                association.animId = r.I32(0); association.currentTime = .25f;
                sa::InitializeCloseDoorInside(close, 73, 10, std::nullopt, cs); close.animation = &association;
                check("wide animation process", 1, sa::ProcessCloseDoorInside(close, 0, groups, 0, cs)); checkTrace(2);
            } else report.Unknown(r);
            // The test clump releases its association before task/context teardown.
            association.SetFinishCallback({});
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "ground_kick_close_door: %s\n", e.what()); return 1; }
}
