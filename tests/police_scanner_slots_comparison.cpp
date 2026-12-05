#include "PoliceScannerSlots.h"
#include "OracleFixture.h"
#include <algorithm>
#include <exception>
#include <memory>

using namespace sa;
using sa::oracle::BitsOfFloat;
namespace {
using Output=std::vector<std::int64_t>;
struct Services final:PoliceScannerServices {
    PoliceScannerState& state;PoliceScannerInputs& inputs;AudioSound& sound;
    std::uint32_t ready{};std::int32_t mode{};Output trace;
    Services(PoliceScannerState& state,PoliceScannerInputs& inputs,AudioSound& sound):state(state),inputs(inputs),sound(sound){}
    std::int32_t Current()const{return state.current==&state.first?1:state.current==&state.second?2:0;}
    void LoadSound(std::uint16_t bank,std::uint16_t id,std::int16_t slot)override{
        trace.insert(trace.end(),{1,bank,id,slot,Current()});
        if(mode==1)inputs.streamingForcedBusy=true;
        else if(mode==2)state.current=Current()==1?&state.second:&state.first;
    }
    bool IsSoundLoaded(std::uint16_t bank,std::uint16_t id,std::int16_t slot)override{
        trace.insert(trace.end(),{2,bank,id,slot,Current()});return (ready&(1u<<(slot-33)))!=0;
    }
    void FrontendEvent(std::int32_t event,float volume,float speed)override{
        if(event!=48||volume!=0.f||speed!=1.f)throw std::runtime_error("unexpected frontend event");
        trace.insert(trace.end(),{3,inputs.now,state.playback,state.controller,Current(),state.sound!=nullptr,
            state.stopping,BitsOfFloat(state.volumeOffset),sound.flags,sound.requestedStop});
        if(mode==3)inputs.now+=17;
    }
};
void Snapshot(Output& out,const PoliceScannerState& s,const PoliceScannerInputs& in,const Services& services,const AudioSound& sound){
    out.insert(out.end(),{s.playback,s.controller,services.Current(),s.sound!=nullptr,s.disabled,s.stopping,s.nextDialogue,
        BitsOfFloat(s.volumeOffset),s.section,s.playbackStart,s.abortPlayback});
    for(const auto& array:{&s.first,&s.second})for(const auto& slot:*array)out.insert(out.end(),{slot.bank,slot.sound});
    out.insert(out.end(),s.slotState.begin(),s.slotState.end());
    out.insert(out.end(),{in.now,in.streamingForcedBusy,sound.flags,sound.requestedStop,sound.entity!=nullptr});
}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    try{
        sa::oracle::Mismatches report("police_scanner_slots");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            if(r.tag!="S"){report.Unknown(r);continue;}report.Case();Output out;
            PoliceScannerState s;PoliceScannerInputs in;AudioSound sound;AudioEntity owner;
            Services services(s,in,sound);services.ready=r.U32(12);services.mode=r.I32(18);
            s.playback=static_cast<std::int16_t>(r.I32(0));s.current=r.I32(1)==0?nullptr:r.I32(1)==1?&s.first:&s.second;
            s.controller=r.I32(2)==0?0u:r.I32(2)==1?11u:22u;s.sound=r.I32(3)?&sound:nullptr;
            s.disabled=static_cast<std::uint8_t>(r.U32(4));s.stopping=static_cast<std::uint8_t>(r.U32(5));
            in.now=r.U32(6);s.nextDialogue=r.U32(7);in.wideScreen=r.I32(8)!=0;
            in.streamingForcedBusy=r.I32(9)!=0;in.requestedModels=r.I32(10);in.dialogueGap=r.I32(11);
            sound.flags=static_cast<std::uint16_t>(r.U32(16));sound.entity=r.I32(17)?&owner:nullptr;
            for(std::size_t n=0;n<5;++n)s.slotState[n]=static_cast<std::int16_t>(r.I32(19+n));
            PoliceScannerSlots a,b;
            PoliceScannerSlots* arrays[]={&s.first,&s.second,&a,&b};
            for(std::size_t n=0;n<4;++n)for(std::size_t k=0;k<5;++k)(*arrays[n])[k]={
                static_cast<std::int16_t>(r.I32(24+n*10+k*2)),static_cast<std::int16_t>(r.I32(25+n*10+k*2))};
            s.volumeOffset=r.F32(64);s.section=static_cast<std::int16_t>(r.I32(65));s.playbackStart=r.U32(66);s.abortPlayback=r.U32(67);
            out.push_back(s.CanPlay(in));s.Enable();out.push_back(s.CanPlay(in));
            const auto& fromA=r.I32(13)==0?a:r.I32(13)==1?s.first:s.second;
            const auto& fromB=r.I32(14)==0?b:r.I32(14)==1?s.first:s.second;
            s.Populate(fromA,fromB);s.PrepSlots();Snapshot(out,s,in,services,sound);
            for(std::size_t n=0;n<5;++n)s.slotState[n]=static_cast<std::int16_t>(r.I32(19+n));
            s.LoadSlots(in,services);Snapshot(out,s,in,services,sound);
            services.ready^=31;s.LoadSlots(in,services);Snapshot(out,s,in,services,sound);
            switch(r.I32(15)){
            case 0:s.Finished(in,services);break;
            case 1:s.Stop(false,in,services);break;
            case 2:s.Stop(true,in,services);break;
            case 3:s.Reset(in,services);break;
            default:{auto entity=std::make_unique<PoliceScannerEntity>(s,in,services,r.I32(15)==4?11u:22u);entity.reset();break;}
            }
            Snapshot(out,s,in,services,sound);out.push_back(static_cast<std::int64_t>(services.trace.size()));
            out.insert(out.end(),services.trace.begin(),services.trace.end());
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-68),static_cast<std::int64_t>(out.size()));
            for(std::size_t n=0;n<std::min(out.size(),r.values.size()-68);++n)
                report.Check(r,("field["+std::to_string(n)+"]").c_str(),r.At(68+n),out[n]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"police_scanner_slots: %s\n",e.what());return 1;}
}
