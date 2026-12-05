#include "ImmediatePedTasks.h"
#include "CarAI.h"
#include "VehiclePhysics.h"
#include "../Private/PedReactionInternal.h"
#include "OracleFixture.h"
#include <array>
#include <new>

namespace {
bool failAllocation{};
struct AllocationFailure {
    explicit AllocationFailure(bool fail) { failAllocation = fail; }
    ~AllocationFailure() { failAllocation = false; }
};
}
// Fail only the Clone object's nothrow allocation; fixture parsing uses normal new.
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    if (failAllocation) return nullptr;
    try { return ::operator new(n); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("immediate_ped_tasks");
        std::array<unsigned, 4> coverage{};
        sa::PathFind paths;
        sa::CarAIState car;
        sa::CrtRandom random;
        sa::jumptask::FallAndGetUp parent(0, 0, 0);
        sa::AnimBlendHierarchy hierarchy;
        sa::AnimBlendAssociation association(std::span<const int>{}, hierarchy);
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            const auto check = [&](const char* name, std::size_t index, auto value) {
                report.Check(r, name, r.At(index), value);
            };
            if (r.tag == "S") {
                ++coverage[0];
                sa::StayInSamePlaceTask source(r.At(0) != 0);
                check("constructor parent", 4, source.parentTask.has_value());
                check("stay type", 5, source.Type());
                bool stay = (r.U32(1) & 0x200000u) != 0;
                check("process", 6, source.Process(stay));
                check("stay projection", 7, (r.U32(1) & ~0x200000u) | (stay ? 0x200000u : 0u));
                check("stay abort", 8, source.MakeAbortable());
                source.parentTask = 99;
                std::unique_ptr<sa::StayInSamePlaceTask> clone;
                { AllocationFailure fail(r.At(2) == 0); clone = source.Clone(); }
                check("stay allocation", 9, clone != nullptr);
                check("stay clone parent", 10, clone && clone->parentTask.has_value());
                check("stay clone setting", 11, clone && clone->enabled);
            } else if (r.tag == "L") {
                ++coverage[1];
                sa::AutoDriverTask source, storage;
                std::vector<std::int32_t> trace;
                std::int32_t refs = 0;
                sa::AutoDriverServices services;
                services.registerReference = [&](auto&) { trace.push_back(1); ++refs; };
                services.unregisterReference = [&](auto&) { trace.push_back(2); --refs; };
                services.allocate = [&]() { trace.push_back(3); return r.At(1) ? &storage : nullptr; };
                source.parentTask = 99;
                sa::InitializeAutoDriver(source, r.At(0) ? std::optional<std::uint32_t>{73} : std::nullopt, services);
                check("auto parent", 4, source.parentTask.has_value());
                check("references", 5, refs);
                source.parentTask = 99;
                auto* clone = sa::CloneAutoDriver(source, services);
                check("auto allocation", 6, clone != nullptr);
                check("auto clone parent", 7, clone && clone->parentTask.has_value());
                check("auto clone target", 8, clone && clone->vehicle.has_value());
                check("clone references", 9, refs);
                if (r.At(2)) { source.vehicle.reset(); storage.vehicle.reset(); refs = 0; }
                check("resolved target", 10, source.vehicle.has_value());
                if (clone) sa::DestroyAutoDriver(*clone, services);
                check("after clone destruction", 11, refs);
                sa::DestroyAutoDriver(source, services);
                check("after destruction", 12, refs);
                check("auto type", 13, sa::AutoDriverTaskType());
                check("auto abort", 14, sa::AutoDriverAbortable());
                check("trace length", 15, trace.size());
                for (std::size_t i = 0; i < trace.size(); ++i) check("reference order", 16 + i, trace[i]);
            } else if (r.tag == "F") {
                ++coverage[2];
                sa::jumptask::ShakeFist source;
                source.parent = &parent;
                source.finished = r.At(1) != 0;
                source.anim = r.At(2) ? &association : nullptr;
                std::unique_ptr<sa::jumptask::ShakeFist> clone;
                { AllocationFailure fail(r.At(0) == 0); clone = source.Clone(); }
                check("fist allocation", 3, clone != nullptr);
                check("fist parent", 4, clone && clone->parent);
                check("fist finished", 5, clone && clone->finished);
                check("fist animation", 6, clone && clone->anim);
                check("fist type", 7, source.Type());
                check("source finished", 8, source.finished);
                check("source animation", 9, source.anim != nullptr);
            } else if (r.tag == "P") {
                ++coverage[3];
                sa::VehiclePhysicsState physics;
                physics.status = static_cast<std::uint8_t>(r.U32(0) >> 3);
                physics.vehicleFlags = r.U32(1); physics.vehicleLowerFlags = r.U32(2);
                sa::AutoPilot pilot;
                pilot.onRails = physics.status == 2;
                pilot.mission = static_cast<std::uint8_t>(r.U32(3));
                pilot.cruiseSpeed = static_cast<std::uint8_t>(r.U32(4));
                const auto node = [&](std::size_t n) {
                    return sa::PathNodeAddress{static_cast<std::uint16_t>(r.U32(n)), static_cast<std::uint16_t>(r.U32(n + 1))};
                };
                pilot.currentNode = node(5); pilot.nextNode = node(7); pilot.previousNode = node(9);
                pilot.currentNavi = static_cast<sa::NaviAddress>(r.U32(11));
                pilot.nextNavi = static_cast<sa::NaviAddress>(r.U32(12));
                pilot.previousNavi = static_cast<sa::NaviAddress>(r.U32(13));
                pilot.pathFindNodesCount = static_cast<std::uint16_t>(r.U32(14));
                check("auto process", 15, sa::ProcessAutoDriver(paths, car, pilot, physics, random));
                check("packed status projection", 16, (r.U32(0) & 7) | (static_cast<std::uint32_t>(physics.status) << 3));
                check("engine flags", 17, physics.vehicleFlags); check("lower flags", 18, physics.vehicleLowerFlags);
                check("mission", 19, pilot.mission); check("cruise", 20, pilot.cruiseSpeed);
                check("current area", 21, pilot.currentNode.area); check("current index", 22, pilot.currentNode.node);
                check("next area", 23, pilot.nextNode.area); check("next index", 24, pilot.nextNode.node);
                check("previous area", 25, pilot.previousNode.area); check("previous index", 26, pilot.previousNode.node);
                check("current link", 27, pilot.currentNavi); check("next link", 28, pilot.nextNavi);
                check("previous link", 29, pilot.previousNavi); check("route count", 30, pilot.pathFindNodesCount);
                report.Check(r, "on-rails projection", (r.U32(16) >> 3) == 2, pilot.onRails);
            } else report.Unknown(r);
        }
        if (coverage != std::array<unsigned, 4>{256, 128, 256, 256}) throw std::runtime_error("incomplete fixture");
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
}
