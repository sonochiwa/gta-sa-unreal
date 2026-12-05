#pragma once
#include "ColModel.h"
#include "SaCoreExport.h"
#include "Weather.h"
#include <cstdint>
#include <functional>

namespace sa {
struct BackupWaitTimer {
    std::uint32_t start{}, duration{};
    bool active{}, stopped{};
};
struct WaitForBackupTask {
    std::uint32_t parent{}, subTask{}, aggressor{}, backup{}; // host handles; zero is absent
    float waitDistance{};
    BackupWaitTimer timer{};
};
struct BackupWaitPed { Vector3 position{}; std::int32_t state{}; };
struct BackupWaitActor {
    Vector3 position{};
    std::uint32_t vehicle{};
    bool inVehicle{};
    float aimingRotation{};
    std::int32_t weaponFireType{}; // active weapon, skill level 1
};
enum class BackupWaitChild : std::uint8_t { Pause, LeaveCar, Heading, GunControl };
struct BackupWaitChildRequest {
    BackupWaitChild kind{};
    std::uint32_t target{};
    std::int32_t duration{};
    float heading{}, headingRate{}, headingTolerance{};
    std::int32_t door{}, delay{};
    bool sensible{}, force{};
    std::int8_t firingTask{};
    std::int16_t burstLength{};
};
struct BackupWaitInputs {
    std::uint32_t now{};
    float headingRate{0.5f}, headingTolerance{0.2f};
};
struct WaitForBackupServices {
    // Stable state: entity removal may clear either reference. bool selects backup (true)
    // or aggressor (false). Callbacks may mutate state but must not invalidate its storage.
    std::function<void(WaitForBackupTask&,bool)> registerReference, unregisterReference;
    std::function<void(WaitForBackupTask&)> destroyChild;
    std::function<WaitForBackupTask*()> allocateTask;
    std::function<const BackupWaitPed&(std::uint32_t)> ped;
    std::function<std::uint32_t(BackupWaitChild)> allocateChild;
    std::function<void(std::uint32_t,const BackupWaitChildRequest&)> initializeChild;
};
SA_CORE_API void InitializeWaitForBackup(WaitForBackupTask&,std::uint32_t aggressor,
    std::uint32_t backup,float distance,const WaitForBackupServices&);
SA_CORE_API void DestroyWaitForBackup(WaitForBackupTask&,const WaitForBackupServices&);
SA_CORE_API std::int32_t WaitForBackupType();
SA_CORE_API std::uint32_t ControlWaitForBackup(const WaitForBackupTask&);
SA_CORE_API WaitForBackupTask* CloneWaitForBackup(const WaitForBackupTask&,const WaitForBackupServices&);
// Supported native types: 202 pause, 704 leave car, 902 heading, 1020 gun control;
// 1302 finished and unknown types return zero. Heading requires a live aggressor handle.
SA_CORE_API std::uint32_t CreateWaitForBackupChild(WaitForBackupTask&,std::int32_t type,
    BackupWaitActor&,const BackupWaitInputs&,CrtRandom&,const WaitForBackupServices&);
SA_CORE_API std::uint32_t FirstWaitForBackup(WaitForBackupTask&,BackupWaitActor&,
    const BackupWaitInputs&,CrtRandom&,const WaitForBackupServices&);
SA_CORE_API std::uint32_t NextWaitForBackup(WaitForBackupTask&,std::int32_t currentType,
    BackupWaitActor&,const BackupWaitInputs&,CrtRandom&,const WaitForBackupServices&);
}
