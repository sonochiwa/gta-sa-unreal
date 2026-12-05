// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Peds/PedIntelligence.{cpp,h}.
// Addresses, revision and proof: docs/notes/decision_maker_lifecycle.ru.md.
#include "DecisionMakerLifecycle.h"
#include <bit>
#include <cmath>
namespace sa {
namespace {
std::uint8_t ProbabilityByte(float value) {
    // __ftol2 (0x821B40): truncate to signed qword, use AL. Invalid FISTP yields
    // the integer-indefinite qword, whose low byte is zero.
    const double d=value;
    if (!std::isfinite(d) || d < -9223372036854775808.0 || d >= 9223372036854775808.0) { return 0; }
    return static_cast<std::uint8_t>(static_cast<std::int64_t>(d));
}
}
void SetPedDecisionDefault(PedDecision& d) { d=PedDecision{}; } // 0x600530
void InitializePedDecision(PedDecision& d) { SetPedDecisionDefault(d); } // 0x6040C0
void InitializePedDecisionMaker(PedDecisionMaker& m) { m.decisions.fill(PedDecision{}); } // 0x4650A0
void CopyPedDecision(PedDecision& destination,const PedDecision& source) { destination=source; } // 0x6006B0
void AddPedDecisionResponse(PedDecision& d,std::int32_t task,const std::array<float,4>& probs,
                            const std::array<std::int32_t,2>& flags) { // 0x600600
    for (std::size_t i=0;i<6;++i) {
        if (d.tasks[i]!=-1) { continue; }
        bool empty=true;
        for (auto p:d.probabilities[i]) { if (p) { empty=false;break; } }
        if (!empty || d.allowed[i][0] || d.allowed[i][1]) { continue; }
        d.tasks[i]=task;
        for (std::size_t j=0;j<4;++j) { d.probabilities[i][j]=ProbabilityByte(probs[j]); }
        for (std::size_t j=0;j<2;++j) { d.allowed[i][j]=flags[j]!=0; }
        return;
    }
}
bool PedDecisionHasResponse(const PedDecision& d) { // 0x600710
    for (auto task:d.tasks) { if (task!=200) { return true; } }return false;
}
PedDecisionMakers* GetPedDecisionMakerInstance(PedDecisionMakers*& instance,const PedDecisionMakerFactory& allocate) { // 0x4684F0
    if (!instance) { instance=allocate(); }return instance;
}
std::int32_t PedDecisionMakers::AddDecisionMaker(const PedDecisionMaker& maker,std::uint8_t type,bool mission) { // 0x607050
    for (std::size_t i=mission?15:0;i<(mission?20:15);++i) {
        if (active[i]) { continue; }
        active[i]=true;types[i]=type;makers[i]=maker;
        count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(count)+1u);
        return static_cast<std::int32_t>(i);
    }return -1;
}
void PedDecisionMakers::RemoveDecisionMaker(std::int32_t index,const PedDecisionOwnerServices& owners) { // 0x6043A0
    const auto slot=static_cast<std::size_t>(index);
    if (!active[slot]) { return; }
    if (types[slot]==0) {
        for (std::size_t i=owners.peds.size();i>0;--i) {
            const auto& ped=owners.peds[i-1];
            if (ped.present && ped.type==index) { owners.setPed(ped.handle,ped.statsDefault); }
        }
    } else {
        for (const auto& group:owners.groups) { if (group.active && group.type==index) { owners.setGroup(group.handle,-1); } }
    }
    active[slot]=false;types[slot]=0;
    count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(count)-1u);
}
void PedDecisionMakers::FlushEventResponse(std::int32_t maker,std::int32_t event) { // 0x604490
    SetPedDecisionDefault(makers[static_cast<std::size_t>(maker)].decisions[static_cast<std::size_t>(eventIndices[static_cast<std::size_t>(event)])]);
}
void PedDecisionMakers::AddEventResponse(std::int32_t maker,std::int32_t event,std::int32_t task,
                                        const std::array<float,4>& probs,const std::array<std::int32_t,2>& flags) { // 0x6044C0
    AddPedDecisionResponse(makers[static_cast<std::size_t>(maker)].decisions[static_cast<std::size_t>(eventIndices[static_cast<std::size_t>(event)])],task,probs,flags);
}
std::int32_t PedDecisionMakers::MakeGroupDecision(std::int32_t type,bool mission,std::int32_t event,PedEventSource source,
                                                bool inVehicle,std::int32_t avoid1,std::int32_t avoid2,std::int32_t avoid3,
                                                std::int32_t seek,CrtRandom& random) const { // 0x606F80
    const auto& maker=type==-1?(mission?defaultMissionGroup:defaultRandomGroup):makers[static_cast<std::size_t>(type)];
    return sa::MakeDecision(maker.decisions[static_cast<std::size_t>(eventIndices[static_cast<std::size_t>(event)])],source,inVehicle,avoid1,avoid2,avoid3,seek,random);
}
std::int32_t PedDecisionMakers::LoadAndAddDecisionMaker(std::string_view name,std::uint8_t type,bool mission,
    const std::function<bool(std::string_view,std::string&)>& read) { // 0x607D30
    PedDecisionMaker maker;std::string text;
    if (read(name,text)) { LoadDecisionMaker(text,maker); }
    return AddDecisionMaker(maker,type,mission);
}
void UnloadPedDecisionMaker(PedDecisionMakers*& instance,std::int32_t index,const PedDecisionOwnerServices& owners,const PedDecisionMakerFactory& allocate) { // 0x607A70
    GetPedDecisionMakerInstance(instance,allocate)->RemoveDecisionMaker(index,owners);
}
void RestartPedDecisionMakers(PedDecisionMakers*& instance,const PedDecisionOwnerServices& owners,const PedDecisionMakerFactory& allocate) { // 0x607D00
    for (std::int32_t i=10;i<20;++i) { UnloadPedDecisionMaker(instance,i,owners,allocate); }
}
std::string PedDecisionMakerName(std::span<const std::string_view> names,std::int32_t index) { return std::string(names[static_cast<std::size_t>(index)]); } // 0x600860
}
