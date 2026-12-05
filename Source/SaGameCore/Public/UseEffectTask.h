#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include "Wanted.h"
#include <functional>

namespace sa {
struct UseEffectTask {
    std::uint32_t parent{},subTask{},effect{},entity{},attractor{},ped{};
    std::int32_t moveState{4};
    std::uint8_t abort{};
};
struct UseEffectPed { Vector3 position{};std::int32_t moveState{},type{}; };
struct UseEffectServices {
    // bool selects the ped field (true) or entity field (false). Storage must stay stable;
    // callbacks may clear references or otherwise update the owner state.
    std::function<void(UseEffectTask&,bool)> registerReference,cleanReference;
    std::function<void(std::uint32_t ped,std::uint32_t attractor)> deregisterPed;
    std::function<std::uint32_t(std::uint32_t ped,std::uint32_t effect,std::uint32_t entity,std::int32_t move)> registerPed;
    std::function<std::uint32_t(std::uint32_t ped,std::uint32_t effect,std::uint32_t entity)> relevantAttractor;
    std::function<std::uint32_t(std::uint32_t attractor,std::uint32_t ped)> taskForPed;
    std::function<std::int32_t(std::uint32_t effect)> scriptedEffectIndex;
    std::function<bool(std::uint32_t task,std::uint32_t ped,std::int32_t priority,std::uint32_t event)> abortChild;
    std::function<std::int32_t(std::uint32_t task)> childType;
    std::function<const Vector3&(std::uint32_t task)> attractPosition;
    std::function<std::int32_t(std::uint32_t event)> eventType;
    std::function<std::uint32_t(std::uint32_t event)> collisionPed;
    std::function<const UseEffectPed&(std::uint32_t)> ped;
    std::function<WantedState&()> wanted;
    PursuitWorld pursuit;
    std::function<std::uint32_t()> createNoneTask;
    std::function<UseEffectTask*()> allocateTask;
    std::function<void(UseEffectTask&)> destroyChild;
    // Optional host override of virtual CreateFirstSubTask; empty uses this class's First.
    std::function<std::uint32_t(UseEffectTask&,std::uint32_t)> firstSubTask;
};
SA_CORE_API void InitializeUseEffect(UseEffectTask&,std::uint32_t effect,std::uint32_t entity,const UseEffectServices&);
SA_CORE_API std::int32_t UseEffectType();
SA_CORE_API void DestroyUseEffect(UseEffectTask&,const UseEffectServices&);
SA_CORE_API bool MakeUseEffectAbortable(UseEffectTask&,std::uint32_t ped,std::int32_t priority,
    std::uint32_t event,const UseEffectServices&);
SA_CORE_API std::uint32_t NextUseEffect(UseEffectTask&,std::uint32_t ped,const UseEffectServices&);
SA_CORE_API std::uint32_t FirstUseEffect(UseEffectTask&,std::uint32_t ped,const UseEffectServices&);
SA_CORE_API std::uint32_t ControlUseEffect(UseEffectTask&,std::uint32_t ped,const UseEffectServices&);
SA_CORE_API UseEffectTask* CloneUseEffect(const UseEffectTask&,const UseEffectServices&);
}
