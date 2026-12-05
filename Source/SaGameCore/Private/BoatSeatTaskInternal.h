#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// Stable handle slots and services follow ADR 0202. The world outlives the task/clones and
// clears registered slots when a vehicle disappears. Zero is null. A valid vehicle is required
// for CreateFirstSubTask, and an owned child for immediate abort (as in the executable).
struct BoatSeatServices {
    virtual ~BoatSeatServices() = default;
    virtual void RegisterVehicle(std::uint32_t& slot) = 0;
    virtual void CleanupVehicle(std::uint32_t& slot) = 0;
    virtual std::uint32_t ModelFlags(std::uint32_t vehicle) const = 0;
};

// CTaskComplexGetOnBoatSeat, adapted from Almamu/gtasa-pc-matching (GPL-3.0).
struct BoatSeat final : Complex {
    BoatSeat(BoatSeatServices& world, std::uint32_t vehicle); // 0x649210
    ~BoatSeat() override; // 0x649280
    BoatSeat(const BoatSeat&) = delete;
    BoatSeat& operator=(const BoatSeat&) = delete;
    std::int32_t Type() const override { return 831; } // 0x649270
    std::unique_ptr<BoatSeat> Clone() const; // 0x64A3B0
    bool MakeAbortable(Context& c, int priority, const Event* event) override; // 0x6492E0
    std::unique_ptr<Task> CreateFirstSubTask(Context& c) override; // 0x649310
    std::unique_ptr<Task> CreateNextSubTask(Context&) override { return nullptr; } // 0x649300
    std::unique_ptr<Task> ControlSubTask(Context&) override { return nullptr; } // 0x6493D0: keep sub

    BoatSeatServices& world;
    std::uint32_t vehicle{};
};

} // namespace sa::jumptask
