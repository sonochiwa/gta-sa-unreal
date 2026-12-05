#pragma once
#include "EntitySeekPositions.h"
#include <cstdint>
#include <memory>

namespace sa {
using SeekTaskHandle=std::uint32_t;
struct SeekScanTimer { std::uint32_t start{},duration{};std::uint8_t active{},stopped{}; };
struct SeekDriveRequest {
    std::uint32_t vehicle{};
    Vector3 point;
    float speed{30.0f};
    std::int32_t style{},model{-1};
    float radius{};
    std::int32_t mode{};
};
class SA_CORE_API SeekAnyMeansServices {
public:
    virtual ~SeekAnyMeansServices()=default;
    virtual void RegisterEntity(std::uint32_t& slot)=0;
    virtual void CleanEntity(std::uint32_t& slot)=0;
    virtual EntitySeekPose Pose(std::uint32_t entity) const=0;
    virtual Vector3 Adjust(std::uint32_t ped,Vector3 candidate)=0; // world adjustment 0x5F5D80
    virtual std::uint32_t TimeInMilliseconds() const=0;
    virtual SeekTaskHandle CreateDrive(const SeekDriveRequest&)=0;
    virtual SeekTaskHandle CreateLeaveAnyCar(std::int32_t delay,bool sensible,bool force)=0;
    virtual void SetDriveTarget(SeekTaskHandle,Vector3 point)=0;
};
// Services outlive tasks. Entity removal clears its stable registered slot to zero.
// Host scheduler owns child handles and their deletion; this class owns only its
// entity reference. Callbacks do not reenter/mutate the task; Adjust may advance time.
class SA_CORE_API SeekAnyMeansOffsetTask {
public:
    SeekAnyMeansOffsetTask(SeekAnyMeansServices&,std::uint32_t entity,std::int32_t period=1000,float radius=8.0f); // supporting 0x695600
    ~SeekAnyMeansOffsetTask(); // supporting entity-reference cleanup of 0x6956D0
    SeekAnyMeansOffsetTask(const SeekAnyMeansOffsetTask&)=delete;
    SeekAnyMeansOffsetTask& operator=(const SeekAnyMeansOffsetTask&)=delete;
    SeekAnyMeansOffsetTask(SeekAnyMeansOffsetTask&&)=delete;
    SeekAnyMeansOffsetTask& operator=(SeekAnyMeansOffsetTask&&)=delete;
    static std::int32_t GetTaskType(); // 0x695690
    static SeekTaskHandle CreateNextSubTask(); // 0x6956A0
    // Native Clone dereferences a failed allocation; defined cases require allocation
    // success. Portable allocation uses normal C++ failure semantics, not null fallback.
    std::unique_ptr<SeekAnyMeansOffsetTask> Clone() const; // 0x696030
    SeekTaskHandle CreateFirstSubTask(std::uint32_t ped); // 0x6960B0: nonnull entity required
    // Expired scans require child to be a valid DriveToPoint; missing entity returns
    // a new LeaveAnyCar for the scheduler to install, leaving child/timer unchanged.
    SeekTaskHandle ControlSubTask(std::uint32_t ped); // 0x696160
    std::uint32_t Entity() const { return entity_; }
    std::int32_t period;
    float radius;
    Vector3 offset;
    SeekScanTimer timer;
    SeekTaskHandle child{};
private:
    Vector3 ComputeSeekPosition(std::uint32_t ped);
    SeekAnyMeansServices& services_;
    std::uint32_t entity_;
};
}
