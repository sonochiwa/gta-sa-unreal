# Спуск SWAT по канату

Issue #332: `CTaskComplexUseSwatRope` в `SwatRope.h` / `SwatRope.cpp`.
Перенесены все восемь адресов issue, второй constructor без вертолёта и
нескалярный destructor, который вызывает указанный в issue deleting destructor.

## Источник

Сначала прочитан `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskEmergencyServices.cpp` (GPL-3.0). Затем инструкции
собственной GTA SA 1.0 US (SHA-256 `237dcd1b…e0e059`) и
`gta-reversed`, revision `7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskTypes/TaskComplexUseSwatRope.cpp`.
Это точный перенос по существующей архитектуре ADR 0001/0002/0006/0072/0174/0181.

| Адрес | Функция | Поведение |
| --- | --- | --- |
| 0x659470 | Constructor с вертолётом | rope ID, progress = 0, fromHeli, регистрация ссылки |
| 0x659410 | Constructor без вертолёта | progress = 0, fromHeli = false, heli отсутствует |
| 0x659530 | MakeAbortable | приоритет/тип события/здоровье, затем согласие дочерней задачи |
| 0x659620 | CreateSubTask | Abseil, Pause 100000 ms, None, Finished |
| 0x659C30 | Clone | новый начальный task той же rope/heli-ветки; возможен отказ выделения |
| 0x6594D0 | Destructor | снятие heli-ссылки и удаление дочерней задачи |
| 0x65A3C0 | Scalar deleting destructor | destructor; освобождение самой задачи только по bit 0 |
| 0x65A3E0 | CreateNextSubTask | Abseil → Pause; Pause/None → Finished; другие → null |
| 0x65A440 | CreateFirstSubTask | Abseil |
| 0x65A460 | ControlSubTask | состояние вертолёта, земля, координата каната, поворот/скорость/реплика |

## Порядок и условия

`MakeAbortable` разрешает запрос при priority 2 без чтения события. Иначе
в исходном порядке опрашивает виртуальный `GetEventType` для типов
10, 52, 58, 66, 64, 73, 41; затем проверяет **health < 20**, не ≤.
Повторные виртуальные вызовы сохранены. Разрешение самой задачи недостаточно:
дочерняя задача должна согласиться. После её ответа collision включается,
standing снимается, скорость становится (+0, +0, +0); остальные флаги сохранены.
При `Finished` standing не снимается, хотя collision/скорость сбрасываются.

Спуск из вертолёта прерывается urgent-запросом (priority 1, event null),
если ссылка потеряна, mission = 58 или heli health ≤ 0. NaN health не считается
разрушением. Если дочерняя задача отказала, обычный шаг продолжается.

Для Pause/Abseil сцена возвращает землю из копии позиции персонажа. Если
`ped.z - 2 < ground.z`, запрашивается urgent abort и при согласии создаётся
None. При отказе текущая задача сохраняется: progress не увеличивается.
Равенство и NaN идут в ветку каната. Progress увеличивается на
`timeStep * 0.003f` с округлением операций как в x87 PC=24.
При найденном канате позиция заменяется, aiming heading вычисляется как
`timeStep * -0.05f + currentHeading`, только вертикальная скорость становится
−0.03f, запрашивается реплика контекста 177. Если канат не найден, тоже
запрашивается urgent abort; при согласии создаётся None.

В прочитанном gta-reversed health проверяется через ≤ 20, при отказе
прерывания у земли продолжается спуск, а ветка отказа поиска каната не
создаёт None. Перенос следует matching и EXE. Это не опции изменения gameplay.

Первый oracle обнаружил семь расхождений на знаке NaN в двух суммах.
Дополнительные нативные прогоны показали: у двух quiet NaN x87 выбирает
большую значащую часть, при равенстве — положительный знак. Signaling NaN
из памяти уступает уже quiet-аккумулятору после FMUL. Это воспроизведено
в `AddX87`; обычное сложение x64 не гарантирует тот же результат.
Узкие наборы теперь проверяют разные payload/sign и signaling operand.
Координаты из сцены копируются побитово, как в наблюдаемом native SetPosition;
арифметическое quieting не распространяется на простое копирование координат.

## Владение и потребитель

Задача хранит 32-битные handles, а не адреса EXE; отсутствие — −1.
`Construct` вызывается на свежем состоянии, `Destroy` — один раз. Внешний
TaskManager владеет дочерней задачей и исполняет запросы создания. Clone
заполняет отдельное стабильное состояние, не переносит дочернюю задачу и
текущий progress. Зарегистрированная heli-ссылка требует стабильного адреса
Task. Регистрация constructor с heli безусловна; oracle фиксирует вызов
сервиса даже при null-ссылке, не объявляя это корректным входом нативного
менеджера ссылок. Очистка проверяет и fromHeli, и наличие heli.

