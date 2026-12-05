#pragma once

#include "PedReactionInternal.h"

namespace sa::jumptask {

// The three RunAnim-derived hit recipes. Playback/abort use the existing RunAnim
// implementation; this issue proves construction, fresh cloning and interruptibility.
enum class DirectionalHitKind { Left, Right, Wall };
struct DirectionalHit final : RunAnim {
    explicit DirectionalHit(DirectionalHitKind kind); // 0x62ED10 / 0x62EDC0 / 0x652F90
    std::unique_ptr<DirectionalHit> Clone() const; // 0x62ED40 / 0x62EDF0 / 0x652FC0
    bool IsInterruptable() const; // 0x62EDB0 / 0x62EE60 / 0x653030
    bool dontInterrupt{};
private:
    DirectionalHitKind kind_;
};

}
