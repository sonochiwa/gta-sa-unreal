#pragma once

#include "CarLineUp.h"
#include "PedJumpInternal.h"

namespace sa::jumptask {

// Adapted from Almamu/gtasa-pc-matching, TaskCarAccessories.cpp (GPL-3.0).
// Vehicle references follow ADR 0202: a stable handle slot, cleared by its owner on deletion.
// Services, utility and association outlive the task and its clones. Blend must return a live
// association. The line-up delegate must implement the locked-door branch; CarLineUp alone
// does not yet support anims 389/390. See docs/notes/locked_car_door.ru.md.
struct LockedCarDoorServices {
    virtual ~LockedCarDoorServices() = default;
    virtual void RegisterVehicle(std::uint32_t& slot) = 0;
    virtual void CleanupVehicle(std::uint32_t& slot) = 0;
    virtual const VehicleAnimationGroup& AnimationGroup(std::uint32_t vehicle) = 0;
    virtual AnimBlendAssociation& Blend(Context& c, std::int32_t group, std::int32_t anim, float delta) = 0;
    virtual void LineUp(Context& c, LineUpPedWithCar* utility, std::uint32_t vehicle,
                        AnimBlendAssociation* anim) = 0;
};

struct LockedCarDoor final : Simple {
    LockedCarDoor(LockedCarDoorServices& services, std::uint32_t vehicle, std::int32_t door,
                  LineUpPedWithCar* utility); // 0x646070
    ~LockedCarDoor() override; // 0x6460F0
    LockedCarDoor(const LockedCarDoor&) = delete;
    LockedCarDoor& operator=(const LockedCarDoor&) = delete;
    std::int32_t Type() const override { return 803; } // 0x6460E0
    std::unique_ptr<LockedCarDoor> Clone() const; // 0x649A10
    bool MakeAbortable(Context& c, int priority, const Event* event) override; // 0x646160
    bool ProcessPed(Context& c) override; // 0x64D8E0
    bool SetPedPosition(Context& c); // 0x646180: delegates to utility, not a geometry port
    void StartAnim(Context& c); // 0x64AE00
    void FinishAnim(); // 0x6461A0

    LockedCarDoorServices& services;
    std::uint32_t vehicle{};
    std::int32_t door{};
    LineUpPedWithCar* utility{};
    bool finished{};
    AnimBlendAssociation* anim{};
};

} // namespace sa::jumptask
