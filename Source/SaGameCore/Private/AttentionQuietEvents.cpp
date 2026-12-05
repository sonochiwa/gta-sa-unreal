// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Event/Events.{cpp,h}.
// Source revisions, addresses and proof: docs/notes/attention_quiet_events.ru.md.
#include "AttentionQuietEvents.h"
#include "PedPhysicsInternal.h"
#include <bit>
#include <cmath>

namespace sa {
namespace {
double QuietLevelStack(const AttentionEventState& event, const Vector3& mic) { // 0x4B2850
    if (event.volume == 0.0f) { return 0.0; }
    using pedphys::Round24;
    const double x=Round24(static_cast<double>(mic.x)-event.heardPosition.x);
    const double y=Round24(static_cast<double>(mic.y)-event.heardPosition.y);
    const double z=Round24(static_cast<double>(mic.z)-event.heardPosition.z);
    const double squared=Round24(Round24(Round24(z*z)+Round24(y*y))+Round24(x*x));
    float range=static_cast<float>(Round24(std::sqrt(squared)));
    if (range < 1.0f) { range=1.0f; }
    const double rangeSquared=Round24(static_cast<double>(range)*range);
    // FLDLG2/FYL2X does not round its result by the x87 precision control. The
    // following FMUL does; FST to float does not replace the live stack value.
    const double logarithm=std::log2(rangeSquared)*0.301029995663981195;
    const double attenuated=Round24(static_cast<double>(event.volume)-Round24(logarithm*10.0));
    return Round24(attenuated-Round24(static_cast<double>(range)*0.01f));
}
std::uint32_t FirstPartnerTask(std::uint32_t ped, const AttentionEventServices& services) {
    for (const std::int32_t type : {0x4B2,0x4BF,0x4B3}) {
        if (const auto task=services.findActiveTask(ped,type)) { return task; }
    }
    return 0;
}
} // namespace

void InitializeAttentionEvent(AttentionEventState& event, AttentionEventKind kind, std::uint32_t source,
                               float volume, std::int32_t time, const Vector3& position,
                               const AttentionEventFrame& frame, const AttentionEventServices& services) { // 0x4AEDF0, 0x4AF010, 0x5E05B0
    event=AttentionEventState{};
    event.kind=kind;
    event.source=source;
    event.volume=volume;
    event.heardTime=time;
    event.heardPosition=position;
    if (event.source) { services.registerReference(event.source); }
    if (kind==AttentionEventKind::QuietSound && event.heardTime==-1) {
        event.heardTime=std::bit_cast<std::int32_t>(frame.time);
        event.heardPosition=services.position(event.source);
    }
}
void DestroyAttentionEvent(AttentionEventState& event, const AttentionEventServices& services) { // 0x4AEEA0, 0x4AF0A0, 0x5DEA00
    if (event.source) { services.cleanReference(event.source); }
}
AttentionEventState* CloneAttentionEvent(const AttentionEventState& event, const AttentionEventFrame& frame,
                                         const AttentionEventServices& services) { // 0x4B7280, 0x4B72F0, 0x5E0670
    auto* copy=services.allocateEvent(event.kind);
    if (copy) { InitializeAttentionEvent(*copy,event.kind,event.source,event.volume,event.heardTime,event.heardPosition,frame,services); }
    return copy;
}
std::int32_t AttentionEventType(AttentionEventKind kind) { // 0x4AEE60, 0x4AF070, 0x5DEA60
    return kind==AttentionEventKind::SexyPed ? 20 : kind==AttentionEventKind::SexyVehicle ? 21 : 62;
}
std::int32_t AttentionEventLifeTime() { return 0; } // 0x4AEE70, 0x4AF080, 0x5DEA70
std::int32_t AttentionEventPriority(AttentionEventKind kind) { // 0x4AEE90, 0x4AF090, 0x5DEAD0
    return kind==AttentionEventKind::SexyPed ? 4 : kind==AttentionEventKind::SexyVehicle ? 3 : 8;
}
std::uint32_t SexyPedEventSource(const AttentionEventState& event) { return event.source; } // 0x4AEE80
bool SexyPedEventAffectsPed(const AttentionEventState& event, std::uint32_t actor,
                            const AttentionEventServices& services) { // 0x4AEF00
    if (!services.isAlive(actor) || !event.source || !services.isAlive(event.source)) { return false; }
    if (services.isLooking(actor) && services.lookTarget(actor)==event.source) { return false; }
    if (const auto mine=FirstPartnerTask(actor,services)) {
        if (const auto theirs=FirstPartnerTask(event.source,services)) {
            // The executable asks the source's type before the listener's.
            const auto theirType=services.taskType(theirs);
            const auto myType=services.taskType(mine);
            if (theirType==myType) { return false; }
        }
    }
    return true;
}
bool SexyVehicleEventAffectsPed(const AttentionEventState& event, std::uint32_t actor,
                                const AttentionEventServices& services) { // 0x4AF100
    return services.isAlive(actor) && event.source;
}
float QuietSoundLevelAt(const AttentionEventState& event, const Vector3& microphone) {
    return static_cast<float>(QuietLevelStack(event,microphone));
}
bool QuietSoundEventAffectsPed(const AttentionEventState& event, std::uint32_t actor,
                               const AttentionEventServices& services) { // 0x4B5240
    if (services.isPlayer(actor) || !services.isAlive(actor) || !event.source) { return false; }
    using pedphys::Round24;
    const double level=QuietLevelStack(event,services.position(actor));
    const float storedLevel=static_cast<float>(level);
    if (level < 30.0) { return false; }
    const auto* previous=services.currentEvent(actor);
    if (previous && previous->kind==AttentionEventKind::QuietSound && previous->source==event.source) {
        const Vector3 difference{event.heardPosition.x-previous->heardPosition.x,
                                 event.heardPosition.y-previous->heardPosition.y,
                                 event.heardPosition.z-previous->heardPosition.z};
        const auto elapsed=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(event.heardTime)-
                                                       static_cast<std::uint32_t>(previous->heardTime));
        const auto squared=[&] {
            const double x=difference.x,y=difference.y,z=difference.z;
            return Round24(Round24(Round24(x*x)+Round24(y*y))+Round24(z*z));
        };
        if (elapsed < 2000 || squared() < 1.0) {
            const double oldLevel=QuietLevelStack(*previous,services.position(actor));
            if (Round24(static_cast<double>(storedLevel)-oldLevel) < 3.0) { return false; }
        }
    }
    return true;
}
} // namespace sa
