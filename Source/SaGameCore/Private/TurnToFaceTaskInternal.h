#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// ADR 0202: a stable entity handle, registered by address so deletion can clear it.
// The service must outlive the task and its clones. Zero is the null handle.
struct TurnToFaceServices {
    virtual ~TurnToFaceServices() = default;
    virtual void RegisterReference(std::uint32_t& entity) = 0;
    virtual void CleanupReference(std::uint32_t& entity) = 0;
    virtual Vector3 Position(std::uint32_t entity) const = 0;
};

// CTaskComplexTurnToFaceEntityOrCoord. Adapted from Almamu/gtasa-pc-matching,
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskGoTo.{cpp,h} (GPL-3.0).
struct TurnToFace final : Complex {
    TurnToFace(TurnToFaceServices& services, std::uint32_t entity, float rate, float tolerance); // 0x66B890
    TurnToFace(TurnToFaceServices& services, Vector3 target, float rate, float tolerance); // 0x66B910
    ~TurnToFace() override; // 0x66B960
    TurnToFace(const TurnToFace&) = delete;
    TurnToFace& operator=(const TurnToFace&) = delete;
    TurnToFace(TurnToFace&&) = delete;
    TurnToFace& operator=(TurnToFace&&) = delete;
    std::int32_t Type() const override { return 920; } // 0x66B900
    std::unique_ptr<TurnToFace> Clone() const; // 0x66D250
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; } // 0x66B9C0
    std::unique_ptr<Task> CreateFirstSubTask(Context& c) override; // 0x670850
    std::unique_ptr<Task> ControlSubTask(Context& c) override; // 0x670920
    float ComputeTargetHeading(const Context& c) const; // 0x66B9D0; entity must still exist.

    TurnToFaceServices& services;
    std::uint32_t entity{};
    bool facingEntity{};
    Vector3 target{}; // Not read in entity mode (the native constructor leaves it unwritten).
    float rate{}, tolerance{};
};

} // namespace sa::jumptask
