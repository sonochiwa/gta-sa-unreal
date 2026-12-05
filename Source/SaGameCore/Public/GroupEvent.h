#pragma once
#include "SaCoreExport.h"
#include "PedGroups.h"
#include <cstdint>
#include <memory>

namespace sa {
class GroupEvent;
using GroupBaseEventHandle=std::uint32_t; // zero is null, never a process pointer
class SA_CORE_API GroupEventServices {
public:
    virtual ~GroupEventServices() = default;
    // A reference remains registered at this slot until cleanup or entity removal.
    // Entity removal writes -1 to registered ped slots, like PedGroups' empty handle.
    virtual void RegisterPedReference(std::int32_t& slot)=0;
    virtual void CleanPedReference(std::int32_t& slot)=0;
    virtual void DestroyBaseEvent(GroupBaseEventHandle)=0;
    virtual GroupBaseEventHandle CloneBaseEvent(GroupBaseEventHandle)=0;
    virtual std::int32_t BaseEventType(GroupBaseEventHandle) const=0;
    virtual bool BaseTakesPriority(GroupBaseEventHandle, GroupBaseEventHandle) const=0;
    // Fresh empty instance bound to these same services, or null on pool exhaustion.
    virtual std::unique_ptr<GroupEvent> AllocateGroupEvent()=0;
};
// Services outlive every instance. Callbacks do not throw or reenter the object.
// The instance owns its base event; copying/moving would break registered slot identity.
class SA_CORE_API GroupEvent {
public:
    GroupEvent(GroupEventServices&, std::int32_t distressedPed=-1, GroupBaseEventHandle baseEvent=0); // 0x4ADFD0
    ~GroupEvent(); // 0x4AE070
    GroupEvent(const GroupEvent&)=delete;
    GroupEvent& operator=(const GroupEvent&)=delete;
    GroupEvent(GroupEvent&&)=delete;
    GroupEvent& operator=(GroupEvent&&)=delete;
    static std::int32_t GetEventType(); // 0x4AE030
    static std::int32_t GetLifeTime(); // 0x4AE040
    static float GetLocalSoundLevel(); // 0x4AE050
    static std::int32_t GetEventPriority(); // 0x4AE060
    static bool AffectsPed(std::int32_t ped); // 0x4AE0D0
    bool AffectsPedGroup(const PedGroups&, int group) const; // 0x4AE0E0
    // Both base handles must be nonnull and valid; the other instance uses the same event pool.
    bool BaseEventTakesPriorityOverBaseEvent(const GroupEvent&) const; // 0x4AE100
    // Nonnull base required. A failed base clone can leave a valid wrapper with a null base.
    std::unique_ptr<GroupEvent> Clone() const; // 0x4B6EE0
    std::int32_t DistressedPed() const { return distressedPed_; }
    GroupBaseEventHandle BaseEvent() const { return baseEvent_; }
    std::int32_t timeActive{};
    bool persistent{};
private:
    GroupEventServices& services_;
    std::int32_t distressedPed_;
    GroupBaseEventHandle baseEvent_;
};
}
