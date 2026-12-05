#include "TaskSequence.h"

#include <bit>

// Adapted from Almamu/gtasa-pc-matching, revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Task/TaskBasic.{cpp,h} (GPL-3.0).
namespace sa {
namespace {
std::int32_t Increment(std::int32_t value) {
    return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value) + 1u);
}
}

std::int32_t AdvanceTaskSequence(std::span<const bool, 8> occupied, std::int32_t repeatMode,
                               std::int32_t& progress, std::int32_t& repeatProgress) {
    progress = Increment(progress);
    if (repeatMode == 0) {
        return progress != 8 && occupied[progress] ? progress : -1;
    }
    if (progress == 8 || !occupied[progress]) {
        progress = 0;
        repeatProgress = Increment(repeatProgress);
    }
    return repeatMode != 1 && repeatProgress == repeatMode ? -1 : progress;
}

TaskSequence::TaskSequence(TaskSequenceServices& services) : services_(services) {}

TaskSequence::~TaskSequence() {
    Flush();
    if (child) services_.DestroyTask(child);
}

std::unique_ptr<TaskSequence> TaskSequence::Clone() const {
    auto result = std::make_unique<TaskSequence>(services_);
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        if (tasks[i]) result->tasks[i] = services_.CloneTask(tasks[i]);
    }
    result->repeatMode = repeatMode;
    result->progress = progress;
    return result;
}

bool TaskSequence::Contains(std::int32_t type) const {
    for (const auto task : tasks) {
        if (task && services_.TaskType(task) == type) return true;
    }
    return false;
}

void TaskSequence::Flush() {
    for (auto& task : tasks) {
        if (task) services_.DestroyTask(task);
        task = 0; // original clears each slot after destruction, in order
    }
    progress = 0;
    repeatMode = 0;
    repeatProgress = 0;
}

void TaskSequence::SetCanBeEmptied(std::uint8_t value) {
    if (refCount == 0 && value == 1) {
        canBeEmptied = 0;
        Flush();
    } else {
        canBeEmptied = value;
    }
}

void TaskSequence::DeRegister() {
    refCount = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(refCount) - 1u);
    if (refCount == 0 && canBeEmptied != 0) {
        canBeEmptied = 0;
        Flush();
    }
}

bool TaskSequence::AddTask(SequenceTaskHandle task) {
    for (auto& slot : tasks) {
        if (!slot) {
            slot = task;
            return true;
        }
    }
    if (task) services_.DestroyTask(task);
    return false;
}

void TaskSequence::AddTask(std::int32_t index, SequenceTaskHandle task) {
    if (index < 8) {
        if (tasks[index]) services_.DestroyTask(tasks[index]);
        tasks[index] = task;
    } else if (task) {
        services_.DestroyTask(task);
    }
}

bool TaskSequence::MakeAbortable(std::uint32_t ped, std::int32_t priority, std::uint32_t event) {
    return services_.AbortTask(child, ped, priority, event);
}

SequenceTaskHandle TaskSequence::CreateFirstSubTask(std::uint32_t) {
    return tasks[progress] ? services_.CloneTask(tasks[progress]) : 0;
}

SequenceTaskHandle TaskSequence::CreateNextSubTask(std::uint32_t ped) {
    return CreateNextSubTask(ped, progress, repeatProgress);
}

SequenceTaskHandle TaskSequence::CreateNextSubTask(std::uint32_t, std::int32_t& current,
                                                 std::int32_t& repeat) {
    std::array<bool, 8> occupied{};
    for (std::size_t i = 0; i < tasks.size(); ++i) occupied[i] = tasks[i] != 0;
    const auto next = AdvanceTaskSequence(occupied, repeatMode, current, repeat);
    return next < 0 ? 0 : services_.CloneTask(tasks[next]);
}

}
