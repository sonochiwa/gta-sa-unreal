#pragma once

#include "SaCoreExport.h"
#include "PedDecision.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {

// Derived payloads and references belong to the host's event factory (ADR 0202).
struct EditableResponseState {
    std::int32_t timeActive{};
    std::uint8_t valid{}, witnessedFirstHand{1};
    std::int16_t taskType{200}, facialTaskType{-1};
};
struct EditableResponsePed {
    std::int32_t type{};
    std::array<float, 3> position{};
    std::uint32_t respectMask{}, vehicle{};
    bool inVehicle{};
    std::int32_t maxToInform{};
    float informDistance{};
};
struct EditableResponseOccupants {
    std::uint32_t driver{};
    std::array<std::uint32_t, 8> passengers{};
    std::uint8_t maxPassengers{}; // Valid vehicle profiles have at most eight slots.
};
struct EditableResponseLookAt {
    std::uint32_t ped{}, entity{};
    const char* reason{"CEventEditableResponse"};
    std::int32_t duration{2000}, bone{-1};
    bool useTorso{true};
    float speed{0.25f};
    std::int32_t blendTime{500}, priority{3};
    bool force{};
};
struct EditableResponseServices {
    // Views stay alive across callbacks; later slots/counts are deliberately read live.
    std::function<const EditableResponsePed&(std::uint32_t)> ped;
    std::function<const EditableResponseOccupants&(std::uint32_t)> vehicle;
    std::function<const std::array<std::uint32_t, 16>&(std::uint32_t)> nearby;
    std::function<EditableResponseState*(const EditableResponseState&)> cloneEditable;
    std::function<void(EditableResponseState*)> destroy;
    std::function<bool(const EditableResponseState&, std::uint32_t)> doInformOccupants;
    std::function<void(std::uint32_t, const EditableResponseState&, bool)> addEvent;
    // Accepted queue entries own the clone; rejected entries do not.
    std::function<bool(std::uint32_t, EditableResponseState*)> addFriends;
    std::function<bool(std::uint32_t, std::uint32_t, EditableResponseState*)> addGroup;
    std::function<std::uint32_t(std::uint32_t)> groupOfPed;
    std::function<std::uint32_t(std::uint32_t)> groupLeader;
    std::function<std::uint32_t(std::uint32_t, std::int32_t)> groupMember;
    std::function<std::uint32_t(const EditableResponseState&)> sourceEntity;
    std::function<bool(std::uint32_t)> entityIsPed;
    std::function<void(const EditableResponseLookAt&)> lookAt;
    std::function<std::int32_t()> playerWantedLevel;
    std::function<std::int32_t(const EditableResponseState&)> eventType;
    std::function<PedEventSource(const EditableResponseState&, std::uint32_t)> eventSource;
    std::function<std::int32_t(std::uint32_t, std::int32_t, PedEventSource, bool,
        std::int32_t, std::int32_t, std::int32_t, std::int32_t)> groupDecision;
};

SA_CORE_API void InitialiseEditableResponse(EditableResponseState& event); // 0x4AC450
SA_CORE_API bool HasEditableResponse(const EditableResponseState& event); // 0x420EF0
SA_CORE_API bool WillRespond(const EditableResponseState& event); // 0x4AC490
// Factory result is non-null, as required by the original virtual CloneEditable contract.
SA_CORE_API EditableResponseState* CloneEditableResponse(const EditableResponseState& event,
    const EditableResponseServices& services); // 0x420ED0
SA_CORE_API bool InformVehicleOccupants(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& services); // 0x4AC4A0
SA_CORE_API bool TriggerEditableResponseLookAt(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& services); // 0x4AC5A0
SA_CORE_API bool InformRespectedFriends(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& services); // 0x4B2B00
SA_CORE_API bool InformEditableResponseGroup(const EditableResponseState& event, std::uint32_t actor,
    const EditableResponseServices& services); // 0x4B7DF0
SA_CORE_API void ComputeGroupResponseTaskType(EditableResponseState& event, std::uint32_t group,
    const EditableResponseServices& services); // 0x4B57A0 (group overload)
}
