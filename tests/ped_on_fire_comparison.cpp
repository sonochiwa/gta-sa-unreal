// Full CTaskComplexOnFire state machine against the executable, including native fire/damage callees.
#include "PedOnFire.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>

namespace {
using namespace sa;
using namespace sa::pedonfire;
using Values=std::vector<std::int64_t>;
using sa::oracle::BitsOfFloat;
constexpr std::size_t N=26;
Values Request(const ChildRequest& q) {
    return {q.type,q.target,q.scream,BitsOfFloat(q.safeDistance),q.duration,q.checkPeriod,
        BitsOfFloat(q.changeThreshold),q.weapon,q.animGroup,q.animId,BitsOfFloat(q.blendDelta),
        BitsOfFloat(q.animSpeed),q.stealth,q.falling,q.fallDirection,q.overRailing};
}
struct Host final : pedonfire::World, FireWorld {
    const sa::oracle::Record& r;
    Task task,copy;
    PedPhysicsState ped;
    FireManager fires;
    PedDamageWorld damage;
    Handle link;
    Values trace,created=Values(16,-1);
    explicit Host(const sa::oracle::Record& rec):r(rec),link(r.At(3)?r.I32(25):None) {
        task.subTask=r.At(0)?50:None;
        ped.pedType=4;
        ped.physicalFlags=(r.U32(13)&~0x80100u)|(r.U32(2)<<8)|(r.U32(14)<<19);
        ped.health=r.F32(8);ped.armour=r.F32(9);
        timeStep=r.F32(10);timeInMilliseconds=r.U32(24);
        auto& f=fires.fires[static_cast<std::size_t>(r.At(25))];
        f.flags=static_cast<std::uint8_t>(r.At(4));f.entityOnFire=r.At(5)?30:None;
        f.entityStartedFire=r.At(7)?33:None;f.timeToBurn=123456;f.fx=r.At(6)!=0;
        pedsOnFire=r.At(15)!=0;entityCheckPeriod=r.I32(21);entityChangeThreshold=r.F32(22);
        damage.playerPed=r.At(18)?PedDamageWorld::PlayerPed::Other:PedDamageWorld::PlayerPed::None;
        damage.defendWeakness=r.F32(12);damage.timeInMilliseconds=r.U32(24);
    }
    template<class... T>void Log(T... v){(trace.push_back(static_cast<std::int64_t>(v)),...);}
    bool AllocateTask() override{Log(1,250);return r.At(17)!=0;}
    Handle AllocateChild(std::int32_t type) override{
        Log(1,type);
        if(type==Die&&r.At(20))fires.fires[static_cast<std::size_t>(r.At(25))].entityStartedFire=66;
        return r.At(17)?60:None;
    }
    void ConstructChild(Handle, const ChildRequest& q) override{
        created=Request(q);Log(3);trace.insert(trace.end(),created.begin(),created.end());
        if(q.type==SmartFlee&&r.At(19))created[1]=None;
    }
    void DeleteChild(Handle h) override{Log(2,h);}
    Handle PlayerPed() override{Log(4);return r.At(18)?77:None;}
    std::int32_t ChildType(Handle h) override{Log(5,h);return r.I32(1);}
    bool AbortChild(Handle h,PedPhysicsState& p) override{Log(6,h,BitsOfFloat(p.health),link);return r.At(16)!=0;}
    void SayPain(const PedPhysicsState&,float probability) override{Log(8,0x15A,BitsOfFloat(probability));}
    void RegisterKill(const PedPhysicsState& p,Handle starter,std::int32_t weapon) override{
        Log(9,starter,weapon,BitsOfFloat(p.health),link);
    }
    DamageSource SourceType(Handle) override{return DamageSource::Object;}
    std::int32_t Rand() override{return 0;}
    bool Read(std::int32_t id,FireEntity& e) override{
        e.type=static_cast<std::uint8_t>(id==30?3:4);e.fire=link;return true;
    }
    void SetEntityFire(std::int32_t id,std::int32_t fire) override{if(id==30)link=fire;}
    void KillFx(std::int32_t fire) override{Log(7,fire);}
    Values Run(){
        std::int64_t result{};Values snapshot;
        if(r.tag=="C")Construct(task);
        else if(r.tag=="D")Destroy(task,*this);
        else if(r.tag=="K"){result=Clone(copy,*this);snapshot={result?copy.subTask:-777};}
        else if(r.tag=="Q")result=CreateSubTask(r.I32(23),*this);
        else if(r.tag=="F")result=CreateFirstSubTask(*this);
        else if(r.tag=="N")result=CreateNextSubTask(task,*this);
        else if(r.tag=="P"){
            Context c{ped,link,r.F32(11),fires,*this,damage};result=ControlSubTask(task,c,*this);
        }else throw std::runtime_error("unknown case "+r.tag);
        const auto& f=fires.fires[static_cast<std::size_t>(r.At(25))];
        Values out{result,GetTaskType(),task.subTask,BitsOfFloat(ped.health),BitsOfFloat(ped.armour),
            ped.lastWeaponDamage,ped.lastDamageEntity,ped.lastDamageTime,ped.bleedingTimer,
            link,f.flags,f.entityOnFire,f.entityStartedFire,f.timeToBurn,f.fx};
        out.insert(out.end(),snapshot.begin(),snapshot.end());out.insert(out.end(),created.begin(),created.end());
        out.push_back(static_cast<std::int64_t>(trace.size()));out.insert(out.end(),trace.begin(),trace.end());
        return out;
    }
};
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"usage: ped_on_fire_comparison <fixture>\n");return 2;}
    try{
        sa::oracle::Mismatches report("ped_on_fire");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            Host host(r);const auto actual=host.Run();report.Case();
            report.Check(r,"length",static_cast<std::int64_t>(r.values.size()-N),static_cast<std::int64_t>(actual.size()));
            for(std::size_t i=0;i<actual.size()&&N+i<r.values.size();++i)
                report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(N+i),actual[i]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"ped_on_fire: %s\n",e.what());return 1;}
}
