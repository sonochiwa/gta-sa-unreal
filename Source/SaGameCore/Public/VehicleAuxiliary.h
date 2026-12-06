#pragma once
#include "CarDamage.h"
#include "Fire.h"
#include "Garages.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace sa {
SA_CORE_API void ChangeVehicleLawEnforcerState(std::uint32_t& flags, std::int32_t& count, std::uint8_t state);
SA_CORE_API bool ShuffleVehiclePassengersToMakeSpace();
SA_CORE_API void ExtinguishVehicleFire(VehiclePhysicsState& car, CarDamageState& damage,
    FireManager& fires, FireWorld& world);
// The garage clock is provided by its ordinary per-frame state. Only timed bombs query player.
SA_CORE_API void ActivateVehicleBomb(CarDamageState& damage, garages::Garages& garageState,
    const std::function<std::int32_t()>& playerPed);
SA_CORE_API void ActivateVehicleBombWhenEntered(VehiclePhysicsState& car, CarDamageState& damage,
    const std::function<void(std::int32_t&)>& registerReference);
SA_CORE_API float HeightAboveVehicleCeiling(float height, std::int32_t flightModel);
SA_CORE_API void UpdateVehiclePassengerCount(std::uint8_t& count, std::uint8_t occupiedSeats);
SA_CORE_API void SetVehicleGettingInFlags(std::uint8_t& flags, std::uint8_t bits);
SA_CORE_API void SetVehicleGettingOutFlags(std::uint8_t& flags, std::uint8_t bits);
SA_CORE_API void ClearVehicleGettingInFlags(std::uint8_t& flags, std::uint8_t bits);

struct VehicleComponentMaterial { std::array<std::uint8_t, 4> color{255, 255, 255, 255}; };
struct VehicleComponentGeometry {
    std::uint32_t flags{};
    std::vector<VehicleComponentMaterial*> materials;
};
struct VehicleComponentAtomic {
    std::uint32_t handle{};
    std::uint16_t id{};
    std::uint8_t objectFlags{};
    VehicleComponentGeometry* geometry{};
};
// Object and child order is the host's RenderWare hierarchy order. Pointers are typed host
// references; objects/materials/children must remain alive during traversal, with no cycles.
struct VehicleComponentFrame {
    std::uint32_t handle{};
    std::vector<VehicleComponentAtomic*> objects;
    std::vector<VehicleComponentFrame*> children;
};
SA_CORE_API VehicleComponentAtomic* SetVehicleAtomicVisibility(VehicleComponentAtomic& atomic, std::int32_t selection);
SA_CORE_API VehicleComponentFrame* SetVehicleFrameVisibility(VehicleComponentFrame& frame, std::int32_t selection);
SA_CORE_API VehicleComponentMaterial* SetVehicleComponentAlpha(VehicleComponentMaterial& material, std::int32_t alpha);
SA_CORE_API void SetVehicleComponentAtomicAlpha(VehicleComponentAtomic& atomic, std::int32_t alpha);
}
