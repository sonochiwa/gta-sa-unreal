#pragma once
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>

namespace sa {
using SequenceTaskHandle = std::uint32_t; // host-owned, 0 = null
struct SequenceRecord {
    std::uint32_t parent{}, subTask{};
    std::int32_t progress{}, repeatMode{}, repeatProgress{};
    std::array<SequenceTaskHandle, 8> tasks{};
    bool flushWhenUnused{};
    std::uint32_t references{};
};
struct TaskSequencePool {
    std::int32_t active{-1};
    std::array<bool, 64> opened{};
    std::array<SequenceRecord, 64> sequences{};
};
struct UseSequenceTask {
    std::uint32_t parent{}, subTask{};
    std::int32_t id{-1}, progress{}, nestedProgress{-1}, repeatProgress{};
};
struct SequenceAbortEvent {
    bool present{};
    std::int32_t type{};
    bool healthZero{}, addToEventGroup{};
};
struct TaskSequenceServices {
    std::function<void(SequenceTaskHandle)> destroyTask;
    std::function<SequenceTaskHandle(SequenceTaskHandle)> cloneTask;
    std::function<std::int32_t(SequenceTaskHandle)> taskType;
    std::function<UseSequenceTask&(SequenceTaskHandle)> resolveUseSequence;
    std::function<bool(SequenceTaskHandle, std::int32_t, const SequenceAbortEvent&)> abortTask;
    // Must return a fresh object or throw. The native Clone dereferences a null allocation.
    std::function<UseSequenceTask&()> allocateUseSequence;
};
// Constructor/Clone require id 0..63. First/Next also accept the released id -1.
// First requires progress 0..7; Next requires -1..7 and a nonempty first task
// when repeating. Abort requires a live child and a valid id. Factories return
// fresh objects; the host owns their lifetime and dispatches concrete leaf tasks.
// Pool init/shutdown flush task arrays, preserving reference counts and flushWhenUnused.
SA_CORE_API void InitializeTaskSequences(TaskSequencePool&, const TaskSequenceServices&); // 0x632D90
SA_CORE_API void ShutdownTaskSequences(TaskSequencePool&, const TaskSequenceServices&); // 0x632DD0
SA_CORE_API std::int32_t AvailableTaskSequenceSlot(const TaskSequencePool&, bool mission); // 0x632E00
SA_CORE_API void InitializeUseSequence(UseSequenceTask&, TaskSequencePool&, std::int32_t id); // 0x635450
SA_CORE_API UseSequenceTask& CloneUseSequence(const UseSequenceTask&, TaskSequencePool&, const TaskSequenceServices&); // 0x637100
SA_CORE_API void DestroyUseSequence(UseSequenceTask&, TaskSequencePool&, const TaskSequenceServices&); // 0x6396C0
SA_CORE_API SequenceTaskHandle FirstUseSequence(UseSequenceTask&, TaskSequencePool&, const TaskSequenceServices&); // 0x6354D0
SA_CORE_API SequenceTaskHandle NextUseSequence(UseSequenceTask&, TaskSequencePool&, const TaskSequenceServices&); // 0x6354A0
SA_CORE_API SequenceTaskHandle ControlUseSequence(const UseSequenceTask&); // 0x635530
SA_CORE_API bool AbortUseSequence(UseSequenceTask&, TaskSequencePool&, std::int32_t priority,
                                 const SequenceAbortEvent&, const TaskSequenceServices&); // 0x639730
} // namespace sa
