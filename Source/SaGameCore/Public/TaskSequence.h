#pragma once

#include "SaCoreExport.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>

namespace sa {

// Stable task identities, null=0. The adapter dispatches to real task implementations;
// these operations are not substitutes for the child's gameplay logic (ADR 0202).
using SequenceTaskHandle = std::uint32_t;
struct SA_CORE_API TaskSequenceServices {
    virtual ~TaskSequenceServices() = default;
    virtual SequenceTaskHandle CloneTask(SequenceTaskHandle task) = 0;
    virtual void DestroyTask(SequenceTaskHandle task) = 0;
    virtual std::int32_t TaskType(SequenceTaskHandle task) = 0;
    virtual bool AbortTask(SequenceTaskHandle task, std::uint32_t ped,
                           std::int32_t priority, std::uint32_t event) = 0;
};

// The cursor part of 0x632C70, shared with the production script task runner.
// Before increment, progress is -1..7. The caller must not continue an empty
// repeating sequence: the native function dereferences its selected null task.
// repeatMode: 0=once, 1=forever, every other signed value=number of traversals.
SA_CORE_API std::int32_t AdvanceTaskSequence(std::span<const bool, 8> occupied,
    std::int32_t repeatMode, std::int32_t& progress, std::int32_t& repeatProgress);

class SA_CORE_API TaskSequence {
public:
    explicit TaskSequence(TaskSequenceServices& services); // 0x632BD0
    ~TaskSequence(); // 0x6389F0: Flush, then destroy active child
    TaskSequence(const TaskSequence&) = delete;
    TaskSequence& operator=(const TaskSequence&) = delete;

    // Outer allocation must succeed, as in the EXE (it dereferences failure).
    // Each child's CloneTask may return null; cloning continues across all slots.
    std::unique_ptr<TaskSequence> Clone() const; // 0x5F6710
    bool Contains(std::int32_t type) const; // 0x41BF10, scans all eight slots
    void SetCanBeEmptied(std::uint8_t value); // 0x463610: raw byte, immediate flush only for 1
    void DeRegister(); // 0x636BC0
    void Flush(); // 0x632C10: leaves refCount/canBeEmptied/active child unchanged
    bool AddTask(SequenceTaskHandle task); // 0x632D10: takes ownership, even when full
    void AddTask(std::int32_t index, SequenceTaskHandle task); // 0x632D50; index >= 0
    bool MakeAbortable(std::uint32_t ped, std::int32_t priority, std::uint32_t event); // 0x632C00; child required
    SequenceTaskHandle CreateNextSubTask(std::uint32_t ped); // 0x638A40
    SequenceTaskHandle CreateNextSubTask(std::uint32_t ped, std::int32_t& progress,
                                         std::int32_t& repeatProgress); // 0x632C70
    SequenceTaskHandle CreateFirstSubTask(std::uint32_t ped); // 0x638A60; progress in 0..7
    SequenceTaskHandle ControlSubTask(std::uint32_t) const { return child; } // 0x632D00

    // Templates and child are distinct owned handles. Caller attaches the result
    // of CreateFirst/Next to its scheduler (which supplies the child's parent).
    std::array<SequenceTaskHandle, 8> tasks{};
    SequenceTaskHandle child{};
    std::int32_t progress{}, repeatMode{}, repeatProgress{}, refCount{};
    std::uint8_t canBeEmptied{};
private:
    TaskSequenceServices& services_;
};

}
