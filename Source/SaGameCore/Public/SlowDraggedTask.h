#pragma once

#include "AnimBlendClump.h"
#include "CarLineUp.h"

#include <memory>

namespace sa {

// Host presentation/placement and stable vehicle references. This host and the
// borrowed line-up utility outlive the task and its clones; reference calls never throw.
class SA_CORE_API SlowDraggedHost {
public:
    virtual ~SlowDraggedHost() = default;
    virtual void Register(std::uint32_t& vehicle) = 0;
    virtual void CleanUp(std::uint32_t& vehicle) = 0;
    virtual const VehicleAnimationGroup& AnimationGroup(std::uint32_t vehicle) const = 0;
    virtual void RemoveCarSitAnim() = 0;
    virtual AnimBlendAssociation* BlendAnimation(std::int32_t group, std::int32_t anim, float blend) = 0;
    virtual AnimBlendAssociation* FindAnimation(std::int32_t anim) = 0;
    virtual void OpenDoor(std::uint32_t vehicle, std::int32_t door, std::int32_t group,
                          std::int32_t anim, float time) = 0;
    virtual void PutPedInCar() = 0;
    virtual void LineUp(LineUpPedWithCar* utility, std::uint32_t vehicle, AnimBlendAssociation&) = 0;
};

// CTaskSimpleCarSlowBeDraggedOut lifecycle, not its ProcessPed scheduler.
// BlendAnimation must return a live association; FindAnimation may return null.
// Supported doors are 8/9/10/11.
class SA_CORE_API SlowDraggedTask {
public:
    SlowDraggedTask(SlowDraggedHost&, std::uint32_t vehicle, std::int32_t door,
                    LineUpPedWithCar* utility, bool draggedBySelf); // 0x648230
    ~SlowDraggedTask(); // 0x6482C0
    SlowDraggedTask(const SlowDraggedTask&) = delete;
    SlowDraggedTask& operator=(const SlowDraggedTask&) = delete;
    SlowDraggedTask(SlowDraggedTask&&) = delete;
    SlowDraggedTask& operator=(SlowDraggedTask&&) = delete;
    std::int32_t Type() const { return 821; } // 0x6482B0
    std::unique_ptr<SlowDraggedTask> Clone() const; // 0x64A040: draggedBySelf resets to false.
    bool MakeAbortable(std::int32_t priority); // 0x64C080
    bool SetPedPosition(); // 0x64C0E0
    void StartAnim(); // 0x64C190
    void FinishAnim(); // 0x6483A0
    std::uint32_t vehicle() const { return vehicle_; }
    std::int32_t door() const { return door_; }
    LineUpPedWithCar* utility() const { return utility_; }
    bool draggedBySelf() const { return draggedBySelf_; }
    bool finished{}, frontAnim{};
    AnimBlendAssociation* anim{};
private:
    std::int32_t AnimId() const;
    std::int32_t AnimGroup(std::int32_t id) const;
    SlowDraggedHost& host_;
    std::uint32_t vehicle_{};
    std::int32_t door_{};
    LineUpPedWithCar* utility_{};
    bool draggedBySelf_{};
};

}
