# DieInCar, DrownInCar и DoHandSignal

Задача #261: 11 функций трёх задач перенесены в core.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskBasic.cpp/.h`, `TaskGangs.cpp/.h`, GPL-3.0.
Эталон — GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x62FC20` | SimpleDieInCar constructor: SimpleDie(group, anim, 4.0f, 0.0f) |
| `0x62FC60` | GetTaskType: 214 |
| `0x635EF0` | Clone: group/anim сохраняются, runtime death/animation state сбрасывается |
| `0x6398F0` | ProcessPed: делегирует существующему SimpleDie::ProcessPed |
| `0x660880` | DoHandSignal constructor: initialised=0 |
| `0x6608A0` | GetTaskType: 1214 |
| `0x6608B0` | Destructor: собственных ресурсов нет |
| `0x6608C0` | Clone: копирует initialised byte |
| `0x660930` | MakeAbortable: true |
| `0x660940` | ProcessPed: запрос/ожидание вторичной задачи жеста |
| `0x62FF70` | DrownInCar::ProcessPed: dying, убрать in-air, player stats/status, death event |

SimpleDieInCar добавлен в существующий private task hierarchy PedJumpInternal.h,
без второй реализации SimpleDie. Он использует существующие animation callbacks
и обработку смерти PedDeath.cpp. Clone сохраняет только group/anim; изменённые
blendDelta/speed и флаги finished/sent-death-event не переносятся.

DoHandSignal вне экрана сразу завершается. На экране читает secondary slot 4.
Если ещё не initialised и слот пуст, создаёт PlayHandSignalAnim(-1,4.0f),
передаёт manager даже null при allocation failure, затем ставит initialised=1.
Уже стоящий hand-signal (type 426) завершает неинициализированную задачу;
другую задачу просит MakeAbortable(URGENT, null), игнорируя ответ. После
инициализации отсутствие hand-signal завершает задачу, его наличие продолжает
ожидание. Clone сохраняет весь байт initialised, а не нормализует его.

DrownInCar вызывает подготовку CPed::SetPedState(DIE), записывает state 54,
очищает in-air bit 0x200. Дважды независимо получает focus ped. Только для
игрока увеличивает TIMES_DROWNED (170) на 1.0 и ставит машине status 9,
сохранив младшие три entity-type bits. Всегда запрашивает CEventDeath(true)
с текущим временем и force=false, затем возвращает true.

## Контракт и потребитель

Применён существующий подход явного состояния, handles и host services (ADR 0202).
Task/ped handles uint32, 0=null. Host владеет дочерней задачей после SetPartialTask;
менеджер может создавать её subtasks или отклонить её. DoHandSignal не владеет
secondary slot и не удаляет его в destructor. Callbacks не входят повторно
в исходную задачу. Clone(allocationAvailable) принимает исход host pool allocation.

Обязательный PreparePedDying выполняет внешнюю часть SetPedState(DIE): освобождение
held entity и удаление special radar blip, если они присутствуют, до записи
pedState. IncrementTimesDrowned, часы и AddDeathEvent также предоставляются
сервисом; обе проверки FocusPed сохранены. Игрок должен иметь валидную машину.
Порт не копирует native x86 layout/vtable/parent pointer.

Прямого production caller новых методов пока нет. Будущие потребители:
`ASaBootstrapGameMode::StepInCarDeath` (SaBootstrapBodies.cpp), существующий
in-car death path в SaBootstrapTrafficOccupants.cpp, player drowning flow и
диспетчер скриптовых задач в SaScriptPlayerTasks.cpp / SaScriptPeds.cpp.
SimpleDie уже используется на существующем пути смерти пешего педа; это не
доказывает подключение нового SimpleDieInCar. Этот PR не меняет host wiring
и не заявляет завершённую новую видимую механику.

## Проверка

`tools/prepare_in_car_death_hand_signal_oracle.py`,
`tests/in_car_death_hand_signal_comparison.cpp`: **256 сценариев, 0 расхождений**:

- 64 DieInCar: constructor/Clone success/failure, сохранение group/anim,
  сброс изменённых blend/speed/finished/sent flags, finished-animation path,
  in-car delegated ProcessPed, однократное death-event request;
- 64 DrownInCar: player/NPC, произвольные ped flags и vehicle status,
  исходный counter, timestamp, state/bit writes и queued drowned event;
- 128 DoHandSignal: visible/offscreen, initialised 0/1/128/255,
  пустой слот/hand-signal/abortable Say/nonabortable scanner, оба allocation
  outcomes для child и Clone, результаты/состояние/упорядоченные calls.

Подменены только task/event allocation (`0x61A5A0`, `0x4B5570`) и renderer
visibility (`0x534540`). Настоящие task manager Get/SetSecondary/AddSubTasks,
PlayHandSignalAnim/StandStill constructors, virtual type/abort methods,
SetPedState, FindPlayerPed, CStats::IncrementStat и CEventGroup::Add с Death
construction/Clone исполняются без подмены на синтетических объектах.
Наблюдатели лишь записывают вызовы. Trace partial getter фильтрует slot 4:
внутренний IK-slot lookup child scheduler не относится к логике DoHandSignal.

На стороне C++ hand scheduler, stats и event queue представлены test services.
Для существующего SimpleDie используются его outputs: deathEvent и исходный
animId определяют запрос CEventDeath в тестовом адаптере. Реальный host adapter
для новых классов пока не подключён.

Пойманы 5 из 5 компилируемых намеренных ошибок (после проверки отменены):

| Изменение | Расхождений |
| --- | ---: |
| DieInCar Clone копирует изменённые blend/speed | 64 |
| Hand Clone забывает initialised history | 50 |
| После allocation failure hand task остаётся неинициализированной | 3 |
| Vehicle status затирает entity-type bits | 29 |
| NPC drowning увеличивает player statistic | 32 |

Итоги Release build/полного CTest/audit публикуются в PR. Unreal не собирался,
игра не запускалась. Не проверены старт клипа SimpleDie (эта ветка здесь
делегирована существующей реализации), воспроизведение жестов, host death/task
wiring, held entity/radar cleanup с реальными ресурсами. Native fixtures/EXE
в Git не входят.
