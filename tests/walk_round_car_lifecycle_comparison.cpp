#include "OracleFixture.h"
#include "WalkRoundCarLifecycle.h"
#include <array>
#include <exception>
#include <vector>
using namespace sa;
namespace {
using Values=std::vector<std::int64_t>;
std::int32_t Byte(std::uint32_t x) { const auto b=x&255u;return b>=128u?static_cast<std::int32_t>(b)-256:static_cast<std::int32_t>(b); }
std::int32_t Nibble(std::uint32_t x) { const auto b=x&15u;return b>=8u?static_cast<std::int32_t>(b)-16:static_cast<std::int32_t>(b); }
void Append(Values& to,const Values& v) { to.insert(to.end(),v.begin(),v.end()); }
void Vector(Values& to,const Vector3& v) { to.insert(to.end(),{oracle::BitsOfFloat(v.x),oracle::BitsOfFloat(v.y),oracle::BitsOfFloat(v.z)}); }
Values State(const WalkRoundCar& t) {
    Values out={t.parentTask,t.childTask,Byte(static_cast<std::uint32_t>(t.moveState)),t.goingForDoor,t.firstSubTaskNeedsCreating,t.routeSide,t.forceDirection};
    Vector(out,t.target);out.insert(out.end(),{t.vehicle,t.routeStoragePresent,t.routeStoragePresent?t.route.count:0,t.timerStart,t.timerInterval,t.timerStarted,t.timerStopped,t.enterCarStartTime});return out;
}
struct Result { Values output;std::size_t inputs{}; };
Result Run(const oracle::Record& r) {
    std::size_t p=0;Values out,events;
    const auto u=[&]() { return r.U32(p++); };
    const auto i=[&]() { return r.I32(p++); };
    const auto f=[&]() { return r.F32(p++); };
    const auto v=[&]() { return Vector3{f(),f(),f()}; };
    WalkRoundCar task;
    if (r.tag=="C") {
        WalkRoundCar clone;WalkRoundCarLifecycleServices services;
        const auto op=u(),move=u();task.moveState=Byte(move);task.vehicle=i();const auto nextVehicle=i();
        task.goingForDoor=u()!=0;task.firstSubTaskNeedsCreating=u()!=0;task.routeSide=i();task.forceDirection=Nibble(u());const auto nextForce=i();
        task.parentTask=u();task.childTask=u();task.route.count=i();task.routeStoragePresent=u()!=0;
        task.timerStart=u();task.timerInterval=u();task.timerStarted=u()!=0;task.timerStopped=u()!=0;task.enterCarStartTime=i();
        task.target=v();for (auto& point:task.route.points) { point=v(); }
        const bool success=u()!=0,routeSuccess=u()!=0,clearRegister=u()!=0,clearClean=u()!=0;
        const auto mutation=u(),cloneSide=u();const auto currentType=i();const bool big=u()!=0;services.targetRadius=f();
        const auto event=[&](Values prefix,const WalkRoundCar& t) { Append(events,prefix);Append(events,State(t)); };
        services.registerReference=[&](WalkRoundCar& t) {
            event({2,&t==&clone},t);if (clearRegister) { t.vehicle=-1; }
            if (mutation&2) { t.firstSubTaskNeedsCreating=false;t.forceDirection=7;if (t.routeStoragePresent) { t.route.count=5; } }
        };
        services.cleanReference=[&](WalkRoundCar& t) { event({3,&t==&clone},t);if (clearClean) { t.vehicle=-1; } };
        services.allocateTask=[&]() {
            event({1,88},task);
            if (mutation&1) { task.moveState=-128;task.goingForDoor=true;task.firstSubTaskNeedsCreating=false;task.routeSide=0;task.forceDirection=-8;task.target={1,2,3};task.vehicle=2; }
            clone.routeSide=static_cast<std::int32_t>(cloneSide);return success?&clone:nullptr;
        };
        services.allocateRoute=[&](WalkRoundCar& t) {
            event({4,1},t);if (mutation&8) { t.vehicle=-1;t.forceDirection=1;t.routeSide=12; }return routeSuccess;
        };
        services.releaseRoute=[&](WalkRoundCar& t) { event({5,&t==&clone},t); };
        services.destroyChild=[&](WalkRoundCar& t) { event({7},t);if (mutation&4) { t.parentTask+=11u;t.childTask=7; } };
        services.allocateFollowRoute=[&]() {
            event({1,60},task);
            if (mutation&16) { task.moveState=-128;task.route.count=mutation&32?0:3;task.route.points[0]={40,41,42};services.targetRadius=3.25f; }
            return success?9u:0u;
        };
        services.initializeFollowRoute=[&](std::uint32_t child,const WalkRoundCarRouteRequest& request) {
            if (child!=9) { throw std::logic_error("unexpected child handle"); }
            Values trace={6,request.moveState,request.mode,oracle::BitsOfFloat(request.targetRadius),oracle::BitsOfFloat(request.slowDownDistance),
                request.mustOvershoot,request.useBlending,request.standStillAfterMove,request.route.count};
            for (std::int32_t k=0;k<request.route.count;++k) { Vector(trace,request.route.points.at(static_cast<std::size_t>(k))); }
            event(trace,task);
        };
        if (op==0) { SetWalkRoundCarVehicle(task,nextVehicle,nextForce,services);out=State(task); }
        else if (op==1) { out={WalkRoundCarType(),WalkRoundCarGoingForDoor(task,big)};Append(out,State(task)); }
        else if (op==2) {
            auto* result=CloneWalkRoundCar(task,services);out.push_back(result!=nullptr);Append(out,result?State(*result):Values(18));
            if (result) { DestroyWalkRoundCar(*result,services); }
            DestroyWalkRoundCar(task,services);Append(out,State(task));Append(out,result?State(*result):Values(18));
        } else if (op==3) { DestroyWalkRoundCar(task,services);out=State(task); }
        else if (op==4) { out.push_back(CreateWalkRoundCarRouteTask(task,services));Append(out,State(task)); }
        else if (op==5) { out.push_back(NextWalkRoundCarTask(task,currentType,services));Append(out,State(task)); }
        else { throw std::logic_error("unknown operation"); }
        if (op==0 || op==4 || op==5) { for (const auto& point:task.route.points) { Vector(out,point); } }
        out.push_back(oracle::BitsOfFloat(services.targetRadius));out.push_back(static_cast<std::int64_t>(events.size()));Append(out,events);
    } else if (r.tag=="R") {
        const bool big=u()!=0;task.goingForDoor=u()!=0;task.forceDirection=i();task.routeSide=i();
        ColModel model;pedgeometry::Entity car;car.model=&model;car.object=false;
        car.matrix.right=v();car.matrix.forward=v();car.matrix.up=v();car.matrix.position=v();model.boxMin=v();model.boxMax=v();model.sphereRadius=f();
        const auto ped=v();task.target=v();const auto n=u();std::vector<std::int32_t> kinds;
        for (std::uint32_t k=0;k<n;++k) { kinds.push_back(i()); }
        std::size_t next=0;
        const pedgeometry::LineOfSight los=[&](const Vector3& a,const Vector3& b) {
            const auto kind=next<kinds.size()?kinds[next]:0;++next;Vector(events,a);Vector(events,b);events.push_back(kind);
            pedgeometry::LineHit hit;
            if (!kind) { return hit; }
            hit.hit=true;
            if (kind<=2) { hit.selfOrEntity=true;return hit; }
            const auto idx=static_cast<std::size_t>(kind-3);
            constexpr std::array<std::int32_t,4> types={3,3,2,4},moves={4,1,0,0};
            const std::array<Vector3,4> forwards={Vector3{.6f,.8f,0},Vector3{-.8f,.6f,0},Vector3{0,1,0},Vector3{1,0,0}};
            constexpr std::array<float,4> bounds={1,1,3.5f,.7f};
            hit.id=kind;hit.ped=types.at(idx)==3;hit.moveState=moves.at(idx);hit.forward=forwards.at(idx);hit.boundRadius=bounds.at(idx);return hit;
        };
        const auto outside=task.ComputeRoute(ped,car,big,los);out.push_back(oracle::BitsOfFloat(outside));Vector(out,task.target);
        out.push_back(task.routeSide);out.push_back(task.route.count);
        for (std::int32_t k=0;k<task.route.count;++k) { Vector(out,task.route.points.at(static_cast<std::size_t>(k))); }
        out.push_back(static_cast<std::int64_t>(next));Append(out,events);
    } else { throw std::logic_error("unknown case"); }
    return {out,p};
}
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        oracle::Mismatches check("walk_round_car_lifecycle");
        for (const auto& r:oracle::ReadFixture(argv[1])) {
            check.Case();const auto result=Run(r);
            check.Check(r,"result count",static_cast<std::int64_t>(r.values.size()-result.inputs),static_cast<std::int64_t>(result.output.size()));
            for (std::size_t j=0;j<result.output.size() && result.inputs+j<r.values.size();++j) {
                check.Check(r,("output "+std::to_string(j)).c_str(),r.At(result.inputs+j),result.output[j]);
            }
        }
        return check.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 2; }
}
