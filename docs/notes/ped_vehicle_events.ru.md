# Special, StuckInAir и события машин

## Источник и модель

Issue #53: Almamu/gtasa-pc-matching, `src/Game/Event/Events.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0. Основной источник прочитан
до переноса, результат сравнен с GTA SA 1.0 US. Используются существующие
value-owned события из `PedEventHistory.h`, `VehicleCollisionEvent` из
`PedWalkRoundObject.h` и очередь `WantedRegisterCrime` из `Wanted.h`.
ADR 0174/0181 описывают использование reference sources. Нового контракта
планировщика или реестра ссылок нет; отдельная ADR не требуется.

## Перенесённые функции

- Special: `0x4B1B10` Type=42, `0x4B1B20` LifeTime=0, `0x4B1B30` AffectsPed=true,
  `0x4B1B40` Priority=52; `0x4B7920` CloneEditable создаёт свежие time/valid,
  witnessedFirstHand=true, task=200, facialTask=-1, не копируя ответ источника.
- StuckInAir: `0x4B1490` constructor, `0x4B1580` AffectsPed,
  `0x4B15B0` TakesPriorityOver, `0x4B1600` GetEventPriority. Стоящий пед не
  затронут; любое ненулевое uint16 stuckState проходит. При живой ссылке на педа,
  текущем событии не 93 и очереди >1 приоритет равен 75, иначе 63.
  Чужое событие с priority<74 и type!=93 уступает безусловно; иначе используется >=.
- `0x4B6BC0` VehicleCollision Clone. Переиспользован существующий payload,
  дополненный pieceType, impactPosition, vehicle handle и time/valid.
  Клон сохраняет импульс, normal/position, piece, машину и signed-byte moveState,
  сбрасывает evadeType, walkRoundDirection, timeActive и valid. Возврат null при
  неудаче event allocation представлен optional и явным allocated.
- VehicleDamage: `0x4B1A00` AffectsPed, `0x4B1A70` GetSourceEntity,
  `0x4B1A90` IsCriminalEvent, `0x4B50B0` ReportCriminalEvent.
  Водитель либо пассажир без водителя затрагивается, пассажир с водителем — нет.
  Нужны живой пед, inflictor и совпадение event vehicle с текущей машиной педа.
  Источник для машины с водителем — её водитель, иначе сам inflictor.
  Преступником считается ped type 0/1 или машина, чей driver равен player.
  Сохранено сравнение driver==player даже если оба null: дополнительных проверок
  оригинал не делает. Только жертва type 6 вызывает регистрацию преступления 8.
  Позиция берётся у inflictor, не у возвращённого GetSourceEntity водителя.

## Данные и владение

Новые события — значения без intrusive CEntity references. Нулевой uint32 handle
означает null. Host каждый раз предоставляет актуальный resolved view;
entityType — уже выделенный тип сущности, без остальных битов native flags.
Смещения/EXE pointers используются только в Python oracle. В C++ нет native
layout, хранения указателей в uint32 или обращения к singleton.

Существующий `VehicleCollisionEvent` расширен в конце, старые поля/их значения
не менялись. Clone сбрасывает transient поля вместо обычного копирования value.
Для ReportCrime используются настоящий существующий WantedState/WantedWorld
и WantedRegisterCrime, а не новый callback или заменитель wanted logic.

## Проверка

`prepare_ped_vehicle_events_oracle.py`, созданный `new_oracle.py`, выполняет все
14 entry из issue. Настоящие native constructors/destructors, CEntity refs,
IsAlive, IsPassenger, FindPlayerPed/Wanted, PoliceDontCare, RegisterCrime и
AddCrimeToQ работают на синтетической памяти. Подменено только выделение event
pool (0x4B5570). Не относящееся к порту CEvent реализовано минимальным input-vtable
с методами чтения type/priority; оригинальные методы не патчатся.

986 сценариев, 0 расхождений:

- 2 Special: dirty source и успешное/неуспешное выделение клона;
- 10 affects Stuck: standing и uint16 edges;
- 420 Stuck priority: null/present target, текущие -1/42/93, signed очередь
  -1/0/1/2/INT_MAX, другие type 42/93 и priorities 62/63/64/73/74/75/76;
- 288 VehicleDamage affects: alive/dead, машина/источник, пассажир, водитель,
  свой/чужой/null текущий vehicle;
- 32 VehicleCollision clones: signed-byte moveState, uint16 piece, обе цели,
  обе ветки allocation, свежесть клона и неизменность полей источника;
- 234 source/crime: ped type -1/0/1/2/6, типы сущности, driver/player/null,
  victim type 0/6/7; placement/matrix position; пустая, полная и duplicate очередь.
  Сравниваются все поля всех 16 записей, включая float bits позиции, victim id,
  время и флаги. Native pointers нормализованы в те же host handles.

Пять разных компилируемых мутаций пойманы:
queue>1 заменено на >=1 (40 расхождений); Clone сохранил evadeType (16);
исключён driver из фильтра пассажира (1); GetSourceEntity вернул inflictor
вместо driver (72); снят фильтр victim type 6 (104).
Первая форма source-мутации не компилировалась из-за unused parameter и не
считалась обнаруженной; исправленная компилируемая форма проверена отдельно.
Изменения после мутаций восстановлены.

## В игре и ограничения

Новые функции пока вызываются только тестом. Существующий payload столкновения
уже используется в PedWalkRoundObject/CarHitsPed, а Wanted — в игре, однако
нового пути вызова helper-функций этот PR не добавляет. Будущий host consumer —
`SaBootstrapPedReactions.cpp` / `SaBootstrapAmbientPeds.cpp` для event dispatch и
`SaBootstrapWanted.cpp` для wanted state. Это перенос событий в ядро, не
законченная механика реакции на повреждение машины или восстановления stuck ped.

Не проверялись Unreal build, кадры, gameplay event dispatch и queue consumption.
Нет доказательства native intrusive reference lifecycle / автообнуления handles
при удалении сущности; домен — живые стабильные сущности с согласованным view.
Клоны allocation failure проверены, allocator/реальный event pool exhaustion — нет.
ReportCrime проверен до очереди, не до роста звёзд, полицейских или аудио.
Переносится результат запроса к существующему stuck checker, не сам его алгоритм.

Повтор: `tools/configure_oracles.ps1`, Release target `ped_vehicle_events_comparison`,
`ctest -C Release -R ped_vehicle_events`. Fixture остаётся в ignored build tree.
