// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), src/Game/Task/TaskThreatResponse.{cpp,h}
// and TaskTimer.h, revision b9840f3f9d4783aeb12f178732f70dabe4159495.
// Instructions and proof: docs/notes/wait_for_backup.ru.md.
#include "WaitForBackup.h"
#include "PlayerControl.h"

namespace sa {
void InitializeWaitForBackup(WaitForBackupTask& task,std::uint32_t aggressor,std::uint32_t backup,
    float distance,const WaitForBackupServices& services) { // 0x697290
    task={};task.aggressor=aggressor;task.backup=backup;task.waitDistance=distance;
    if (task.aggressor) { services.registerReference(task,false); }
    if (task.backup) { services.registerReference(task,true); }
}
void DestroyWaitForBackup(WaitForBackupTask& task,const WaitForBackupServices& services) { // 0x697330
    if (task.aggressor) { services.unregisterReference(task,false); }
    if (task.backup) { services.unregisterReference(task,true); }
    if (task.subTask) { services.destroyChild(task); } // base 0x61A3D0; clear after deleting child
    task.subTask=0;
}
std::int32_t WaitForBackupType() { return 602; } // 0x697320
std::uint32_t ControlWaitForBackup(const WaitForBackupTask& task) { return task.subTask; } // 0x6973A0
WaitForBackupTask* CloneWaitForBackup(const WaitForBackupTask& source,const WaitForBackupServices& services) { // 0x697740
    auto* clone=services.allocateTask();
    if (clone) { InitializeWaitForBackup(*clone,source.aggressor,source.backup,source.waitDistance,services); }
    return clone;
}
std::uint32_t CreateWaitForBackupChild(WaitForBackupTask& task,std::int32_t type,BackupWaitActor& actor,
    const BackupWaitInputs& input,CrtRandom& random,const WaitForBackupServices& services) { // 0x6973B0
    BackupWaitChildRequest request;
    switch (type) {
    case 202:
        request.kind=BackupWaitChild::Pause;
        if (actor.vehicle && actor.inVehicle) {
            const float roll=static_cast<float>(random.Next())*3.0517578e-05f;
            request.duration=1000+static_cast<std::int32_t>(roll*1000.f);
        }
        break;
    case 704: request.kind=BackupWaitChild::LeaveCar;break;
    case 902: {
        request.kind=BackupWaitChild::Heading;
        const auto& target=services.ped(task.aggressor).position;
        const float dx=target.x-actor.position.x,dy=target.y-actor.position.y;
        request.heading=LimitRadianAngle(GetRadianAngleBetweenPoints(dx,dy,0.f,0.f));
        actor.aimingRotation=request.heading; // even when child allocation fails
        break;
    }
    case 1020: request.kind=BackupWaitChild::GunControl;break;
    default: return 0;
    }
    const auto child=services.allocateChild(request.kind);
    if (!child) { return 0; }
    // Native reads these arguments after allocation; a host callback can invalidate a target.
    switch (request.kind) {
    case BackupWaitChild::Pause: break;
    case BackupWaitChild::LeaveCar:
        request.target=actor.vehicle;request.sensible=true;break;
    case BackupWaitChild::Heading:
        request.headingRate=input.headingRate;request.headingTolerance=input.headingTolerance;break;
    case BackupWaitChild::GunControl:
        request.target=task.aggressor;request.firingTask=1;request.burstLength=100;request.duration=2000;break;
    }
    services.initializeChild(child,request);
    return child;
}
std::uint32_t FirstWaitForBackup(WaitForBackupTask& task,BackupWaitActor& actor,const BackupWaitInputs& input,
    CrtRandom& random,const WaitForBackupServices& services) { // 0x6980C0
    task.timer.start=input.now;task.timer.duration=20000;task.timer.active=true; // stopped is preserved
    return CreateWaitForBackupChild(task,202,actor,input,random,services);
}
std::uint32_t NextWaitForBackup(WaitForBackupTask& task,std::int32_t currentType,BackupWaitActor& actor,
    const BackupWaitInputs& input,CrtRandom& random,const WaitForBackupServices& services) { // 0x697F10
    std::int32_t next=1302;
    switch (currentType) {
    case 202: next=actor.vehicle && actor.inVehicle?704:902;break;
    case 704: next=902;break;
    case 902: next=actor.weaponFireType==1?1020:1302;break;
    case 1020:
        if (task.backup) {
            const auto& backup=services.ped(task.backup);
            if (backup.state!=54 && backup.state!=55) { // CPed::IsAlive, 0x5E0170
                bool expired=false;
                if (task.timer.active) { // CTaskTimer::IsOutOfTime, 0x420E30
                    if (task.timer.stopped) { task.timer.start=input.now;task.timer.stopped=false; }
                    expired=input.now>=task.timer.start+task.timer.duration;
                }
                if (!expired) {
                    const float dx=actor.position.x-backup.position.x,dy=actor.position.y-backup.position.y;
                    const float squared=dx*dx+dy*dy;
                    if (!(squared<task.waitDistance*task.waitDistance)) { next=902; }
                }
            }
        }
        break;
    default: return 0;
    }
    return CreateWaitForBackupChild(task,next,actor,input,random,services);
}
}
