#include "VehicleAuxiliary.h"
#include <bit>

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Vehicles/Vehicle.cpp. The player's 1.0 US executable is the behavioral reference.
namespace sa {
// CVehicle::ChangeLawEnforcerState (0x6D2330).
void ChangeVehicleLawEnforcerState(std::uint32_t& flags, std::int32_t& count, std::uint8_t state) {
    const bool current = (flags & 1) != 0;
    if (current == (state != 0)) return;
    if (state) flags |= 1;
    else flags &= ~1u;
    count = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(count) + (state ? 1u : 0xFFFFFFFFu));
}
// CVehicle::ShufflePassengersToMakeSpace (0x6D2450): no rearrangement is performed.
bool ShuffleVehiclePassengersToMakeSpace() { return true; }
// CVehicle::ExtinguishCarFire (0x6D2460).
void ExtinguishVehicleFire(VehiclePhysicsState& car, CarDamageState& damage,
    FireManager& fires, FireWorld& world) {
    if (car.status != 5) car.health = car.health > 300.f ? car.health : 300.f;
    if (damage.fireSlot != -1) {
        fires.fires[static_cast<std::size_t>(damage.fireSlot)].flags &= ~fire_flag::CreatedByScript;
        fires.Extinguish(damage.fireSlot, world);
        damage.fireSlot = -1;
    }
    if (damage.vehicleType == 0) {
        if (damage.manager.GetEngineStatus() >= 225) damage.manager.SetEngineStatus(215);
        damage.burnTimer = 0.f;
    }
}
// CVehicle::ActivateBomb (0x6D24F0).
void ActivateVehicleBomb(CarDamageState& damage, garages::Garages& garageState,
    const std::function<std::int32_t()>& playerPed) {
    const auto type = damage.bombAndLights & 7;
    if (type == 1) {
        damage.bombAndLights = static_cast<std::uint8_t>((damage.bombAndLights & 0xF8) | 4);
        damage.bombTimer = 7000;
        damage.whoDetonatedMe = playerPed();
        garageState.TriggerMessage("GA_12", -1, 3000, -1);
    } else if (type == 2) {
        damage.bombAndLights = static_cast<std::uint8_t>((damage.bombAndLights & 0xF8) | 5);
        garageState.TriggerMessage("GA_12", -1, 3000, -1);
    }
}
// CVehicle::ActivateBombWhenEntered (0x6D2570).
void ActivateVehicleBombWhenEntered(VehiclePhysicsState& car, CarDamageState& damage,
    const std::function<void(std::int32_t&)>& registerReference) {
    if (damage.hasDriver) {
        if (!(car.vehicleLowerFlags & VehicleFlag::kDriverLastFrame) && (damage.bombAndLights & 7) == 5) {
            damage.bombTimer = 1000;
            damage.whoDetonatedMe = damage.bombOwner;
            if (damage.whoDetonatedMe != -1) registerReference(damage.whoDetonatedMe);
        }
        car.vehicleLowerFlags |= VehicleFlag::kDriverLastFrame;
    } else {
        car.vehicleLowerFlags &= ~VehicleFlag::kDriverLastFrame;
    }
}
// CVehicle::HeightAboveCeiling (0x6D2600).
float HeightAboveVehicleCeiling(float height, std::int32_t flightModel) {
    if (flightModel == 1 || flightModel == 2) {
        if (height < 500.f) return -1.f;
        if (height < 950.f) return height - 500.f;
        if (height < 1500.f) return -1.f;
        return (height - 1000.f) + 500.f;
    }
    return height < 800.f ? -1.f : height - 800.f;
}
// SetVehicleAtomicVisibilityCB, object overload (0x6D2690).
VehicleComponentAtomic* SetVehicleAtomicVisibility(VehicleComponentAtomic& atomic, std::int32_t selection) {
    if (atomic.id & 3) atomic.objectFlags = (atomic.id & 3) == selection ? 4 : 0;
    return &atomic;
}
// SetVehicleAtomicVisibilityCB, frame overload (0x6D26D0).
VehicleComponentFrame* SetVehicleFrameVisibility(VehicleComponentFrame& frame, std::int32_t selection) {
    for (auto* object : frame.objects) SetVehicleAtomicVisibility(*object, selection);
    for (auto* child : frame.children) SetVehicleFrameVisibility(*child, selection);
    return &frame;
}
// SetCompAlphaCB (0x6D2950): low byte only, preserve RGB.
VehicleComponentMaterial* SetVehicleComponentAlpha(VehicleComponentMaterial& material, std::int32_t alpha) {
    material.color[3] = static_cast<std::uint8_t>(alpha);
    return &material;
}
// CVehicle::SetComponentAtomicAlpha (0x6D2960).
void SetVehicleComponentAtomicAlpha(VehicleComponentAtomic& atomic, std::int32_t alpha) {
    atomic.geometry->flags |= 0x40;
    for (auto* material : atomic.geometry->materials) SetVehicleComponentAlpha(*material, alpha);
}
// CVehicle::UpdatePassengerList (0x6D29E0): clear a stale count, never recount occupied seats.
void UpdateVehiclePassengerCount(std::uint8_t& count, std::uint8_t occupiedSeats) {
    if (!count || !occupiedSeats) count = 0;
}
// CVehicle::SetGettingInFlags (0x6D3000).
void SetVehicleGettingInFlags(std::uint8_t& flags, std::uint8_t bits) { flags |= bits; }
// CVehicle::SetGettingOutFlags (0x6D3020).
void SetVehicleGettingOutFlags(std::uint8_t& flags, std::uint8_t bits) { flags |= bits; }
// CVehicle::ClearGettingInFlags (0x6D3040, patched load at 0x403844).
void ClearVehicleGettingInFlags(std::uint8_t& flags, std::uint8_t bits) { flags &= ~bits; }
}
