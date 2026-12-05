#include "WaterBikeEvents.h"
#include "OracleFixture.h"

#include <iostream>

namespace {
using namespace sa;
using Values=std::vector<std::int64_t>;
const std::int32_t times[]{INT32_MIN,-1,0,INT32_MAX};
void Append(Values& a,const Values& b) {a.insert(a.end(),b.begin(),b.end());}
void SetVectors(KnockOffBikeEvent& e,int i) {
    e.moveSpeed={static_cast<float>(i)+0.125f,-static_cast<float>(i)-0.25f,-0.0f};
    e.collisionImpactVelocity={12.5f,static_cast<float>(i)+0.5f,-4.0f};
}
Values Snapshot(const KnockOffBikeEvent& e) {
    return {e.timeActive,e.persistent,oracle::BitsOfFloat(e.moveSpeed.x),oracle::BitsOfFloat(e.moveSpeed.y),oracle::BitsOfFloat(e.moveSpeed.z),
            oracle::BitsOfFloat(e.collisionImpactVelocity.x),oracle::BitsOfFloat(e.collisionImpactVelocity.y),oracle::BitsOfFloat(e.collisionImpactVelocity.z),
            oracle::BitsOfFloat(e.damageIntensity),oracle::BitsOfFloat(e.damage),e.time,e.draggingPed,e.forcedPed,
            e.direction,e.victimDriver,e.forceKnockOff,e.type,e.exitDoor,e.vehicle};
}
Values Snapshot(const InteriorUseEvent& e) {return {e.base.timeActive,e.base.valid,e.info,e.interior,e.duration,e.instantly};}
Values Run(const oracle::Record& r) {
    if (r.tag=="W") return {InWaterEventType(),InWaterEventLifeTime(),InWaterEventPriority(),
                             InWaterAffectsPed(r.I32(1)!=54 && r.I32(1)!=55,r.I32(0)==0 || r.I32(0)==1,r.I32(2))};
    if (r.tag=="F") {
        InWaterEvent e{{1234,true},r.F32(1)};const auto c=CloneInWaterEvent(e,r.I32(0)!=0);
        Values out{c.has_value()};if (c) Append(out,{c->base.timeActive,c->base.valid,oracle::BitsOfFloat(c->buoyancyFraction)});return out;
    }
    if (r.tag=="I") {
        InteriorUseEvent e{{1234,true},r.I32(1) ? 4u : 0u,r.I32(2) ? 5u : 0u,r.I32(3),static_cast<std::uint8_t>(r.U32(4))};
        const auto c=CloneInteriorUseEvent(e,r.I32(0)!=0);
        Values out{InteriorUseEventType(),InteriorUseEventLifeTime(),InteriorUseAffectsPed(),InteriorUseEventPriority(),c.has_value()};
        if (c) Append(out,Snapshot(*c));Append(out,Snapshot(e));return out;
    }
    if (r.tag=="V") {
        InteriorUseEvent e;e.base={r.I32(2),r.I32(3)!=0};
        return {InteriorUseIsValid(e,r.I32(0)!=0,r.I32(1)!=54 && r.I32(1)!=55)};
    }
    if (r.tag=="L") {
        const auto e=MakeLeaderEnteredCarEvent(r.I32(0) ? 3u : 0u);
        return {e.base.timeActive,e.base.valid,e.witnessedFirstHand,e.task,e.facialTask,e.vehicle};
    }
    if (r.tag=="N") {
        KnockOffBikeEvent e;SetVectors(e,2);e.forceKnockOff=r.I32(0)!=0;e.victimDriver=true;
        e.timeActive=1234;e.persistent=true;e.damageIntensity=9.5f;e.damage=-2.5f;e.time=-1;
        e.draggingPed=2;e.forcedPed=true;e.direction=255;e.type=255;e.exitDoor=255;e.vehicle=3;
        InitializeKnockOffBikeEvent(e);return Snapshot(e);
    }
    if (r.tag=="C") {
        const int i=r.I32(0);KnockOffBikeEvent source;SetVectors(source,i);
        source.damageIntensity=static_cast<float>(i)+0.75f;source.damage=-static_cast<float>(i)-0.5f;
        source.time=times[i%4];source.draggingPed=i%3 ? 2u : 0u;source.forcedPed=source.draggingPed!=0;
        source.direction=static_cast<std::uint8_t>(i*17);source.victimDriver=(i&1)!=0;source.forceKnockOff=((i>>1)&1)!=0;
        source.type=static_cast<std::uint8_t>(i*31);source.exitDoor=static_cast<std::uint8_t>(i*47);
        source.vehicle=i%2 ? 3u : 0u;source.timeActive=100+i;source.persistent=true;
        KnockOffBikeEvent destination;destination.timeActive=-77;destination.persistent=true;destination.forceKnockOff=r.I32(1)!=0;
        auto& target=r.I32(2) ? source : destination;CopyKnockOffBikeEvent(target,source);return Snapshot(target);
    }
    if (r.tag=="R") {
        KnockOffBikeEvent e;e.draggingPed=r.I32(0) ? 2u : 0u;e.forcedPed=e.draggingPed!=0;
        WantedState wanted;
        if (r.I32(3)==1) wanted.crimes[0]={5,1,1,{0,0,0},true,true};
        else if (r.I32(3)==2) for (std::uint32_t i=0;i<16;++i) wanted.crimes[i]={1,100+i,1,{0,0,0},false,false};
        WantedWorld world;world.timeInMs=12345;
        KnockOffBikeReportCrime(e,r.I32(1),r.I32(2),{12.5f,-8.25f,-0.0f},1,wanted,world);
        Values out;
        for (const auto& c:wanted.crimes) Append(out,{c.type,c.id,c.startTime,oracle::BitsOfFloat(c.position[0]),
                                                     oracle::BitsOfFloat(c.position[1]),oracle::BitsOfFloat(c.position[2]),c.alreadyReported,c.policeDontReallyCare});
        return out;
    }
    throw std::runtime_error("unknown fixture tag");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        sa::oracle::Mismatches check("water_bike_events");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            check.Case();const auto out=Run(r);
            const std::size_t offset=r.tag=="W" || r.tag=="C" ? 3 : r.tag=="F" ? 2 : r.tag=="I" || r.tag=="R" ? 5 : r.tag=="V" ? 4 : 1;
            check.Check(r,"length",r.values.size()-offset,out.size());
            for (std::size_t i=0;i<out.size();++i) check.Check(r,("field "+std::to_string(i)).c_str(),r.At(offset+i),out[i]);
        }
        return check.Finish();
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
