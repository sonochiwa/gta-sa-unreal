#include "SeekAnyMeansOffset.h"

namespace sa {
// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Task/TaskSeekEntity.h (GPL-3.0); verified against GTA SA 1.0 US.
SeekAnyMeansOffsetTask::SeekAnyMeansOffsetTask(SeekAnyMeansServices& services,std::uint32_t entity,std::int32_t scanPeriod,float targetRadius):
    period(scanPeriod),radius(targetRadius),services_(services),entity_(entity) { // 0x695600
    if (entity_) { services_.RegisterEntity(entity_); }
}
SeekAnyMeansOffsetTask::~SeekAnyMeansOffsetTask() {
    if (entity_) { services_.CleanEntity(entity_); }
}
std::int32_t SeekAnyMeansOffsetTask::GetTaskType() { return 922; } // 0x695690
SeekTaskHandle SeekAnyMeansOffsetTask::CreateNextSubTask() { return 0; } // 0x6956A0
std::unique_ptr<SeekAnyMeansOffsetTask> SeekAnyMeansOffsetTask::Clone() const { // 0x696030
    auto clone=std::make_unique<SeekAnyMeansOffsetTask>(services_,entity_);
    clone->offset=offset;return clone;
}
Vector3 SeekAnyMeansOffsetTask::ComputeSeekPosition(std::uint32_t ped) {
    return OffsetEntitySeekPosition(services_.Pose(entity_),offset,[&](Vector3 point){ return services_.Adjust(ped,point); });
}
SeekTaskHandle SeekAnyMeansOffsetTask::CreateFirstSubTask(std::uint32_t ped) { // 0x6960B0
    const auto point=ComputeSeekPosition(ped);
    timer.start=services_.TimeInMilliseconds();timer.duration=static_cast<std::uint32_t>(period);timer.active=1;
    SeekDriveRequest request;request.point=point;request.radius=radius;return services_.CreateDrive(request);
}
SeekTaskHandle SeekAnyMeansOffsetTask::ControlSubTask(std::uint32_t ped) { // 0x696160
    if (!entity_) { return services_.CreateLeaveAnyCar(0,true,false); }
    if (timer.active) {
        if (timer.stopped) { timer.start=services_.TimeInMilliseconds();timer.stopped=0; }
        const auto now=services_.TimeInMilliseconds();
        if (now>=timer.start+timer.duration) {
            timer.start=now;timer.duration=static_cast<std::uint32_t>(period);timer.active=1;
            const auto point=ComputeSeekPosition(ped);services_.SetDriveTarget(child,point);
        }
    }
    return child;
}
}
