#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include <array>
#include <cstdint>
#include <functional>
namespace sa::scm {
struct ScriptResourceEntry {
    std::int32_t index{-1};
    std::uint32_t owner{}; // running-script handle, not a pointer
    std::uint16_t type{};
};
struct ScriptResourceManager { std::array<ScriptResourceEntry,75> entries{}; };
SA_CORE_API void InitializeScriptResources(ScriptResourceManager&); // 0x470480
// Compare the full input type before truncating to uint16 on insertion, like the executable.
SA_CORE_API void AddScriptResource(ScriptResourceManager&,std::int32_t index,std::uint32_t type,std::uint32_t owner); // 0x4704B0
// true means no other owner remains, even if this owner had no matching entry.
SA_CORE_API bool RemoveScriptResource(ScriptResourceManager&,std::int32_t index,std::uint32_t type,std::uint32_t owner); // 0x470510
SA_CORE_API bool HasScriptResource(const ScriptResourceManager&,std::int32_t index,std::uint32_t type); // 0x470620
struct ScriptSearchLightServices {
    std::function<std::int32_t(std::int32_t,std::int32_t)> actualIndex;
    std::function<Vector3(std::uint32_t)> position;
    std::function<bool(const Vector3&,std::int32_t)> pointWithin;
};
// Resolves script thing type 2 before querying the entity position.
SA_CORE_API bool IsEntityWithinScriptSearchLight(std::int32_t handle,std::uint32_t entity,const ScriptSearchLightServices&); // 0x493900
}
