// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision and paths in
// docs/notes/set_pieces.ru.md. Verified against gta_sa.exe 1.0 US.
#include "SetPieces.h"
#include <bit>
#include <cmath>

namespace sa {
namespace {
// _ftol (0x821B40): truncate to signed int64, then retain AX. Integer
// indefinite for non-finite/out-of-int64 inputs has a zero low word.
std::int16_t Compress(float value) {
    const float scaled = value * 4.0f;
    if (!std::isfinite(scaled) || scaled >= 0x1p63f || scaled < -0x1p63f) { return 0; }
    return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(static_cast<std::int64_t>(scaled)));
}
void Put(std::span<std::uint8_t> bytes, std::size_t offset, std::uint32_t value, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) { bytes[offset + i] = static_cast<std::uint8_t>(value >> (8 * i)); }
}
std::uint32_t Get(std::span<const std::uint8_t> bytes, std::size_t offset, std::size_t size) {
    std::uint32_t value{};
    for (std::size_t i = 0; i < size; ++i) { value |= std::uint32_t{bytes[offset + i]} << (8 * i); }
    return value;
}
std::array<std::uint8_t, 210 * 32> EncodePieces(const SetPiecesState& state) {
    std::array<std::uint8_t, 210 * 32> data{};
    for (std::size_t i = 0; i < state.pieces.size(); ++i) {
        const auto& p = state.pieces[i];
        Put(data, i * 32, p.lastActivationTime, 4);
        for (std::size_t j = 0; j < 12; ++j) { Put(data, i * 32 + 4 + j * 2, static_cast<std::uint16_t>(p.coordinates[j]), 2); }
        data[i * 32 + 28] = p.type;
        for (std::size_t j = 0; j < 3; ++j) { data[i * 32 + 29 + j] = p.reserved[j]; }
    }
    return data;
}
} // namespace

// 0x4994F0 (body 0x1562350): records survive reinitialisation.
void SetPiecesInit(SetPiecesState& state) { state.count = 0; state.debug = false; }

// 0x499500: AddOne does not reset LastActivationTime or the padding bytes.
void SetPiecesAddOne(SetPiecesState& state, std::uint8_t type, const std::array<float, 12>& c) {
    if (state.count >= SetPiecesState::kCapacity) { return; }
    auto& piece = state.pieces[state.count];
    piece.type = type;
    for (std::size_t axis = 0; axis < 2; ++axis) {
        piece.coordinates[axis] = Compress(c[axis] < c[axis + 2] ? c[axis] : c[axis + 2]);
        piece.coordinates[axis + 2] = Compress(c[axis] > c[axis + 2] ? c[axis] : c[axis + 2]);
    }
    constexpr std::array<std::size_t, 8> order{4, 5, 8, 9, 6, 7, 10, 11};
    for (std::size_t i = 0; i < order.size(); ++i) { piece.coordinates[i + 4] = Compress(c[order[i]]); }
    ++state.count;
}

// 0x49AA00 (body 0x1569C50): one eighth each frame, truncating both boundaries.
void SetPiecesUpdate(SetPiecesState& state, std::uint32_t frame,
                     const std::function<void(std::int32_t, SetPiece&)>& update) {
    const auto batch = static_cast<std::int32_t>(frame & 7);
    for (std::int32_t i = batch * state.count / 8; i < (batch + 1) * state.count / 8; ++i) {
        update(i, state.pieces[i]);
    }
}

// 0x5D3C70: two storage calls, including the inactive tail.
bool SetPiecesSave(const SetPiecesState& state, const SetPiecesSaveBuffer& write) {
    std::array<std::uint8_t, 4> count{};
    Put(count, 0, static_cast<std::uint32_t>(state.count), 4);
    write(count);
    const auto data = EncodePieces(state);
    write(data);
    return true;
}

// 0x5D3CA0: native saves are little endian; debug is not part of this block.
bool SetPiecesLoad(SetPiecesState& state, const SetPiecesLoadBuffer& read) {
    std::array<std::uint8_t, 4> count{};
    Put(count, 0, static_cast<std::uint32_t>(state.count), 4);
    read(count);
    state.count = std::bit_cast<std::int32_t>(Get(count, 0, 4));
    auto data = EncodePieces(state);
    read(data);
    for (std::size_t i = 0; i < state.pieces.size(); ++i) {
        auto& p = state.pieces[i];
        p.lastActivationTime = Get(data, i * 32, 4);
        for (std::size_t j = 0; j < 12; ++j) { p.coordinates[j] = std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(Get(data, i * 32 + 4 + j * 2, 2))); }
        p.type = data[i * 32 + 28];
        for (std::size_t j = 0; j < 3; ++j) { p.reserved[j] = data[i * 32 + 29 + j]; }
    }
    return true;
}

// 0x5FFE60: mission peds scan first; replacement releases even a same-vehicle reference.
void ScanForVehiclesInRange(std::uint32_t& closest, const VehicleScanPed& ped,
                            const VehicleScanServices& services) {
    if (!services.isAlive()) { return; }
    if (ped.vehicle && ped.inVehicle) {
        if (ped.createdBy == 2) { services.scanEntities(); }
        if (closest) { services.cleanReference(closest); }
        closest = ped.vehicle;
        if (closest) { services.registerReference(closest); }
    } else { services.scanEntities(); }
}
} // namespace sa
