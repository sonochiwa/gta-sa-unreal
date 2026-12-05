#pragma once
#include "PedAttractors.h"

namespace sa {
struct AttractorQueueState {
    std::uint32_t entity{};
    std::vector<std::int32_t> attracted, arrived;
    std::vector<ped_attractor::TaskPair> pairs;
    float queueTime{};
};
// Shared by all attractors. An unused task is removed here when issued or replaced.
struct AttractorPendingTasks { std::vector<std::uint32_t> tasks; };
enum class AttractorQueueTaskKind : std::uint8_t { GoTo, Use, UsePaired, Wait };
struct AttractorQueueTaskRequest {
    AttractorQueueTaskKind kind{};
    Vector3 position{};
    float heading{}, time{};
    std::int32_t slot{}, moveState{4};
};
struct AttractorQueueServices {
    std::function<void(std::uint32_t&)> cleanEntityReference;
    // May mutate the pair, but must not invalidate pairs, attracted or arrived storage.
    std::function<void(std::uint32_t,ped_attractor::TaskPair&)> deleteTask;
    // Existing virtual attractor operations; bind the appropriate base/shelter implementations.
    std::function<bool(std::int32_t)> departure, isHead;
    std::function<std::int32_t()> type;
    std::function<void(std::int32_t,Vector3&)> position;
    std::function<void(std::int32_t,float&)> heading;
    // Separate allocation/initialization preserves the executable's failure paths and order.
    // 0 is allocation failure; initializeTask is called only for a non-null handle.
    std::function<std::uint32_t(AttractorQueueTaskKind)> allocateTask;
    std::function<void(std::uint32_t,const AttractorQueueTaskRequest&)> initializeTask;
};
SA_CORE_API std::int32_t AttractorQueueTail(const AttractorQueueState&); // 0x5EB5B0
// Destroys only the containers and entity reference, never the tasks or shared pending list.
SA_CORE_API void DestroyAttractorQueue(AttractorQueueState&, const AttractorQueueServices&); // 0x5EC410
SA_CORE_API std::uint32_t GetAttractorTaskForPed(AttractorQueueState&, AttractorPendingTasks&, std::int32_t ped); // 0x5EC500
SA_CORE_API void SetAttractorTaskForPed(AttractorQueueState&, AttractorPendingTasks&, std::int32_t ped,
                                      std::uint32_t task, const AttractorQueueServices&); // 0x5EECA0
SA_CORE_API bool DeregisterAttractorPed(AttractorQueueState&, std::int32_t ped,
                                       const AttractorQueueServices&); // 0x5EC5B0
// Position/heading services must initialize their output, as required for a live attractor effect.
// Callbacks may update task pairs but must not invalidate the attracted/arrived vectors.
SA_CORE_API bool BroadcastAttractorArrival(AttractorQueueState&, AttractorPendingTasks&, std::int32_t ped,
                                         const AttractorQueueServices&); // 0x5EEF80
} // namespace sa
