#include "WorldPlayerQueries.h"
#include "OracleFixture.h"
#include <array>
#include <cstdio>
#include <exception>
#include <vector>

namespace {
using Values = std::vector<std::int64_t>;
using sa::oracle::Record;
void Append(Values& out, const Values& values) { out.insert(out.end(), values.begin(), values.end()); }
sa::Vector3 Vec(const Record& r, std::size_t i) { return {r.F32(i), r.F32(i + 1), r.F32(i + 2)}; }
Values Bits(const sa::Vector3& v) {
    return {sa::oracle::BitsOfFloat(v.x), sa::oracle::BitsOfFloat(v.y), sa::oracle::BitsOfFloat(v.z)};
}
Values Scene(const Record& r) {
    std::array<sa::WorldPlayerEntity, 7> entities{};
    for (unsigned i = 0; i < entities.size(); ++i) {
        const auto start = 12 + i * 14;
        auto& e = entities[i];
        e.handle = i + 1;
        e.hasMatrix = r.At(start) != 0;
        e.placementPosition = Vec(r, start + 1);
        e.placementHeading = r.F32(start + 4);
        e.speed = Vec(r, start + 5);
        e.matrix.forward = {r.F32(start + 8), r.F32(start + 9), 0};
        e.matrix.position = Vec(r, start + 10);
        e.vehicleType = r.I32(start + 13);
    }
    sa::WorldPlayerQueries queries;
    queries.focus = static_cast<std::uint8_t>(r.U32(0));
    queries.generatedAroundCamera = r.At(1) != 0;
    queries.camera = entities[6];
    for (unsigned i = 0; i < 2; ++i) {
        const auto start = 2 + i * 5;
        auto& slot = queries.players[i];
        slot.ped = r.At(start) ? &entities[i * 3] : nullptr;
        slot.vehicle = r.At(start + 1) ? &entities[i * 3 + 1] : nullptr;
        slot.remote = r.At(start + 2) ? &entities[i * 3 + 2] : nullptr;
        slot.inVehicle = r.At(start + 3) != 0;
        slot.wanted = r.U32(start + 4);
    }
    auto handle = [](const sa::WorldPlayerEntity* e) -> std::int64_t { return e ? e->handle : 0; };
    auto reference = [&](const sa::Vector3& v) -> Values {
        std::int64_t ref = 0;
        auto identify = [&](const sa::WorldPlayerEntity& e) {
            if (&v == &e.placementPosition) ref = e.handle * 10 + 1;
            else if (&v == &e.matrix.position) ref = e.handle * 10 + 2;
            else if (&v == &e.speed) ref = e.handle * 10 + 3;
        };
        for (const auto& e : entities) identify(e);
        identify(queries.camera);
        Values result{ref};
        Append(result, Bits(v));
        return result;
    };
    sa::EntryExitManager interiors;
    auto& entries = interiors.MutableEntryExits();
    entries.resize(4);
    for (unsigned i = 0; i < 4; ++i) {
        const auto start = 111 + 10 * i;
        auto& e = entries[i];
        e.left = r.F32(start);
        e.bottom = r.F32(start + 1);
        e.right = r.F32(start + 2);
        e.top = r.F32(start + 3);
        e.entranceZ = r.F32(start + 4);
        e.exitPosition = Vec(r, start + 5);
        e.area = static_cast<std::uint8_t>(r.U32(start + 8));
        e.link = r.I32(start + 9);
    }
    interiors.SetStack(r.I32(110), {r.I32(151), r.I32(152), r.I32(153), r.I32(154)});
    Values out;
    for (const auto player : {-2147483647 - 1, -2, -1, 0, 1}) {
        const unsigned index = player < 0 ? queries.focus : static_cast<unsigned>(player);
        const auto& slot = queries.players[index];
        Append(out, {handle(queries.Ped(player)), queries.Wanted(player),
                     handle(queries.Vehicle(player, false)), handle(queries.Vehicle(player, true)),
                     handle(queries.Train(player)), slot.ped != nullptr});
        if (slot.ped) {
            out.push_back(handle(queries.Entity(player)));
            Append(out, reference(queries.Speed(player)));
        }
        const auto& focused = queries.players[queries.focus];
        const bool focusedVehicle = focused.ped && focused.vehicle && focused.inVehicle;
        const bool validCentre = queries.generatedAroundCamera || slot.remote || focusedVehicle || slot.ped;
        out.push_back(validCentre);
        if (validCentre) {
            Append(out, reference(queries.Centre(player)));
            Append(out, Bits(queries.CentreForMap(player, interiors)));
        }
    }
    for (unsigned player = 0; player < 2; ++player) {
        Append(out, reference(queries.CentreNoSniperShift(player)));
        const auto& slot = queries.players[player];
        const bool validHeading = slot.ped || slot.remote;
        out.push_back(validHeading);
        if (validHeading) out.push_back(sa::oracle::BitsOfFloat(queries.Heading(player)));
    }
    return out;
}

Values Pool(const Record& r, std::size_t& inputs) {
    const auto count = r.U32(0);
    std::vector<sa::WorldDummySlot> slots(count);
    for (unsigned i = 0; i < count; ++i)
        slots[i] = {r.At(2) ? 0u : i + 1, static_cast<std::uint8_t>(r.U32(3 + i))};
    inputs = 3 + count;
    Values visits;
    sa::Matrix matrix;
    sa::WorldRepositionModel model;
    sa::WorldRepositionServices services;
    services.groundZ = [](const sa::Vector3&) -> float { throw std::runtime_error("unexpected pool ground query"); };
    services.updateRenderMatrix = [](std::uint32_t) { throw std::runtime_error("unexpected pool render update"); };
    services.updateRenderFrame = services.updateRenderMatrix;
    sa::RepositionCertainWorldObjects(slots, [&](std::uint32_t handle) {
        visits.push_back(handle);
        if (r.At(1) && handle > 1) slots[handle - 2].poolFlags ^= 128;
        sa::RepositionOneWorldObject(handle, matrix, false, model, services);
    });
    Values out{static_cast<std::int64_t>(visits.size())};
    Append(out, visits);
    for (const auto& slot : slots) out.push_back(slot.poolFlags);
    return out;
}

Values Object(const Record& r, std::size_t& inputs) {
    sa::WorldRepositionModel model;
    model.hasCollisionData = r.At(2) != 0;
    model.minZ = r.F32(3);
    model.maxZ = r.F32(4);
    sa::Matrix matrix{Vec(r, 5), Vec(r, 8), Vec(r, 11), Vec(r, 14)};
    std::size_t cursor = 18;
    const auto nboxes = r.U32(17);
    for (unsigned i = 0; i < nboxes; ++i) {
        model.boxes.push_back({Vec(r, cursor), Vec(r, cursor + 3)});
        cursor += 6;
    }
    const auto nspheres = r.U32(cursor++);
    for (unsigned i = 0; i < nspheres; ++i) {
        model.sphereCentres.push_back(Vec(r, cursor));
        cursor += 3;
    }
    const bool floor = r.At(cursor++) != 0;
    const float groundLevel = r.F32(cursor++);
    sa::WorldRepositionModelIndices indices;
    const auto simpleIndex = r.U32(cursor++);
    const auto lampIndex = r.U32(cursor++);
    const auto atomicFlags = static_cast<std::uint16_t>(r.U32(cursor++));
    if (r.U32(0) & 1) indices.groundAligned.at(simpleIndex) = 2500;
    if (r.U32(0) & 4) indices.lamps.at(lampIndex) = 2500;
    if (r.U32(0) & 8) indices.buoy = 2500;
    sa::ClassifyWorldRepositionModel(model, 2500, atomicFlags, indices);
    inputs = cursor;
    Values trace;
    sa::WorldRepositionServices services;
    services.groundZ = [&](const sa::Vector3& probe) {
        trace.push_back(1);
        Append(trace, Bits(probe));
        // The native oracle executes the vertical query over an empty world or a synthetic
        // floor below the first probe. A buoy's subsequent query result is deliberately unused.
        return floor ? groundLevel : 0.f;
    };
    services.updateRenderMatrix = [&](std::uint32_t) {
        Append(trace, {2, sa::oracle::BitsOfFloat(matrix.position.z)});
    };
    services.updateRenderFrame = [&](std::uint32_t) {
        Append(trace, {3, sa::oracle::BitsOfFloat(matrix.position.z)});
    };
    sa::RepositionOneWorldObject(1, matrix, r.At(1) != 0, model, services);
    Values out;
    for (const auto& v : {matrix.right, matrix.forward, matrix.up, matrix.position}) Append(out, Bits(v));
    out.push_back(static_cast<std::int64_t>(trace.size()));
    Append(out, trace);
    return out;
}
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: world_player_queries_comparison <fixture>\n");
        return 2;
    }
    try {
        sa::oracle::Mismatches report("world_player_queries");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::size_t inputs = 155;
            Values actual;
            if (r.tag == "P") actual = Scene(r);
            else if (r.tag == "D") actual = Pool(r, inputs);
            else if (r.tag == "O") actual = Object(r, inputs);
            else { report.Unknown(r); continue; }
            report.Check(r, "output length", static_cast<std::int64_t>(r.values.size() - inputs),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t i = 0; i < actual.size() && i + inputs < r.values.size(); ++i)
                report.Check(r, ("output " + std::to_string(i)).c_str(), r.At(inputs + i), actual[i]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "world_player_queries_comparison: %s\n", e.what());
        return 1;
    }
}
