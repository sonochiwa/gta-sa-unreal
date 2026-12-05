# BuildingCollision, CarUpsideDown, ChatPartner и CopCarBeingStolen

## Источник и модель

Issue #252. Almamu/gtasa-pc-matching, `src/Game/Event/Events.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0; исходник прочитан до
переноса, инструкции и результаты проверены по GTA SA 1.0 US.
Использован существующий подход value-owned event summaries из `PedEventHistory.h`,
`PedBasicEvent` и local normalization pattern из `CarHitsPed.cpp` с точным
unordered branch оригинала. ADR 0174/0181 описывают использование reference
sources. Новый реестр/планировщик не вводится, отдельная ADR не требуется.

## Перенесено

- BuildingCollision: `0x4ACF00` constructor, `0x4AD070` AffectsPed,
  `0x4AD1E0` IsHeadOnCollision, `0x4B3120` CanTreatBuildingAsObject.
  MoveState — signed int16. Игрок, мёртвый пед, moveState=1, прикрепление,
  активный Climb 267 и текущее GunAimedAt 31 исключаются.
  Normal.z>0.707 исключается у обычного здания. После flatten z=0 и Normalise
  dot> -0.422 исключается; для того же здания в событиях 6/60 нужен dot<=-0.5.
  HeadOn использует строго -dot>0.866. Нулевой normal получает x=1; NaN идёт
  по normalise branch, как в native FCMP/TEST (не заменён на zero-vector fallback).
  Inlined dot складывает y+z, затем x; normalization складывает x²+y², затем z².
- CanTreatBuildingAsObject возвращает true для временного здания, иначе
  dx=abs(max.x-min.x), dy=abs(max.y-min.y), dz=max.z-min.z. dz намеренно без abs.
  Нужны dz<2 и хотя бы одна ширина<6, либо обе ширины<6 при любой высоте.
  Границы 2/6 строгие. Размеры берутся из локального ColModel, без world transform.
- CarUpsideDown: `0x4B1CC0` constructor, `0x4B1DB0` AffectsPed.
  Фильтр читает текущую машину педа, не vehicle из события. Игрок, выключенный
  getOut flag, ped не в машине, mission ped без машины/на boat type 5,
  bike type 2 и quad type 9 исключаются; затем проверяется IsAlive.
  Саму ориентацию машины этот фильтр не измеряет.
- ChatPartner: `0x4AECD0` constructor, `0x4AED30` type=19,
  `0x4AED40` life=0, `0x4AED50` priority=5, `0x4AEDC0` AffectsPed,
  `0x4B7210` Clone. Нужен живой пед и ненулевой partner. Clone сохраняет
  leader/partner, сбрасывает возраст/persistence; allocation failure явный optional.
- CopCarBeingStolen: `0x4B1740` constructor, `0x4B1860` AffectsPed.
  Нужны criminal/vehicle, оба педа живы, ped type 6, совпадение текущей машины
  с машиной события и inVehicle flag.

## Данные и consumer

События — значения, uint32 handles с null=0. Host предоставляет согласованные
живые resolved views; native pointers/layout существуют только в Python oracle.
`PedBasicEvent.valid` представляет native persistence byte.

Новых production callers пока нет. Будущие consumers —
`Source/SaUnreal/Private/SaBootstrapPedReactions.cpp`, `SaBootstrapAmbientPeds.cpp`
для collision/chat dispatch, `SaBootstrapCarJack.cpp` для cop-car event.
Это порт фильтров/данных в ядро, не законченные реакции или их подключение к игре.

## Доказательство

`prepare_building_car_events_oracle.py`, созданный `new_oracle.py`, выполняет все
14 entry issue. Реальные constructors, normalization, model-bound reads,
GetCurrentEventType/GetCurrentEvent, FindActiveTaskByType, IsAlive/IsPlayer и
CEntity refs работают на синтетической памяти. Подменено только выделение event
pool 4B5570. Синтетические input events/tasks читают заданные type/next через
vtable; оригинальные реализации под тестом не заменены.

2001 сценарий, 0 расхождений:

- 18 building constructors: null/present building, signed int16 narrowing,
  piece и float bits импульса/normal/position;
- 257 building predicates: независимые фильтры, z=0.707, точные пороги dot,
  равенство/чужая цель текущего события, zero/signed zero, quiet NaN, случайные векторы;
- 280 object-size queries: temporary, dx/dy по обе стороны 6, dz по обе стороны 2,
  отрицательные размеры и отсутствие abs у dz;
- 774 upside-down: игроки/NPC, alive/dead, flags, mission/обычный, car/bike/boat/quad,
  событие с null/другой машиной; отдельно безопасный mission-null путь;
- 24 chat: leader/partner, alive/dead, fresh clone, dirty source неизменен,
  allocation success/failure;
- 648 cop-car: обе ссылки, оба alive/dead, ped type, inVehicle и identity машины.

Пойманы 5/5 компилируемых мутаций: перепутана цель building history (12 расхождений),
HeadOn >= вместо > (10), abs у dz (13), mission boat проходит upside-down (4),
chat Clone наследует age/persistence (24). Все изменения восстановлены.

## Ограничения и native bug

Деструктор CarUpsideDown 0x4B1D50 не входит в issue: оригинал ошибочно вызывает
RegisterReference вместо CleanUpOldReference. Он не переносился и не исполняется
oracle. После измерения конструктор/фильтр harness явно очищает свою тестовую
ссылку, чтобы не оставлять её в памяти следующего сценария; это cleanup harness,
не исправленный native destructor. Остальные перечисленные деструкторы работают
в oracle. В C++ values вообще не владеют intrusive references: lifecycle и
автообнуление handles при удалении сущности не заявлены.

При разрешённых flags у non-mission педа native безусловно разыменовывает текущую
машину: нужен ненулевой currentVehicle. Mission-null ветка проверена; invalid
non-mission null input не входит в домен. Численный oracle использует обычные
ограниченные векторы, ±0 и выбранные quiet NaNs. Полный extended-exponent диапазон
x87, overflow/underflow normalization и signaling NaNs не доказаны.
Unreal build, кадры, gameplay dispatch, физические контакты и реакции не проверены.
Allocation failure Clone покрыт, реальное исчерпание event pool — нет.

Повтор: `tools/configure_oracles.ps1`, Release target `building_car_events_comparison`,
`ctest -C Release -R building_car_events`. Fixture остаётся в ignored build tree.
