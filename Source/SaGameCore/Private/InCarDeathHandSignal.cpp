#include "InCarDeathHandSignal.h"
#include "PedJumpInternal.h"

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// TaskBasic.cpp/.h and TaskGangs.cpp/.h (GPL-3.0); verified against GTA SA 1.0 US.
namespace sa::jumptask {
SimpleDieInCar::SimpleDieInCar(std::int32_t group,std::int32_t anim):SimpleDie(group,anim,4.0f,0.0f) {} // 0x62FC20
std::int32_t SimpleDieInCar::Type() const { return 214; } // 0x62FC60
std::unique_ptr<SimpleDieInCar> SimpleDieInCar::Clone(bool allocationAvailable) const { // 0x635EF0
    return allocationAvailable ? std::make_unique<SimpleDieInCar>(animGroup,animId) : nullptr;
}
bool SimpleDieInCar::ProcessPed(Context& c) { return SimpleDie::ProcessPed(c); } // 0x6398F0
}
namespace sa {
DoHandSignalTask::DoHandSignalTask()=default; // 0x660880
DoHandSignalTask::~DoHandSignalTask()=default; // 0x6608B0
std::int32_t DoHandSignalTask::GetTaskType() { return 1214; } // 0x6608A0
std::unique_ptr<DoHandSignalTask> DoHandSignalTask::Clone(bool allocationAvailable) const { // 0x6608C0
    if (!allocationAvailable) { return nullptr; }
    auto task=std::make_unique<DoHandSignalTask>();task->initialised=initialised;return task;
}
bool DoHandSignalTask::MakeAbortable(std::int32_t) { return true; } // 0x660930
bool DoHandSignalTask::ProcessPed(std::uint32_t ped,DoHandSignalServices& services) { // 0x660940
    if (!services.OnScreen(ped)) { return true; }
    const auto task=services.PartialTask(ped);
    if (!initialised) {
        if (!task) {
            const auto created=services.CreateHandSignal();services.SetPartialTask(ped,created);initialised=1;
        } else if (services.TaskType(task)==426) { return true; }
        else { services.AbortUrgent(ped,task); }
    } else {
        if (!task || services.TaskType(task)!=426) { return true; }
    }
    return false;
}
bool ProcessDrownInCar(PedPhysicsState& state,std::uint32_t ped,std::uint8_t& vehicle,DrownInCarServices& services) { // 0x62FF70
    services.PreparePedDying(ped);
    state.pedState=54;state.pedFlags[0]&=~0x200u;
    if (ped==services.FocusPed()) { services.IncrementTimesDrowned(); }
    if (ped==services.FocusPed()) { vehicle=static_cast<std::uint8_t>((vehicle&7u)|0x48u); }
    services.AddDeathEvent(ped,services.TimeInMilliseconds(),true,false);return true;
}
}
