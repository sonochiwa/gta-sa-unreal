#pragma once
#include "AnimBlendClump.h"
#include "CarDamage.h"
#include "HandlingData.h"
#include <functional>

namespace sa {
struct CarFallOutTask {
    std::uint32_t parent{},vehicle{},utility{};
    std::int32_t door{};
    std::uint8_t finished{};
    AnimBlendAssociation* animation{}; // stable association owned by the host clump
};
struct CarFallOutVehicle {
    std::int32_t baseType{}; // zero is automobile
    VehicleAnimationGroup animationGroup{};
    DamageManager damage{};
};
struct CarFallOutAnim { std::int32_t group{},id{}; };
struct CarFallOutServices {
    std::function<void(CarFallOutTask&)> registerReference,cleanReference;
    std::function<CarFallOutTask*()> allocateTask;
    std::function<CarFallOutVehicle&(std::uint32_t)> vehicle;
    std::function<AnimBlendClump&(std::uint32_t ped)> clump;
    std::function<std::int32_t(std::uint32_t ped)> motionGroup;
    std::function<bool(std::uint32_t ped)> inVehicle;
    // Must return a valid association. Animations/rendering belong to the host.
    std::function<AnimBlendAssociation*(std::uint32_t ped,std::int32_t group,std::int32_t id,float delta)> blend;
    std::function<void(std::uint32_t ped)> positionInCar;
    std::function<void(std::uint32_t utility,std::uint32_t ped,std::uint32_t vehicle,AnimBlendAssociation*)> lineUp;
    std::function<void(std::uint32_t vehicle,std::uint32_t ped,std::int32_t door,std::int32_t group,std::int32_t anim,float time)> openDoor;
};
SA_CORE_API void InitializeCarFallOut(CarFallOutTask&,std::uint32_t vehicle,std::int32_t door,std::uint32_t utility,const CarFallOutServices&);
SA_CORE_API std::int32_t CarFallOutType();
SA_CORE_API void DestroyCarFallOut(CarFallOutTask&,const CarFallOutServices&);
SA_CORE_API CarFallOutTask* CloneCarFallOut(const CarFallOutTask&,const CarFallOutServices&);
SA_CORE_API bool PositionCarFallOutPed(CarFallOutTask&,std::uint32_t ped,const CarFallOutServices&);
SA_CORE_API CarFallOutAnim ComputeCarFallOutAnim(const CarFallOutTask&,const CarFallOutServices&);
SA_CORE_API void FinishCarFallOut(CarFallOutTask&,const CarFallOutServices&);
SA_CORE_API bool AbortCarFallOut(CarFallOutTask&,std::uint32_t ped,std::int32_t priority,const CarFallOutServices&);
SA_CORE_API void RemoveCarSitAnimations(std::uint32_t ped,const CarFallOutServices&);
// Task, services and vehicle/clump storage must outlive the installed animation callback.
// Destruction preserves the native callback; the host must prevent invocation on dead storage.
SA_CORE_API void StartCarFallOutAnim(CarFallOutTask&,std::uint32_t ped,const CarFallOutServices&);
SA_CORE_API bool ProcessCarFallOut(CarFallOutTask&,std::uint32_t ped,const CarFallOutServices&);
}
