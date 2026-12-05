#pragma once

#include "ScriptNamedAnim.h"

#include <memory>
#include <string>

namespace sa {

// Rendering/resource boundaries, following ADR 0202. Returned clips and associations are
// host-owned; they must outlive the task's use. BlendNamed must return an association.
struct SA_CORE_API ScriptAnimServices {
    virtual ~ScriptAnimServices() = default;
    // Same block/name resolution as CAnimManager: null if either is missing.
    virtual const AnimBlendHierarchy* FindHierarchy(std::string_view block, std::string_view name) = 0;
    virtual AnimBlendAssociation& BlendNamed(const AnimBlendHierarchy* hierarchy, std::uint32_t flags, float blend) = 0;
    virtual void UpdateRpHAnim() = 0;
};

struct ScriptAnimTimer {
    std::uint32_t start{};
    std::int32_t interval{};
    bool started{}, stopped{};
};

// Only the lifecycle operations below are ported; these are not ProcessPed schedulers.
class SA_CORE_API ScriptAnimTask {
public:
    ScriptAnimTask(const ScriptAnimTask&) = delete;
    ScriptAnimTask& operator=(const ScriptAnimTask&) = delete;
    virtual ~ScriptAnimTask(); // 0x61A6F0, reached by 0x61BF10 / 0x48E090
    AnimBlendAssociation* anim{};
    bool finished{}, dontInterrupt{}, holdLastFrame{};
    ScriptAnimTimer timer;
protected:
    explicit ScriptAnimTask(bool hold = false) : holdLastFrame(hold) {}
    void Finish(); // 0x61A8A0
};

class SA_CORE_API NamedAnimTask final : public ScriptAnimTask {
public:
    // The native default constructor leaves the recipe undefined. Fill it before use.
    NamedAnimTask() = default; // 0x6674B0: only base state and timer are initialized
    // Valid native names fit the 24-byte clip and 16-byte block buffers (including NUL).
    NamedAnimTask(ScriptAnimServices& services, std::string name, std::string block,
                  std::uint32_t flags, float blend, std::int32_t time, bool dontInterrupt,
                  bool runInSequence, bool offsetPed, bool holdLastFrame); // 0x61A990
    std::unique_ptr<NamedAnimTask> Clone(ScriptAnimServices& services) const; // 0x61B770
    std::int32_t Type() const { return 401; } // 0x61AA90
    void StartAnim(ScriptAnimServices& services, std::uint32_t now); // 0x61BB10
    void FinishMovePed(AnimBlendAssociation& association); // 0x61AAA0
    // A real ped matrix is required, as in the executable. UpdateRpHAnim runs before
    // the matrix is read; the service may refresh it. The flag is CEntity's hierarchy flag.
    void OffsetPedPosition(ScriptAnimServices& services, AnimRwMatrix& matrix, bool& dontUpdateHierarchy); // 0x61AB00

    std::string name, block;
    float blend{};
    const AnimBlendHierarchy* hierarchy{};
    std::int32_t time{};
    Vector3 offset;
    std::uint32_t flags{};
    std::int16_t animId{};
    bool runInSequence{}, offsetAtEnd{}, offsetAvailable{};
};

class SA_CORE_API TimedAnimTask final : public ScriptAnimTask {
public:
    TimedAnimTask(std::int32_t group, std::int32_t animId, float blend, float blendOut,
                  std::int32_t duration, bool hold); // 0x61AB70
    TimedAnimTask(std::int32_t group, std::int32_t animId, float blend, float blendOut,
                  std::int32_t duration, std::int32_t type, bool hold); // 0x61ABE0; task name unused
    std::unique_ptr<TimedAnimTask> Clone() const; // 0x61B810
    std::int32_t Type() const { return type; } // 0x48E0E0
    std::int32_t group{}, animId{};
    float blend{}, blendOut{};
    std::int32_t duration{};
    std::uint16_t type{};
};

}
