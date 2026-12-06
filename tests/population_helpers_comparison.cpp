// Replay synthetic cases against the actual 1.0 US instructions. No game data is checked in.
#include "PopulationHelpers.h"
#include "TrafficOccupants.h"
#include "ExeTables.h"
#include "OracleFixture.h"
#include <array>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using sa::oracle::Record;
using sa::oracle::Mismatches;

std::array<std::uint32_t*, 15> Counters(sa::PopulationPedCounters& c) {
    return {&c.dealers, &c.gangs[0], &c.gangs[1], &c.gangs[2], &c.gangs[3], &c.gangs[4],
            &c.gangs[5], &c.gangs[6], &c.gangs[7], &c.gangs[8], &c.gangs[9],
            &c.emergency, &c.cops, &c.female, &c.male};
}
void Count(const Record& r, Mismatches& report) {
    sa::PopulationPedCounters c;
    const auto fields = Counters(c);
    for (unsigned i = 0; i < fields.size(); ++i) *fields[i] = r.U32(3 + i);
    bool counted = (r.U32(1) & 4) != 0;
    sa::UpdatePopulationPedCount(c, r.I32(0), counted, static_cast<std::uint8_t>(r.U32(2)));
    const auto flags = (r.U32(1) & ~4u) | (counted ? 4u : 0u);
    report.Check(r, "counted flag", r.At(18), flags);
    for (unsigned i = 0; i < fields.size(); ++i)
        report.Check(r, "counter", r.At(19 + i), *fields[i]);
}

sa::PopulationGroups CabModels(std::uint8_t state) {
    std::vector<sa::PopulationModel> models;
    for (int id : {262, 261, 220, 234, 182, 206}) {
        sa::PopulationModel m;
        m.id = id;
        m.name = "cab" + std::to_string(id);
        m.loaded = state == 1;
        m.streamingState = state;
        models.push_back(m);
    }
    sa::PopulationGroups groups;
    if (!groups.SetModels(models)) throw std::runtime_error("synthetic cab models");
    return groups;
}

void Driver(const Record& r, Mismatches& report) {
    const auto groups = CabModels(static_cast<std::uint8_t>(r.U32(5)));
    sa::TrafficOccupants traffic;
    traffic.cabDriverIndex = r.I32(3);
    sa::CrtRandom random(r.U32(2));
    std::vector<std::int64_t> trace;
    auto callback = [&](int kind, std::int32_t model, std::uint32_t flags = 0) {
        trace.insert(trace.end(), {kind, model, flags});
        if (r.At(6)) traffic.cabDriverIndex = (traffic.cabDriverIndex + 1) % 6;
    };
    sa::PopulationDriverServices services;
    services.defaultCabDriver = [&] {
        return traffic.FindSpecificDriverModelForCar(420, r.U32(4), groups, random);
    };
    services.requestModel = [&](std::int32_t model, std::uint32_t flags) { callback(1, model, flags); };
    services.setModelDeletable = [&](std::int32_t model) { callback(2, model); };
    services.setTxdDeletable = [&](std::int32_t model) { callback(3, model); };
    std::int32_t result = 0;
    if (r.At(0) == 0)
        result = traffic.FindSpecificDriverModelForCar(r.I32(1), r.U32(4), groups, random);
    else if (r.At(0) == 1)
        sa::LoadPopulationDriverModels(r.I32(1), services);
    else
        sa::RemovePopulationDriverModels(r.I32(1), services);
    report.Check(r, "driver", r.At(7), result);
    report.Check(r, "random state", r.At(8), random.State());
    report.Check(r, "cab index", r.At(9), traffic.cabDriverIndex);
    report.Check(r, "stream calls", r.At(10), static_cast<std::int64_t>(trace.size() / 3));
    for (std::size_t i = 0; i < trace.size() && i < r.U32(10) * 3u; ++i)
        report.Check(r, "stream trace", r.At(11 + i), trace[i]);

    // Also prove the vector adapter actually used by Traffic, with its normal host boundary.
    if (r.At(0) == 1 && !r.At(6)) {
        sa::TrafficOccupants host;
        host.cabDriverIndex = r.I32(3);
        sa::CrtRandom hostRandom(r.U32(2));
        const auto requested = host.LoadSpecificDriverModelsForCar(r.I32(1), r.U32(4), groups, hostRandom);
        report.Check(r, "host requests", r.At(10), static_cast<std::int64_t>(requested.size()));
        for (std::size_t i = 0; i < requested.size() && i < r.U32(10); ++i)
            report.Check(r, "host requested model", r.At(12 + i * 3), requested[i]);
        report.Check(r, "host random state", r.At(8), hostRandom.State());
        report.Check(r, "host cab index", r.At(9), host.cabDriverIndex);
    }
}

