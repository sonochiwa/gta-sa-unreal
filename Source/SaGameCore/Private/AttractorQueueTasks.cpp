// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Peds/PedAttractor.cpp.
// Revision, addresses and proof: docs/notes/attractor_queue_tasks.ru.md.
#include "AttractorQueueTasks.h"
#include <algorithm>

namespace sa {
namespace {
template<class T> void EraseFirst(std::vector<T>& values, const T& value) {
    const auto it=std::find(values.begin(),values.end(),value);
    if (it!=values.end()) { values.erase(it); }
}
void ErasePedPair(AttractorQueueState& state, std::int32_t ped) {
    const auto it=std::find_if(state.pairs.begin(),state.pairs.end(),[&](const auto& pair) { return pair.ped==static_cast<std::uint32_t>(ped); });
    if (it!=state.pairs.end()) { state.pairs.erase(it); }
}
std::uint32_t NewTask(const AttractorQueueTaskRequest& request, const AttractorQueueServices& services) {
    const auto task=services.allocateTask(request.kind);
    if (task) { services.initializeTask(task,request); }
    return task;
}
}
std::int32_t AttractorQueueTail(const AttractorQueueState& state) { // 0x5EB5B0
    return state.arrived.empty()?0:state.arrived.back();
}
void DestroyAttractorQueue(AttractorQueueState& state, const AttractorQueueServices& services) { // 0x5EC410
    if (state.entity) { services.cleanEntityReference(state.entity); }
    std::vector<ped_attractor::TaskPair>{}.swap(state.pairs);
    std::vector<std::int32_t>{}.swap(state.arrived);
    std::vector<std::int32_t>{}.swap(state.attracted);
}
std::uint32_t GetAttractorTaskForPed(AttractorQueueState& state, AttractorPendingTasks& pending, std::int32_t ped) { // 0x5EC500
    for (auto& pair : state.pairs) {
        if (pair.ped!=static_cast<std::uint32_t>(ped)) { continue; }
        const auto task=pair.task;
        if (!pair.usedTask) { EraseFirst(pending.tasks,task); }
        pair.usedTask=true;
        return task;
    }
    return 0;
}
void SetAttractorTaskForPed(AttractorQueueState& state, AttractorPendingTasks& pending, std::int32_t ped,
                           std::uint32_t task, const AttractorQueueServices& services) { // 0x5EECA0
    for (auto& pair : state.pairs) {
        if (pair.ped!=static_cast<std::uint32_t>(ped)) { continue; }
        if (!pair.usedTask && pair.task) {
            EraseFirst(pending.tasks,pair.task);
            // Read the pair again, as the executable does immediately before virtual delete.
            if (pair.task) { services.deleteTask(pair.task,pair); }
        }
        pair.task=task;
        pair.usedTask=false;
        pending.tasks.push_back(pair.task);
        return;
    }
    state.pairs.push_back({static_cast<std::uint32_t>(ped),task,-1,0,false});
    pending.tasks.push_back(task);
}
bool DeregisterAttractorPed(AttractorQueueState& state, std::int32_t ped, const AttractorQueueServices& services) { // 0x5EC5B0
    ErasePedPair(state,ped);
    const auto it=std::find(state.attracted.begin(),state.attracted.end(),ped);
    if (it!=state.attracted.end()) { state.attracted.erase(it); return true; }
    return services.departure(ped);
}
bool BroadcastAttractorArrival(AttractorQueueState& state, AttractorPendingTasks& pending, std::int32_t ped,
                               const AttractorQueueServices& services) { // 0x5EEF80
    if (std::find(state.arrived.begin(),state.arrived.end(),ped)==state.arrived.end()) {
        state.arrived.push_back(ped);
        EraseFirst(state.attracted,ped);
        for (const auto other : state.attracted) {
            AttractorQueueTaskRequest request;
            request.kind=AttractorQueueTaskKind::GoTo;
            request.slot=static_cast<std::int32_t>(state.arrived.size());
            services.position(request.slot,request.position);
            services.heading(request.slot,request.heading);
            request.time=state.queueTime;
            SetAttractorTaskForPed(state,pending,other,NewTask(request,services),services);
        }
    }
    AttractorQueueTaskRequest request;
    if (services.isHead(ped)) {
        request.kind=services.type()==7?AttractorQueueTaskKind::UsePaired:AttractorQueueTaskKind::Use;
    } else { request.kind=AttractorQueueTaskKind::Wait; }
    const auto task=services.allocateTask(request.kind);
    if (task) {
        if (request.kind==AttractorQueueTaskKind::Wait) { request.slot=ped_attractor::GetQueueSlot(state.arrived,ped); }
        services.initializeTask(task,request);
    }
    SetAttractorTaskForPed(state,pending,ped,task,services);
    return true;
}
} // namespace sa
