#include "ClosestScriptedAttractor.h"
#include "OracleFixture.h"
#include <array>
#include <vector>
namespace {
using I=std::int64_t;
void Append(std::vector<I>& o,std::initializer_list<I> v) { o.insert(o.end(),v.begin(),v.end()); }
void StateOut(std::vector<I>& o,const sa::ClosestScriptedAttractorState& s) { Append(o,{s.parent,s.child,s.moveState}); }
std::vector<I> Run(const sa::oracle::Record& r) {
    std::size_t cursor=0; const auto next=[&]() { return r.At(cursor++); };
    const auto mode=next(),flags=next();
    const auto move=static_cast<std::int32_t>(next());
    const auto parent=static_cast<std::uint32_t>(next()),child=static_cast<std::uint32_t>(next());
    sa::ClosestScriptedAttractorState state{parent,child,move},clone;
    sa::ScriptedAttractorPed ped;
    ped.model=static_cast<std::int16_t>(next()); ped.type=static_cast<std::int32_t>(next());
    for (auto& f:ped.position) f=sa::oracle::FloatFromBits(next());
    sa::Scripted2dEffectsState effects;
    std::array<std::array<float,3>,64> positions;
    std::array<bool,64> empty;
    for (std::size_t i=0;i<64;++i) {
        auto& slot=effects.slots[i];
        slot.active=static_cast<std::uint8_t>(next()); slot.useList=static_cast<std::uint8_t>(next());
        for (auto& n:slot.userTypes) n=static_cast<std::int32_t>(next());
        for (auto& n:slot.userPedTypes) n=static_cast<std::int32_t>(next());
        for (auto& f:positions[i]) f=sa::oracle::FloatFromBits(next());
        const bool valid=next()!=0; const auto capacity=next(),attracted=next(),arrived=next();
        empty[i]=valid && attracted+arrived<capacity;
    }
    if (cursor!=1098) throw std::runtime_error("input schema");
    std::vector<I> trace;
    bool allocated=false;
    std::uint16_t effect=0;
    std::uint32_t entity=0;
    std::int32_t constructedMove=4;
    sa::ClosestScriptedAttractorServices s;
    s.effectPosition=[&](std::uint16_t i) -> const std::array<float,3>& { return positions.at(i); };
    s.hasEmptySlot=[&](std::uint16_t i) { Append(trace,{3,i}); return empty.at(i); };
    s.deleteChild=[&](std::uint32_t c) { Append(trace,{2,c,1}); if (flags & 16) state.child=3; };
    s.interestingEvent=[&](std::int32_t type,std::uint32_t p) {
        Append(trace,{4,type,p}); if (flags & 4) state.moveState=7; else if (flags & 8) state.moveState=6;
    };
    s.allocate=[&](bool isParent) -> std::uint32_t {
        Append(trace,{1,isParent?16:36}); if (flags & 2) state.moveState=-123;
        allocated=(flags & 1)==0; return allocated?4u:0u;
    };
    s.constructUseEffect=[&](std::uint32_t task,std::uint16_t i,std::uint32_t e,std::int32_t m) {
        if (task!=4) throw std::runtime_error("factory handle"); effect=i;entity=e;constructedMove=m;
    };
    I result=0;
    switch (mode) {
    case 0: sa::InitialiseClosestScriptedAttractor(state,(flags & 1)!=0); break;
    case 1: result=sa::ClosestScriptedAttractorTaskType(); break;
    case 2: sa::DestroyClosestScriptedAttractor(state,s); break;
    case 3: result=sa::NextClosestScriptedAttractorTask(); break;
    case 4: { const auto selected=sa::ComputeClosestFreeScriptedEffect(effects,ped,s); result=selected?*selected+1:0; break; }
    case 5: result=sa::ControlClosestScriptedAttractorTask(state); break;
    case 6: result=sa::CloneClosestScriptedAttractor(clone,s); break;
    case 7: result=sa::FirstClosestScriptedAttractorTask(state,5,effects,ped,s); break;
    default: throw std::runtime_error("mode");
    }
    std::vector<I> out{result}; StateOut(out,state);
    out.push_back(static_cast<I>(trace.size()));out.insert(out.end(),trace.begin(),trace.end());out.push_back(allocated);
    if (allocated) {
        if (mode==6) StateOut(out,clone);
        else Append(out,{0,0,effect,entity,0,0,constructedMove,0});
    }
    return out;
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches report("closest_scripted_attractor");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r);continue; }
            report.Case();const auto out=Run(r);
            report.Check(r,"output length",r.values.size()-1098,out.size());
            for (std::size_t i=0;i<out.size() && i+1098<r.values.size();++i) {
                const auto label="output["+std::to_string(i)+"]";
                report.Check(r,label.c_str(),r.At(1098+i),out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
