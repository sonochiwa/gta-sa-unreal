#include "LeaveCar.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("car_wait_tasks");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            const auto check = [&](const char* name, std::size_t index, auto actual) {
                report.Check(r, name, r.At(index), actual);
            };
            sa::CarWaitTask task, clone;
            const auto vehicle = [](bool present) -> std::optional<std::uint32_t> {
                return present ? std::optional<std::uint32_t>{73} : std::nullopt;
            };
            if (r.tag == "L") {
                std::vector<std::int32_t> trace;
                std::int32_t refs = 0;
                sa::CarWaitServices services;
                services.registerReference = [&](auto&) { trace.push_back(1); ++refs; };
                services.unregisterReference = [&](auto&) { trace.push_back(2); --refs; };
                services.allocateTask = [&]() { trace.push_back(3); return r.I32(2) ? &clone : nullptr; };
                task.parentTask = 99;
                const auto kind = static_cast<sa::CarWaitKind>(r.I32(0));
                if (kind == sa::CarWaitKind::Door)
                    sa::InitializeDoorCarWait(task, vehicle(r.I32(1)), r.I32(3), r.I32(4), services);
                else sa::InitializeSlowCarWait(task, vehicle(r.I32(1)), static_cast<sa::WaitToSlowDownType>(r.I32(3)), services);
                check("parent", 5, task.parentTask.value_or(0));
                check("vehicle", 6, task.vehicle.has_value());
                check("task type", 7, sa::CarWaitTaskType(task.kind));
                check("initial references", 8, refs);
                task.parentTask = 0x12345678;
                const auto* copy = sa::CloneCarWait(task, services);
                check("clone allocation", 9, copy != nullptr);
                if (copy) {
                    check("clone parent", 10, copy->parentTask.value_or(0));
                    check("clone vehicle", 11, copy->vehicle.has_value());
                    check("clone input", 12, kind == sa::CarWaitKind::Door ? copy->door : static_cast<std::int32_t>(copy->slowType));
                    check("clone other door", 13, kind == sa::CarWaitKind::Door ? copy->otherDoor : 0);
                }
                check("clone references", 14, refs);
                if (r.I32(18)) { task.vehicle.reset(); clone.vehicle.reset(); refs = 0; }
                if (copy) sa::DestroyCarWait(clone, services);
                check("destroy clone references", 15, refs);
                sa::DestroyCarWait(task, services);
                check("destroy references", 16, refs);
                check("trace length", 17, trace.size());
                for (std::size_t i = 0; i < trace.size(); ++i) check("reference call order", 19 + i, trace[i]);
            } else if (r.tag == "A") {
                if (r.I32(0) == 0) sa::InitializeDoorCarWait(task, 73, 10, 8);
                else sa::InitializeSlowCarWait(task, 73, static_cast<sa::WaitToSlowDownType>(r.I32(5)));
                const sa::CarWaitEvent event{r.I32(2) == 1 ? 9 : 33, r.I32(3) != 0, r.I32(4) != 0};
                check("abort", 6, sa::MakeCarWaitAbortable(task, r.I32(1), r.I32(2) ? &event : nullptr));
                check("slow type after abort", 7, r.I32(0) ? static_cast<std::int32_t>(task.slowType) : r.I32(5));
            } else if (r.tag == "D") {
                sa::InitializeDoorCarWait(task, vehicle(r.I32(0)), r.I32(1), r.I32(2));
                check("door process", 5, sa::ProcessDoorCarWait(task, static_cast<std::uint8_t>(r.I32(3)), static_cast<std::uint8_t>(r.I32(4))));
            } else if (r.tag == "P") {
                if (r.I32(0) == 0) sa::InitializeDoorCarWait(task, vehicle(r.I32(1)), 10, 8);
                else sa::InitializeSlowCarWait(task, vehicle(r.I32(1)), sa::WaitToSlowDownType::StepOrJump);
                const auto pedVehicle = r.I32(2) == 0 ? std::nullopt : std::optional<std::uint32_t>{r.I32(2) == 1 ? 73u : 74u};
                check("placement dispatch", 4, sa::CarWaitRequestsSeatPosition(task, pedVehicle, r.I32(3) != 0));
                check("position task result", 5, true);
            } else report.Unknown(r);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "car_wait_tasks: %s\n", error.what()); return 1;
    }
}
