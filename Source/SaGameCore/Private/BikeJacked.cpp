// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskCarAccessories.cpp,
// revision b9840f3f9d4783aeb12f178732f70dabe4159495 (GPL-3.0).
#include "BikeJacked.h"

namespace sa::bikejacked {

void Construct(Task& task, Handle vehicle, std::int32_t door, std::int32_t downTime,
               Handle draggingPed, std::uint8_t wasDriver, World& world) { // 0x648B90
    task = {};
    task.vehicle = vehicle;
    task.door = door;
    task.downTime = downTime;
    task.draggingPed = draggingPed;
    task.wasDriver = wasDriver;
    if (task.vehicle != None) world.RegisterReference(task.vehicle, Reference::TaskVehicle);
    if (task.draggingPed != None) world.RegisterReference(task.draggingPed, Reference::TaskDraggingPed);
}

bool Clone(const Task& task, Task& copy, World& world) { // 0x64A200
    if (!world.AllocateTask()) return false;
    Construct(copy, task.vehicle, task.door, task.downTime, task.draggingPed, task.wasDriver, world);
    return true;
}

void Destroy(Task& task, World& world) { // 0x648C40
    if (task.vehicle != None) world.CleanUpReference(task.vehicle, Reference::TaskVehicle);
    if (task.draggingPed != None) world.CleanUpReference(task.draggingPed, Reference::TaskDraggingPed);
    if (task.utility) world.FreeUtility(*task.utility); // 0x64FC00 is an empty destructor.
    if (task.animation) { // 0x4CEBE0
        task.animation->callback = Callback::Default;
        task.animation->callbackTask = nullptr;
    }
}

std::int32_t GetTaskType() { return 0x33A; } // 0x648C30

bool MakeAbortable(Task& task, std::int32_t priority) { // 0x648CE0
    if (priority != 2) return false;
    if (task.animation) task.animation->blendDelta = -1000.0f;
    return true; // Neither the association nor its finish callback is cleared here.
}

bool SetPedPosition(const Ped& ped, World& world) { // 0x648D00
    if (ped.ownVehicle != None && ped.inVehicle) world.SetPedPositionInCar(ped);
    return true;
}

void FinishAnimBikeHit(Task& task) { // 0x648D30
    task.animation = nullptr;
    task.finished = true;
    task.finishAnimation = task.door == 10 || task.door == 8 ? 0x69 : 0x6A;
}

bool ProcessPed(Task& task, const Ped& ped, const Vehicle& vehicle, std::uint32_t nowMs, World& world) { // 0x64C970
    if (task.vehicle == None) return true;
    if (!ped.inVehicle && !task.animation) return true;
    if (task.finished) {
        if (task.finishAnimation == NoAnimation) return true;
        world.BlendAnimation(0, task.finishAnimation, 100.0f);
        Event event;
        event.vehicle = task.vehicle;
        event.draggingPed = task.draggingPed;
        event.knockOff.moveSpeed = vehicle.moveSpeed;
        event.knockOff.collisionImpactVelocity = vehicle.damageNormal;
        event.knockOff.time = task.downTime;
        event.knockOff.forcedPed = event.draggingPed != None;
        event.knockOff.victimDriver = (task.wasDriver & 1) != 0;
        event.knockOff.forceKnockOff = true;
        event.knockOff.type = 0x37;
        if (event.vehicle != None) world.RegisterReference(event.vehicle, Reference::EventVehicle);
        if (event.draggingPed != None) world.RegisterReference(event.draggingPed, Reference::EventDraggingPed);
        event.knockOff.forcedPed = event.draggingPed != None;
        world.AddKnockOffEvent(ped, event);
        task.finishAnimation = NoAnimation;
        if (event.vehicle != None) world.CleanUpReference(event.vehicle, Reference::EventVehicle);
        if (event.draggingPed != None) world.CleanUpReference(event.draggingPed, Reference::EventDraggingPed);
        return false;
    }
    const bool player = ped.type == 0 || ped.type == 1;
    if (!player && vehicle.driver == ped.handle) world.SetRadioStation(ped);
    if (player && ped.ownVehicle != None) world.AboutToExitAsDriver(ped.ownVehicle);
    if (!task.animation) {
        const Animation* draggingAnimation = nullptr;
        if (task.draggingPed != None) {
            draggingAnimation = world.FindAnimation(task.draggingPed, 0x16D);
            if (!draggingAnimation) draggingAnimation = world.FindAnimation(task.draggingPed, 0x16C);
            if (!draggingAnimation) draggingAnimation = world.FindAnimation(task.draggingPed, 0x16B);
        }
        if (task.draggingPed == None || !draggingAnimation || draggingAnimation->currentTime > 0.3f) {
            if (task.draggingPed != None) {
                // 0x6497A0 / 0x6497F0: choose the speech context, not its playback policy.
                const auto victim = [&] {
                    return world.Say(ped.handle, vehicle.audioType == 0 ? 0x76 : 0x77) != -1;
                };
                const auto jacker = [&] {
                    const std::int16_t context = vehicle.audioType == 1 ? 0x79 : vehicle.audioType == 0
                        ? (ped.femaleForAudio ? 0x7A : 0x7B) : 0x7C;
                    return world.Say(task.draggingPed, context) != -1;
                };
                if ((world.RandomNumber() & 1023) > 512) {
                    if (!victim()) jacker();
                } else if (!jacker()) victim();
            }
            task.animation = &world.BlendAnimation(vehicle.rideAnimationGroup, 0xC9, 8.0f);
            task.animation->callback = Callback::BikeHit;
            task.animation->callbackTask = &task;
            world.PedJackedAudio(ped);
        }
    }
    if (!task.utility && world.AllocateUtility())
        task.utility = LineUpPedWithCar::Make({}, nowMs, 0, 0, task.door);
    return false;
}

} // namespace sa::bikejacked
