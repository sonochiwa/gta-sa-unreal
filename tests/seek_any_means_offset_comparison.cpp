// Native instructions: tools/prepare_seek_any_means_offset_oracle.py.
#include "SeekAnyMeansOffset.h"
#include "OracleFixture.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using Values=std::vector<std::int64_t>;
void Vec(Values& out,sa::Vector3 v) { out.insert(out.end(),{sa::oracle::BitsOfFloat(v.x),sa::oracle::BitsOfFloat(v.y),sa::oracle::BitsOfFloat(v.z)}); }
struct Services final:sa::SeekAnyMeansServices {
    bool cloning{},firstFail{},leaveFail{},hasDrive{};std::uint32_t now{},after{};sa::EntitySeekPose pose;sa::Vector3 adjusted;
    sa::SeekDriveRequest drive;Values trace;std::vector<std::pair<std::uint32_t*,int>> refs;
    void RegisterEntity(std::uint32_t& slot) override { const int role=cloning ? 1 : 0;refs.emplace_back(&slot,role);trace.insert(trace.end(),{1,role,1}); }
    void CleanEntity(std::uint32_t& slot) override {
        const auto i=std::find_if(refs.begin(),refs.end(),[&](const auto& r){ return r.first==&slot; });
        if (i==refs.end()) { throw std::runtime_error("unknown reference"); }
        trace.insert(trace.end(),{2,i->second,1});refs.erase(i);
    }
    void Forget() { for (const auto& r:refs) { *r.first=0; }refs.clear(); }
    sa::EntitySeekPose Pose(std::uint32_t entity) const override { if (entity!=1) { throw std::runtime_error("null target"); }return pose; }
    sa::Vector3 Adjust(std::uint32_t ped,sa::Vector3 point) override {
        if (ped!=17) { throw std::runtime_error("wrong seeker"); }
        trace.push_back(3);Vec(trace,point);now=after;return adjusted;
    }
    std::uint32_t TimeInMilliseconds() const override { return now; }
    sa::SeekTaskHandle CreateDrive(const sa::SeekDriveRequest& r) override {
        trace.insert(trace.end(),{4,r.vehicle});Vec(trace,r.point);trace.insert(trace.end(),{sa::oracle::BitsOfFloat(r.speed),r.style,r.model,sa::oracle::BitsOfFloat(r.radius),r.mode});
        if (firstFail) { return 0; }
        drive=r;hasDrive=true;return 1;
    }
    sa::SeekTaskHandle CreateLeaveAnyCar(std::int32_t delay,bool sensible,bool force) override {
        trace.insert(trace.end(),{5,delay,sensible,force});return leaveFail ? 0u : 2u;
    }
    void SetDriveTarget(sa::SeekTaskHandle task,sa::Vector3 point) override {
        if (task!=1 || !hasDrive) { throw std::runtime_error("invalid drive child"); }
        trace.insert(trace.end(),{6,task});Vec(trace,point);drive.point=point;
    }
};
void State(Values& out,const sa::SeekAnyMeansOffsetTask& task) {
    out.insert(out.end(),{task.Entity(),task.period,sa::oracle::BitsOfFloat(task.radius),task.timer.start,task.timer.duration,task.timer.active,task.timer.stopped});Vec(out,task.offset);out.push_back(task.child);
}
void Drive(Values& out,const Services& services) {
    if (!services.hasDrive) { out.insert(out.end(),10,-999);return; }
    const auto& d=services.drive;out.push_back(d.vehicle);Vec(out,d.point);
    out.insert(out.end(),{sa::oracle::BitsOfFloat(d.speed),d.style,d.model,sa::oracle::BitsOfFloat(d.radius),d.mode,0});
}
}
int main(int argc,char** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: seek_any_means_offset_comparison <fixture>\n");return 2; }
    try {
        sa::oracle::Mismatches report("seek_any_means_offset");std::size_t cases=0;
        for (const auto& r:sa::oracle::ReadFixture(argv[1])) {
            if (r.tag!="C") { report.Unknown(r);continue; }
            ++cases;report.Case();std::size_t cursor=0;Services services;
            const bool matrix=r.At(cursor++)!=0;services.firstFail=r.At(cursor++)!=0;const bool remove=r.At(cursor++)!=0,cloneAfter=r.At(cursor++)!=0;services.leaveFail=r.At(cursor++)!=0;
            const auto period=r.I32(cursor++);const auto radius=r.F32(cursor++);
            const auto readVec=[&] { sa::Vector3 v;v.x=r.F32(cursor++);v.y=r.F32(cursor++);v.z=r.F32(cursor++);return v; };
            const auto offset=readVec(),pos1=readVec(),pos2=readVec(),ret1=readVec(),ret2=readVec();
            const auto firstNow=r.U32(cursor++),firstAfter=r.U32(cursor++),controlNow=r.U32(cursor++),controlAfter=r.U32(cursor++);
            sa::SeekScanTimer timer;timer.start=r.U32(cursor++);timer.duration=r.U32(cursor++);timer.active=static_cast<std::uint8_t>(r.At(cursor++));timer.stopped=static_cast<std::uint8_t>(r.At(cursor++));
            if (matrix) { services.pose.matrixForward=sa::Vector3{0,1,0}; }
            auto task=std::make_unique<sa::SeekAnyMeansOffsetTask>(services,1,period,radius);task->offset=offset;
            services.pose.position=pos1;services.now=firstNow;services.after=firstAfter;services.adjusted=ret1;
            task->child=task->CreateFirstSubTask(17);Values actual{task->GetTaskType(),task->CreateNextSubTask()};State(actual,*task);Drive(actual,services);actual.push_back(static_cast<std::int64_t>(services.refs.size()));
            task->timer=timer;if (remove && cloneAfter) { services.Forget(); }
            services.cloning=true;auto clone=task->Clone();State(actual,*clone);actual.push_back(static_cast<std::int64_t>(services.refs.size()));
            if (remove && !cloneAfter) { services.Forget(); }
            services.pose.position=pos2;services.now=controlNow;services.after=controlAfter;services.adjusted=ret2;
            actual.push_back(task->child ? static_cast<std::int64_t>(task->ControlSubTask(17)) : -999);
            State(actual,*task);Drive(actual,services);State(actual,*clone);actual.push_back(static_cast<std::int64_t>(services.refs.size()));
            clone.reset();task.reset();actual.push_back(static_cast<std::int64_t>(services.refs.size()));actual.push_back(static_cast<std::int64_t>(services.trace.size()));actual.insert(actual.end(),services.trace.begin(),services.trace.end());
            report.Check(r,"output size",static_cast<std::int64_t>(r.values.size()-cursor),static_cast<std::int64_t>(actual.size()));
            for (std::size_t i=0;i<actual.size();++i) { report.Check(r,("output["+std::to_string(i)+"]").c_str(),r.At(cursor+i),actual[i]); }
        }
        if (cases!=576) { throw std::runtime_error("expected 576 complete cases"); }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"seek_any_means_offset_comparison: %s\n",e.what());return 1; }
}
