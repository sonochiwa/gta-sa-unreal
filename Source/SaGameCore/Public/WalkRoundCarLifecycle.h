#pragma once
#include "PedWalkRoundCar.h"
#include <functional>

namespace sa {
struct WalkRoundCarRouteRequest {
    std::int32_t moveState{};
    const pedgeometry::PointRoute& route; // stable live view, used only during construction
    std::int32_t mode{};
    float targetRadius{},slowDownDistance{};
    bool mustOvershoot{},useBlending{},standStillAfterMove{};
};
struct WalkRoundCarLifecycleServices {
    std::function<void(WalkRoundCar&)> registerReference,cleanReference;
    std::function<WalkRoundCar*()> allocateTask;
    // Empty callbacks use the existing inline PointRoute. A host may model a bounded route pool.
    std::function<bool(WalkRoundCar&)> allocateRoute;
    std::function<void(WalkRoundCar&)> releaseRoute;
    std::function<void(WalkRoundCar&)> destroyChild;
    std::function<std::uint32_t()> allocateFollowRoute;
    std::function<void(std::uint32_t,const WalkRoundCarRouteRequest&)> initializeFollowRoute;
    float targetRadius{0.5f};
};
SA_CORE_API std::int32_t WalkRoundCarType();
// Only native-initialized fields are reset; cached geometry and route-side bits are retained.
SA_CORE_API void InitializeWalkRoundCar(WalkRoundCar&,std::int32_t moveState,const Vector3& target,
    std::int32_t vehicle,bool goingForDoor,std::int32_t force,const WalkRoundCarLifecycleServices&);
// vehicle uses the existing core convention: -1 is absent. SetNewVehicle requires a live vehicle
// and route storage; callbacks may clear the reference but must preserve state storage.
SA_CORE_API void SetWalkRoundCarVehicle(WalkRoundCar&,std::int32_t vehicle,std::int32_t force,
    const WalkRoundCarLifecycleServices&);
SA_CORE_API bool WalkRoundCarGoingForDoor(const WalkRoundCar&,bool bigVehicle);
SA_CORE_API WalkRoundCar* CloneWalkRoundCar(const WalkRoundCar&,const WalkRoundCarLifecycleServices&);
SA_CORE_API void DestroyWalkRoundCar(WalkRoundCar&,const WalkRoundCarLifecycleServices&);
// Route storage must exist, with count in [0,8]. Returned child is assigned by the task manager.
SA_CORE_API std::uint32_t CreateWalkRoundCarRouteTask(WalkRoundCar&,const WalkRoundCarLifecycleServices&);
SA_CORE_API std::uint32_t NextWalkRoundCarTask(WalkRoundCar&,std::int32_t currentType,
    const WalkRoundCarLifecycleServices&);
}
