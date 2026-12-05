#include "DecisionMakerLifecycle.h"
#include "OracleFixture.h"
#include <bit>
#include <memory>
#include <vector>
#include <sstream>
namespace {
using Values=std::vector<std::int64_t>;
sa::PedDecision Read(const sa::oracle::Record& r,std::size_t n) {
 sa::PedDecision d;for (auto& task:d.tasks) { task=r.I32(n++); }
 for (auto& row:d.probabilities) { for (auto& p:row) { p=static_cast<std::uint8_t>(r.U32(n++)); } }
 for (auto& row:d.allowed) { for (auto& b:row) { b=r.At(n++)!=0; } }return d;
}
void Snap(Values& out,const sa::PedDecision& d) {
 for (auto task:d.tasks) { out.push_back(task); }for (const auto& row:d.probabilities) { for (auto p:row) { out.push_back(p); } }
 for (const auto& row:d.allowed) { for (auto b:row) { out.push_back(b); } }
}
void Add(Values& out,const Values& values) { out.insert(out.end(),values.begin(),values.end()); }
void Meta(Values& out,const sa::PedDecisionMakers& m) {
 out.push_back(m.count);for (bool active:m.active) { out.push_back(active); }for (auto type:m.types) { out.push_back(type); }for (auto ref:m.scriptReferences) { out.push_back(ref); }
}
void Setup(sa::PedDecisionMakers& m,std::uint32_t mask,std::int32_t count) {
 m.count=count;m.eventIndices[7]=9;for (std::size_t i=0;i<20;++i) { m.active[i]=((mask>>i)&1)!=0;m.types[i]=static_cast<std::uint8_t>(i%3);m.scriptReferences[i]=static_cast<std::uint16_t>(100+i); }
}
const std::array<std::string_view,15> files{"RANDOM.ped","m_norm.ped","m_plyr.ped","RANDOM.grp","MISSION.grp","GangMbr.ped","Cop.ped","R_Norm.ped","R_Tough.ped","R_Weak.ped","Fireman.ped","m_empty.ped","Indoors.ped","RANDOM2.grp","SYNTH.ped"};
std::string Csv(std::size_t id) {
 std::ostringstream text;text<<"header\n7 6";for (int i=0;i<6;++i) { text<<' '<<1000+100*id+static_cast<std::size_t>(i)<<' '<<20+i<<' '<<40+i<<' '<<10+i<<' '<<30+i<<' '<<i%2<<" 1 0 0 0 0 0 0"; }text<<'\n';return text.str();
}
}
int main(int argc,char** argv) {
 if (argc!=2) { return 2; }
 try {
  sa::oracle::Mismatches report("decision_maker_lifecycle");
  for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
   report.Case();Values out;std::size_t offset=0;
   if (r.tag=="D") {
    auto d=Read(r,9);const auto source=Read(r,51);bool result=false;
    switch (r.At(0)) {
    case 0:sa::SetPedDecisionDefault(d);break;
    case 1:sa::InitializePedDecision(d);break;
    case 2:sa::CopyPedDecision(d,r.At(1)?d:source);break;
    case 3:sa::AddPedDecisionResponse(d,r.I32(2),{r.F32(3),r.F32(4),r.F32(5),r.F32(6)},{r.I32(7),r.I32(8)});break;
    case 4:result=sa::PedDecisionHasResponse(d);break;
    default:throw std::runtime_error("unknown decision operation");
    }
    out.push_back(result);Snap(out,d);offset=93;
   } else if (r.tag=="E") {
    auto makers=std::make_unique<sa::PedDecisionMakers>();makers->eventIndices[7]=9;makers->makers[3].decisions[9]=Read(r,1);
    if (r.At(0)==0) { makers->FlushEventResponse(3,7); }
    else { makers->AddEventResponse(3,7,900,{r.F32(43),r.F32(44),r.F32(45),r.F32(46)},{r.I32(47),r.I32(48)}); }
    Snap(out,makers->makers[3].decisions[9]);offset=49;
   } else if (r.tag=="K") {
    sa::PedDecisionMaker m;for (auto& d:m.decisions) { d.tasks.fill(std::bit_cast<std::int32_t>(r.U32(0)));d.probabilities[0][0]=123;d.allowed[0][0]=true; }
    sa::InitializePedDecisionMaker(m);for (const auto& d:m.decisions) { Snap(out,d); }offset=1;
   } else if (r.tag=="I") {
    auto storage=std::make_unique<sa::PedDecisionMakers>();Setup(*storage,0x55555,17);auto* instance=r.At(0)?storage.get():nullptr;Values trace;
    sa::GetPedDecisionMakerInstance(instance,[&]() -> sa::PedDecisionMakers* { trace.push_back(3);if (!r.At(1)) { return nullptr; }*storage=sa::PedDecisionMakers{};return storage.get(); });
    out.push_back(instance!=nullptr);Meta(out,*storage);out.push_back(static_cast<std::int64_t>(trace.size()));Add(out,trace);offset=2;
   } else if (r.tag=="R") {
    auto m=std::make_unique<sa::PedDecisionMakers>();Setup(*m,r.U32(2),r.I32(3));m->types[static_cast<std::size_t>(r.At(1))]=static_cast<std::uint8_t>(r.U32(4));
    std::array<sa::PedDecisionOwner,3> peds{};std::array<std::int32_t,3> inGroup{31,32,33};sa::PedDecisionOwnerServices owners;Values trace;
    for (std::size_t i=0;i<3;++i) { const auto n=6+i*3;peds[i]={r.At(n)!=0,static_cast<std::uint32_t>(i+1),r.I32(n+1),static_cast<std::int8_t>(r.I32(n+2))}; }
    owners.peds=peds;for (std::size_t i=0;i<8;++i) { const auto n=15+i*2;owners.groups[i]={r.At(n)!=0,static_cast<std::uint32_t>(100+i),r.I32(n+1)}; }
    auto record=[&](auto kind,auto handle,auto value,auto slot) { Add(trace,{kind,handle,value,slot,m->active[static_cast<std::size_t>(slot)],m->types[static_cast<std::size_t>(slot)],m->count});if (r.At(5)) { m->count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(m->count)+3u); } };
    owners.setPed=[&](auto handle,auto value) { const auto i=handle-1;auto& p=peds.at(i);record(1,handle,value,p.type);if (p.type==0) { inGroup[i]=value; }else if (value==0) { inGroup[i]=p.type;p.type=value; }else { p.type=value; } };
    owners.setGroup=[&](auto handle,auto value) { auto& group=owners.groups.at(handle-100);record(2,handle,value,group.type);group.type=value; };
    auto* instance=m.get();sa::PedDecisionMakerFactory allocate=[]() -> sa::PedDecisionMakers* { throw std::runtime_error("unexpected catalog allocation"); };
    if (r.At(0)==0) { m->RemoveDecisionMaker(r.I32(1),owners); }
    else if (r.At(0)==1) { sa::UnloadPedDecisionMaker(instance,r.I32(1),owners,allocate); }
    else { sa::RestartPedDecisionMakers(instance,owners,allocate); }
    Meta(out,*m);for (std::size_t i=0;i<3;++i) { Add(out,{peds[i].type,inGroup[i]}); }for (const auto& group:owners.groups) { out.push_back(group.type); }
    out.push_back(static_cast<std::int64_t>(trace.size()));Add(out,trace);offset=31;
   } else if (r.tag=="G") {
    auto m=std::make_unique<sa::PedDecisionMakers>();m->eventIndices[7]=9;const auto type=r.I32(0);const bool mission=r.At(1)==1;auto& maker=type==-1?(mission?m->defaultMissionGroup:m->defaultRandomGroup):m->makers[static_cast<std::size_t>(type)];maker.decisions[9]=Read(r,7);
    sa::CrtRandom random(r.U32(6));out={m->MakeGroupDecision(type,mission,7,static_cast<sa::PedEventSource>(r.At(2)),r.At(3)!=0,r.I32(4),-1,-1,r.I32(5),random),random.State()};offset=49;
   } else if (r.tag=="N") {
    std::array<std::string,8> text;std::array<std::string_view,8> names;for (std::size_t i=0;i<8;++i) { text[i]="SYNTH"+std::to_string(i);names[i]=text[i]; }
    const auto name=sa::PedDecisionMakerName(names,r.I32(0));out.push_back(static_cast<std::int64_t>(name.size()));for (unsigned char c:name) { out.push_back(c); }offset=1;
   } else if (r.tag=="F" || r.tag=="Z") {
    auto m=std::make_unique<sa::PedDecisionMakers>();Values trace;std::string_view missing;
    if (r.tag=="F") { Setup(*m,r.U32(0),std::popcount(r.U32(0)));if (r.At(3)) { missing="SYNTH.ped"; } }
    else { m->eventIndices[7]=9;if (r.At(0)) { missing=files.at(static_cast<std::size_t>(r.At(0)-1)); } }
    const auto read=[&](std::string_view name,std::string& text) { std::size_t id=0;while (files.at(id)!=name) { ++id; }Add(trace,{4,static_cast<std::int64_t>(id)});if (name==missing) { return false; }text=Csv(id);return true; };
    if (r.tag=="F") {
     const auto result=m->LoadAndAddDecisionMaker("SYNTH.ped",static_cast<std::uint8_t>(r.U32(1)),r.At(2)!=0,read);out.push_back(result);Meta(out,*m);
     if (result>=0) { for (const auto& d:m->makers[static_cast<std::size_t>(result)].decisions) { Snap(out,d); } }offset=4;
    } else {
     std::string error;if (!m->LoadDefaults(read,&error)) { throw std::runtime_error(error); }Meta(out,*m);for (const auto& maker:m->makers) { for (const auto& d:maker.decisions) { Snap(out,d); } }
     for (const auto* maker:{&m->defaultRandom,&m->defaultMission,&m->defaultPlayer,&m->defaultRandomGroup,&m->defaultMissionGroup}) { for (const auto& d:maker->decisions) { Snap(out,d); } }offset=1;
    }
    out.push_back(static_cast<std::int64_t>(trace.size()));Add(out,trace);
   } else { report.Unknown(r);continue; }
   report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
   if (r.values.size()-offset==out.size()) { for (std::size_t i=0;i<out.size();++i) { report.Check(r,"state",r.At(offset+i),out[i]); } }
  }return report.Finish();
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
