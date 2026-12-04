#include "PedSupportPrimitives.h"
#include "AnimManager.h"
#include "OracleFixture.h"
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <vector>

using Values=std::vector<std::int64_t>;
struct References:sa::PedSupportReferences {
    std::vector<std::uint32_t*> fields;
    std::array<int,3> active{};
    Values trace;
    void Call(int op,std::uint32_t& field) {
        const auto it=std::find(fields.begin(),fields.end(),&field);
        if(it==fields.end() || !field || field>3) { throw std::runtime_error("invalid reference"); }
        trace.insert(trace.end(),{op,field,it-fields.begin(),field});
        active[field-1]+=op==1?1:-1;
    }
    void Register(std::uint32_t& field) override { Call(1,field); }
    void CleanUp(std::uint32_t& field) override { Call(2,field); }
    void Install() { for(auto* field:fields) { if(*field) { ++active[*field-1]; } } }
    void Append(Values& out) {
        for(auto n:active) { out.push_back(n); }
        out.push_back(static_cast<std::int64_t>(trace.size()));out.insert(out.end(),trace.begin(),trace.end());
    }
};
struct Streaming:sa::MotionAnimationStreaming {
    Values trace;
    void Request(std::int32_t model,std::uint32_t flags) override { trace.insert(trace.end(),{1,model,flags}); }
    void MakeDeletable(std::int32_t model) override { trace.insert(trace.end(),{2,model,0}); }
};
int main(int argc,char** argv) {
    if(argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("ped_support_primitives");int cases=0;
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();++cases;std::size_t next=0;Values actual;
            const auto u=[&] { return r.U32(next++); };
            const auto i=[&] { return r.I32(next++); };
            if(r.tag=="A") {
                const auto op=u();const auto kind=static_cast<sa::AcquaintanceKind>(u());const auto mask=u();
                sa::PedAcquaintances a;for(auto& x:a.masks) { x=u(); }
                if(op==0) { a.SetAcquaintances(kind,mask); }
                if(op==1) { a.ClearAsAcquaintance(kind,mask); }
                if(op==2) { a.ClearAcquaintances(kind); }
                if(op==3) { a=sa::PedAcquaintances{}; }
                for(auto x:a.masks) { actual.push_back(x); }actual.push_back(a.GetAcquaintances(kind));
            } else if(r.tag=="C") {
                sa::CoverPointOccupancy cover;cover.type=static_cast<std::int8_t>(i());
                for(auto& x:cover.peds) { x=u(); }const auto ped=u(),op=u();References refs;
                refs.fields={&cover.peds[0],&cover.peds[1]};refs.Install();
                actual.push_back(sa::CanAccommodateAnotherPed(cover));
                if(op==0) { sa::ReserveCoverPointForPed(cover,ped,refs); }
                else { sa::ReleaseCoverPointForPed(cover,ped,refs); }
                actual.push_back(sa::CanAccommodateAnotherPed(cover));
                for(auto x:cover.peds) { actual.push_back(x); }refs.Append(actual);
            } else if(r.tag=="S") {
                const auto destroy=u();const auto start=i(),period=i();std::array<std::uint32_t,17> values;
                for(auto& x:values) { x=u(); }References refs;auto scan=std::make_unique<sa::EntityScanner>(refs);
                actual={scan->timerStart,scan->timerPeriod};for(auto x:scan->entities) { actual.push_back(x); }
                actual.push_back(scan->closest);
                for(std::size_t n=0;n<16;++n) { scan->entities[n]=values[n];refs.fields.push_back(&scan->entities[n]); }
                scan->closest=values[16];refs.fields.push_back(&scan->closest);refs.Install();scan->timerStart=start;scan->timerPeriod=period;
                if(destroy) { scan.reset();actual.push_back(start);actual.push_back(period);actual.insert(actual.end(),17,0); }
                else {
                    scan->Clear();actual.push_back(scan->timerStart);actual.push_back(scan->timerPeriod);
                    for(auto x:scan->entities) { actual.push_back(x); }actual.push_back(scan->closest);
                    const auto traceSize=refs.trace.size();scan->Clear();report.Check(r,"idempotent clear",traceSize,refs.trace.size());
                }
                refs.Append(actual);
            } else if(r.tag=="G") {
                const auto count=u();auto cursor=i(),model=i();std::vector<std::uint16_t> models(count);
                for(auto& x:models) { x=static_cast<std::uint16_t>(u()); }std::array<std::uint8_t,64> states;
                for(auto& x:states) { x=static_cast<std::uint8_t>(u()); }
                actual.push_back(sa::PedStreamedInForThisGang(models,states));
                actual.push_back(sa::PickStreamedInPedForThisGang(models,states,cursor,model));
                actual.push_back(cursor);actual.push_back(model);
            } else if(r.tag=="M") {
                const auto layout=u();const auto fat=sa::oracle::FloatFromBits(u()),muscle=sa::oracle::FloatFromBits(u());
                sa::AnimManager anims;
                const std::vector<std::vector<const char*>> names{{"other","fat","muscular"},{"MUSCULAR","other","FAT"},{"other"},{}};
                for(const char* name:names.at(layout)) { anims.RegisterAnimBlock(name); }
                Streaming streaming;sa::RequestMotionGroupAnims(fat,muscle,anims,streaming);
                actual.push_back(static_cast<std::int64_t>(streaming.trace.size()));actual.insert(actual.end(),streaming.trace.begin(),streaming.trace.end());
            } else { report.Unknown(r);continue; }
            for(auto x:actual) { report.Check(r,"state/trace",r.At(next++),x); }
            report.Check(r,"record consumed",r.values.size(),next);
        }
        if(cases!=1024) { throw std::runtime_error("incomplete fixture"); }
        return report.Finish();
    } catch(const std::exception& e) { std::fprintf(stderr,"ped_support_primitives: %s\n",e.what());return 1; }
}
