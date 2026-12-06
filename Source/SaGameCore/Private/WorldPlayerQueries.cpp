#include "WorldPlayerQueries.h"
#include <cmath>
#include <algorithm>

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), b9840f3f9d4783aeb12f178732f70dabe4159495,
// src/Game/Core/player.cpp and World.cpp. Verified against the player's 1.0 US executable.
namespace sa {
const WorldPlayerSlot& WorldPlayerQueries::Resolve(std::int32_t player) const {
    return players[static_cast<std::size_t>(player < 0 ? focus : player)];
}
// FindPlayerPed (0x56E210).
const WorldPlayerEntity* WorldPlayerQueries::Ped(std::int32_t player) const { return Resolve(player).ped; }
// FindPlayerWanted (0x56E230), independent of the ped pointer.
std::uint32_t WorldPlayerQueries::Wanted(std::int32_t player) const { return Resolve(player).wanted; }
// FindPlayerVehicle (0x56E0D0): remote is considered only when the ped is marked in a vehicle.
const WorldPlayerEntity* WorldPlayerQueries::Vehicle(std::int32_t player, bool returnRemote) const {
    const auto& slot = Resolve(player);
    if (!slot.ped || !slot.inVehicle) return nullptr;
    if (returnRemote && slot.remote) return slot.remote;
    return slot.vehicle;
}
// FindPlayerEntity (0x56E120).
const WorldPlayerEntity* WorldPlayerQueries::Entity(std::int32_t player) const {
    const auto& slot = Resolve(player);
    if (slot.inVehicle && slot.vehicle) return slot.vehicle;
    return slot.ped;
}
// FindPlayerSpeed (0x56E090).
const Vector3& WorldPlayerQueries::Speed(std::int32_t player) const { return Entity(player)->speed; }
// FindPlayerTrain (0x56E160).
const WorldPlayerEntity* WorldPlayerQueries::Train(std::int32_t player) const {
    const auto vehicle = Vehicle(player, false);
    return vehicle && vehicle->vehicleType == 6 ? vehicle : nullptr;
}
// FindPlayerCentreOfWorld (0x56E250). The vehicle lookup uses focus, not the selected index.
const Vector3& WorldPlayerQueries::Centre(std::int32_t player) const {
    const auto& slot = Resolve(player);
    if (generatedAroundCamera) return camera.Position();
    if (slot.remote) return slot.remote->Position();
    if (const auto vehicle = Vehicle(-1, false)) return vehicle->Position();
    return slot.ped->Position();
}
// FindPlayerCentreOfWorld_NoSniperShift (0x56E320): the initial index is not focus-resolved.
const Vector3& WorldPlayerQueries::CentreNoSniperShift(std::uint32_t player) const {
    if (generatedAroundCamera) return camera.Position();
    const auto& slot = players[player];
    if (slot.remote) return slot.remote->Position();
    if (const auto vehicle = Vehicle(static_cast<std::int32_t>(player), false)) return vehicle->Position();
    if (slot.ped) return slot.ped->Position();
    static const Vector3 nullVector{};
    return nullVector;
}
// FindPlayerCentreOfWorldForMap (0x56E400).
Vector3 WorldPlayerQueries::CentreForMap(std::int32_t player, const EntryExitManager& interiors) const {
    return interiors.PositionRelativeToOutside(Centre(player));
}
// FindPlayerHeading (0x56E450), fpatan with a matrix, stored heading without one.
float WorldPlayerQueries::Heading(std::uint32_t player) const {
    const auto& slot = players[player];
    const auto entity = slot.remote ? slot.remote : Entity(static_cast<std::int32_t>(player));
    if (!entity->hasMatrix) return entity->placementHeading;
    return static_cast<float>(std::atan2(-static_cast<double>(entity->matrix.forward.x),
                                       static_cast<double>(entity->matrix.forward.y)));
}
// Model classification in CWorld::RepositionOneObject (0x569850).
void ClassifyWorldRepositionModel(WorldRepositionModel& model, std::int16_t modelIndex,
    std::uint16_t atomicFlags, const WorldRepositionModelIndices& indices) {
    const auto matches = [&](std::uint16_t id) { return std::int32_t(modelIndex) == std::int32_t(id); };
    model.groundAligned = std::any_of(indices.groundAligned.begin(), indices.groundAligned.end(), matches);
    model.lamp = std::any_of(indices.lamps.begin(), indices.lamps.end(), matches);
    model.buoy = matches(indices.buoy);
    // CAtomicModelInfo::GetIsAnyTree (0x4212C0 -> 0x156C780).
    const auto tree = atomicFlags & 0x7800;
    model.tree = tree == 0x800 || tree == 0x1000;
}
// CWorld::RepositionOneObject (0x569850), required by the pool walk below.
void RepositionOneWorldObject(std::uint32_t handle, Matrix& matrix, bool hasRenderObject,
    const WorldRepositionModel& model, const WorldRepositionServices& services) {
    const auto sync = [&] {
        if (hasRenderObject) services.updateRenderMatrix(handle);
        services.updateRenderFrame(handle);
    };
    if (model.groundAligned || model.tree) {
        const float height = std::max(model.maxZ - model.minZ, 2.f); // Keep unordered height as native does.
        const Vector3 probe{matrix.position.x, matrix.position.y, matrix.position.z + height};
        matrix.position.z = services.groundZ(probe) - model.minZ;
        sync();
    } else if (model.lamp) {
        const float height = std::max(model.maxZ - model.minZ, 2.f);
        Vector3 best = matrix.position;
        if (model.hasCollisionData) {
            if (model.boxes.size() == 1) {
                const auto& box = model.boxes[0];
                best = TransformPoint(matrix, {(box.min.x + box.max.x) * .5f,
                                                (box.min.y + box.max.y) * .5f, box.min.z});
            } else if (!model.sphereCentres.empty()) {
                best.z = 1000.f;
                for (const auto& centre : model.sphereCentres)
                    if (centre.z < best.z) best = centre;
                if (best.z < 1000.f) best = TransformPoint(matrix, best);
            }
            const Vector3 probe{best.x, best.y, matrix.position.z + height};
            matrix.position.z = services.groundZ(probe) - model.minZ;
            sync();
        }
    }
    if (model.buoy) {
        static_cast<void>(services.groundZ({matrix.position.x, matrix.position.y, matrix.position.z + 2.f}));
        const float height = model.maxZ - model.minZ;
        matrix.position.z = (6.f - .5f * height) + .2f * height;
    }
}
// CWorld::RepositionCertainDynamicObjects (0x56B9C0).
void RepositionCertainWorldObjects(std::span<const WorldDummySlot> slots,
    const std::function<void(std::uint32_t)>& repositionOne) {
    for (std::size_t i = slots.size(); i > 0; --i) {
        const auto& slot = slots[i - 1];
        if (!(slot.poolFlags & 0x80) && slot.handle) repositionOne(slot.handle);
    }
}
}
