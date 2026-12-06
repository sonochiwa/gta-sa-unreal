// GoTo/stop parent state and child mutations against the executable.
#include "GoToStandStill.h"
#include "OracleFixture.h"
#include <cstdio>
#include <exception>
#include <vector>
namespace {
using namespace sa;
using namespace sa::gotostand;
using Values=std::vector<std::int64_t>;
using sa::oracle::BitsOfFloat;
constexpr std::size_t N=39;
Values State(const Task& t){return {t.subTask,t.moveState,BitsOfFloat(t.target.x),BitsOfFloat(t.target.y),
    BitsOfFloat(t.target.z),BitsOfFloat(t.radius),BitsOfFloat(t.slowDownDistance),t.flags};}
Values State(const GoToState& g){return {g.moveState,BitsOfFloat(g.target.x),BitsOfFloat(g.target.y),
    BitsOfFloat(g.target.z),BitsOfFloat(g.radius),g.flags};}
Values Request(const ChildRequest& q){return {q.type,q.moveState,BitsOfFloat(q.target.x),BitsOfFloat(q.target.y),
    BitsOfFloat(q.target.z),BitsOfFloat(q.radius),q.duration,BitsOfFloat(q.blendDelta),q.flag1,q.flag2,q.vehicle};}
struct Host final : World {
    const sa::oracle::Record& r;
    Task task,copy;
    GoToState oldChild,newChild;
    Ped ped;
    Values trace,created=Values(11,-1);
    explicit Host(const sa::oracle::Record& rec):r(rec){
        task.subTask=r.At(0)?50:None;task.moveState=r.I32(2);task.target={r.F32(3),r.F32(4),r.F32(5)};
        task.radius=r.F32(6);task.slowDownDistance=r.F32(7);task.flags=static_cast<std::uint8_t>(r.At(8));
        ped.position={r.F32(17),r.F32(18),r.F32(19)};ped.forward={r.F32(20),r.F32(21),r.F32(22)};
        ped.extractedVelocityY=r.F32(23);ped.timeStep=r.F32(24);ped.inVehicle=r.At(25)!=0;ped.vehicle=r.At(26)?77:None;
        oldChild.moveState=r.I32(29);oldChild.target={r.F32(30),r.F32(31),r.F32(32)};
        oldChild.radius=r.F32(33);oldChild.flags=static_cast<std::uint8_t>(r.At(34));
    }
    template<class... T>void Log(T... v){(trace.push_back(static_cast<std::int64_t>(v)),...);}
    bool AllocateTask() override{Log(1,903,task.flags);return r.At(28)!=0;}
    Handle AllocateChild(std::int32_t type) override{Log(1,type,task.flags);return r.At(28)?60:None;}
    void ConstructChild(Handle,const ChildRequest& q) override{
        created=Request(q);Log(3);trace.insert(trace.end(),created.begin(),created.end());
        if(q.type==GoTo)newChild={q.moveState,q.target,q.radius,static_cast<std::uint8_t>(q.flag2?8:0)};
    }
    std::int32_t ChildType(Handle h) override{Log(2,h);return r.I32(1);}
    bool AbortChild(Handle h) override{Log(4,h,task.flags);return r.At(27)!=0;}
    GoToState& GoToChild(Handle h) override{
        if(h==50)return oldChild;
        if(h==60)return newChild;
        throw std::runtime_error("invalid go-to child: native allocation precondition");
    }
    Values Run(){
        std::int64_t result{};Values snapshot;
        const Vector3 target{r.F32(9),r.F32(10),r.F32(11)};
        if(r.tag=="C")Construct(task,r.I32(2),target,r.F32(12),r.F32(13),static_cast<std::uint8_t>(r.At(14)),static_cast<std::uint8_t>(r.At(15)));
        else if(r.tag=="T")SetTarget(task,target,r.F32(12),r.F32(13),static_cast<std::uint8_t>(r.At(16)));
        else if(r.tag=="K"){result=Clone(task,copy,*this);snapshot=result?State(copy):Values(8,-777);}
        else if(r.tag=="Q")result=CreateSubTask(task,r.I32(35),ped,*this);
        else if(r.tag=="F")result=CreateFirstSubTask(task,ped,*this);
        else if(r.tag=="N")result=CreateNextSubTask(task,ped,*this);
        else if(r.tag=="P")result=ControlSubTask(task,ped,*this);
        else if(r.tag=="M")oldChild.moveState=SelectMoveState(ped.position,oldChild.target,r.F32(36),r.F32(37));
        else throw std::runtime_error("unknown case "+r.tag);
        Values out{result,GetTaskType()};const auto parent=State(task);out.insert(out.end(),parent.begin(),parent.end());
        out.insert(out.end(),snapshot.begin(),snapshot.end());const auto old=State(oldChild);out.insert(out.end(),old.begin(),old.end());
        const auto fresh=created[0]==GoTo?State(newChild):Values(6,-777);out.insert(out.end(),fresh.begin(),fresh.end());
        out.insert(out.end(),created.begin(),created.end());out.push_back(static_cast<std::int64_t>(trace.size()));
        out.insert(out.end(),trace.begin(),trace.end());return out;
    }
};
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"usage: go_to_stand_still_comparison <fixture>\n");return 2;}
    try{
        sa::oracle::Mismatches report("go_to_stand_still");
        for(const auto& r:sa::oracle::ReadFixture(argv[1])){
            Host host(r);const auto actual=host.Run();report.Case();
            report.Check(r,"length",static_cast<std::int64_t>(r.values.size()-N),static_cast<std::int64_t>(actual.size()));
            for(std::size_t i=0;i<actual.size()&&N+i<r.values.size();++i)
                report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(N+i),actual[i]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"go_to_stand_still: %s\n",e.what());return 1;}
}
