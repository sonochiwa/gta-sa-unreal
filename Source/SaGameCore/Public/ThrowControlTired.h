#pragma once

#include "ThrowProjectile.h"

namespace sa {

// Secondary attack slot, with the same handle convention as ThrowProjectileTask (-1=null).
// AddThrow installs synchronously; a live target's position must be available.
// The host invalidates target fields when their entity is deleted, as CEntity references do.
class SA_CORE_API ThrowControlHost {
public:
    virtual ~ThrowControlHost() = default;
    virtual std::int32_t SecondaryType() const = 0; // -1 when empty
    virtual ThrowProjectileTask* GetThrow() = 0;
    virtual void AddThrow(std::unique_ptr<ThrowProjectileTask>) = 0;
    virtual bool AbortSecondary(std::int32_t priority, const void* event) = 0;
    virtual Vector3 TargetPosition(std::int32_t target) const = 0;
};

class SA_CORE_API ThrowControlTask {
public:
    ThrowControlTask(std::int32_t target, const Vector3* position); // 0x61F8B0
    std::int32_t Type() const { return 1021; } // 0x61F940
    std::unique_ptr<ThrowControlTask> Clone() const; // 0x6230B0
    bool MakeAbortable(ThrowControlHost&, std::int32_t priority, const void* event); // 0x61F9B0
    bool ProcessPed(ThrowControlHost&, const Vector3& pedPosition, std::int32_t& moveState,
                    float& desiredHeading, std::uint32_t nowMs); // 0x61F9F0
    bool finished{}, started{};
    std::int32_t target{-1};
    Vector3 position{};
};

class SA_CORE_API TiredHost {
public:
    virtual ~TiredHost() = default;
    virtual void SetMoveAnimation() = 0;
    virtual AnimBlendAssociation* BlendAnimation(std::int32_t group, std::int32_t anim, float blend) = 0;
    virtual AnimBlendAssociation* FindAnimation(std::int32_t anim) = 0;
};

struct TiredInputs {
    std::uint32_t nowMs{};
    bool isFocusPlayer{}; // pointer identity with FindPlayerPed(), not just CPed::IsPlayer.
    std::int32_t defaultPlayerMotionGroup{54}; // existing CClothes::GetDefaultPlayerMotionGroup
};

class SA_CORE_API TiredTask {
public:
    explicit TiredTask(std::int32_t duration) : duration(duration) {} // 0x630F20
    ~TiredTask() = default; // 0x630F60: deliberately no callback reset or fade.
    void StartAnim(TiredHost&, std::int32_t& moveState, const TiredInputs&); // 0x630F70
    bool MakeAbortable(TiredHost&, std::int32_t priority); // 0x630FF0
    bool ProcessPed(TiredHost&, std::int32_t& moveState, const TiredInputs&); // 0x637970
    std::int32_t duration{};
    std::uint32_t timerStart{}, timerInterval{};
    bool timerStarted{}, timerStopped{};
    AnimBlendAssociation* anim{}; // borrowed; association lifetime belongs to the host.
};

} // namespace sa
