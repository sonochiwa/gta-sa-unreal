#pragma once
#include "Collision.h"
#include "EntryExits.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace sa {
// Host-resolved entities. Handles replace native pointer identities; referenced snapshots
// must outlive the query and any returned vector reference.
struct WorldPlayerEntity {
    std::uint32_t handle{};
    Vector3 placementPosition{}, speed{};
    float placementHeading{};
    bool hasMatrix{};
    Matrix matrix;
    std::int32_t vehicleType{};
    const Vector3& Position() const { return hasMatrix ? matrix.position : placementPosition; }
};
struct WorldPlayerSlot {
    const WorldPlayerEntity* ped{};
    const WorldPlayerEntity* vehicle{};
    const WorldPlayerEntity* remote{};
    std::uint32_t wanted{};
    bool inVehicle{};
};
// Player/focus indices have the native precondition 0..1. Negative indices resolve to focus
// only on the methods whose native entry explicitly does so. Queries requiring a ped retain
// that precondition; Vehicle, Ped, Wanted, Train and NoSniperShift support their native nulls.
struct SA_CORE_API WorldPlayerQueries {
    std::array<WorldPlayerSlot, 2> players;
    std::uint8_t focus{};
    bool generatedAroundCamera{};
    WorldPlayerEntity camera;

    const WorldPlayerEntity* Ped(std::int32_t player) const;
    std::uint32_t Wanted(std::int32_t player) const;
    const WorldPlayerEntity* Vehicle(std::int32_t player, bool returnRemote) const;
    const WorldPlayerEntity* Entity(std::int32_t player) const;
    const WorldPlayerEntity* Train(std::int32_t player) const;
    const Vector3& Speed(std::int32_t player) const;
    const Vector3& Centre(std::int32_t player) const;
    const Vector3& CentreNoSniperShift(std::uint32_t player) const;
    Vector3 CentreForMap(std::int32_t player, const EntryExitManager& interiors) const;
    float Heading(std::uint32_t player) const;
private:
    const WorldPlayerSlot& Resolve(std::int32_t player) const;
};

struct WorldDummySlot {
    std::uint32_t handle{};
    std::uint8_t poolFlags{0x80}; // High bit marks a free slot; low seven bits are its generation.
};
struct WorldRepositionBox { Vector3 min{}, max{}; };
struct WorldRepositionModel {
    // Set by ClassifyWorldRepositionModel from runtime model indices and AtomicModelInfo flags.
    bool groundAligned{}, tree{}, lamp{}, buoy{};
    float minZ{}, maxZ{};
    bool hasCollisionData{};
    std::vector<WorldRepositionBox> boxes;
    std::vector<Vector3> sphereCentres;
};
struct WorldRepositionModelIndices {
    std::array<std::uint16_t, 21> groundAligned;
    std::array<std::uint16_t, 12> lamps;
    std::uint16_t buoy{0xFFFF};
    WorldRepositionModelIndices() { groundAligned.fill(0xFFFF); lamps.fill(0xFFFF); }
};
SA_CORE_API void ClassifyWorldRepositionModel(WorldRepositionModel& model, std::int16_t modelIndex,
    std::uint16_t atomicFlags, const WorldRepositionModelIndices& indices);
struct WorldRepositionServices {
    std::function<float(const Vector3&)> groundZ;
    std::function<void(std::uint32_t)> updateRenderMatrix;
    std::function<void(std::uint32_t)> updateRenderFrame;
};
// Host provides a materialized matrix, collision geometry and model classifications.
SA_CORE_API void RepositionOneWorldObject(std::uint32_t handle, Matrix& matrix, bool hasRenderObject,
    const WorldRepositionModel& model, const WorldRepositionServices& services);
// Pool traversal only; the host supplies RepositionOneObject for each occupied nonnull slot.
// Slots must retain their storage; a callback may mutate the flags of slots still to be visited.
SA_CORE_API void RepositionCertainWorldObjects(std::span<const WorldDummySlot> slots,
    const std::function<void(std::uint32_t)>& repositionOne);
}
