# Задача горящего NPC

Issue #235, `CTaskComplexOnFire`: новый `PedOnFire.h` / `PedOnFire.cpp`.
Перенесены все восемь функций issue. Используются существующие
`FireManager::Extinguish`, `FireDamage` и `ComputeDamageResponse`;
формула урона и алгоритмы огня/брони/здоровья не дублируются.

## Источник и адреса

Первым прочитан `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Task/TaskBasic.cpp`
(GPL-3.0). Затем — собственная GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`, и
`gta-reversed`, revision `7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskTypes/TaskComplexOnFire.cpp`.
Действуют ADR 0001/0002/0006/0072/0174/0181.

| Адрес | Функция | Перенос |
| --- | --- | --- |
| 0x633390 | Constructor | пустой parent, без дочерней задачи |
| 0x6333B0 | GetTaskType | 0xFA |
| 0x6333C0 | Destructor | удаляет дочернюю задачу через TaskManager, очищает handle |
| 0x633470 | CreateSubTask | SmartFleeEntity, Die, Finished/неизвестный → null |
| 0x636E30 | Clone | новая пустая задача, возможен отказ выделения |
| 0x6391B0 | CreateNextSubTask | после SmartFlee/Die → Finished, остальные тоже null |
| 0x6391F0 | CreateFirstSubTask | SmartFleeEntity |
| 0x639200 | ControlSubTask | тушение, прерывание, урон, переход к смерти и credit |

Поддержка: 0x6333D0 ComputeFireDamage; 0x5393F0 Extinguish;
0x4AD3F0/0x4AD420 damage calculator constructor/destructor;
0x4B5AC0 ComputeDamageResponse с 0x4AD430 AccountForPedDamageStats,
0x4AD550 AccountForPedArmour, 0x4AD610 ComputeWillForceDeath,
0x4B3210 ComputeWillKillPed; 0x61A3B0/0x61A3D0 task base lifecycle;
0x65C430 SmartFleeEntity constructor; 0x630040 Die constructor;
0x56E210 FindPlayerPed, 0x56E0D0 FindPlayerVehicle, 0x56D2D0 PedsOnFire.

## Поведение и порядок

Сначала при `physicalFlags & 0x100` и наличии огня вызывается существующий
Extinguish; это происходит и для child, отличного от SmartFlee. Затем
заново читаются child type и fire link. Когда огня больше нет, parent
завершается только если дочерняя задача приняла urgent abort (priority 1,
null event). При отказе возвращается исходный child.
В прочитанном gta-reversed результат этого abort игнорируется: перенос
сохраняет поведение EXE/matching.

При оставшемся огне и разрешении локализации запрашивается боль 0x15A,
probability = 0.1. Ответ на реплику не меняет дальнейшие действия.
Если ped не fireproof (`physicalFlags & 0x80000`), существующий расчёт
получает starter текущего fire, `FireDamage(timeStep, multiplier)`,
WEAPON_FLAMETHROWER 0x25, torso 3, без pain audio калькулятора.
`damageWorld` должен описывать этого персонажа и источник так же, как
для других вызовов `ComputeDamageResponse`; SourceType задаёт хост.

Переход к Die определяется `response.healthZero`, не `forceDeath` и не
прямой проверкой ped.health. Сначала child должен принять urgent abort.
Затем создаётся Die и только после этого регистрируется kill с weapon
**MOLOTOV 0x12**, а не 0x25. Starter читается заново после выделения и
конструирования child; credit регистрируется и при отказе выделения Die.

SmartFlee: target = FindPlayerPed(-1), scream false, distance 1000,
duration 100000 ms, check period/change threshold — значения текущего
контекста World (по умолчанию 1000 ms / 1). Выделение происходит раньше
поиска игрока; при отказе lookup и constructor не вызываются.
Die: Unarmed 0, group 0, anim 15, blend 4, speed 0, остальные flags/direction 0.

Handles — явные int32, −1 означает отсутствие; offsets/адреса EXE только
в oracle. Context ссылается на существующие ped state, fire link, FireManager,
FireWorld и PedDamageWorld. `FireWorld::SetEntityFire` должен обновлять эту
же ссылку персонажа. Родитель не присваивает возвращённый child себе:
назначением и владением занимается TaskManager. Construct — на свежем
состоянии, Destroy — один раз; Next/Control требуют существующего child.
В death-ветке fire должен оставаться доступен до регистрации kill, как
требует и нативный порядок чтения. Списки ссылок и lifetime хостовых задач
не заменяются адресами x86.

## Потребитель

Существующий `FExplosionHost::StepBurningPeds` в `SaBootstrapExplosions.cpp`
уже вызывает FireDamage и применяет урон к NPC, но не исполняет эти task
transitions. Новый API пока вызывают только тесты. Предполагаемая интеграция:
NPC TaskManager создаёт OnFire и исполняет SmartFlee/Die; NPC-ветка текущего
DamagePed заменяется ControlSubTask, иначе урон применится дважды.
PlayerOnFire и пятисекундный таймер игрока — другая задача и здесь не меняются.
Unreal-адаптер, NPC task ownership, flee/death playback и статистика kill
в движке ещё не подключены; весь игровой эффект не заявляется готовым.

## Проверка

`tools/prepare_ped_on_fire_oracle.py` + `tests/ped_on_fire_comparison.cpp`:
6400 случаев, 0 расхождений. Fixture — только сгенерированные состояния,
без игровых assets/таблиц. x87 control word 0x7F.

| Набор | Случаи | Покрытие |
| --- | ---: | --- |
| C / D / K | 256 каждый | reset, child deletion, clone/allocation failure |
| Q | 512 | constructor args обоих child, неизвестный/Finished, allocation failure |
| F | 512 | первый SmartFlee, focus-player link, инвалидирование ссылки child |
| N | 512 | next-переходы по child type |
| P | 4096 | вода/огонь/flags, полный урон здоровью и броне, abort, Die/kill ordering |

Нативно исполняются все target entry points, base lifecycle, оба child
constructors, Extinguish и **полный** ComputeFireDamage/ComputeDamageResponse
с перечисленными выше gameplay-callees. Они не подменены ответом «умер/жив».
Child constructors наблюдаются hook-ами для фактических аргументов,
но не заменяются. PedsOnFire и player lookup исполняются нативно.
Пропусков инструкций защиты нет.

Host boundaries: 0x61A5A0 allocation; 0x571B70/0x571A00 reference management;
virtual child type/abort/delete; 0x4AA3F0 FX kill; 0x5EFFE0 speech;
0x4B9340 RegisterKill (статистика). Проверяются порядок/аргументы, все
представленные поля parent/ped/fire, тип/аргументы созданного child,
очистка fire link, health/armour/last-damage поля. Входы: все fire flag byte
значения в случайной выборке, все 60 fire slots, finite float32 здоровье,
броня, timeStep/multiplier/defend weakness, произвольные physical DWORD,
check period int32 extrema, часы uint32, отказ abort/allocation. Источник
урона в этом новом наборе — object или null, жертва NPC; ped/player источники
и response flags шире проверяются существующим ped_damage oracle.

`tools/ped_on_fire_mutations.json`: 8/8 компилируемых поломок обнаружены:
water bit 0x8000000 вместо 0x100; завершение вопреки отказу abort; scream true
для SmartFlee; invulnerable вместо fireproof; forceDeath вместо healthZero;
weapon 0x25 вместо 0x12 в credit; caching starter до child allocation;
потеря удаления child в destructor. При caching starter — 37 несовпадений:
callback выделения меняет starter, в том числе при allocation failure.

Полная сборка Release и DLL interface check прошли. Итоговый ctest:
483 passed, 0 failed, 0 skipped, 35.16 секунды. Публичный аудит: 0 findings.
Unreal не собирался/не запускался; scene/runtime child behavior, живые
reference lists, flee animation, речь, kill statistics и производительность
в игре не проверены. Отклонений от вычислений/порядка EXE в перенесённой
задаче нет; новая архитектурная ADR не требуется.
