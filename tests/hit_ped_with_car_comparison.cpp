// CTaskComplexHitPedWithCar against the executable, including native hit-side geometry.
#include "HitPedWithCar.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>
namespace {
using namespace sa;
using namespace sa::hitpedwithcar;
using Values=std::vector<std::int64_t>;
using sa::oracle::BitsOfFloat;
constexpr std::size_t N=46;
Values State(const Task& t){return {t.subTask,t.vehicle,BitsOfFloat(t.impulse),t.hitSide,t.downTime,
    BitsOfFloat(t.moveDirection.x),BitsOfFloat(t.moveDirection.y),BitsOfFloat(t.moveDirection.z)};}
Values Request(const ChildRequest& q){return {q.type,q.vehicle,BitsOfFloat(q.impulse),BitsOfFloat(q.direction.x),
    BitsOfFloat(q.direction.y),BitsOfFloat(q.direction.z),q.animId,q.animGroup,q.downTime};}
struct Host final : World {
    const sa::oracle::Record& r;
    Task task,copy;
    Ped ped;
    ColModel model;
    Vehicle vehicle;
    Values trace,created=Values(9,-1);
    explicit Host(const sa::oracle::Record& rec):r(rec){
        task.subTask=r.At(0)?50:None;task.vehicle=r.At(2)?77:None;task.impulse=r.F32(3);
        task.hitSide=r.I32(4);task.downTime=r.I32(5);task.moveDirection={r.F32(6),r.F32(7),r.F32(8)};
        ped.type=r.I32(9);ped.damageNormalZ=r.F32(10);ped.matrix.position={r.F32(16),r.F32(17),r.F32(18)};
        ped.matrix.right={r.F32(19),r.F32(20),r.F32(21)};ped.matrix.forward={r.F32(22),r.F32(23),r.F32(24)};
        ped.matrix.up={0.0f,0.0f,1.0f};
        vehicle.entity.matrix.position={r.F32(25),r.F32(26),r.F32(27)};
        vehicle.entity.matrix.right={r.F32(28),r.F32(29),r.F32(30)};
        vehicle.entity.matrix.forward={r.F32(31),r.F32(32),r.F32(33)};
        vehicle.entity.matrix.up={r.F32(34),r.F32(35),r.F32(36)};
        vehicle.moveSpeed={r.F32(37),r.F32(38),r.F32(39)};
        model.boxMin={r.F32(40),r.F32(41),r.F32(42)};model.boxMax={r.F32(43),r.F32(44),r.F32(45)};
        model.sphereRadius=20.0f;vehicle.entity.model=&model;
    }
    template<class... T>void Log(T... v){(trace.push_back(static_cast<std::int64_t>(v)),...);}
    void RegisterVehicle(Handle& h) override{Log(2,h);if(r.At(15))h=None;}
    void CleanUpVehicle(Handle& h) override{Log(3,h);}
    bool AllocateTask() override{Log(1,505);return r.At(14)!=0;}
    Handle AllocateChild(std::int32_t type) override{
        Log(1,type);if(type==Fall&&r.At(13))task.hitSide=(task.hitSide+1)&3;return r.At(14)?60:None;
    }
    void ConstructChild(Handle,const ChildRequest& q) override{
        created=Request(q);Log(4);trace.insert(trace.end(),created.begin(),created.end());
    }
    void DeleteChild(Handle h) override{Log(6,h);}
    std::int32_t ChildType(Handle h) override{Log(5,h);return r.I32(1);}
    bool HurtChildWillKill(Handle) override{return r.At(12)!=0;}
    Values Run(){
        std::int64_t result{};Values snapshot,direction;
        if(r.tag=="C")Construct(task,r.At(2)?77:None,r.F32(3),*this);
        else if(r.tag=="D")Destroy(task,*this);
        else if(r.tag=="P")result=ControlSubTask(task);
        else if(r.tag=="H")result=HitHurtsPed(task,ped);
        else if(r.tag=="L")result=HitKillsPed(task,ped);
        else if(r.tag=="E"){const auto v=ComputeEvasiveStepMoveDir(ped,vehicle);direction={BitsOfFloat(v.x),BitsOfFloat(v.y),BitsOfFloat(v.z)};}
        else if(r.tag=="K"){result=Clone(task,copy,*this);snapshot=result?State(copy):Values(8,-777);}
        else if(r.tag=="Q")result=CreateSubTask(task,r.I32(11),*this);
        else if(r.tag=="F")result=CreateFirstSubTask(task,ped,vehicle,*this);
        else if(r.tag=="N")result=CreateNextSubTask(task,*this);
        else throw std::runtime_error("unknown case "+r.tag);
        Values out{result,GetTaskType()};const auto state=State(task);out.insert(out.end(),state.begin(),state.end());
        out.insert(out.end(),snapshot.begin(),snapshot.end());out.insert(out.end(),direction.begin(),direction.end());
        out.insert(out.end(),created.begin(),created.end());out.push_back(static_cast<std::int64_t>(trace.size()));
        out.insert(out.end(),trace.begin(),trace.end());return out;
    }
};
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"usage: hit_ped_with_car_comparison <fixture>\n");return 2;}
    try{
        sa::oracle::Mismatches report("hit_ped_with_car");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            Host host(r);const auto actual=host.Run();report.Case();
            report.Check(r,"length",static_cast<std::int64_t>(r.values.size()-N),static_cast<std::int64_t>(actual.size()));
            for(std::size_t i=0;i<actual.size()&&N+i<r.values.size();++i)
                report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(N+i),actual[i]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"hit_ped_with_car: %s\n",e.what());return 1;}
}
