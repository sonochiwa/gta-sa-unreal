// Native instructions produce expected state/calls/ownership; synthetic host profiles replay here.
#include "EditableResponse.h"
#include "PedReactions.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>

namespace {
using I = std::int64_t;
using State = sa::EditableResponseState;
void Append(std::vector<I>& out, std::initializer_list<I> values) {
    out.insert(out.end(), values.begin(), values.end());
}
void StateOut(std::vector<I>& out, const State& s) {
    Append(out, {s.timeActive, s.valid, s.witnessedFirstHand, s.taskType, s.facialTaskType});
}
std::vector<I> Run(const sa::oracle::Record& r) {
    std::size_t cursor = 0;
    const auto next = [&]() { return r.At(cursor++); };
    const auto mode = next(), flags = next(), profile = next(), wanted = next();
    sa::CrtRandom random(static_cast<std::uint32_t>(next()));
    const auto payloadSource = static_cast<std::uint32_t>(next());
    const auto leader = static_cast<std::uint32_t>(next());
    const bool active = next() != 0;
    State event;
    event.timeActive = static_cast<std::int32_t>(next());
    event.valid = static_cast<std::uint8_t>(next());
    event.witnessedFirstHand = static_cast<std::uint8_t>(next());
    event.taskType = static_cast<std::int16_t>(next());
    event.facialTaskType = static_cast<std::int16_t>(next());
    std::array<sa::EditableResponsePed, 11> peds{};
    for (std::uint32_t i = 1; i <= 10; ++i) {
        auto& p = peds[i];
        p.type = static_cast<std::int32_t>(next());
        for (auto& f : p.position) f = sa::oracle::FloatFromBits(next());
        p.respectMask = static_cast<std::uint32_t>(next());
        p.inVehicle = next() != 0;
        p.vehicle = 1;
        p.maxToInform = static_cast<std::int32_t>(next());
        p.informDistance = sa::oracle::FloatFromBits(next());
    }
    sa::EditableResponseOccupants vehicle, otherVehicle;
    vehicle.driver = static_cast<std::uint32_t>(next());
    vehicle.maxPassengers = static_cast<std::uint8_t>(next());
    for (auto& p : vehicle.passengers) p = static_cast<std::uint32_t>(next());
    std::array<std::uint32_t, 16> nearby{};
    for (auto& p : nearby) p = static_cast<std::uint32_t>(next());
    std::array<std::uint32_t, 7> members{};
    for (auto& p : members) p = static_cast<std::uint32_t>(next());
    sa::PedDecision decision;
    for (std::uint32_t i = 0; i < 6; ++i) {
        decision.tasks[i] = static_cast<std::int32_t>(next());
        for (auto& p : decision.probabilities[i]) p = static_cast<std::uint8_t>(next());
        for (auto& a : decision.allowed[i]) a = next() != 0;
    }
    if (cursor != 168) throw std::runtime_error("input schema");
    struct Entry { std::uint32_t target{}; std::int32_t index{-2}; };
    std::array<Entry, 8> friends{}, groupQueue{};
    for (auto* queue : {&friends, &groupQueue}) {
        for (std::size_t i = 0; i < queue->size(); ++i) {
            if (profile == 1) (*queue)[i] = {10, -1};
            else if (profile == 2 && i == 0) (*queue)[i] = {1, -1};
        }
    }
    std::array<State, 64> copies{};
    std::array<bool, 64> freed{};
    std::size_t allocated = 0;
    std::vector<I> trace;
    const auto indexOf = [&](const State* p) { return static_cast<std::int32_t>(p - copies.data()); };
    const auto mutate = [&]() {
        nearby[1] = 0;
        peds[1].respectMask = 0;
        peds[1].type = 6;
        peds[1].position = {100.f, 100.f, 100.f};
    };
    sa::EditableResponseServices s;
    s.ped = [&](std::uint32_t p) -> const sa::EditableResponsePed& { return peds.at(p); };
    s.vehicle = [&](std::uint32_t v) -> const sa::EditableResponseOccupants& {
        return v == 1 ? vehicle : otherVehicle;
    };
    s.nearby = [&](std::uint32_t) -> const std::array<std::uint32_t, 16>& { return nearby; };
    s.cloneEditable = [&](const State&) {
        auto* p = &copies.at(allocated++);
        if (flags & 2) { event.taskType = -123; event.facialTaskType = 456; event.witnessedFirstHand = 7; }
        sa::InitialiseEditableResponse(*p);
        return p;
    };
    s.destroy = [&](State* p) {
        const auto i = indexOf(p);
        if (freed.at(i)) throw std::runtime_error("double delete");
        freed[i] = true;
        Append(trace, {3, i});
    };
    s.doInformOccupants = [&](const State&, std::uint32_t actor) {
        Append(trace, {1, actor});
        if (flags & 16) event.witnessedFirstHand = 0;
        return (flags & 1) != 0;
    };
    s.addEvent = [&](std::uint32_t p, const State& copy, bool valid) {
        Append(trace, {2, p}); StateOut(trace, copy); Append(trace, {valid});
        if (flags & 8) { vehicle.maxPassengers = 2; vehicle.passengers[1] = 10; peds[1].vehicle = 2; }
    };
    const auto enqueue = [&](auto& queue, std::uint32_t p, State* copy, bool friendQueue) {
        if (std::any_of(queue.begin(), queue.end(), [&](const Entry& e) { return e.target == p; })) return false;
        auto empty = std::find_if(queue.begin(), queue.end(), [](const Entry& e) { return e.index == -2; });
        if (empty == queue.end()) return false;
        if (friendQueue) random.Next();
        empty->target = p;
        if (flags & 4) mutate();
        empty->index = indexOf(copy);
        return true;
    };
    s.addFriends = [&](std::uint32_t p, State* copy) {
        Append(trace, {4, p}); StateOut(trace, *copy);
        return enqueue(friends, p, copy, true);
    };
    s.addGroup = [&](std::uint32_t p, std::uint32_t g, State* copy) {
        Append(trace, {5, p, g}); StateOut(trace, *copy);
        return enqueue(groupQueue, p, copy, false);
    };
    s.groupOfPed = [&](std::uint32_t p) -> std::uint32_t {
        return active && (leader == p || std::find(members.begin(), members.end(), p) != members.end()) ? 1 : 0;
    };
    s.groupLeader = [&](std::uint32_t) { Append(trace, {8}); return leader; };
    s.groupMember = [&](std::uint32_t, std::int32_t i) { Append(trace, {9, i}); return members.at(i); };
    s.sourceEntity = [&](const State&) {
        return payloadSource == 11 && vehicle.driver ? vehicle.driver : payloadSource;
    };
    s.entityIsPed = [](std::uint32_t p) { return p >= 1 && p <= 10; };
    s.lookAt = [&](const sa::EditableResponseLookAt& request) {
        if (std::string(request.reason) != "CEventEditableResponse") throw std::runtime_error("look reason");
        Append(trace, {6, request.ped, request.entity, request.duration, request.bone, 0,
            request.useTorso, sa::oracle::BitsOfFloat(request.speed), request.blendTime, request.priority, request.force});
    };
    s.playerWantedLevel = [&]() { return static_cast<std::int32_t>(wanted); };
    s.eventType = [](const State&) { return 75; };
    s.eventSource = [&](const State&, std::uint32_t p) {
        Append(trace, {10, p});
        const auto source = s.sourceEntity(event);
        sa::PedReactionProfile profileState;
        profileState.acquaintances.masks[0] = peds[p].respectMask;
        profileState.acquaintances.masks[4] = flags & 32 ? ~peds[p].respectMask : 0;
        return sa::ComputeEventSourceType(profileState, peds[p].type, source >= 1 && source <= 10,
            source >= 1 && source <= 10 ? peds[source].type : 0);
    };
    s.groupDecision = [&](std::uint32_t, std::int32_t type, sa::PedEventSource source, bool inVehicle,
                         std::int32_t a, std::int32_t b, std::int32_t c, std::int32_t seek) {
        Append(trace, {7, type, static_cast<std::int32_t>(source), inVehicle, a, b, c, seek});
        return sa::MakeDecision(decision, source, inVehicle, a, b, c, seek, random);
    };
    I result = 0;
    switch (mode) {
    case 0: sa::InitialiseEditableResponse(event); break;
    case 1: sa::CloneEditableResponse(event, s); break;
    case 2: result = sa::WillRespond(event); break;
    case 3: result = sa::InformVehicleOccupants(event, 1, s); break;
    case 4: result = sa::TriggerEditableResponseLookAt(event, 1, s); break;
    case 5: result = sa::InformRespectedFriends(event, 1, s); break;
    case 6: result = sa::InformEditableResponseGroup(event, 1, s); break;
    case 7: sa::ComputeGroupResponseTaskType(event, 1, s); break;
    case 8: result = sa::HasEditableResponse(event); break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> output{result};
    StateOut(output, event);
    output.push_back(static_cast<I>(trace.size()));
    output.insert(output.end(), trace.begin(), trace.end());
    output.push_back(static_cast<I>(allocated));
    for (std::size_t i = 0; i < allocated; ++i) {
        StateOut(output, copies[i]);
        Append(output, {payloadSource, sa::oracle::BitsOfFloat(17.25f), freed[i]});
    }
    for (const auto* queue : {&friends, &groupQueue})
        for (const auto& e : *queue) Append(output, {e.target, e.index});
    output.push_back(random.State());
    return output;
}
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        sa::oracle::Mismatches report("editable_response");
        for (const auto& record : sa::oracle::ReadFixture(argv[1])) {
            if (record.tag != "C") { report.Unknown(record); continue; }
            report.Case();
            const auto actual = Run(record);
            report.Check(record, "output length", record.values.size()-168, actual.size());
            for (std::size_t i = 0; i < actual.size() && i+168 < record.values.size(); ++i) {
                const auto label = "output[" + std::to_string(i) + "]";
                report.Check(record, label.c_str(), record.At(168+i), actual[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
}
