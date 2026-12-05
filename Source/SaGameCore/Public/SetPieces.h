#pragma once
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>
#include <span>

namespace sa {
// Adapted from gtasa-pc-matching, Game/Control/setpieces.{h,cpp} (GPL-3.0).
struct SetPiece {
    std::uint32_t lastActivationTime{};
    // Signed quarter units: min, max, generation1, generation2, helper1, helper2; x then y.
    std::array<std::int16_t, 12> coordinates{};
    std::uint8_t type{};
    std::array<std::uint8_t, 3> reserved{}; // preserved native save padding
};
struct SetPiecesState {
    static constexpr std::int32_t kCapacity = 210;
    std::int32_t count{}; // valid runtime range 0..210
    bool debug{};
    std::array<SetPiece, kCapacity> pieces{};
};
SA_CORE_API void SetPiecesInit(SetPiecesState& state); // 0x4994F0
// Input order: activation corners, generation1, helper1, generation2, helper2.
SA_CORE_API void SetPiecesAddOne(SetPiecesState& state, std::uint8_t type,
                                 const std::array<float, 12>& coordinates); // 0x499500
// Dispatch only: caller supplies CSetPiece::Update, including spawning/collision services.
// The callback may change count; the native loop reads it again after each call.
SA_CORE_API void SetPiecesUpdate(SetPiecesState& state, std::uint32_t frame,
                                 const std::function<void(std::int32_t, SetPiece&)>& update); // 0x49AA00
using SetPiecesSaveBuffer = std::function<void(std::span<const std::uint8_t>)>;
using SetPiecesLoadBuffer = std::function<void(std::span<std::uint8_t>)>;
SA_CORE_API bool SetPiecesSave(const SetPiecesState& state, const SetPiecesSaveBuffer& write); // 0x5D3C70
SA_CORE_API bool SetPiecesLoad(SetPiecesState& state, const SetPiecesLoadBuffer& read); // 0x5D3CA0
struct VehicleScanPed {
    std::uint32_t vehicle{}; // 0 is null; all other handles belong to the host
    bool inVehicle{};
    std::uint8_t createdBy{};
};
// Same service boundary as PedListScanServices (ADR 0202).
struct VehicleScanServices {
    std::function<bool()> isAlive;
    std::function<void()> scanEntities; // mode VEHICLE_SCAN (0), same scanner and ped
    std::function<void(std::uint32_t&)> cleanReference;
    std::function<void(std::uint32_t&)> registerReference;
};
// closest has a stable address for the lifetime of a registered reference (ADR 0202).
SA_CORE_API void ScanForVehiclesInRange(std::uint32_t& closest, const VehicleScanPed& ped,
                                        const VehicleScanServices& services); // 0x5FFE60
} // namespace sa
