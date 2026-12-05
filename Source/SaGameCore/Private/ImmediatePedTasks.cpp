// Adapted from Almamu/gtasa-pc-matching@b9840f3f9d4783aeb12f178732f70dabe4159495
// (GPL-3.0), TaskBasic.{cpp,h} and TaskCarAccessories.{cpp,h}. Also consulted
// gta-reversed@7beed6d04dc4a113dcce06e096c1d432882896de, the corresponding task files.
// docs/notes/immediate-ped-tasks.ru.md.
#include "ImmediatePedTasks.h"
#include "CarAIMission.h"
#include "VehiclePhysics.h"
#include <new>

namespace sa {
StayInSamePlaceTask::StayInSamePlaceTask(bool value) : enabled(value) {} // 0x62F590
std::int32_t StayInSamePlaceTask::Type() const { return 204; } // 0x62F5B0
bool StayInSamePlaceTask::MakeAbortable() const { return true; } // 0x62F5C0
bool StayInSamePlaceTask::Process(bool& stayInSamePlace) const { // 0x62F5E0
    stayInSamePlace = enabled;
    return true;
}
std::unique_ptr<StayInSamePlaceTask> StayInSamePlaceTask::Clone() const { // 0x635BD0
    return std::unique_ptr<StayInSamePlaceTask>(new (std::nothrow) StayInSamePlaceTask(enabled));
}

void InitializeAutoDriver(AutoDriverTask& task, std::optional<std::uint32_t> vehicle,
    const AutoDriverServices& services) { // 0x648F40
    task.parentTask.reset();
    task.vehicle = vehicle;
    if (task.vehicle) services.registerReference(task);
}
void DestroyAutoDriver(AutoDriverTask& task, const AutoDriverServices& services) { // 0x648FC0
    if (task.vehicle) services.unregisterReference(task);
}
AutoDriverTask* CloneAutoDriver(const AutoDriverTask& source, const AutoDriverServices& services) { // 0x64A2F0
    auto* clone = services.allocate();
    if (clone) InitializeAutoDriver(*clone, source.vehicle, services);
    return clone;
}
std::int32_t AutoDriverTaskType() { return 827; } // 0x648FA0
bool AutoDriverAbortable() { return false; } // 0x648FB0
bool ProcessAutoDriver(const PathFind& paths, const CarAIState& car, AutoPilot& pilot,
    VehiclePhysicsState& physics, CrtRandom& random) { // 0x649020
    CarAIMission::JoinCarWithRoadSystem(paths, car, pilot, random);
    physics.status = 3;
    pilot.onRails = false; // portable projection of the same STATUS_PHYSICS
    pilot.mission = 1;
    pilot.cruiseSpeed = 10;
    // SetEngineOn(true): a broken engine (second flag word, bit 9) is switched OFF.
    if ((physics.vehicleLowerFlags & 0x200u) != 0) physics.vehicleFlags &= ~VehicleFlag::kEngineOn;
    else physics.vehicleFlags |= VehicleFlag::kEngineOn;
    return true;
}
}