Для MakeAbortable, Next и Control дочерняя задача уже должна существовать;
для не-immediate MakeAbortable событие должно существовать. Хост отвечает
за эти предусловия так же, как исходный TaskManager. Позиция задаётся одним
полем независимо от наличия матрицы у исходного CPed.

Новый API пока вызывают только тесты. Предполагаемый потребитель —
`ASaBootstrapGameMode::StepPoliceHelis` в `SaBootstrapPoliceHelis.cpp`:
он уже сообщает, что `SendDownSwat` отсутствует. Эта задача нужна созданному
SWAT-персонажу после выдачи rope ID, но не создаёт вертолёт, канат или бойца.
Нужны host-адаптер World, TaskManager/NPC ownership и scene rope manager.
Механика SWAT в игре целиком не заявляется готовой.

## Oracle и границы

`tools/prepare_swat_rope_oracle.py`, `tests/swat_rope_comparison.cpp`:
9107 случаев, 0 расхождений. Fixture — только сгенерированные состояния и
ответы сервисов, без assets/таблиц EXE; x87 control word 0x7F.

| Набор | Случаи | Проверка |
| --- | ---: | --- |
| C | 512 | оба constructors, регистрация/инвалидирование ссылки |
| K | 512 | clone, отказ выделения, сохранение исходной задачи, reset |
| D | 512 | флаг fromHeli, null-ссылка, удаление child, младший бит deleteFlags |
| A | 2048 | приоритеты, событие, health около 20, ответы и side effects child abort |
| Q | 512 | создание каждого subtask/Finished/неизвестного типа |
| F | 256 | первый Abseil, allocation failure |
| N | 512 | переходы дочерних задач |
| P | 4243 | вертолёт/земля/канат, граница 2 m, float32 и 147 NaN-комбинаций |

Сравниваются represented task/ped state, тип и duration созданного child,
аргументы и порядок host service вызовов. У ground/rope ответов проверяются
обе стороны результата, у child abort — последовательность разных ответов
и изменения флагов перед возвратом; у event type есть меняющиеся ответы.
Также сцена может заменить child handle во время запроса: дальнейший abort
получает новый handle, но обычный return сохраняет прежний, как EBP в EXE.
Позиция CPed проверяется с матрицей и без неё. Есть int32 extrema rope ID,
произвольные DWORD-флаги, signed zero, infinity, соседние биты 20/4,
NaN обоих знаков и разных payload, signaling NaN в арифметике и координатах.

Нативно исполняются target entry points и базовые task lifecycle
0x61A390/0x61A3B0/0x61A3D0; constructors Abseil 0x6586A0 с RunAnim 0x61A900,
Pause 0x48E750 (перемещён в 0x1562630), None (inline в CreateSubTask),
GetTaskType созданных children, SetPosition 0x4241C0. Патчированный вход
CreateSubTask и перемещённый constructor Pause исполняются без skips.

Host boundaries: 0x571B70/0x571A00 — reference ownership;
0x61A5A0/0x61A5B0 — allocation/free; virtual child type/abort/delete и
GetEventType — TaskManager/event dispatch; 0x616920 — ground scene query;
0x555E40 — rope scene query; 0x5EFFE0 — speech. Native Pause constructor
наблюдается hook-ом для аргумента duration, но не подменяется.
В порте children представлены запросом типа/duration: полный RunAnim/Pause
runtime, dispatch-политика, списки ссылок, rope interpolation/physics,
FindZCoorForPed и playback речи здесь не реализуются и не сравниваются.

`tools/swat_rope_mutations.json`: 8/8 компилируемых поломок обнаружены:
health ≤ 20; земля с ≤; повторный scene query вместо abort при пропаже
каната; продолжение после отказа у земли; float64 multiply+add для конечных
входов (50 несовпадений, без подмены NaN-пути); очистка чужих ped flags;
проверка всего deleteFlags вместо младшего бита; отрицательный знак при
равных NaN payload (34 несовпадения).

Итоговая сборка Release и DLL interface check прошли. Полный ctest:
483 passed, 0 failed, 0 skipped, 36.17 секунды. Публичный аудит: 0 findings.
Unreal не собирался/не запускался; SWAT dispatch, анимация/звук/канат в игре,
сцены и производительность не проверены. Отклонений от измеренного поведения
перенесённой задачи нет, новая архитектурная ADR не требуется.
