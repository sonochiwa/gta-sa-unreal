# Reset/Clone оружия и небольшие задачи (#9)

## Источник и адреса

Источник истины — GTA SA 1.0 US (`237dcd1b…e0e059`). Использован
Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`: `src/Game/Task/TaskAttack.{cpp,h}`,
`TaskBasic.{cpp,h}`, `TaskAnims.h`, `src/Game/Control/entryexits.cpp` и `script8.cpp`.
Рецепты и поведение подтверждены дизассемблером и исполнением EXE.

Все 14 функций issue перенесены:

| Адрес | Перенос |
| --- | --- |
| `0x43E2E0` | Конструктор Uninterruptable, US body `0x156CBA0` |
| `0x48DFE0` | Конструктор UseAtm, US body `0x1565D10` |
| `0x48E010` | UseAtm::Clone |
| `0x48E080` | UseAtm::IsInterruptable: false |
| `0x48E960` | UseAtm destructor: существующий RunAnim cleanup |
| `0x61DF20` | UseGun::GetTaskType: 1017 |
| `0x622F20` | UseGun::Clone |
| `0x624DC0` | UseGun::Reset |
| `0x631CC0` | Turn180 constructor |
| `0x631CE0` | Turn180::GetTaskType: 228 |
| `0x631CF0` | Turn180::MakeAbortable: false |
| `0x631D00` | Turn180 destructor: очистка finish callback |
| `0x636570` | Turn180::Clone |
| `0x639990` | Turn180::ProcessPed |

Дополнительно перенесён callback Turn180 `0x631D60`; минимальный интерфейс
Uninterruptable повторяет type=201 (`0x43E380`), abort только immediate
(`0x43E390`) и ProcessPed=false (`0x43E3A0`).

## UseGun

В существующий экспортируемый `UseGunTask` добавлены Type, Clone и Reset;
раскладка полей класса не менялась. Reset записывает координаты и полный
16-битный burst length, обнуляет burst shots, задаёт countdown=255 и losBlocked=false
**до** существующего AbortIk. Затем сбрасывает arm/look IK и меняет target при
изменении идентичности. Аргумент command в оригинале не используется; команды,
finished, inControl, move control, fired state, анимация и weaponInfo сохраняются.

Clone создаёт новую задачу с nextCommand=**lastCommand источника**, теми же
координатами, целью, burst length и aimImmediate. Остальное состояние свежее:
lastCommand=-1, нет анимации/weaponInfo, движения/выстрелов/IK, countdown=255.

Сохранено существующее представление UseGunEntity: снимок состояния и id вместо
нативной CEntity-ссылки. Новый Reset использует id для сравнения идентичности,
SetTarget — для смены снимка; автоматическое обнуление CEntity references в ядро
этой задачей не добавлялось. Native oracle исполняет реальные reference chains,
но C++ сравнение доказывает проекцию target identity, не универсальную систему
инвалидации сущностей. Полный native reference lifetime — граница прежнего API.

UseGun уже используется host-кодом `SaBootstrapControls.cpp`,
`SaBootstrapBulletTraces.cpp`, `SaBootstrapDriveBy.cpp` и другими системами оружия.
**Новые Reset/Clone пока вызываются только тестом**: следующие потребители —
переиспользование/копирование gun task в `SaBootstrapControls.cpp` и script task
dispatch в `SaScriptPlayerTasks.cpp`. Этот PR не обещает изменения стрельбы в игре.

## Остальные задачи

UseAtm — настоящая `RunAnim`: type=420, group=0, animId=151, blend=4,
holdLastFrame=false. Clone восстанавливает рецепт, а не изменённые поля/прогресс.
IsInterruptable доступен непосредственно у UseAtm; общий scheduler с этим query
не добавлялся. Деструктор использует существующий RunAnim cleanup.

Turn180 работает с настоящей `AnimBlendAssociation`. Первый ProcessPed без
ассоциации задаёт heading rate multiplier=0, blend(0,136,4), finish callback.
При уже существующей ассоциации rate повторно не обнуляется. Callback ставит
finished и обнуляет anim pointer; следующий ProcessPed восстанавливает rate
(multiplier=1) и возвращает true. Деструктор очищает только finish callback,
без fade и восстановления rate; Clone не переносит parent/progress/anim.
Сервис Blend и ассоциации должны жить дольше задачи/клонов; Blend обязан успешно
вернуть ассоциацию, как требует native вызывающий код.

Новых production вызовов этих трёх задач нет. Будущие потребители: pedestrian
turn reactions через `SaBootstrapPedReactions.cpp`, script/attractor ATM dispatch
через `SaScriptPeds.cpp`, entry/exit ограничения через `SaBootstrapInteriors.cpp`.
Это core-port, игровые пути ещё требуется подключить и проверить в движке.
Новые классы приватны. Используются существующие explicit state/host-service
подходы; нового архитектурного решения или ADR нет.

## Исполняемая проверка

`tools/new_oracle.py` создал модуль `GunTaskLifecycle`, генератор
`tools/prepare_gun_task_lifecycle_oracle.py` с `ExeOracle` и сравнение
`tests/gun_task_lifecycle_comparison.cpp` с `OracleFixture.h`.
Fixture не коммитится. **519 случаев, 0 расхождений**:

- 384 G: null/same/different target, независимые next/last/ignored commands,
  изменённые поля задачи, unsigned burst 0/1/32767/32768/65535, signed shots,
  старые countdown, все комбинации IK queries, сохранение anim/weaponInfo,
  Reset, свежий Clone, тип задачи и ordered IK trace. На границах IK query
  сравниваются уже записанные burst length/shots/countdown/losBlocked.
- 96 T: finished/active/empty состояния, вызовы ProcessPed до/после callback,
  отсутствие повторного blend и повторного обнуления rate, запрет abort,
  свежий Clone и cleanup callback при удалении.
- 32 A: рецепт ATM, Clone после изменения полей/finished/parent, реальные
  animation flags/fade/callback при уничтожении с разными blendAmount/delta.
- 7 U: конструктор, parent, type, ProcessPed и abort на границах int32.

В EXE без подмены выполняются Reset, Clone, конструкторы, AbortIK `0x61DFA0`,
цепочки ссылок `0x571B70`/`0x571A00`, animation callback setters, Turn180 callback,
RestoreHeadingRate `0x5DFD60` и деструкторы. После native gun destructors
проверяются пустые списки ссылок обеих синтетических целей.
Защищённые конструкторы идут по своим US jumps; пропусков push ss/pop ss
не потребовалось — эти пути их не исполняют.

Заменены только allocation `0x61A5A0`, presentation blend `0x4D4610` и существующая
IK presentation граница: IsArmPointing/AbortPointArm/IsLooking/AbortLookAt
(`0x6182B0`, `0x6182F0`, `0x6181A0`, `0x618280`). Сам AbortIK не подменён.
Heading rate сопоставлен с отношением native rate к синтетическому базовому rate.
Пустой callback ядра соответствует default callback EXE.

Все **5 из 5 компилируемых мутаций** пойманы, исходники восстановлены и пересобраны:

| Ошибка | Расхождений |
| --- | ---: |
| Clone берёт nextCommand вместо lastCommand | 330 |
| Reset теряет старший бит burst length | 565 |
| Burst shots сбрасываются после IK query вместо до него | 428 |
| Turn180 не восстанавливает heading rate | 168 |
| Деструктор Turn180 очищает delete вместо finish callback | 36 |

## Не проверено

Unreal не собирался, игра не запускалась; новые host callers не подключались.
Полные inherited RunAnim ProcessPed/abort, реальные ATM/turn clips, IK solver,
animation blend, целевая CEntity-инвалидация ядра и allocation failure не сравнивались.
Существующий UseGun oracle и остальные headless-тесты входят в общий финальный
прогон. Файлы игры/converted content не изменялись.


Финальная проверка Release: сборка 32,84 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 27,21 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
