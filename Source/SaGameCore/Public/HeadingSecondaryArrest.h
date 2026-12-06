#pragma once

#include "AnimBlendClump.h"
#include "IkLookAt.h"

#include <memory>

namespace sa {

struct HeadingIkInputs {
    Vector3 position{};
    bool isFocusPlayer{}, playerControlsDisabled{}, onScreen{};
    bool hasLookAtEntity{}, hasSecondaryIk{};
    std::int32_t parentType{-1};
};
class SA_CORE_API HeadingIkHost {
public:
    virtual ~HeadingIkHost() = default;
    virtual void LookAt(const IkLookAtInfo&, std::int32_t priority) = 0;
    virtual void AbortLookAt(std::uint32_t blendMs) = 0;
};
SA_CORE_API void SetUpHeadingIk(bool& doingIk, float heading, const HeadingIkInputs&, HeadingIkHost&); // 0x667F20
SA_CORE_API void QuitHeadingIk(bool doingIk, bool isLooking, HeadingIkHost&); // 0x667E80

// Defined fields of CTaskSimpleAnim; the constructor leaves unused flag bits unspecified.
struct SimpleAnimationState {
    explicit SimpleAnimationState(std::uint8_t hold) : holdLastFrame((hold & 1) != 0) {} // 0x61A6C0
    AnimBlendAssociation* anim{};
    bool finished{}, dontInterrupt{}, holdLastFrame{};
};

using SecondaryTaskToken = std::uint32_t; // zero=null, never a truncated pointer.
class SA_CORE_API SecondaryBehaviourHost {
public:
    virtual ~SecondaryBehaviourHost() = default;
    virtual SecondaryTaskToken Current(std::int32_t slot) = 0;
    virtual bool Abort(SecondaryTaskToken task, std::int32_t priority) = 0;
    virtual SecondaryTaskToken CloneTask(SecondaryTaskToken task) = 0;
    virtual void Install(SecondaryTaskToken task, std::int32_t slot) = 0;
    virtual void DestroyTask(SecondaryTaskToken task) noexcept = 0;
};
// Owns the prototype; the host outlives the task/clones. Install transfers the
// cloned token to the slot, not the original. Add requires a non-null prototype.
class SA_CORE_API AffectSecondaryBehaviour {
public:
    AffectSecondaryBehaviour(SecondaryBehaviourHost&, std::uint8_t add, std::int32_t slot,
                             SecondaryTaskToken prototype); // 0x691270
    ~AffectSecondaryBehaviour(); // 0x6912C0
    AffectSecondaryBehaviour(const AffectSecondaryBehaviour&) = delete;
    AffectSecondaryBehaviour& operator=(const AffectSecondaryBehaviour&) = delete;
    AffectSecondaryBehaviour(AffectSecondaryBehaviour&&) = delete;
    AffectSecondaryBehaviour& operator=(AffectSecondaryBehaviour&&) = delete;
    std::int32_t Type() const { return 306; } // 0x6912A0
    bool MakeAbortable(std::int32_t) const { return false; } // 0x6912B0
    bool ProcessPed(); // 0x691320
    std::unique_ptr<AffectSecondaryBehaviour> Clone() const; // 0x692910
    std::uint8_t add() const { return add_; }
    std::int32_t slot() const { return slot_; }
    SecondaryTaskToken prototype() const { return prototype_; }
private:
    SecondaryBehaviourHost& host_;
    std::uint8_t add_{};
    std::int32_t slot_{};
    SecondaryTaskToken prototype_{};
};

struct ArrestLifecycleTarget {
    bool exists{}, isPlayer{}, inVehicle{}, beingArrested{};
    std::int32_t pedState{};
};
struct ArrestAbortEvent {
    std::int32_t type{-1}; // -1=no event
    bool damageCalculated{}, damageFatal{};
};
class SA_CORE_API ArrestCleanupHost {
public:
    virtual ~ArrestCleanupHost() = default;
    // Unregister only: target/view/association remain alive through this call.
    virtual void CleanUpTargetReference() = 0;
};
SA_CORE_API void ReleaseArrestPed(AnimBlendAssociation* anim, ArrestLifecycleTarget&, ArrestCleanupHost&); // 0x68B690
SA_CORE_API bool AbortArrestPed(AnimBlendAssociation*& anim, ArrestLifecycleTarget&, std::int32_t priority,
                                const ArrestAbortEvent&); // 0x68B740

} // namespace sa
