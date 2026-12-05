#pragma once

#include "AnimBlendClump.h"
#include "Weather.h"

#include <memory>
#include <optional>

namespace sa {
struct ChokingPed {
    Vector3 position, forward{0, 1, 0};
    std::int32_t pedType{4};
    float desiredHeading{};
};

// Rendering/audio, time and entity-registry boundaries (ADR 0202). Returned
// associations are host-owned and nonnull; services and RNG outlive the task.
struct SA_CORE_API ChokingServices {
    virtual ~ChokingServices() = default;
    virtual void RegisterReference(std::uint32_t& entity) = 0;
    virtual void CleanUpReference(std::uint32_t& entity) = 0;
    virtual Vector3 Position(std::uint32_t entity) = 0;
    virtual std::uint32_t Now() = 0;
    virtual AnimBlendAssociation& Blend(std::uint32_t ped, std::int32_t animId, float delta) = 0;
    virtual void SayCough(std::uint32_t ped) = 0; // 0x5EFFE0, context 340, probability 1
};

class SA_CORE_API ChokingTask {
public:
    ChokingTask(ChokingServices&, CrtRandom&, std::uint32_t attacker, std::uint8_t teargas); // 0x6202C0
    ~ChokingTask(); // 0x620370
    ChokingTask(const ChokingTask&) = delete;
    ChokingTask& operator=(const ChokingTask&) = delete;
    ChokingTask(ChokingTask&&) = delete;
    ChokingTask& operator=(ChokingTask&&) = delete;
    std::unique_ptr<ChokingTask> Clone() const; // 0x623220, fresh random duration and start time
    std::int32_t Type() const { return 263; } // 0x620360
    bool MakeAbortable(std::int32_t priority, std::optional<std::int32_t> eventPriority); // 0x6203F0
    void DeleteAnimChoke(); // 0x620480, association argument unused
    // timeStep is the game's ms_fTimeStep, not milliseconds. It must be finite
    // and its conversion to elapsed milliseconds representable as signed int64.
    bool ProcessPed(std::uint32_t pedId, ChokingPed& ped, float timeStep); // 0x620490
    void UpdateChoke(std::uint32_t pedId, std::uint32_t attacker, std::uint8_t teargas); // 0x620660

    std::uint32_t attacker{}; // stable registered handle, null=0
    AnimBlendAssociation* anim{};
    std::uint32_t remaining{}, started{};
    std::uint8_t teargas{}, finished{};
private:
    void BindCallback();
    std::uint32_t Duration();
    float RandomSpeed(float scale, float offset);
    ChokingServices& services_;
    CrtRandom& random_;
};
}
