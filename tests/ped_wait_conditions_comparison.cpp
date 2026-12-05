#include "PedWaitConditions.h"
#include "OracleFixture.h"
#include <bit>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Append(Values& a,const Values& b) { a.insert(a.end(),b.begin(),b.end()); }
Values Snapshot(const sa::LeaderAreaWaitTask& t) {
    return {t.parent,t.target,t.startTime,t.timerStarted,t.grabbedStartPosition,t.collisionDisabled};
}
Values Snapshot(const sa::PedInCarWaitTask& t) { return {t.parent,t.target,t.walkingToDoor}; }
}
int main(int argc,char** argv) {
    if (argc!=2) { return 2; }
    try {
        sa::oracle::Mismatches report("ped_wait_conditions");
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            Values events,actual;
            sa::LeaderAreaWaitTask leader,leaderClone;
            sa::PedInCarWaitTask car,carClone;
            sa::PedWaitConditionServices services;
            services.registerReference=[&](auto& slot) {
                if (&slot!=&leader.target && &slot!=&leaderClone.target && &slot!=&car.target && &slot!=&carClone.target) {
                    throw std::runtime_error("unstable registration slot");
                }
                Append(events,{1,&slot==&leaderClone.target || &slot==&carClone.target,slot});
            };
            services.cleanReference=[&](auto& slot) {
                if (&slot!=&leader.target && &slot!=&leaderClone.target && &slot!=&car.target && &slot!=&carClone.target) {
                    throw std::runtime_error("unstable cleanup slot");
                }
                Append(events,{2,&slot==&leaderClone.target || &slot==&carClone.target,slot});
            };
            services.blendIdle=[&](auto group,auto blend) { Append(events,{7,group,sa::oracle::BitsOfFloat(blend)}); };
            if (r.tag=="N") {
                const bool isLeader=r.At(0)==0;
                const bool fail=r.At(2)!=0;
                services.allocateLeader=[&]() -> sa::LeaderAreaWaitTask* { Append(events,{3,0x38}); return fail?nullptr:&leaderClone; };
                services.allocateCar=[&]() -> sa::PedInCarWaitTask* { Append(events,{3,0x10}); return fail?nullptr:&carClone; };
                if (isLeader) {
                    sa::InitializeLeaderAreaWait(leader,r.U32(1),services);
                    actual.push_back(sa::LeaderAreaWaitType()); Append(actual,Snapshot(leader));
                    leader.parent=123; leader.startTime=987; leader.timerStarted=true;
                    leader.grabbedStartPosition=true; leader.collisionDisabled=true;
                    auto* clone=sa::CloneLeaderAreaWait(leader,services);
                    actual.push_back(clone!=nullptr); if (clone) { Append(actual,Snapshot(*clone)); }
                    Append(actual,Snapshot(leader));
                    if (clone) { sa::DestroyLeaderAreaWait(*clone,services); }
                    sa::DestroyLeaderAreaWait(leader,services);
                } else {
                    sa::InitializePedInCarWait(car,r.U32(1),services);
                    actual.push_back(sa::PedInCarWaitType()); Append(actual,Snapshot(car));
                    car.parent=123; car.walkingToDoor=true;
                    auto* clone=sa::ClonePedInCarWait(car,services);
                    actual.push_back(clone!=nullptr); if (clone) { Append(actual,Snapshot(*clone)); }
                    Append(actual,Snapshot(car));
                    if (clone) { sa::DestroyPedInCarWait(*clone,services); }
                    sa::DestroyPedInCarWait(car,services);
                }
                actual.push_back(static_cast<std::int64_t>(events.size())); Append(actual,events);
            } else if (r.tag=="B") {
                sa::WaitConditionActor actor; actor.entityFlags=r.U32(1);
                actual={sa::AbortLeaderAreaWait(actor,r.I32(0)),actor.entityFlags,sa::AbortPedInCarWait()};
            } else if (r.tag=="C") {
                car.target=r.U32(0); car.walkingToDoor=r.At(1)!=0;
                sa::WaitConditionActor actor; actor.handle=2; actor.moveState=4;
                services.findActiveTask=[&](auto handle,auto type) {
                    Append(events,{4,handle==1,type});
                    if (handle!=1) { throw std::runtime_error("query against wrong ped"); }
                    if (type==0x320) { return r.At(2)!=0; }
                    if (type==0x327) { return r.At(3)!=0; }
                    throw std::runtime_error("wrong task type");
                };
                const bool result=sa::ProcessPedInCarWait(car,actor,{r.At(4)<=1,r.At(5)!=0,r.At(6)!=0},services);
                actual={result,car.walkingToDoor,actor.moveState,static_cast<std::int64_t>(events.size())}; Append(actual,events);
            } else if (r.tag=="L") {
                leader.target=r.U32(0); leader.collisionDisabled=r.At(1)!=0;
                leader.timerStarted=r.At(2)!=0; leader.startTime=123;
                sa::WaitConditionActor actor; actor.handle=2; actor.entityFlags=r.U32(11);
                actor.moveState=4; actor.moveStateAnim=5; actor.moveBlendRatio=0.5f;
                sa::LeaderAreaWaitInputs in;
                in.time=r.U32(10); in.entryExitState=r.I32(3); in.motionAnimGroup=r.I32(12); in.timeStep=r.F32(13);
                in.actorArea=2; in.targetArea=r.At(4)?2:3;
                in.inVehicle=r.At(5)!=0; in.ducking=r.At(6)!=0; in.hasPlayerData=r.At(8)!=0;
                services.findActiveTask=[&](auto handle,auto type) {
                    Append(events,{4,handle==1,type});
                    if (handle!=2 || type!=0x116) { throw std::runtime_error("wrong leader task query"); }
                    return r.At(9)!=0;
                };
                sa::DuckTask duck(0,0,-1,0);
                duck.moveX=0.4f; duck.moveY=-0.6f; duck.inControl=false;
                services.findDuckTask=[&](auto handle) -> sa::DuckTask* {
                    if (handle!=2) { throw std::runtime_error("wrong duck ped"); }
                    Append(events,{5,0}); return r.At(7)?&duck:nullptr;
                };
                const bool result=sa::ProcessLeaderAreaWait(leader,actor,in,services);
                actual={result,leader.startTime,leader.timerStarted,leader.collisionDisabled,actor.entityFlags,
                        actor.moveState,actor.moveStateAnim,sa::oracle::BitsOfFloat(actor.moveBlendRatio),
                        sa::oracle::BitsOfFloat(duck.moveX),sa::oracle::BitsOfFloat(duck.moveY),duck.inControl,
                        static_cast<std::int64_t>(events.size())}; Append(actual,events);
            } else { report.Unknown(r); continue; }
            const std::size_t offset=r.tag=="N"?3:r.tag=="B"?2:r.tag=="C"?7:14;
            report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,"state/trace",r.At(offset+i),actual[i]); }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
