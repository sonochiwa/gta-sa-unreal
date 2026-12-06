# EnterCarAsDriverTimed: ограничение времени посадки водителем

Перенесены все девять адресов issue #299 в `EnterCarDriverTimed.h/.cpp`:
`0x63AD70` конструктор, `0x63ADF0 GetTaskType`, `0x63AE00` деструктор,
`0x63AE60 MakeAbortable`, `0x63AED0 CreateNextSubTask`, `0x63AEE0 ControlSubTask`,
`0x63AFF0 StopTimer`, `0x63D780 Clone`, `0x6405B0 CreateFirstSubTask`.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskCar.cpp/.h`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан gta-reversed
(`7beed6d04dc4a113dcce06e096c1d432882896de`). Все целевые инструкции проверены по
собственной GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`; EXE остаётся эталоном.
Конструктор использует переход `0x40A4B9`, который oracle реально исполняет.

## Состояние и lifecycle

State хранит handles parent/child/vehicle, signed int32 maximumTime/moveState,
существующий TaskTimer с uint32 start/interval и отдельный stopped. Handle 0 — отсутствие.
Конструктор обнуляет parent/child/таймер, задаёт RUN=6 и регистрирует vehicle после
инициализации полей. Тип задачи — 713. Деструктор сначала снимает vehicle reference,
потом удаляет текущего child и обнуляет только child. Callback cleanup может заменить
child перед удалением. Next возвращает 0.

Clone выделяет новый parent, после allocation читает source vehicle/maximumTime,
вызывает свежий конструктор, затем читает source moveState ещё раз после возможного
register callback. Timer/parent/child оригинала не копируются. Source и clone storage
должны различаться и переживать callbacks. Host владеет ресурсами и handles;
освобождение parent allocation не является частью его деструктора.

## Таймер и прерывания

MakeAbortable сначала вызывает child MakeAbortable с исходными ped/priority/event.
Результат запоминается. Только при true и priority=1 или 2 проверяется событие:
NULL либо событие вне списка временных приостанавливает таймер. При других приоритетах
GetEventType вообще не вызывается. Это порядок PC EXE; gta-reversed проверяет
событие до switch приоритета. StopTimer требует ненулевой event и проверяет его тип
даже при started=false. Используется существующий IsTemporaryPedEvent в C++ backend;
в native oracle исполняется настоящий CEventHandler::IsTemporaryEvent `0x4BC370`.

Pause при started=true задаёт stopped=true и делает unsigned
`interval -= now - start`, сохраняя start/started. Остаток не ограничивается нулём;
повторная Pause даже уже остановленного таймера снова вычитает прошедшее время.
Clock берётся после child/event callbacks; они могут изменить текущее время.

Control сначала проверяет vehicle: при отсутствии возвращает 0 без возобновления
таймера. У started/stopped таймера start становится текущим now, stopped очищается.
Затем используется исходное unsigned `now >= start + interval`, включая переполнение
суммы. Если таймер не истёк, возвращается текущий child. После истечения вызывается
child MakeAbortable(ped, urgent=1, event=0); только после true читаются ped.inVehicle
и driver текущего vehicle. Callback может поменять child, vehicle и ped flag.
Если ped всё ещё снаружи, а driver отсутствует, выделяется CarSetPedInAsDriver,
после allocation читается vehicle, вызывается constructor с utility=NULL,
после constructor устанавливается warping=true. Иначе возвращается текущий child
после callbacks. State.child назначает внешний scheduler, не factory.

First при maximumTime>=0 записывает start=now, interval=maximumTime, started=true,
сохраняя stopped. Отрицательный maximumTime оставляет прежние поля таймера.
После allocation вызывается EnterCar(vehicle, asDriver=true, остальные три flags=false),
задаётся derived driver variant и только после constructor читается текущий moveState
родителя для child. Backend constructEnterCar/setMoveState обязан сохранить этот порядок.

### Контракт allocation

В отличие от многих соседних задач, все три factory-ветки требуют успешной allocation.
Оригинал после отказа Clone пишет moveState в NULL+0x14, First — в NULL+0x24,
Control — warping byte в NULL+0x18. Это подтверждено тремя отдельными native probes:
allocator возвращает 0, memory-write hook фиксирует адрес и останавливает эмуляцию.
Нулевая страница отображена в Unicorn только ради SEH, поэтому probe не выдаёт эти
записи за корректный возврат метода. В core не добавлена успешная альтернативная
ветка после отказа; сервис allocate должен вернуть существующий объект/handle либо
не продолжать вызов. Нормальные сравнения используют успешные allocations.

Используются явные handles и сервисы со стабильным временем жизни данных (ADR 0202,
`0202-ik-look-at-services.ru.md`), существующий TaskTimer и classifier. Нового
архитектурного решения или намеренных алгоритмических отклонений нет.

## Oracle

`tools/prepare_enter_car_driver_timed_oracle.py` + `tests/enter_car_driver_timed_comparison.cpp`:
2816 случаев, 0 расхождений: 2304 широких (256 на метод), 256 directed event/pause
и 256 deadline/warp. Дополнительно подтверждены три native NULL-write allocation failures.
Сравниваются все parent/clone поля, return handles, live clock, ped.inVehicle,
порядок allocation/references/child abort/event type/deletion, semantic поля детей:
driver EnterCar flags/movement/инициализированные counters и CarSetPedInAsDriver
finished/animation/vehicle/utility/warping/counters. Child storage в профиле обнулён;
неинициализированные padding/старшие flag bits не заявляются как новый перенос.

Кроме целевых тел реально исполняются complex base lifecycle `0x61A3B0`/`0x61A3D0`,
EnterCar constructor `0x63A220` и inline driver variant в First,
CarSetPedInAsDriver constructor `0x6470E0`, simple base constructor `0x61A390`,
IsTemporaryEvent `0x4BC370`. Заменены только task allocation `0x61A5A0`, reference
register/cleanup `0x571B70`/`0x571A00`, synthetic child abort/deletion и virtual
GetEventType. Ни одна целевая функция, classifier или child constructor не заменяется;
инструкции защиты не пропускаются. Layout и offsets находятся только в oracle.

`tools/enter_car_driver_timed_mutations.json`: пойманы 8 из 8 компилируемых поломок:
clamp unsigned remaining time (159 расхождений), инверсия temporary event filter (382),
пропуск urgent priority (296), snapshot ped.inVehicle до child abort (371),
отсутствие warping=true (54), movement до child constructor (95), копирование running
таймера в clone (681), возобновление таймера от нуля вместо текущего now (213).

## Потребитель и границы

Новые API вызываются тестом; production host вызовов нет. Будущий потребитель —
`SaScriptWorld.cpp::EnterCarAsDriver` (opcode 0x05CB) → `SaScriptPeds.cpp`:
player branch уже запускает обычную посадку и явно логирует отсутствие timed warp;
NPC branch идёт к машине и затем помещает ped в seat. Этот PR не меняет эти adapters
и не объявляет ограничение времени работающим в игре.

Не проверялись Unreal build, сцена, анимации и performance. Полное выполнение EnterCar/
CarSetPedInAsDriver, native pools/references, scheduler и engine wiring не переносились.
Child constructor state доказывает factory protocol, не новый полный child task.
MakeAbortable/Control требуют существующий child там, где оригинал его разыменовывает;
StopTimer требует event. Не моделируется исчезновение объектов внутри callbacks.
Game assets и извлечённые таблицы не копируются; fixture остаётся в build.
