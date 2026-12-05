#include "Source/SaGameCore/Private/InteriorChairTaskInternal.h"
#include "OracleFixture.h"
#include <algorithm>
#include <exception>

using namespace sa;
using namespace sa::jumptask;
using sa::oracle::BitsOfFloat;
namespace {
using Output=std::vector<std::int64_t>;
struct Services final:InteriorChairServices {
    AnimBlendHierarchy hierarchy;
    AnimBlendAssociation zero{std::span<const int>{},hierarchy},one{std::span<const int>{},hierarchy},out{std::span<const int>{},hierarchy};
    bool loaded{},hasOut{},looking{};
    std::int32_t world{};
    mutable Output trace;
    Services() {zero.animId=one.animId=0;zero.blendAmount=one.blendAmount=0.f;chairOffset={.25f,-.2f,.7f};}
    bool AnimationsLoaded()const override {trace.push_back(1);return loaded;}
    AnimBlendAssociation* Find(Context&,std::int32_t id)override {trace.insert(trace.end(),{2,id});return hasOut?&out:nullptr;}
    AnimBlendAssociation* Blend(Context&,std::int32_t group,std::int32_t id,float rate)override {
        trace.insert(trace.end(),{5,group,id,BitsOfFloat(rate)});one.animId=id;return &one;
    }
    bool IsLooking(Context&)const override {trace.push_back(3);return looking;}
    void AbortLookAt(Context&,std::int32_t time)override {trace.insert(trace.end(),{4,time});}
    std::optional<Vector3> WatchTarget(Context&)const override {trace.push_back(6);if(world==2)return Vector3{3.f,4.f,1.f};return std::nullopt;}
    void LookAt(Context&,const Vector3& p,std::int32_t time)override {trace.insert(trace.end(),{7,time,BitsOfFloat(p.x),BitsOfFloat(p.y),BitsOfFloat(p.z)});}
};
void TaskState(Output& out,const InteriorChair& t,const Services& s) {
    out.insert(out.end(),{t.Type(),t.parent!=nullptr,t.duration,t.info!=nullptr,t.instantly,
        t.anim==&s.zero?1:t.anim==&s.one?2:0,t.previousAnim,t.timer.start,t.timer.interval,t.timer.started,
        t.timer.stopped,t.updatePosition,t.finished,t.aborting});
}
void Association(Output& out,const AnimBlendAssociation& a) {
    out.insert(out.end(),{static_cast<std::int16_t>(a.animId),BitsOfFloat(a.blendDelta),BitsOfFloat(a.speed),
        static_cast<std::int32_t>(a.callbackType),bool(a.callback),bool(a.callback)});
}
void State(Output& out,const InteriorChair& t,const Services& s,const Context& c) {
    TaskState(out,t,s);
    out.insert(out.end(),{c.ped.moveState,BitsOfFloat(c.ped.currentRotation),BitsOfFloat(c.ped.aimingRotation),
        BitsOfFloat(c.ped.animMovingShiftX),BitsOfFloat(c.ped.animMovingShiftY)});
    for (const auto& v:{c.ped.matrix.right,c.ped.matrix.forward,c.ped.matrix.up,c.ped.matrix.position})
        out.insert(out.end(),{BitsOfFloat(v.x),BitsOfFloat(v.y),BitsOfFloat(v.z)});
    Association(out,s.zero);Association(out,s.one);out.push_back(t.random.State());
}
}
int main(int argc,char** argv) {
    if(argc!=2)return 2;
    try {
        sa::oracle::Mismatches report("interior_chair");
        PedPhysicsState ped;PlayerPedState player;AnimBlendClump clump;AnimManager anims;
        CollisionWorld collision;SurfaceInfos surfaces;PedPhysicsWorld physics(collision,surfaces);
        Context c{ped,player,nullptr,clump,anims,physics,{}};
        for(const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if(r.tag!="C"){report.Unknown(r);continue;}report.Case();Output out;
            Services s;s.loaded=r.I32(7)!=0;s.hasOut=r.I32(8)!=0;s.looking=r.I32(9)!=0;s.world=r.I32(10);
            CrtRandom random(r.U32(19));
            const Vector3 positions[]={{5.f,6.f,9.f},{2.f,-3.f,7.f},{2.005f,-2.994f,7.007f}};
            ChairInfo info{positions[r.I32(20)],{1.f,2.f,0.f}};
            auto task=std::make_unique<InteriorChair>(s,random,r.I32(0),&info,r.I32(1)!=0);
            TaskState(out,*task,s);
            ComplexJump parent(0,false);task->parent=&parent;
            task->anim=r.I32(2)==-1?nullptr:&s.zero;task->previousAnim=r.I32(3);
            task->updatePosition=r.I32(4)!=0;task->finished=r.I32(5)!=0;task->aborting=r.I32(6)!=0;
            task->timer={r.U32(12),r.I32(13),r.I32(14)!=0,r.I32(15)!=0};
            s.zero.animId=r.I32(2);
            if(task->anim)task->anim->SetFinishCallback(ChairFinishCallback{task.get()});
            ped.matrix={{.6f,.8f,.2f},{-.8f,.6f,-.1f},{0.f,0.f,1.f},{2.f,-3.f,7.f}};
            ped.currentRotation=.4f;ped.aimingRotation=-1.f;ped.moveState=0;
            ped.animMovingShiftX=ped.animMovingShiftY=0.f;
            c.in.timeInMilliseconds=r.U32(11);
            out.push_back(task->ProcessPed(c));State(out,*task,s,c);
            if(r.I32(17)&&task->anim) {
                auto* association=task->anim;
                association->callback(*association);
            }
            out.push_back(task->MakeAbortable(c,r.I32(16),nullptr));TaskState(out,*task,s);
            c.in.timeInMilliseconds=r.U32(11)+r.U32(18);
            out.push_back(task->ProcessPed(c));State(out,*task,s,c);
            auto clone=task->Clone();TaskState(out,*clone,s);clone.reset();task.reset();
            Association(out,s.zero);Association(out,s.one);
            out.push_back(static_cast<std::int64_t>(s.trace.size()));out.insert(out.end(),s.trace.begin(),s.trace.end());
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-21),static_cast<std::int64_t>(out.size()));
            for(std::size_t n=0;n<std::min(out.size(),r.values.size()-21);++n)
                report.Check(r,("field["+std::to_string(n)+"]").c_str(),r.At(21+n),out[n]);
        }
        return report.Finish();
    }catch(const std::exception& e){std::fprintf(stderr,"interior_chair: %s\n",e.what());return 1;}
}
