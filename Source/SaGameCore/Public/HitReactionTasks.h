#pragma once
#include "SaCoreExport.h"
#include <cstdint>
#include <memory>

namespace sa {
enum class HitReactionKind { GunRear, GunRight, Back, Behind, Front };
struct HitReactionState {
    std::int32_t animGroup{},animId{};
    float blendDelta{4.0f};
    std::uint16_t taskType{};
    bool finished{},dontInterrupt{},holdLastFrame{};
    std::uint32_t association{}; // host-owned animation handle, zero is null
};
// Ports the construction/Clone recipe and noninterruptibility of five RunAnim
// derivatives. It does not own the association or implement inherited playback,
// abort, finish callbacks or destruction; the host RunAnim scheduler does that.
class SA_CORE_API HitReactionTask {
public:
    // Constructors: GunRear 0x62EF20, GunRight 0x62F080, Back 0x62EC60,
    // Behind 0x652EE0, Front 0x637250. Kind must be one of the enumerators.
    explicit HitReactionTask(HitReactionKind);
    // Clones: 0x62EF50, 0x62F0B0, 0x62EC90, 0x652F10, 0x637290, respectively.
    // allocationAvailable is the host task-pool result, not a gameplay option.
    std::unique_ptr<HitReactionTask> Clone(bool allocationAvailable=true) const;
    // IsInterruptable: 0x62EFC0, 0x62F120, 0x62ED00, 0x652F80, 0x637280.
    bool IsInterruptable(std::uint32_t ped) const;
    HitReactionKind Kind() const { return kind_; }
    HitReactionState& State() { return state_; }
    const HitReactionState& State() const { return state_; }
private:
    HitReactionKind kind_;
    HitReactionState state_;
};
}
