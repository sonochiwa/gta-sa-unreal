// Full native entries / real CarDrive outcomes; portable derived wrappers keep explicit delegates.
#include "CarJack.h"
#include "CarAI.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("car_set_tasks");
        sa::CarTempActionTask trajectory;
        sa::AutoPilot trajectoryPilot;
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::vector<std::int32_t> trace;
            std::int32_t refs = 0;
            sa::CarSlowDraggedOutTask slow, slowClone;
            sa::CarTempActionTask temp, tempClone;
            sa::AutoPilot pilot;
            const auto check = [&](const char* name, std::size_t column, auto actual) {
                report.Check(r, name, r.At(column), actual);
            };
            const auto vehicle = [](bool present) -> std::optional<std::uint32_t> {
                return present ? std::optional<std::uint32_t>{73} : std::nullopt;
            };
            const auto checkTrace = [&](std::size_t column) {
                check("trace length", column, trace.size());
                for (std::size_t i = 0; i < trace.size(); ++i) check("call order", column + 1 + i, trace[i]);
            };
            sa::CarSetTaskServices services;
            services.registerReference = [&](auto&) { trace.push_back(1); ++refs; };
            services.unregisterReference = [&](auto&) { trace.push_back(2); --refs; };
            services.allocateSlowTask = [&]() { trace.push_back(3); return r.I32(2) ? &slowClone : nullptr; };
            services.allocateTempTask = [&]() { trace.push_back(3); return r.I32(2) ? &tempClone : nullptr; };
            services.pilot = [&](std::uint32_t handle) -> sa::AutoPilot& {
                report.Check(r, "resolved vehicle handle", 73, handle);
                return r.tag == "T" || r.tag == "U" ? trajectoryPilot : pilot;
            };
            sa::CarTempActionDrive drive;
            drive.initialize = [&](auto& ref, auto target) {
                trace.push_back(4); ref.parentTask.reset(); ref.vehicle = target;
                if (target) services.registerReference(ref);
            };
            drive.destroy = [&](auto& ref) {
                trace.push_back(5); if (ref.vehicle) services.unregisterReference(ref);
            };
            drive.process = [&](auto& ref) {
                trace.push_back(6); check("target at base entry", 9, ref.vehicle.has_value());
                return r.I32(8) != 0; // measured real native CarDrive outcome, not a native stub
            };
            drive.makeAbortable = [&](auto&, std::int32_t priority, const void* event) {
                trace.push_back(7);
                report.Check(r, "null event passthrough", 0, event != nullptr);
                report.Check(r, "forwarded priority", r.tag == "U" ? 1 : r.I32(1), priority);
                return r.I32(r.tag == "U" ? 1 : 4) != 0;
            };
            if (r.tag == "L") {
                const bool isTemp = r.I32(0) != 0;
                if (isTemp) sa::InitializeCarTempAction(temp, vehicle(r.I32(1)), r.I32(4), r.U32(5), drive);
                else sa::InitializeCarSlowDraggedOut(slow, vehicle(r.I32(1)), r.I32(4), services);
                auto& sourceRef = isTemp ? temp.reference : slow.reference;
                check("type", 6, isTemp ? sa::CarTempActionTaskType() : sa::CarSlowDraggedOutTaskType());
                check("parent presence", 7, sourceRef.parentTask.has_value());
                check("vehicle presence", 8, sourceRef.vehicle.has_value());
                check("source input", 9, isTemp ? temp.action : slow.door);
                check("duration", 10, isTemp ? temp.durationMs : 0);
                check("initial references", 11, refs);
                sourceRef.parentTask = 0x12345678;
                sa::CarTempActionTask* tc = isTemp ? sa::CloneCarTempAction(temp, drive, services) : nullptr;
                sa::CarSlowDraggedOutTask* sc = !isTemp ? sa::CloneCarSlowDraggedOut(slow, services) : nullptr;
                const bool copied = tc || sc;
                check("allocation", 12, copied);
                if (copied) {
                    const auto& ref = isTemp ? tc->reference : sc->reference;
                    check("clone parent", 13, ref.parentTask.has_value());
                    check("clone vehicle", 14, ref.vehicle.has_value());
                    check("clone input", 15, isTemp ? tc->action : sc->door);
                    check("clone duration", 16, isTemp ? tc->durationMs : 0);
                }
                check("clone references", 17, refs);
                if (r.I32(3)) { sourceRef.vehicle.reset(); slowClone.reference.vehicle.reset(); tempClone.reference.vehicle.reset(); refs = 0; }
                if (tc) sa::DestroyCarTempAction(*tc, drive);
                if (sc) sa::DestroyCarSlowDraggedOut(*sc, services);
                check("after clone destruction", 18, refs);
                if (isTemp) sa::DestroyCarTempAction(temp, drive); else sa::DestroyCarSlowDraggedOut(slow, services);
                check("after source destruction", 19, refs);
                checkTrace(20);
            } else if (r.tag == "P" || r.tag == "T") {
                const bool trajectoryCase = r.tag == "T";
                sa::CarTempActionTask& task = trajectoryCase ? trajectory : temp;
                sa::AutoPilot& ap = trajectoryCase ? trajectoryPilot : pilot;
                if (!trajectoryCase) {
                    sa::InitializeCarTempAction(task, vehicle(r.I32(0)), r.I32(3), r.U32(4), drive);
                    ap.tempAction = static_cast<std::uint8_t>(r.U32(5)); ap.tempActionTime = r.U32(6);
                } else if (r.I32(1) == 0) {
                    trajectoryPilot = {};
                    sa::InitializeCarTempAction(task, std::nullopt, r.I32(2), r.U32(3), drive);
                }
                if (trajectoryCase && r.I32(4)) ap.tempAction = 0;
                trace.clear();
                const bool result = sa::ProcessCarTempAction(task, vehicle(r.I32(trajectoryCase ? 5 : 1)), r.U32(7), drive, services);
                check("process", 10, result); check("target", 11, task.reference.vehicle.has_value());
                check("consumed action", 12, task.action); check("stored byte action", 13, ap.tempAction);
                check("finish time", 14, ap.tempActionTime); checkTrace(15);
            } else if (r.tag == "A" || r.tag == "U") {
                const bool trajectoryCase = r.tag == "U";
                sa::CarTempActionTask& task = trajectoryCase ? trajectory : temp;
                sa::AutoPilot& ap = trajectoryCase ? trajectoryPilot : pilot;
                if (!trajectoryCase) sa::InitializeCarTempAction(task, vehicle(r.I32(0)), 7, 100, drive);
                ap.tempAction = trajectoryCase ? 7 : 127; ap.tempActionTime = trajectoryCase ? 123 : 0xFFFFFFFEu;
                trace.clear();
                const bool result = sa::MakeCarTempActionAbortable(task, trajectoryCase ? 1 : r.I32(1), trajectoryCase ? 77 : r.U32(3), drive, services);
                check("abort", trajectoryCase ? 2 : 5, result);
                check("aborted action", trajectoryCase ? 3 : 6, ap.tempAction);
                check("aborted finish", trajectoryCase ? 4 : 7, ap.tempActionTime);
                checkTrace(trajectoryCase ? 5 : 8);
            } else if (r.tag == "S") check("slow abort", 1, sa::MakeCarSlowDraggedOutAbortable());
            else report.Unknown(r);
        }
        // The derived wrapper passes event identity to the base; its event-specific
        // bike handling is outside the native NPC/empty-clump fixture domain.
        sa::CarTempActionTask forwarding;
        sa::CarTempActionDrive forwardingDrive;
        sa::CarSetTaskServices forwardingServices;
        int event;
        bool forwarded = false;
        forwardingDrive.makeAbortable = [&](auto&, std::int32_t priority, const void* actual) {
            forwarded = priority == INT32_MIN && actual == &event;
            return false;
        };
        if (sa::MakeCarTempActionAbortable(forwarding, INT32_MIN, 0, forwardingDrive,
                forwardingServices, &event) || !forwarded)
            throw std::runtime_error("abort event/priority forwarding");
        return report.Finish();
    } catch (const std::exception& error) { std::fprintf(stderr, "car_set_tasks: %s\n", error.what()); return 1; }
}
