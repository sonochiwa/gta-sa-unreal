// CTaskComplexExtinguishFires + real core fire selectors against the executable.
#include "ExtinguishFires.h"
#include "OracleFixture.h"
#include <array>
#include <cstdio>
#include <exception>
#include <vector>
namespace {
using namespace sa;
using namespace sa::extinguishfires;
using Values=std::vector<std::int64_t>;
using sa::oracle::BitsOfFloat;
constexpr std::size_t N=55;
Values Request(const ChildRequest& q){return {q.type,BitsOfFloat(q.position.x),BitsOfFloat(q.position.y),
    BitsOfFloat(q.position.z),q.moveState,BitsOfFloat(q.radius),BitsOfFloat(q.slowDownDistance),
    q.duration,BitsOfFloat(q.blendDelta),q.command,q.burstLength,q.maxDuration,q.flag1,q.flag2};}
struct Host final : extinguishfires::World,FireWorld {
    const sa::oracle::Record& r;
    Task task,copy;
    FireManager fires;
    Vector3 position;
    std::array<std::uint8_t,60> types{};
    std::array<std::int32_t,60> links{};
    Values trace,created=Values(14,-1);
    explicit Host(const sa::oracle::Record& rec):r(rec){
        task.subTask=r.At(0)?50:None;task.fire=r.I32(2);position={r.F32(3),r.F32(4),r.F32(5)};
        slowDownDistance=r.F32(9);
        for(auto& f:fires.fires)f.flags=0;
        links.fill(None);
        for(std::size_t j=0;j<6;++j){
            const auto o=13+j*7;const auto slot=static_cast<std::size_t>(r.At(o));auto& f=fires.fires[slot];
            f.flags=static_cast<std::uint8_t>(r.At(o+1));types[slot]=static_cast<std::uint8_t>(r.At(o+2));
            f.entityOnFire=types[slot]?100+static_cast<std::int32_t>(slot):None;
            f.position={r.F32(o+3),r.F32(o+4),r.F32(o+5)};f.fx=r.At(o+6)!=0;f.timeToBurn=123456;
            if(types[slot])links[slot]=static_cast<std::int32_t>(slot);
        }
    }
    template<class... T>void Log(T... v){(trace.push_back(static_cast<std::int64_t>(v)),...);}
    bool AllocateTask() override{Log(1,604);return r.At(8)!=0;}
    Handle AllocateChild(std::int32_t type) override{Log(1,type);return r.At(8)?60:None;}
    void ConstructChild(Handle,const ChildRequest& q) override{
        created=Request(q);Log(3);trace.insert(trace.end(),created.begin(),created.end());
    }
    void DeleteChild(Handle h) override{Log(2,h);}
    std::int32_t ChildType(Handle h) override{Log(5,h);return r.I32(1);}
    bool AbortChild(Handle h) override{Log(6,h,task.fire);return r.At(7)!=0;}
    void RetargetGoTo(Handle h,const Vector3& p,float radius,float slow) override{
        Log(4,h,BitsOfFloat(p.x),BitsOfFloat(p.y),BitsOfFloat(p.z),BitsOfFloat(radius),BitsOfFloat(slow),0);
    }
    std::int32_t Rand() override{return 0;}
    bool Read(std::int32_t id,FireEntity& e) override{
        const auto i=static_cast<std::size_t>(id-100);e.type=types[i]&7;e.fire=links[i];return true;
    }
    void SetEntityFire(std::int32_t id,std::int32_t fire) override{links[static_cast<std::size_t>(id-100)]=fire;}
    void KillFx(std::int32_t fire) override{Log(7,fire);}
    Values Run(){
        std::int64_t result{};Values snapshot;Context c{position,r.I32(6),fires,*this};
        if(r.tag=="C")Construct(task);
        else if(r.tag=="D")Destroy(task,*this);
        else if(r.tag=="K"){result=Clone(copy,*this);snapshot=result?Values{copy.subTask,copy.fire}:Values(2,-777);}
        else if(r.tag=="G")result=fires.FindNearestFire(position,r.At(10)!=0,r.At(11)!=0,*this);
        else if(r.tag=="R")result=GetNearestFire(c);
        else if(r.tag=="F")result=CreateFirstSubTask(task,c,*this);
        else if(r.tag=="N")result=CreateNextSubTask(task,c,*this);
        else if(r.tag=="P")result=ControlSubTask(task,c,*this);
        else throw std::runtime_error("unknown case "+r.tag);
        Values out{result,GetTaskType(),task.subTask,task.fire};out.insert(out.end(),snapshot.begin(),snapshot.end());
        for(std::size_t j=0;j<6;++j){
            const auto slot=static_cast<std::size_t>(r.At(13+j*7));const auto& f=fires.fires[slot];
            out.insert(out.end(),{f.flags,f.entityOnFire,f.timeToBurn,f.fx,links[slot]});
        }
        out.insert(out.end(),created.begin(),created.end());out.push_back(static_cast<std::int64_t>(trace.size()));
        out.insert(out.end(),trace.begin(),trace.end());return out;
    }
};
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"usage: extinguish_fires_comparison <fixture>\n");return 2;}
    try{
        sa::oracle::Mismatches report("extinguish_fires");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            Host host(r);const auto actual=host.Run();report.Case();
            report.Check(r,"length",static_cast<std::int64_t>(r.values.size()-N),static_cast<std::int64_t>(actual.size()));
            for(std::size_t i=0;i<actual.size()&&N+i<r.values.size();++i)
                report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(N+i),actual[i]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"extinguish_fires: %s\n",e.what());return 1;}
}
