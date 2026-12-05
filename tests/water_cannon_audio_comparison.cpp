#include "AudioWaterCannon.h"
#include "OracleFixture.h"
#include <algorithm>
#include <exception>
#include <memory>

using namespace sa;
using sa::oracle::BitsOfFloat;
namespace {
using Output=std::vector<std::int64_t>;
void Sound(Output& out,const AudioSound& s){
    out.insert(out.end(),{s.bankSlot,s.soundId,s.entity!=nullptr,s.event,BitsOfFloat(s.clientVariable),
        BitsOfFloat(s.volume),BitsOfFloat(s.rollOff),BitsOfFloat(s.speed),BitsOfFloat(s.speedVariance),
        BitsOfFloat(s.currPos.x),BitsOfFloat(s.currPos.y),BitsOfFloat(s.currPos.z),
        BitsOfFloat(s.prevPos.x),BitsOfFloat(s.prevPos.y),BitsOfFloat(s.prevPos.z),
        s.lastFrameUpdatedAt,s.currTimeUpdateMs,s.prevTimeUpdateMs,BitsOfFloat(s.doppler),s.frameDelay,s.flags,s.playTime,s.requestedStop});
}
void Zero(AudioSound& s){s=AudioSound{};s.event=0;s.clientVariable=0.f;s.listenerVolume=0.f;s.listenerSpeed=0.f;s.length=0;}
struct Services final:WaterCannonAudioServices{
    std::array<AudioSound,8> pool;
    WaterCannonAudioSource source;
    WaterCannonAudio* owner{};
    std::uint32_t loaded{},fail{},requests{};bool mutate{};
    Output trace;
    Services(){for(auto& s:pool)Zero(s);}
    bool IsBankLoaded(std::int16_t bank,std::int16_t slot)override{
        trace.insert(trace.end(),{1,bank,slot});return (loaded&(slot==0?1u:2u))!=0;
    }
    AudioSound* Request(const AudioPlayParams& p)override{
        AudioSound s;s.bankSlot=p.bankSlot;s.soundId=p.soundId;s.entity=p.entity;s.volume=p.volume;
        s.rollOff=p.rollOff;s.speed=p.speed;s.speedVariance=p.speedVariance;s.doppler=p.doppler;
        s.frameDelay=p.frameDelay;s.flags=p.flags;s.playTime=p.playTime;s.event=p.event;s.clientVariable=p.clientVariable;
        s.SetPosition(p.position);
        const auto n=requests++;trace.push_back(2);Sound(trace,s);
        if(mutate&&n==0){source.closestPoint=1;owner->splashing=true;owner->splashPosition={11.f,12.f,13.f};}
        if((fail&(1u<<n))!=0)return nullptr;
        pool[n]=s;return &pool[n];
    }
    std::int64_t Id(const AudioSound* p)const{return p?1+(p-pool.data()):0;}
};
void Entity(Output& out,const WaterCannonAudio& a,const Services& s){
    out.insert(out.end(),{a.initialised,a.splashing,BitsOfFloat(a.splashPosition.x),BitsOfFloat(a.splashPosition.y),
        BitsOfFloat(a.splashPosition.z),BitsOfFloat(a.splashStrength),a.source!=nullptr});
    for(auto* sound:a.sounds)out.push_back(s.Id(sound));
    out.insert(out.end(),{s.source.closestPoint,s.source.id,s.requests});
}
void State(Output& out,const WaterCannonAudio& a,const Services& s){Entity(out,a,s);for(const auto& sound:s.pool)Sound(out,sound);}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    try{
        sa::oracle::Mismatches report("water_cannon_audio");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            report.Case();Output out;std::size_t offset{};Services s;
            auto a=std::make_unique<WaterCannonAudio>(s);s.owner=a.get();
            if(r.tag=="S"){
                offset=14;out.push_back(a->initialised);
                for(auto& sound:s.pool){sound.bankSlot=sound.soundId=-1;sound.entity=a.get();sound.event=-1;
                    sound.clientVariable=-1.f;sound.volume=1.f;sound.rollOff=2.f;sound.speed=3.f;sound.doppler=1.f;sound.flags=0x84;}
                s.loaded=r.U32(2);s.source.used[0]=static_cast<std::uint8_t>(r.U32(3));s.source.used[1]=1;s.source.id=r.U32(4);
                s.fail=r.U32(5);s.mutate=r.I32(6)!=0;s.source.points[0]={2.f,3.f,4.f};s.source.points[1]={-5.f,6.f,7.f};
                for(std::size_t n=0;n<4;++n)a->sounds[n]=r.I32(8+n)?&s.pool[static_cast<std::size_t>(r.I32(8+n)-1)]:nullptr;
                a->Initialise(&s.source);Entity(out,*a,s);a->initialised=r.I32(0)!=0;
                if(r.I32(1))a->SetSplashInfo({-2.f,5.f,9.f},-3.f);else a->ClearSplashInfo();Entity(out,*a,s);
                a->Service();State(out,*a,s);
                // The native null callback only clears already-null slots, with no observable effect.
                if(r.I32(12))a->UpdateParameters(s.pool[static_cast<std::size_t>(r.I32(12)-1)],static_cast<std::int16_t>(r.I32(13)));
                Entity(out,*a,s);a->Terminate();State(out,*a,s);
                if(r.I32(7))a->ClearSplashInfo();
                // Destructor changes sound objects, while the entity's scalar state is retained natively.
                Entity(out,*a,s);a.reset();for(const auto& sound:s.pool)Sound(out,sound);
            }else if(r.tag=="G"){
                offset=7;s.fail=r.U32(6);
                if(r.I32(2)){a->sounds[static_cast<std::size_t>(r.I32(0))]=&s.pool[0];auto& sound=s.pool[0];
                    sound.entity=a.get();sound.volume=1.f;sound.rollOff=7.f;sound.speed=3.f;sound.flags=4;}
                a->UpdateSound(r.I32(1)!=0,static_cast<std::int16_t>(r.I32(0)),std::bit_cast<std::int16_t>(std::uint16_t{0x8001}),
                    -1,r.F32(3),r.F32(4),{1.f,-2.f,3.f},r.F32(5));Entity(out,*a,s);Sound(out,s.pool[0]);
                // Snapshot precedes destructor in this direct helper case.
            }else{report.Unknown(r);continue;}
            out.push_back(static_cast<std::int64_t>(s.trace.size()));out.insert(out.end(),s.trace.begin(),s.trace.end());
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(out.size()));
            for(std::size_t n=0;n<std::min(out.size(),r.values.size()-offset);++n)
                report.Check(r,("field["+std::to_string(n)+"]").c_str(),r.At(offset+n),out[n]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"water_cannon_audio: %s\n",e.what());return 1;}
}
