// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), Game/Control/script{9,11}.cpp.
// Source revisions and proof: docs/notes/script_runtime_extras.ru.md.
#include "ScriptRuntimeExtras.h"
namespace sa::scm {
void InitializeScriptResources(ScriptResourceManager& state) { // 0x470480
    state.entries.fill(ScriptResourceEntry{});
}
void AddScriptResource(ScriptResourceManager& state,std::int32_t index,std::uint32_t type,std::uint32_t owner) { // 0x4704B0
    ScriptResourceEntry* free=nullptr;
    for (auto& entry : state.entries) {
        if (entry.index==index && entry.type==type && entry.owner==owner) { return; }
        if (entry.type==0) { free=&entry; }
    }
    if (free) { *free={index,owner,static_cast<std::uint16_t>(type)}; }
}
bool RemoveScriptResource(ScriptResourceManager& state,std::int32_t index,std::uint32_t type,std::uint32_t owner) { // 0x470510
    ScriptResourceEntry* found=nullptr;
    std::uint32_t others=0;
    for (auto& entry : state.entries) {
        if (entry.index!=index || entry.type!=type) { continue; }
        if (entry.owner==owner) { found=&entry; }
        else { ++others; }
    }
    if (found) { *found=ScriptResourceEntry{}; }
    return others==0;
}
bool HasScriptResource(const ScriptResourceManager& state,std::int32_t index,std::uint32_t type) { // 0x470620
    for (const auto& entry : state.entries) { if (entry.index==index && entry.type==type) { return true; } }
    return false;
}
bool IsEntityWithinScriptSearchLight(std::int32_t handle,std::uint32_t entity,const ScriptSearchLightServices& services) { // 0x493900
    const auto index=services.actualIndex(handle,2);
    if (index<0) { return false; }
    const auto position=services.position(entity);
    return services.pointWithin(position,index);
}
}
