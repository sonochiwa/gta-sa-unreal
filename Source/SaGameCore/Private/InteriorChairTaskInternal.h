#pragma once

#include "PedReactionInternal.h"
#include "Weather.h"

#include <optional>

namespace sa::jumptask {

struct ChairInfo { Vector3 position{}, direction{}; };
struct InteriorChairServices {
    virtual ~InteriorChairServices() = default;
    virtual bool AnimationsLoaded() const = 0;
    virtual AnimBlendAssociation* Find(Context&, std::int32_t id) = 0;
    virtual AnimBlendAssociation* Blend(Context&, std::int32_t group, std::int32_t id, float blend) = 0;
    virtual bool IsLooking(Context&) const = 0;
    virtual void AbortLookAt(Context&, std::int32_t blendMs) = 0;
    // The world's group lookup and closest free type-0 interior info within 10 units.
    virtual std::optional<Vector3> WatchTarget(Context&) const = 0;
    virtual void LookAt(Context&, const Vector3& target, std::int32_t timeMs) = 0;
    Vector3 chairOffset{}; // CCarEnterExit::ms_vecPedChairAnimOffset, current host data.
};

struct InteriorChair;
struct ChairFinishCallback {
    InteriorChair* task;
    void operator()(AnimBlendAssociation&) const; // 0x675DD0
};

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskInterior.{cpp,h}.
struct InteriorChair final : Simple {
    InteriorChair(InteriorChairServices& services, CrtRandom& random, std::int32_t duration,
                  const ChairInfo* info, bool instantly)
        : services(services), random(random), duration(duration), info(info), instantly(instantly) {} // 0x675C30
    ~InteriorChair() override; // 0x675C90
    InteriorChair(const InteriorChair&) = delete;
    InteriorChair& operator=(const InteriorChair&) = delete;
    InteriorChair(InteriorChair&&) = delete;
    InteriorChair& operator=(InteriorChair&&) = delete;
    std::int32_t Type() const override { return 1407; } // 0x675C80
    std::unique_ptr<InteriorChair> Clone() const; // 0x675CF0 (misnamed constructor in backlog).
    bool MakeAbortable(Context&, int priority, const Event*) override; // 0x675D60
    bool ProcessPed(Context&) override; // 0x676D30
    // Services, RNG, info and animation storage must outlive the task and clones.
    InteriorChairServices& services;
    CrtRandom& random;
    std::int32_t duration{};
    const ChairInfo* info{};
    bool instantly{};
    AnimBlendAssociation* anim{};
    std::int32_t previousAnim{-1};
    TaskTimer timer;
    bool updatePosition{}, finished{}, aborting{};
};

} // namespace sa::jumptask
