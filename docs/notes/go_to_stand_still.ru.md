# Подход к точке и остановка

Issue #234, `CTaskComplexGoToPointAndStandStill`: `GoToStandStill.h/.cpp`.
Перенесены все восемь функций issue и SelectMoveState. Последний уже
переиспользован в production `PlayerGroup.cpp`, вместо дублирования формулы.

## Источник и адреса

Первым прочитан `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskGoTo.cpp` и `TaskGoTo.h` (GPL-3.0). Затем — собственная
GTA SA 1.0 US (SHA-256 `237dcd1b…e0e059`) и `gta-reversed`, revision
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskTypes/TaskComplexGoToPointAndStandStill.cpp`.
Действуют ADR 0001/0002/0006/0072/0174/0181.

| Адрес | Функция | Перенос |
| --- | --- | --- |
| 0x46FE60 | SetTarget / GoToPoint | сравнение/обновление цели и флага new-target |
| 0x668120 | Constructor | move/flags, SetTarget, exact-stop clamp |
| 0x668230 | GetTaskType | 903 |
| 0x6682D0 | CreateSubTask | LeaveCar, GoTo, StandStill, Pause, Finished |
| 0x668570 | ControlSubTask | abort при новой цели, обновление темпа движения |
| 0x66CEA0 | Clone | новый constructor, без текущего child/tracking/success |
| 0x66DBA0 | CreateNextSubTask | LeaveCar → GoTo/Finished; GoTo → Stand; Stand → Finished |
| 0x66DC40 | CreateFirstSubTask | снимает new-target и выбирает LeaveCar/GoTo |
| 0x668250 | SelectMoveState | общий выбор walk/run/sprint по XY |

Нативная поддержка oracle: 0x61A3B0 base constructor; 0x509760 сравнение
векторов; 0x667CD0 SimpleGoToPoint constructor с 0x61A390;
0x62F310 StandStill constructor; 0x48E750 Pause constructor
(перемещённый 0x1562630); 0x63B8C0 LeaveCar constructor;
0x40FE60 vector subtraction и 0x40FDB0 vector dot product (Z, Y, X).

## Состояние и PC-поведение

Parent flags: 1 overshoot, 2 stop-exactly, 4 new-target, 8 tracking,
16 successful. SetTarget принимает force как весь ненулевой байт; ctor
читает только младшие биты overshoot/exact. Ctor сохраняет старые flags
по маске 0xE4, сбрасывает child/tracking/success и вызывает SetTarget.
При exact overshoot снимается, radius поднимается хотя бы до 0.5 для
move ≤ 4 или 1 для move > 4, slowDownDistance становится нулём.

В PC SetTarget сравнивает старый radius с самим собой, не с аргументом.
Поэтому изменение только radius при той же точке/slowDownDistance и force=0
может не примениться; старый NaN radius, напротив, заставляет обновление.
Это не исправлено на сравнение с новым параметром. Constructor использует
тот же тест, в том числе старые target/radius/slowDownDistance из pool cell.
В порте они заданы явными полями typed Task до Construct: чтения
неинициализированной C++ памяти нет. Default Task описывает нулевую ячейку,
а oracle варьирует прежние значения. Construct используется для свежей
ячейки без владения старым child. Clone заполняет отдельную свежую ячейку.

Первый child — LeaveCar, если ped ещё в машине, иначе GoTo; new-target
снимается до выделения. LeaveCar получает текущую машину, 0/0, true/false.
GoTo получает исходный move state, точку, radius, false/overshoot. Tracking
ставит child bit 0x10 (don't-complete-this-frame), не overshoot bit 0x08.
Run 6 выбирает walk/run с радиусами slowDownDistance / 100000000;
sprint 7 — walk/run/sprint с радиусами slowDownDistance / 10. У границ
сравнения строгие. Другие move state не заменяются выбором темпа.

После LeaveCar task заканчивается, если ped остался в машине, иначе идёт
GoTo. После GoTo child success bit 0x04 переносится в parent bit 0x10,
затем создаётся StandStill. Обычный Stand — 1 ms, false/false, blend 8.
Exact-stop при GoTo child: Stand 2000 ms, false/true, blend из
`dot(target-position, forward)`. Dot считается **(z-product + y-product) +
x-product**. Если extractedVelocityY < 0.01, blend 8. Иначе при dot > 0.01:
`50 / ((dot / (extractedVelocityY * 0.5) - 1) * timeStep)`, с верхним пределом
16; при dot ≤ 0.01 — 16. Нижнего clamp нет. Pause — 1 ms.

При new-target Control делает urgent abort (priority 1, null event).
Отказ сохраняет child и new-target. При согласии заново вызывается First.
Без новой цели Control меняет tempo только у GoTo child. Parent не
присваивает себе возвращённый child: это делает TaskManager.

Есть нативные предусловия: Next/Control требуют child; exact-stop math —
матрицу ped; после выделения GoTo tracking или move 6/7 немедленно читают/
пишут child, поэтому отказ выделения в этих ветках не является корректным
состоянием EXE. Oracle не скрывает null dereference: там allocation успешен;
отказы покрыты у остальных веток и Clone. Порте не добавлен скрытый ранний
return, меняющий это поведение. Handles — int32 с −1 для null, адресов x86
и offsets в core нет. World отдаёт typed GoToState для child-полей, которые
parent реально читает/меняет; остальной child runtime остаётся у TaskManager.

## Потребитель

`GangFollowerSeekStep` в `PlayerGroup.cpp` теперь вызывает общий SelectMoveState.
Этот путь уже вызывается `ASaBootstrapGameMode::StepPlayerGroupFollower` в
`SaBootstrapPlayerGroup.cpp`. Имеющийся PlayerGroup oracle входит в полный
headless прогон и проверяет production-путь после замены формулы.

Полная новая parent state machine пока вызывается тестами. Для неё нужны
World adapter и TaskManager dispatch в NPC/скриптовом движении; предполагаемые
потребители — `StepPlayerGroupFollower` и текущие GoTo-запросы
`ScriptPedTasks`. Это не означает подключения всей задачи в Unreal.
Engine не собирался/не запускался; новый runtime movement/stop не наблюдался.

## Проверка

`prepare_go_to_stand_still_oracle.py` + `go_to_stand_still_comparison.cpp`:
9216 случаев, 0 расхождений; только синтетические данные, x87 PC=24.

| Набор | Случаи | Покрытие |
| --- | ---: | --- |
| C | 1024 | ctor, prior pool cell, bit widths, exact clamp |
| T | 1024 | SetTarget, radius-only change, force, NaN |
| K | 512 | Clone, fresh state, allocation failure |
| Q | 2048 | каждый вид child, exact-stop math, allocation failure |
| F | 512 | First, vehicle flag, new-target ordering |
| N | 1024 | Next, success bit, vehicle/stop transitions |
| P | 2048 | retarget abort acceptance/refusal, update tempo |
| M | 1024 | прямой SelectMoveState, соседние биты границ 5/10 |

Полностью исполняются все target entry points, SelectMoveState, vector math
и child constructors. Constructors наблюдаются hook-ами для настоящих
аргументов, но не заменяются. Host boundaries: 0x61A5A0 allocation;
0x571B70/0x571A00 reference management; virtual child type/abort.
Пропусков защиты нет. Сравниваются все parent поля/байт flags, оба GoToState
(move, target, radius, flags), constructor args и порядок/состояние при
сервисах. Есть int32 extrema move state, все raw flags, неканонические
bool bytes, matrix/no-matrix позиции, quiet NaN, signed zero, finite float32,
extracted speed около 0.01, timeStep 0, success/tracking/overshoot combinations.
Внутреннее состояние иных child и полное исполнение GoTo/LeaveCar/Stand/Pause
не заявляются доказанными этим parent-oracle.

`go_to_stand_still_mutations.json`: 8/8 компилируемых поломок обнаружены:
исправление self-radius теста (673 несовпадения); running minimum для walk
clamp (35); весь overshoot byte как bool (175); walk при равной границе (69);
blend 16 вместо 8 ниже speed threshold (76); неверный tracking bit (448);
неверный success bit (280); перезапуск после отказа abort (7455).

Полная сборка Release и DLL interface check прошли. Итоговый ctest:
483 passed, 0 failed, 0 skipped, 31.83 секунды, включая оба PlayerGroup теста.
Публичный аудит: 0 findings. Unreal,
visual movement/animation, реальные reference lists, engine link и
производительность не проверены. Отклонений от измеренного поведения EXE
в переносе нет; новая архитектурная ADR не требуется.
