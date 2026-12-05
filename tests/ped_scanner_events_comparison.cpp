#include "PedScannerEvents.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using Values = std::vector<std::int64_t>;
void Response(Values& out, const PerceptionResponse& response) {
    out.insert(out.end(), {response.base.timeActive, response.base.valid, response.witnessedFirstHand,
                          response.task, response.facialTask});
}
PedThreat Ped(bool present, std::int32_t id = 42) {
    return present ? PedThreat{PedThreat::Kind::Ped, id} : PedThreat{};
}
Values Run(const sa::oracle::Record& r, std::size_t& offset) {
    Values out;
    if (r.tag == "R") {
        offset = 5;
        PedBasicEvent source{r.I32(3), r.U32(4) != 0};
        out = {RevivedEventType(), RevivedEventLifeTime(), RevivedEventPriority(),
               RevivedAffectsPed(static_cast<std::uint8_t>(r.U32(0)), r.U32(1) != 0)};
        const auto clone = CloneRevivedEvent(source, r.U32(2) != 0);
        out.push_back(clone.has_value());
        if (clone) out.insert(out.end(), {clone->timeActive, clone->valid});
    } else if (r.tag == "C") {
        offset = 3;
        if (r.U32(0) == 0) {
            const auto event = MakeScriptedAttractorEvent(r.U32(2), r.U32(1) ? 42u : 0u);
            Response(out, event.response);
            out.insert(out.end(), {event.effect, event.entity, event.forceUse});
        } else if (r.U32(0) == 1) {
            const auto event = MakeSeenCopEvent(Ped(r.U32(1) != 0));
            Response(out, event.response);
            out.push_back(event.acquaintance.id);
        } else {
            const auto event = MakeSeenPanickedEvent(Ped(r.U32(1) != 0));
            Response(out, event.response);
            out.push_back(event.panickedPed.id);
        }
    } else if (r.tag == "P") {
        offset = 8;
        const auto event = MakeSeenPanickedEvent(Ped(r.U32(0) != 0, r.U32(0) == 2 ? 9 : 7));
        const SeenPanickedQuery query{r.I32(1) == 0 || r.I32(1) == 1, r.U32(0) == 2,
                                     r.U32(2) != 0, r.U32(3) != 0,
                                     {r.F32(5), r.F32(6), r.F32(7)}, {}};
        out.push_back(SeenPanickedAffectsPed(event, query));
    } else if (r.tag == "A") {
        offset = 1;
        AttractorScanResults results;
        for (std::size_t i = 0; i < 10; ++i) {
            results.entities[i] = static_cast<std::uint32_t>(i + 1);
            results.effects[i] = static_cast<std::uint32_t>(i + 11);
            results.minimumDistanceSquared[i] = -100.0f - static_cast<float>(i);
        }
        ClearAttractorScanResults(results, r.F32(0));
        for (auto v : results.entities) out.push_back(v);
        for (auto v : results.effects) out.push_back(v);
        for (auto v : results.minimumDistanceSquared) out.push_back(sa::oracle::BitsOfFloat(v));
    } else if (r.tag == "S") {
        offset = 6;
        VehiclePotentialCollisionScanner timer{r.U32(0), r.U32(1), r.U32(2) != 0, r.U32(3) != 0};
        std::int64_t calls = 0, limit = 0, fired = 0;
        ScanPedEventsNow(timer, r.I32(4), r.U32(5), [&](auto& current, std::int32_t maxVehicles) {
            ++calls;
            limit = maxVehicles;
            if (&current != &timer) throw std::runtime_error("scanner must receive its own timer");
            if (current.Due(r.U32(5))) ++fired; // matches native empty-primary-task scan
        });
        out = {timer.start, timer.interval, timer.started, timer.reset, calls, limit, fired};
    } else throw std::runtime_error("unknown fixture tag");
    return out;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("ped_scanner_events");
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            std::size_t offset{};
            const auto actual = Run(record, offset);
            report.Check(record, "length", static_cast<std::int64_t>(record.values.size() - offset),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t n = 0; n < std::min(actual.size(), record.values.size() - offset); ++n)
                report.Check(record, "state/result", record.At(offset + n), actual[n]);
        }
        return report.Finish();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "ped_scanner_events_comparison: %s\n", error.what()); return 1;
    }
}
