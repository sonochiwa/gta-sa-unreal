#pragma once

#include "CarLineUp.h"
#include "KnockOffBike.h"
#include "SaCoreExport.h"

#include <cstdint>
#include <optional>

// Adapted from gtasa-pc-matching, TaskCarAccessories.cpp (GPL-3.0).
// CTaskSimpleBikeJacked: docs/notes/bike_jacked.ru.md.
namespace sa::bikejacked {

using Handle = std::int32_t;
inline constexpr Handle None = -1;
inline constexpr std::int32_t NoAnimation = 0xBF;
enum class Callback : std::uint8_t { None, BikeHit, Default };
enum class Reference : std::uint8_t { TaskVehicle, TaskDraggingPed, EventVehicle, EventDraggingPed };

struct Task;
struct Animation {
    float currentTime{};
    float blendDelta{};
    Callback callback{};
    Task* callbackTask{};
};

struct Task {
    bool finished{};
    Animation* animation{}; // Host-owned association; must outlive the task's callback.
    std::int32_t finishAnimation{NoAnimation};
    Handle vehicle{None};
    std::int32_t door{}, downTime{};
    Handle draggingPed{None};
    std::uint8_t wasDriver{}; // The constructor copies the complete input byte.
    std::optional<LineUpPedWithCar> utility;
};

struct Ped {
    Handle handle{None};
    std::uint32_t type{}; // CPed::IsPlayer: types 0 and 1 only.
    bool inVehicle{};
    Handle ownVehicle{None};
    bool femaleForAudio{};
};

struct Vehicle {
    Handle driver{None};
    std::int32_t rideAnimationGroup{};
    std::int16_t audioType{}; // VehicleTypeForAudio: 0 car, 1 bike, otherwise generic.
    Vector3 moveSpeed{}, damageNormal{};
};

struct Event {
    KnockOffBikeEvent knockOff;
    Handle vehicle{None}, draggingPed{None};
};

// References may be invalidated by the host. Animation, audio, placement, allocation and
// event-queue operations remain host services. Allocation can fail just as in the executable.
class SA_CORE_API World {
public:
    virtual ~World() = default;
    virtual void RegisterReference(Handle& handle, Reference slot) = 0;
    virtual void CleanUpReference(Handle& handle, Reference slot) = 0;
    virtual bool AllocateTask() = 0;
    virtual bool AllocateUtility() = 0;
    virtual void FreeUtility(const LineUpPedWithCar& utility) = 0;
    virtual void SetRadioStation(const Ped& ped) = 0;
    virtual void AboutToExitAsDriver(Handle vehicle) = 0;
    virtual const Animation* FindAnimation(Handle ped, std::int32_t id) = 0;
    virtual std::uint32_t RandomNumber() = 0;
    // CPed::Say returns an Int16: -1 is the only failure value.
    virtual std::int16_t Say(Handle ped, std::int16_t context) = 0;
    virtual Animation& BlendAnimation(std::int32_t group, std::int32_t id, float delta) = 0;
    virtual void PedJackedAudio(const Ped& ped) = 0;
    virtual void AddKnockOffEvent(const Ped& ped, const Event& event) = 0;
    virtual void SetPedPositionInCar(const Ped& ped) = 0;
};

SA_CORE_API void Construct(Task& task, Handle vehicle, std::int32_t door, std::int32_t downTime,
                           Handle draggingPed, std::uint8_t wasDriver, World& world); // 0x648B90
// Keep task/copy at stable addresses while references or animation callbacks are registered.
SA_CORE_API bool Clone(const Task& task, Task& copy, World& world); // 0x64A200
SA_CORE_API void Destroy(Task& task, World& world); // 0x648C40; call once, before releasing state.
SA_CORE_API std::int32_t GetTaskType(); // 0x648C30
SA_CORE_API bool MakeAbortable(Task& task, std::int32_t priority); // 0x648CE0
SA_CORE_API bool SetPedPosition(const Ped& ped, World& world); // 0x648D00
SA_CORE_API void FinishAnimBikeHit(Task& task); // 0x648D30
SA_CORE_API bool ProcessPed(Task& task, const Ped& ped, const Vehicle& vehicle,
                            std::uint32_t nowMs, World& world); // 0x64C970

} // namespace sa::bikejacked
