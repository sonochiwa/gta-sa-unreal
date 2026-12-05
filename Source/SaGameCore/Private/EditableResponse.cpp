// Adapted from Almamu/gtasa-pc-matching, src/Game/Event/Events.cpp (GPL-3.0),
// with names also checked in gta-reversed. gta_sa.exe 1.0 US is the behavior reference.
#include "../Public/EditableResponse.h"
#include "../Public/PedStats.h"
#include <bit>
#include "PedPhysicsInternal.h"

namespace sa {
namespace {
bool IsPlayer(std::int32_t type) { return type == 0 || type == 1; }
EditableResponseState* InformCopy(const EditableResponseState& event, const EditableResponseServices& s) {
    auto* copy = CloneEditableResponse(event, s);
    copy->taskType = 200;
    copy->witnessedFirstHand = 0;
    return copy;
}
}
void InitialiseEditableResponse(EditableResponseState& event) { // 0x4AC450
    event.timeActive = 0;
    event.valid = 0;
    event.witnessedFirstHand = 1;
    event.taskType = 200;
    event.facialTaskType = -1;
}
bool HasEditableResponse(const EditableResponseState&) { return true; } // 0x420EF0
bool WillRespond(const EditableResponseState& event) { return event.taskType != 200; } // 0x4AC490
EditableResponseState* CloneEditableResponse(const EditableResponseState& event,
    const EditableResponseServices& s) { // 0x420ED0
    auto* copy = s.cloneEditable(event);
    copy->taskType = event.taskType;
    copy->facialTaskType = event.facialTaskType;
    copy->witnessedFirstHand = event.witnessedFirstHand;
    return copy;
}
bool InformVehicleOccupants(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& s) { // 0x4AC4A0
    if (s.ped(actor).inVehicle && s.doInformOccupants(event, actor) && event.witnessedFirstHand) {
        const auto& vehicle = s.vehicle(s.ped(actor).vehicle);
        const auto deliver = [&](std::uint32_t target) {
            if (target && target != actor) {
                auto* copy = InformCopy(event, s);
                s.addEvent(target, *copy, false);
                s.destroy(copy);
            }
        };
        deliver(vehicle.driver);
        for (std::uint32_t i = 0; i < vehicle.maxPassengers; ++i)
            deliver(vehicle.passengers[i]);
    }
    return true;
}
bool TriggerEditableResponseLookAt(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& s) { // 0x4AC5A0
    const auto source = s.sourceEntity(event);
    if (source) {
        EditableResponseLookAt request;
        request.ped = actor;
        request.entity = source;
        request.bone = s.entityIsPed(source) ? 5 : -1;
        s.lookAt(request);
    }
    return true;
}
bool InformRespectedFriends(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& s) { // 0x4B2B00
    if (!event.witnessedFirstHand) return false;
    const auto max = s.ped(actor).maxToInform;
    const auto distance = s.ped(actor).informDistance;
    if (max == 0) return false;
    const auto respect = s.ped(actor).respectMask;
    const auto& nearby = s.nearby(actor);
    std::int32_t count = 0;
    for (std::uint32_t i = 0; i < 16 && count < max; ++i) {
        const auto target = nearby[i];
        if (!target) continue;
        const auto& ped = s.ped(actor);
        const auto& other = s.ped(target);
        bool inform;
        if (ped.type == 6)
            inform = other.type == 6 && s.playerWantedLevel() == 0;
        else if (IsPlayer(ped.type))
            inform = (other.respectMask & PedTypes::GetPedFlag(ped.type)) != 0;
        else
            inform = (respect & PedTypes::GetPedFlag(other.type)) != 0;
        if (!inform) continue;
        using pedphys::Round24;
        const auto x = Round24(static_cast<double>(ped.position[0]) - other.position[0]);
        const auto y = Round24(static_cast<double>(ped.position[1]) - other.position[1]);
        const auto z = Round24(static_cast<double>(ped.position[2]) - other.position[2]);
        const auto zx = Round24(Round24(z * z) + Round24(x * x));
        if (!(Round24(zx + Round24(y * y)) < Round24(static_cast<double>(distance) * distance))) continue;
        auto* copy = InformCopy(event, s);
        if (s.addFriends(target, copy)) ++count;
        else s.destroy(copy);
    }
    return count != 0;
}
bool InformEditableResponseGroup(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& s) { // 0x4B7DF0
    const auto group = s.groupOfPed(actor);
    if (!group) return false;
    auto* copy = InformCopy(event, s);
    if (!s.addGroup(actor, group, copy)) s.destroy(copy);
    return true;
}
void ComputeGroupResponseTaskType(EditableResponseState& event, std::uint32_t group,
    const EditableResponseServices& s) { // 0x4B57A0
    if (event.taskType != 200) return;
    const auto type = s.eventType(event);
    auto representative = s.groupLeader(group);
    if (representative && IsPlayer(s.ped(representative).type)) representative = 0;
    for (std::int32_t i = 0; !representative && i < 7; ++i)
        representative = s.groupMember(group, i);
    const auto decide = [&](std::uint32_t ped) {
        const auto source = s.eventSource(event, ped);
        const auto result = s.groupDecision(group, type, source, s.ped(ped).inVehicle, 1200, 1700, 300, -1);
        event.taskType = std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(result));
    };
    if (representative) decide(representative);
    else event.taskType = 200;
    if (event.taskType == 200 && s.groupLeader(group) && IsPlayer(s.ped(s.groupLeader(group)).type))
        decide(s.groupLeader(group));
}
}
