// Adapted from Almamu/gtasa-pc-matching, TaskCarAccessories.cpp/.h, GPL-3.0,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8. gta_sa.exe 1.0 US is the reference.
#include "BoatSeatTaskInternal.h"

#include <new>

namespace sa::jumptask {

BoatSeat::BoatSeat(BoatSeatServices& world, std::uint32_t vehicle) : world(world), vehicle(vehicle) {
    if (vehicle) world.RegisterVehicle(this->vehicle);
}

BoatSeat::~BoatSeat() {
    if (vehicle) world.CleanupVehicle(vehicle);
    // Complex destroys the child after the vehicle reference is removed.
}

std::unique_ptr<BoatSeat> BoatSeat::Clone() const {
    return std::unique_ptr<BoatSeat>(new (std::nothrow) BoatSeat(world, vehicle));
}

bool BoatSeat::MakeAbortable(Context& c, int priority, const Event* event) {
    return priority == kAbortImmediate && sub->MakeAbortable(c, priority, event);
}

std::unique_ptr<Task> BoatSeat::CreateFirstSubTask(Context&) {
    const std::int32_t id = (world.ModelFlags(vehicle) & 0x400u) != 0 ? 60 : 81;
    return std::unique_ptr<Task>(new (std::nothrow) RunAnim(400, 0, id, 1.0f, false, 0));
}

} // namespace sa::jumptask
