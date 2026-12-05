#include "ScriptRuntimeExtras.h"
#include "Shopping.h"
#include "ScriptVm.h"
#include "OracleFixture.h"
#include <cstring>
#include <memory>
#include <vector>
namespace {
using Values=std::vector<std::int64_t>;
void Add(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
struct Entities:sa::scm::ScriptBrainEntities {
 sa::scm::PedBrainState ped;sa::scm::ObjectBrainState object;
 sa::scm::PedBrainState* Ped(std::int32_t h) override { return h==1?&ped:nullptr; }
 sa::scm::ObjectBrainState* Object(std::int32_t h) override { return h==1?&object:nullptr; }
};
struct Game:sa::scm::ScriptGame {
 bool loaded{};Values* trace{};
 bool HasStreamedScriptLoaded(int) override { return loaded; }
 void RequestStreamedScript(int i) override { Add(*trace,{1,i,4}); }
 void MarkStreamedScriptAsNoLongerNeeded(int i) override { Add(*trace,{2,i}); }
};
}
int main(int argc,char** argv) {
 if (argc!=2) { return 2; }
 try {
  sa::oracle::Mismatches report("script_runtime_extras");
  for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
   report.Case();Values out,trace;std::size_t offset=0;
   if (r.tag=="R") {
    sa::scm::ScriptResourceManager state;
    for (std::size_t i=0;i<75;++i) { const auto n=4+i*3;state.entries[i]={r.I32(n),r.U32(n+1),static_cast<std::uint16_t>(r.U32(n+2))}; }
    bool result=false;
    switch (r.At(0)) {
    case 0:sa::scm::InitializeScriptResources(state);break;
    case 1:sa::scm::AddScriptResource(state,r.I32(1),r.U32(2),r.U32(3));break;
    case 2:result=sa::scm::RemoveScriptResource(state,r.I32(1),r.U32(2),r.U32(3));break;
    case 3:result=sa::scm::HasScriptResource(state,r.I32(1),r.U32(2));break;
    default:throw std::runtime_error("unknown resource operation");
    }
    out.push_back(result);for (const auto& e:state.entries) { Add(out,{e.index,e.owner,e.type}); }offset=229;
   } else if (r.tag=="S") {
    sa::Shopping::IncrementStat2(r.I32(0),r.I32(1),[&](auto stat,float amount) { Add(trace,{stat,sa::oracle::BitsOfFloat(amount)}); });offset=2;
   } else if (r.tag=="F") {
    std::size_t calls=0;
    out={sa::Shopping::FindSectionInSection(7,"parent","child",[&](auto file,auto name) { Add(trace,{file,name=="parent"?0:1});return r.At(calls++)!=0; })};offset=2;
   } else if (r.tag=="P") {
    sa::Shopping shopping;shopping.SetCurrentProperty(r.U32(0));report.Check(r,"property",r.At(1),shopping.CurrentProperty());continue;
   } else if (r.tag=="L") {
    sa::scm::ScriptSearchLightServices s;
    s.actualIndex=[&](auto handle,auto type) { Add(trace,{1,handle,type});return r.I32(0); };
    s.position=[&](auto h) -> sa::Vector3 { Add(trace,{2,h});return {r.F32(3),r.F32(4),r.F32(5)}; };
    s.pointWithin=[&](const auto& p,auto index) { Add(trace,{3,sa::oracle::BitsOfFloat(p.x),sa::oracle::BitsOfFloat(p.y),sa::oracle::BitsOfFloat(p.z),index});return r.At(2)!=0; };
    out={sa::scm::IsEntityWithinScriptSearchLight(0x12345678,1,s)};offset=6;
   } else if (r.tag=="B") {
    using namespace sa::scm;
    const auto op=r.I32(0),kind=r.I32(1),mode=r.I32(2),flags=r.I32(4);Entities e;Game game;game.loaded=r.At(3)!=0;game.trace=&trace;
    e.ped.hasScriptBrain=(flags&1)!=0;e.ped.waitingForScriptBrain=(flags&2)!=0;e.object.status=static_cast<std::uint8_t>(flags);
    ScriptHost host;auto vm=std::make_unique<ScriptVm>(host);ScriptWorld world;world.brains=&e;world.game=&game;vm->SetWorld(world);
    if (game.loaded) { for (int i=0;i<8;++i) { vm->SetStreamedScript(i,{0x01,0x00,0x04,0x00}); } }
    vm->streamedScriptUsers.resize(8);for (std::size_t i=0;i<8;++i) { vm->streamedScriptUsers[i]=static_cast<std::uint8_t>(r.U32(7)+i); }
    auto& brains=vm->brains;brains.Init();
    for (std::size_t i=0;i<2;++i) {
     auto& b=brains.brains[i];b.streamedScript=static_cast<std::int16_t>(2+i);b.attachType=static_cast<std::int8_t>(mode==2 && i==0?(kind+1)%6:kind);b.active=r.At(5)!=0;
     const char* name=mode==0 || (mode==1 && i==1)?"WRONG":"TEST";std::memcpy(b.tail.data(),name,std::strlen(name));
    }
    const auto name=r.At(8)?"missing":"tEsT";bool result=false;
    if (op==0) { brains.RequestAttractorScriptBrainWithThisName(*vm,name,[&](auto index,auto requestFlags) { Add(trace,{1,index,requestFlags});if (r.At(9)) { brains.brains[mode==2?1:0].streamedScript=3; } }); }
    else if (op==1) { brains.MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(*vm,name); }
    else if (op==2) { result=brains.HasAttractorScriptBrainWithThisNameLoaded(*vm,name); }
    else if (op==3) { brains.StartAttractorScriptBrainWithThisName(*vm,name,1,r.At(6)!=0); }
    else if (op==4) { brains.StartOrRequestNewStreamedScriptBrainWithThisName(*vm,name,kind==1,1,static_cast<std::int8_t>(kind)); }
    else { throw std::runtime_error("unknown brain operation"); }
    out.push_back(result);for (auto users:vm->streamedScriptUsers) { out.push_back(users); }
    Add(out,{brains.brains[0].streamedScript,brains.brains[1].streamedScript,e.ped.hasScriptBrain,e.ped.waitingForScriptBrain,e.ped.brainToLoad,e.object.status,e.object.brainToLoad});
    Values waiting;for (std::size_t i=0;i<brains.waiting.size();++i) { const auto& w=brains.waiting[i];if (w.used) { Add(waiting,{static_cast<std::int64_t>(i),w.object,w.handle,w.brain}); } }
    out.push_back(static_cast<std::int64_t>(waiting.size()/4));Add(out,waiting);const bool started=vm->activeScripts>=0;out.push_back(started);
    if (started) { const auto& script=vm->scripts[vm->activeScripts];const auto scriptIndex=(script.baseIp-kStreamedScriptBase)/kStreamedScriptStride;Add(out,{scriptIndex,script.externalType,script.locals[0],script.locals[1]}); }
    offset=10;
   } else { report.Unknown(r);continue; }
   if (r.tag!="R") { out.push_back(static_cast<std::int64_t>(trace.size()));Add(out,trace); }
   report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
   if (r.values.size()-offset==out.size()) { for (std::size_t i=0;i<out.size();++i) { report.Check(r,"state/trace",r.At(offset+i),out[i]); } }
  }return report.Finish();
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
