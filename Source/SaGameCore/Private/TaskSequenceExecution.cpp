// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Task/TaskBasic.{cpp,h}.
// Revision, addresses, preconditions and proof: docs/notes/task_sequence_execution.ru.md.
#include "TaskSequenceExecution.h"
#include <bit>

namespace sa {
namespace {
std::int32_t Increment(std::int32_t value) {
    return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value) + 1u);
}
void Flush(SequenceRecord& sequence, const TaskSequenceServices& services) { // 0x632C10
    for (auto& task : sequence.tasks) {
        if (task) { services.destroyTask(task); }
        task = 0; // the destructor observes its slot before it is cleared
    }
    sequence.progress = 0;
    sequence.repeatMode = 0;
    sequence.repeatProgress = 0;
}
void Deregister(SequenceRecord& sequence, const TaskSequenceServices& services) { // 0x636BC0
    --sequence.references;
    if (sequence.references == 0 && sequence.flushWhenUnused) {
        sequence.flushWhenUnused = false;
        Flush(sequence, services);
    }
}
} // namespace

void InitializeTaskSequences(TaskSequencePool& pool, const TaskSequenceServices& services) { // 0x632D90
    pool.active = -1;
    ShutdownTaskSequences(pool, services);
}
void ShutdownTaskSequences(TaskSequencePool& pool, const TaskSequenceServices& services) { // 0x632DD0
    for (std::size_t i = 0; i < pool.sequences.size(); ++i) {
        pool.opened[i] = false;
        Flush(pool.sequences[i], services);
    }
}
std::int32_t AvailableTaskSequenceSlot(const TaskSequencePool& pool, bool mission) { // 0x632E00
    const std::int32_t first = mission ? 32 : 0;
    for (std::int32_t i = first; i < first + 32; ++i) {
        if (!pool.opened[i] && !pool.sequences[i].tasks[0]) { return i; }
    }
    return -1;
}
void InitializeUseSequence(UseSequenceTask& task, TaskSequencePool& pool, std::int32_t id) { // 0x635450
    task = UseSequenceTask{};
    task.id = id;
    ++pool.sequences[id].references;
}
UseSequenceTask& CloneUseSequence(const UseSequenceTask& source, TaskSequencePool& pool,
                                   const TaskSequenceServices& services) { // 0x637100
    auto& task = services.allocateUseSequence();
    InitializeUseSequence(task, pool, source.id);
    task.progress = source.progress;
    task.nestedProgress = source.nestedProgress;
    // repeatProgress is reconstructed, not copied.
    return task;
}
void DestroyUseSequence(UseSequenceTask& task, TaskSequencePool& pool,
                         const TaskSequenceServices& services) { // 0x6396C0, base 0x61A3D0
    if (task.id != -1) { Deregister(pool.sequences[task.id], services); }
    if (task.subTask) { services.destroyTask(task.subTask); }
    task.subTask = 0;
}
SequenceTaskHandle FirstUseSequence(UseSequenceTask& task, TaskSequencePool& pool,
                                     const TaskSequenceServices& services) { // 0x6354D0
    if (task.id == -1) { return 0; }
    const auto source = pool.sequences[task.id].tasks[task.progress];
    const auto child = source ? services.cloneTask(source) : 0;
    if (task.nestedProgress != -1 && child && services.taskType(child) == 0x113) {
        auto& nested = services.resolveUseSequence(child);
        nested.progress = task.nestedProgress;
        nested.nestedProgress = -1;
    }
    return child;
}
SequenceTaskHandle NextUseSequence(UseSequenceTask& task, TaskSequencePool& pool,
                                    const TaskSequenceServices& services) { // 0x6354A0, 0x632C70
    if (task.id == -1) { return 0; }
    auto& sequence = pool.sequences[task.id];
    task.progress = Increment(task.progress);
    if (sequence.repeatMode == 0) {
        if (task.progress == 8 || !sequence.tasks[task.progress]) { return 0; }
    } else {
        if (task.progress == 8 || !sequence.tasks[task.progress]) {
            task.progress = 0;
            task.repeatProgress = Increment(task.repeatProgress);
        }
        if (sequence.repeatMode != 1 && task.repeatProgress == sequence.repeatMode) { return 0; }
    }
    return services.cloneTask(sequence.tasks[task.progress]);
}
SequenceTaskHandle ControlUseSequence(const UseSequenceTask& task) { return task.subTask; } // 0x635530
bool AbortUseSequence(UseSequenceTask& task, TaskSequencePool& pool, std::int32_t priority,
                       const SequenceAbortEvent& event, const TaskSequenceServices& services) { // 0x639730
    const bool abort = services.abortTask(task.subTask, priority, event);
    if (abort && event.present && event.type == 9 && event.healthZero && event.addToEventGroup) {
        Deregister(pool.sequences[task.id], services);
        task.id = -1;
    }
    return abort;
}
} // namespace sa