void Gang(const Record& r, Mismatches& report) {
    const unsigned gang = static_cast<std::uint16_t>(r.I32(0));
    const int base = sa::PopulationGroups::TranslatePedGroup(gang + 18, 0);
    const int target = sa::PopulationGroups::TranslatePedGroup(gang + 18, r.U32(1));
    const int first = base == target ? 100 : 200;
    sa::PopulationGroups groups;
    std::vector<sa::PopulationModel> models;
    for (int id = 100; id <= 220; ++id) {
        if (id > 120 && id < 200) continue;
        sa::PopulationModel model;
        model.id = id;
        model.name = "p" + std::to_string(id);
        model.loaded = id >= first && id < first + 21 && ((r.U32(6) >> (id - first)) & 1);
        models.push_back(model);
    }
    if (!groups.SetModels(models)) throw std::runtime_error("synthetic gang models");
    std::string rows;
    for (int row = 0; row < 57; ++row) {
        const int start = row == target ? first : 100;
        const int count = row == base ? r.I32(4) : row == target ? r.I32(5) : 1;
        for (int i = 0; i < count; ++i) rows += "p" + std::to_string(start + i) + " ";
        rows += '\n';
    }
    if (!groups.LoadPedGroups(rows)) throw std::runtime_error("synthetic gang groups");
    sa::CrtRandom random(r.U32(3));
    const auto result = sa::ChoosePopulationGangOccupation(r.I32(0), r.U32(1), r.I32(2) != -1,
                                                         groups, random);
    report.Check(r, "gang model", r.At(7), result);
    report.Check(r, "gang random state", r.At(8), random.State());
}
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: population_helpers_comparison <fixture> <gta_sa.exe>\n");
        return 2;
    }
    try {
        std::string error;
        if (!sa::LoadExeTables(argv[2], error)) throw std::runtime_error(error);
        Mismatches report("population_helpers");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            if (r.tag == "C") Count(r, report);
            else if (r.tag == "D") Driver(r, report);
            else if (r.tag == "G") Gang(r, report);
            else if (r.tag == "M") {
                sa::PopulationModel model;
                model.pedStat = r.I32(0);
                model.pedType = r.I32(1);
                report.Check(r, "sunbather", r.At(2), sa::PopulationGroups::IsSunbather(model));
                report.Check(r, "solicit in car", r.At(3), sa::CanPopulationSolicitPlayerInCar(model));
                report.Check(r, "jeer", r.At(4), sa::CanPopulationJeerAtStripper(model));
            } else if (r.tag == "F") {
                report.Check(r, "solicit on foot", r.At(1), sa::CanPopulationSolicitPlayerOnFoot(r.I32(0)));
            } else if (r.tag == "T") {
                report.Check(r, "effect time", r.At(2), sa::IsPopulationEffectTimeCorrect(
                    static_cast<std::uint8_t>(r.U32(0)), static_cast<std::uint8_t>(r.U32(1))));
            } else if (r.tag == "H") {
                const std::array state{r.U32(0), r.U32(1), static_cast<std::uint32_t>(r.I32(2))};
                const auto ped = sa::AddExistingPopulationPedInCar(state[0], state[1]);
                sa::MovePopulationOutOfAbandonedZones();
                sa::DealWithPopulationZoneChange(r.I32(2), r.I32(3), r.At(4) != 0);
                report.Check(r, "ped identity", r.At(5), ped);
                for (unsigned i = 0; i < state.size(); ++i)
                    report.Check(r, "no-op state", r.At(6 + i), state[i]);
            } else report.Unknown(r);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "population_helpers_comparison: %s\n", error.what());
        return 1;
    }
}
