#pragma once
#include "BusAreaWaitTasks.h"
#include "PedReactionInternal.h"

namespace sa::jumptask {
// Composition reuses the already ported StandStill, as OnEscalator does.
class AreaCodesWait {
public:
    AreaCodesWait(AreaWaitReferences&,std::uint32_t target); // 0x635540
    ~AreaCodesWait(); // 0x6355E0
    AreaCodesWait(const AreaCodesWait&)=delete;
    AreaCodesWait& operator=(const AreaCodesWait&)=delete;
    AreaCodesWait(AreaCodesWait&&)=delete;
    AreaCodesWait& operator=(AreaCodesWait&&)=delete;
    static std::int32_t Type(); // 0x6355C0
    static bool MakeAbortable(std::int32_t priority); // 0x6355D0
    std::unique_ptr<AreaCodesWait> Clone(bool allocationAvailable=true) const; // 0x637190
    // Frame snapshots from the host. TargetArea is ignored when the reference is null.
    // On-foot waiting delegates the existing NPC/non-ducked StandStill core path.
    bool ProcessPed(Context&,std::uint8_t ownArea,std::uint8_t targetArea,std::int32_t enterExitState); // 0x635640
    std::uint32_t Target() const { return target_; }
    StandStill standStill;
private:
    AreaWaitReferences& references_;
    std::uint32_t target_;
};
}
