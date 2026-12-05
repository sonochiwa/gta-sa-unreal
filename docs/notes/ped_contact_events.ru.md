# События контакта пешеходов и входа в машину

## Источник и модель

Issue #232. Almamu/gtasa-pc-matching, `src/Game/Event/Events.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0; исходник прочитан до
переноса, инструкции и результаты проверены по GTA SA 1.0 US.
Используется существующий подход value-owned event summaries из
`PedEventHistory.h`, `PedBasicEvent` и существующий `IsTemporaryPedEvent`.
ADR 0174/0181 описывают reference sources. Новый реестр/планировщик не вводится.

## Перенесено

- PassObject: `0x65DC70` constructor, `0x4B1700` IsValid. Конструктор сохраняет
  byte isPasser и handle педа, сбрасывает base. При ненулевом аргументе-педе
  IsValid проверяет только IsAlive; при null — persistence или timeActive<=0.
  `PedBasicEvent.valid` здесь представляет native persistence byte, не результат IsValid.
- PedCollisionWithPed: `0x4AC990` constructor, `0x4ACAD0` TakesPriorityOver,
  `0x4ACB10` AffectsPed. WithPlayer `0x5FED40` использует тот же payload,
  другой event type (3 вместо 2). Состояния движения сохраняются как signed int16.
- AffectsPed исключает мёртвого/прикреплённого педа, отсутствие второго педа,
  любую сторону в машине, static counter второго >30 и угрозу со стороны второго.
  При moveState<4 нужен второй пед — лидер группы. Dot(normal,forward)>-0.5
  не проходит, равенство и unordered проходят. Порядок x87: z*y-слагаемые
  (normal.z*forward.z + normal.y*forward.y), затем normal.x*forward.x; PC=24.
- Для обоих педов Deal 1202 выбирается перед Greet 1203; совпавшие выбранные
  партнёрские задачи исключают событие. Исключаются active AvoidOtherPed 917
  с той же целью и KillPedOnFoot 1000 с той же целью вместе с FightControl 1019.
  Временное чужое событие уступает безусловно; иначе нужен priority<=60.
- EnteredMyVehicle: `0x4AEB40` type=17, `0x4AEB50` life=0,
  `0x4AEB60` source=entrant, `0x4AEB70` sound=60, `0x4AEC00` AffectsPed,
  `0x4B7170` CloneEditable. Нужен живой пед в совпадающей ненулевой машине
  и ненулевой entrant. Клон сохраняет entrant/vehicle/door, заново создаёт
  editable response (time=0, persistence=false, witnessed=true, task=200, facial=-1).

## Интерфейс с host

Все entity pointers представлены uint32 handles, null=0. Query содержит текущие
состояния объектов, угрозы, группы и задач, которые разрешает host. Нативные
смещения существуют только в oracle; C++ не воспроизводит native layout.
Intrusive CEntity registration/auto-nulling не добавлены: это существующая
value projection, а не новый native event object с собственным реестром ссылок.
Allocation failure Clone представлен optional и явным allocated, как у других
value-owned event clone helpers. Новая ADR для этого не нужна.

Production caller новых helpers пока отсутствует. `PedReactions` / `CarJack`
уже используются игрой, но этот PR не меняет их диспетчер. Будущие consumers:
`Source/SaUnreal/Private/SaBootstrapPedReactions.cpp`,
`SaBootstrapAmbientPeds.cpp`, `SaBootstrapCarJack.cpp`. Нет утверждения,
что после одного этого PR изменилось поведение столкновений в игре.

## Доказательство

`prepare_ped_contact_events_oracle.py`, созданный `new_oracle.py`, выполняет
все 12 entry issue, настоящие конструкторы/деструкторы и CEntity refs.
Поиск задач (681740/681720), GetPedsGroup/IsLeader, IsThreatenedBy, IsAlive,
IsTemporaryEvent и dot product исполняются без подмены. Подменено только
выделение event-pool (4B5570). Синтетические input tasks/events имеют vtable,
читающую заданные поля type/next/priority; оригинальные реализации не заменены.
Настоящие списки ссылок очищаются после уничтожения исходного события и клона.

628 сценариев, 0 расхождений:

- 32 constructor: обе разновидности collision, null/present target, signed
  int16 edges/переполнение входного int32, piece, float bits нормали/позиции;
- 240 PassObject: target, байт 0/1/255, null/live/dead аргумент-пед,
  signed age INT_MIN/-1/0/1/INT_MAX и persistence;
- 72 Entered Affects/свойства: entrant/vehicle, alive/dead, inVehicle,
  null/своя/чужая текущая машина;
- 12 CloneEditable: allocation success/failure, signed door edges, dirty source,
  свежий response клона и неизменный source;
- 45 priority: временные/нетипичные типы, значения ниже/на/выше 60;
- 227 Affects collision: независимые фильтры, граница static counter 30,
  move/group/threat комбинации, все комбинации partner flags, совпадение целей
  avoid/kill/fight, dot threshold, NaN/infinity, округление и произвольные векторы.

Все 5 компилируемых мутаций пойманы: dot в порядке x+y+z (1 расхождение),
Greet перед Deal (3), live PassObject ограничен возрастом (24), Clone наследует
response task (6), AvoidOtherPed блокирует чужую цель (2). Изменения восстановлены.

## Ограничения

Unreal build, gameplay dispatch, физические контакты и реакции на экране не
проверялись. Полная семантика поведения партнёрских/боевых задач не переносится:
здесь проверяются события и чтение состояния дерева. Native CEntity lifetime и
автообнуление portable handles не доказаны; нужны живые согласованные views.
Clone Entered проверен с живыми ненулевыми entrant/vehicle: native constructor
регистрирует их без null guard. Случай клонирования после их удаления не входит
в доказательство. Проверен сигнал allocation failure, не реальное истощение pool.

Повтор: `tools/configure_oracles.ps1`, Release target `ped_contact_events_comparison`,
`ctest -C Release -R ped_contact_events`. Fixture генерируется в ignored build tree.
