# Реакция пешехода на удар автомобилем

Issue #312, `CTaskComplexHitPedWithCar`: `HitPedWithCar.h/.cpp`.
Перенесены все десять функций issue и HitKillsPed. Сторона удара и сторона
машины переиспользуют существующие `pedgeometry::PedHitSide` / `HitSide`;
геометрия не подменяется готовым номером стороны в oracle.

## Источник и адреса

Первым прочитан `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskCollisionResponse.cpp` (GPL-3.0). Затем — собственная
GTA SA 1.0 US (SHA-256 `237dcd1b…e0e059`) и `gta-reversed`, revision
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskTypes/TaskComplexHitPedWithCar.cpp`.
Применяются ADR 0001/0002/0006/0072/0174/0181.

| Адрес | Функция | Перенос |
| --- | --- | --- |
| 0x6539A0 | Constructor | vehicle/impulse, downTime = 1000, регистрация ссылки |
| 0x653A20 | GetTaskType | 505 |
| 0x653A30 | Destructor | снятие ссылки до удаления child |
| 0x653A90 | ControlSubTask | возвращает имеющийся child |
| 0x653AA0 | HitKillsPed | дополнительные строгие пороги смерти |
| 0x653AE0 | HitHurtsPed | строгий порог урона / вертикальная нормаль |
| 0x653B40 | ComputeEvasiveStepMoveDir | направление машины по стороне её коробки |
| 0x6559B0 | Clone | повторный constructor, не копирование transient state |
| 0x6560E0 | CreateSubTask | Kill/Hurt/Evasive/HitBehind/Fall/None/Finished |
| 0x656300 | CreateFirstSubTask | сторона удара, затем Kill/Hurt/Evasive |
| 0x657AF0 | CreateNextSubTask | после Hurt — Fall, если child не убивает; прочие заканчиваются |

## Поведение и порядок

Типы ped 0 и 1 — игроки, все остальные значения — NPC. Смертельный порог
impulse > 20 для игрока, > 12 для NPC. Порог Hurt: > 10 / > 6 соответственно.
Независимо от этого Hurt также выбирается при damageNormal.z < −0.8 и
impulse > 3. Все границы строгие, NaN impulse не проходит ни одну.
CreateFirst сначала вычисляет PedHitSide из ped matrix и скорости машины,
даже если затем выбирается Kill; только после этого идут проверки смерти
и травмы. При слабом ударе вычисляется направление уклонения.

Entity hit side 0 → forward машины, 1 → −right, 2 → −forward, 3 → right.
Вектор берётся полностью в 3D из матрицы, не приводится к единичной длине и
не уплощается; отрицательные направления умножаются на −1, сохраняя signed zero.

Child requests: Kill/Hurt получают текущие vehicle и impulse; Evasive —
vehicle и moveDirection; Fall — anim 26/25/24/27 для side 0/1/2/3, group 0,
текущий downTime; HitBehind и None имеют свои constructors. Fall anim
выбирается **до выделения**, downTime читается после него. Остальные
vehicle/impulse/direction тоже читаются после allocation. Finished/неизвестный
тип возвращает null без выделения.

После Hurt child-флаг willKill останавливает parent; при false создаётся
FallAndGetUp. После None/Fall/HitBehind/Evasive/Kill parent заканчивается.
Control не меняет ни child, ни vehicle. Destructor сначала снимает vehicle
reference, затем удаляет child и очищает child handle; ссылка vehicle не
обнуляется искусственно. Constructor не инициализирует hitSide/moveDirection:
их прежние typed-поля сохраняются, как prior pool-cell storage в EXE.
Clone использует свежий constructor: сбрасывает child/downTime и не копирует
side/direction, но повторяет vehicle/impulse и регистрацию ссылки.

Handles — int32 с −1 для null; native offsets только в oracle. Task и clone
output должны жить по стабильным адресам до cleanup регистрации. Construct
применяется к свежей ячейке без владения старым child, Destroy — один раз.
First требует живой/разрешённой машины и её collision model; static direction
helper — корректную vehicle geometry. Next требует child; Fall — hitSide
0…3, установленный First. Неопределённый anim вне этого диапазона у нативной
функции не объявляется поддержанным поведением.

## Потребитель

Сейчас новый API вызывают только тесты. Предполагаемая точка подключения —
`ASaBootstrapGameMode::AnswerAmbientPedCollisionEvent` в
`SaBootstrapPedAvoidance.cpp`. После `ComputeVehicleCollisionResponse`
этот путь уже сообщает, что HitPedWithCar/Evasive не исполняются для NPC.
Нужны World adapter, владение task/vehicle references и выполнение
Kill/Hurt/Evasive/Fall children. Это перенос parent и его запросов, а не
заявление о полностью подключённой реакции NPC в Unreal.

## Проверка

`prepare_hit_ped_with_car_oracle.py` + `hit_ped_with_car_comparison.cpp`:
11008 случаев, 0 расхождений; только синтетические данные, x87 PC=24.

| Набор | Случаи | Покрытие |
| --- | ---: | --- |
| C / D / K | 512 каждый | constructor/pool fields, reference invalidation/cleanup, clone/allocation failure |
| P | 256 | passthrough Control, включая null child |
| H | 2048 | Hurt, границы impulse/normal, player/NPC, NaN/Inf |
| L | 1024 | Kill thresholds, соседние биты и signed type extrema |
| E | 1024 | реальная geometry стороны и 3D направления |
| Q | 2048 | каждый child request, animation map, allocation failure/callback ordering |
| F | 2048 | полный First с обеими геометрическими функциями |
| N | 1024 | child willKill и последующий Fall/Finished |

Нативно исполняются все target entry points и HitKillsPed; _ftol 0x821B40
для constructor time; 0x61A3B0/0x61A3D0 base lifecycle; 0x5DF8F0 IsPlayer;
0x5F3640/0x5F1E70 PedHitSide; 0x5F3BC0/0x5F3AC0 EntityHitSide,
0x5F36A0 segment planes и 0x5F1FA0 bounding corners с model lookup/math.
Синтетический CColModel читается через модель 400, без игровых таблиц.

Child constructors 0x653C10 Kill, 0x653EA0 Hurt, 0x6532D0 Evasive,
0x6786C0 Fall, 0x652EE0 HitBehind (с 0x61A900 RunAnim), 0x463540 None
наблюдаются для фактических аргументов, но исполняются нативно. Патчированные
входы выполняются без skips. Host boundaries: 0x61A5A0 allocation,
0x571B70/0x571A00 reference management, virtual child type/delete.
Внутренние child reference lists и их дальнейший runtime здесь не сравниваются.

Сравниваются все представленные поля parent/clone, направление и ordered
constructor/service traces. Есть impulse около 3/6/10/12/20, normal около
−0.8, signed zero, ±infinity, quiet NaN, ped type int32 extrema, произвольный
int32 downTime, разные yaw/tilt, ненулевой Z у осей, позиции с разных сторон,
нулевые компоненты скорости, отказ allocation и инвалидирование регистрации.
Callback выделения Fall меняет сохранённую сторону: anim должен остаться
выбранным до этого изменения. Первое сравнение прошло без исправлений порта.

`hit_ped_with_car_mutations.json`: 8/8 компилируемых поломок обнаружены:
Hurt с ≥ (678 несовпадений); отрицательный ped type как player (92);
normal с ≤ (501); потеря знака left direction (2793); удаление child до
vehicle cleanup (520); выбор anim после allocation callback (128);
обратный willKill в Next (779); копирование старого downTime в Clone (205).

Полная сборка Release и DLL interface check прошли. Итоговый ctest:
483 passed, 0 failed, 0 skipped, 35.77 секунды. Публичный аудит: 0 findings. Unreal
не собирался и не запускался; live task dispatch, child damage/fall execution,
анимация, реальные reference lists и производительность не проверены.
Отклонений от измеренных вычислений и порядка EXE нет; новая ADR не требуется.
