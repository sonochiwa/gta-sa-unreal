# Завершение событий воды, интерьера и велосипеда

## Источник и модель

Issue #62. Almamu/gtasa-pc-matching, `src/Game/Event/Events.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0; исходник прочитан до
переноса, инструкции и результаты проверены по GTA SA 1.0 US.
Используются существующие `KnockOffBikeEvent`, `PedBasicEvent`, value-owned
summaries и `WantedRegisterCrime`. ADR 0174/0181 описывают reference sources.
Нового механизма планирования/реестра ссылок нет, отдельная ADR не требуется.

## Перенесено

- InWater: `0x4B1390` type=66, `0x4B13A0` life=0, `0x4B13B0` priority=62,
  `0x4B13D0` AffectsPed, `0x4B7810` Clone. Живой игрок затронут даже при
  активной задаче InWater 268; NPC с такой задачей — нет. Клон сохраняет fraction,
  сбрасывает возраст/persistence. Existing `PedFallEvents.cpp` теперь вызывает
  этот проверенный helper вместо собственной копии выражения; поведение сохранено.
- InteriorUseInfo: `0x4B1640` IsValid, `0x674EE0` type=81, `0x674EF0` life=0,
  `0x674F00` Clone, `0x674F80` AffectsPed=true, `0x674FB0` priority=9.
  Ненулевой аргумент-пед проверяется только на IsAlive; null использует
  persistence/age<=0. Clone сохраняет info/interior handles, signed duration,
  byte instantly, создавая свежий base. `PedBasicEvent.valid` представляет
  native persistence byte, не результат IsValid.
- KnockOffBike: `0x4AFC70` default initialization, `0x4AFDD0` From,
  `0x4B4E80` ReportCriminalEvent. Default constructor обнуляет скалярные поля,
  handles и base, но не два вектора и force flag. In-place Initialize сохраняет
  эти уже имеющиеся значения вместо неявного обнуления.
  From копирует payload/handles/driver/door, оставляет force flag и base назначения.
  Это не обычное присваивание. `forcedPed` — прежняя bool-проекция draggingPed;
  callers поддерживают их согласованность. В существующий payload в конце
  добавлены handles/door/base; прежние производители событий не менялись.
  ReportCrime для жертвы-полицейского и dragging ped type 0/1 добавляет crime 5
  по позиции жертвы и её id, используя существующий WantedRegisterCrime.
- LeaderEnteredCarAsDriver: `0x48E1C0 -> 0x156DC10`, свежий editable response
  и vehicle handle. Protected body выполнен целиком; push ss/pop ss на этом пути
  не встретились, инструкции и helpers не пропускались.

## Где вызывается

InWaterAffectsPed вызывается в обработке группы событий `PedIntelligence` из
`PedFallEvents.cpp`, которую production host использует через PedFall:
`SaBootstrapPedReactions.cpp` / `SaBootstrapGameMode.cpp`. В этой части новый
helper уже лежит на действующем пути ядра. Это рефакторинг с сохранением поведения.
Остальные новые helpers пока вызывает тест. Будущие consumers —
`SaBootstrapInteriors.cpp`, `SaBootstrapKnockOffBike.cpp`, `SaBootstrapPlayerGroup.cpp`.
Этот PR не добавляет dispatch этих событий и не утверждает появление новых реакций в игре.

## Доказательство

`prepare_water_bike_events_oracle.py`, созданный `new_oracle.py`, выполняет
все 15 entry issue. Реальные constructors/destructors, CEntity refs, IsPlayer,
IsAlive, GetActiveTask, FindPlayerWanted, RegisterCrime и AddCrimeToQ работают
на синтетической памяти. Подменено только выделение pool/new (4B5570/4B5620).
Синтетическая input task читает свой заданный type через vtable; оригинальная
реализация под тестом не заменена. Списки ссылок очищены после From/self-copy.

411 сценариев, 0 расхождений:

- 27 water properties/Affects: игроки/NPC, alive/dead, нет задачи/268/другая;
- 12 water clones: allocation success/failure, dirty base, ±0, finite fraction,
  infinity и quiet NaN с payload;
- 96 interior clones/properties: null/present handles, signed duration edges,
  byte instantly 0/1/255, fresh base, allocation success/failure;
- 60 interior validity: null/live/dead пед, signed age edges и persistence;
- 2 leader constructors: null/present vehicle, свежие editable fields;
- 2 default bike constructors: заранее заполненная unowned pool memory,
  оба force flags, сохранённые векторы и очищенные скалярные поля;
- 32 From: независимый destination и self-copy, несовпадающие force flags,
  signed time edges, byte direction/type/door, payload и target identities;
- 180 crime reports: dragging ped/null, player/nonplayer types, victim types,
  placement/matrix position, empty/duplicate/full wanted queue. Сравниваются
  все поля всех 16 записей, включая float bits, время, id и flags.

Пойманы 5/5 компилируемых мутаций: игрок подавлен InWater task (3 расхождения),
water Clone наследует base (12), From копирует чужой force flag (8), crime
идёт против не-полицейского (72), interior Clone теряет duration (36).
Все изменения после мутаций восстановлены.

## Ограничения

Unreal build, кадры, gameplay dispatch новых interior/bike/leader helpers и
конечные реакции не проверены. Wanted проверен до очереди, не до звёзд/полиции/аудио.
Values содержат handles с null=0; intrusive reference lifetime и автообнуление
при удалении сущности в C++ не воспроизводятся и не заявлены. Нужны живые
согласованные resolved inputs. Native From проверен для свежего destination
без старых registered references и для self-copy; перезапись чужих старых
native references вне доказательства. Constructor — только unowned pool memory,
не разрушение живого объекта. Unwritten padding и верхние биты flags не моделируются.
Water clone с signaling NaN и реальное исчерпание allocator не проверены;
allocation failure явно покрыт. Полный цикл физики/утопления/сброса с велосипеда
этот oracle не выполняет; существующие behavior tests проверяются общим CTest.

Повтор: `tools/configure_oracles.ps1`, Release target `water_bike_events_comparison`,
`ctest -C Release -R water_bike_events`. Fixture остаётся в ignored build tree.
