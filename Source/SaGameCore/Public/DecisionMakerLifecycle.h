#pragma once
#include "PedDecision.h"
#include <span>
namespace sa {
SA_CORE_API void SetPedDecisionDefault(PedDecision&); // 0x600530
SA_CORE_API void InitializePedDecision(PedDecision&); // 0x6040C0
SA_CORE_API void InitializePedDecisionMaker(PedDecisionMaker&); // 0x4650A0
SA_CORE_API void CopyPedDecision(PedDecision&,const PedDecision&); // 0x6006B0
SA_CORE_API void AddPedDecisionResponse(PedDecision&,std::int32_t task,const std::array<float,4>&,
                                       const std::array<std::int32_t,2>&); // 0x600600
SA_CORE_API bool PedDecisionHasResponse(const PedDecision&); // 0x600710: false only when all tasks are 200
struct PedDecisionOwner {
    bool present{};
    std::uint32_t handle{};
    std::int32_t type{};
    std::int8_t statsDefault{};
};
struct GroupDecisionOwner { bool active{};std::uint32_t handle{};std::int32_t type{}; };
struct PedDecisionOwnerServices {
    std::span<const PedDecisionOwner> peds;
    std::array<GroupDecisionOwner,8> groups{};
    std::function<void(std::uint32_t,std::int32_t)> setPed,setGroup;
};
using PedDecisionMakerFactory=std::function<PedDecisionMakers*()>;
// Host-owned singleton slot; the factory supplies a fresh initialized catalog or null.
SA_CORE_API PedDecisionMakers* GetPedDecisionMakerInstance(PedDecisionMakers*&,const PedDecisionMakerFactory&); // 0x4684F0
// Unload/Restart require successful lazy allocation; indices must be in [0,20).
SA_CORE_API void UnloadPedDecisionMaker(PedDecisionMakers*&,std::int32_t,const PedDecisionOwnerServices&,
                                       const PedDecisionMakerFactory&); // 0x607A70
SA_CORE_API void RestartPedDecisionMakers(PedDecisionMakers*&,const PedDecisionOwnerServices&,
                                         const PedDecisionMakerFactory&); // 0x607D00, slots 10..19
// Names are host-supplied plain labels (the original table contains no printf substitutions).
// Index must name an entry; no original name table is embedded in the port.
SA_CORE_API std::string PedDecisionMakerName(std::span<const std::string_view>,std::int32_t index); // 0x600860
}
