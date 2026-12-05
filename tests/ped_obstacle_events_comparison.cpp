// Native constructors, real sphere geometry and group membership queries.
#include "PedObstacleEvents.h"
#include "OracleFixture.h"

#include <algorithm>
#include <vector>

namespace {
using namespace sa;
using Values = std::vector<std::int64_t>;

void Response(Values& out, const ObstacleResponse& response) {
    out.insert(out.end(), {response.base.timeActive, response.base.valid, response.witnessedFirstHand,
                          response.task, response.facialTask});
}
void Vector(Values& out, const Vector3& v) {
    out.insert(out.end(), {sa::oracle::BitsOfFloat(v.x), sa::oracle::BitsOfFloat(v.y),
                          sa::oracle::BitsOfFloat(v.z)});
}
Vector3 Read(const sa::oracle::Record& r, std::size_t n) {
    return {r.F32(n), r.F32(n + 1), r.F32(n + 2)};
}
Values Run(const sa::oracle::Record& r, std::size_t& offset) {
    Values out;
    if (r.tag == "C") {
        offset = 7;
        const auto kind = r.U32(0);
        const auto id = r.U32(1) ? 42u : 0u;
        if (kind < 2) {
            const auto event = kind == 0 ? MakeGroupAttackEvent(id) : MakeGroupGatherEvent(id);
            Response(out, event.response);
            out.insert(out.end(), {event.command, event.sourcePed});
        } else {
            auto event = kind == 2 ? MakePotentialRunOverEvent(id)
                       : kind == 3 ? MakePotentialObjectEvent(id, r.I32(2))
                       : kind == 4 ? MakePotentialPedEvent(id, Read(r, 3), r.I32(2))
                                   : MakePotentialVehicleEvent(id, r.I32(2));
            Response(out, event.response);
            out.push_back(event.entity);
            if (kind == 4) Vector(out, event.target);
            if (kind != 2) {
                out.push_back(event.moveState);
            } else {
                out.insert(out.end(), {PotentialRunOverType(), PotentialRunOverLifeTime(),
                                      sa::oracle::BitsOfFloat(PotentialRunOverSoundLevel())});
                event.response.base = {123, true};
                event.response.task = 999;
                event.response.facialTask = 888;
                const auto copy = ClonePotentialRunOverEvent(event, r.U32(6) != 0);
                out.push_back(copy.has_value());
                if (copy) {
                    Response(out, copy->response);
                    out.push_back(copy->entity);
                }
            }
        }
    } else if (r.tag == "F") {
        offset = 10;
        const auto event = MakePotentialFireEvent(Read(r, 4), r.F32(0), r.I32(1));
        Response(out, event.response);
        Vector(out, event.position);
        out.push_back(sa::oracle::BitsOfFloat(event.strength));
        out.push_back(sa::oracle::BitsOfFloat(event.radius));
        out.push_back(event.moveState);
        out.push_back(PotentialFireAffectsPed(event, r.U32(2) != 0, r.U32(3) == 1,
                                              {-10, 0, 0}, Read(r, 7)));
    } else if (r.tag == "G") {
        offset = 6;
        GroupAttackQuery query;
        query.leaderPresent = r.U32(0) != 0;
        query.leaderIsPlayer = r.U32(1) != 0;
        query.leaderArea = static_cast<std::uint8_t>(r.U32(2));
        for (std::size_t i = 0; i < 7; ++i) {
            query.followers[i] = {(r.U32(3) >> i & 1) != 0, (r.U32(4) >> i & 1) != 0,
                static_cast<std::uint8_t>((r.U32(5) >> i & 1) ? query.leaderArea ^ 1 : query.leaderArea)};
        }
        out.push_back(GroupAttackAffectsGroup(query));
    } else if (r.tag == "P") {
        offset = 3;
        out.push_back(PotentialPedTakesPriority(r.I32(0), r.I32(1), r.I32(2)));
    } else {
        throw std::runtime_error("unknown tag");
    }
    return out;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("ped_obstacle_events");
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
        std::fprintf(stderr, "ped_obstacle_events_comparison: %s\n", error.what());
        return 1;
    }
}
