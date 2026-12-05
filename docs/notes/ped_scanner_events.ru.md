# События оживления, восприятия паники и управление сканером

Задача #68: дополнены value-owned события по образцу `PedEventHistory`, конструкторы
восприятия и управление сканером. Новый модуль — `PedScannerEvents.h/.cpp`.
Нового вызова из Unreal нет: будущий потребитель — обработка событий фоновых педов в
`Source/SaUnreal/Private/SaBootstrapAmbientPeds.cpp`; таймер автомобиля использует уже
существующий `VehiclePotentialCollisionScanner` из `PedWalkRoundCar`.

## Источник и адреса

Адаптировано из [Almamu/gtasa-pc-matching](https://github.com/Almamu/gtasa-pc-matching),
`src/Game/Event/Events.cpp/.h` и `src/Game/Peds/PedIntelligence.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0. Сверено с инструкциями
`gta_sa.exe` 1.0 US, SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

| Адрес | Перенос |
| --- | --- |
| `0x4AEC70` Revived GetEventType | 18 |
| `0x4AEC80` GetLifeTime | 0 |
| `0x4AEC90` GetEventPriority | 74 |
| `0x4AECB0` AffectsPed | Не миссионный (createdBy != 2), не живой |
| `0x4B71E0` Clone | Новые timeActive/valid, не копия источника; null при отказе выделения |
| `0x5FFF90` Clear из backlog | Очистка 10 результатов аттракторов, подробнее ниже |
| `0x6053D0` ScanForEventsNow | Только тип 0, reset таймера и dispatch автомобильного сканера |
| `0x5FEF40` ScriptedAttractor Constructor | Свежий editable response, effect/entity, forceUse = false |
| `0x5FF380` SeenCop Constructor1 | Свежий editable response и acquaintance |
| `0x4B2080` SeenPanickedPed Constructor | Свежий editable response и panickedPed |
| `0x4B53C0` AffectsPed | Не игрок, другая существующая цель, её текущее событие с источником, расстояние < 10 м |

Оживление не ограничивается NPC: проверяются createdBy и IsAlive, не IsPlayer.
Дальность паники трёхмерная: `(dx² + dy²) + dz² < 100`, без включения границы.
Alive/IsPlayer и сведения о текущем событии передаются как явные результаты запросов мира;
новый модуль не заменяет весь PedIntelligence или обработчик событий.

Editable response начинает с timeActive = 0, valid = false, witnessedFirstHand = true,
task = 200, facialTask = −1. Идентичность сущности хранится существующим `PedThreat` для
педов и uint32 handle для произвольной сущности аттрактора; effect также host handle.
Нативные указатели, vtable и CReferences не переносятся в core. Владелец мира разрешает
handles перед построением запроса. Для SeenCop/SeenPanicked допустимы только ped/none.
Автоматическое обнуление native-поля при удалении сущности в эти value DTO не добавлялось;
новый oracle сравнивает конструкторы для живой либо отсутствующей цели, не её удаление.

## Граница Clear и принудительного сканирования

Название в backlog — `CEventScanner::Clear`, но инструкции `0x5FFF90` работают с layout
вложенного CAttractorScanner: entity[10], effect[10], minimumDistanceSquared[10]. Поэтому
публичная функция принимает только `AttractorScanResults`. Она обнуляет identities, ставит
25 для обычных очередей и квадрат searchDistance (по умолчанию 15) для индексов 4 и 7.
Activation, timer и previous effect/entity не затрагиваются; oracle отдельно проверяет
неизменность native-префикса. Нельзя трактовать этот адрес как memset всего EventScanner.

ScanForEventsNow действует только для scanType == 0. При уже начатом таймере ставит
start = now и interval = UINT32_MAX, затем вызывает vehicle scanner с лимитом 16. Для
остальных типов не делает ничего. Поведение Due переиспользовано, включая unsigned wrap:
например, при now == 0 установка interval = −1 сама по себе не гарантирует немедленный scan.
Callback обязателен для типа 0 и получает тот же объект таймера. Это явная граница
диспетчеризации: caller предоставляет текущего педа, nearby vehicles и доставку событий,
а не подставляет заранее вычисленный результат новой функции.

## Доказательство

`prepare_ped_scanner_events_oracle.py` + `ped_scanner_events_comparison.cpp`: 698 случаев,
0 расхождений: 32 оживления/clone, 10 конструкторов, 393 panic query, 7 clear и 256 scan.
Покрыты отказ event-pool allocation, грязный источник Clone, миссионные/обычные педы,
отсутствие источника/текущего события, self/player/none, обе формы native-позиции (матрица
или placement), точки до/на/после 10 м, 3D-дальность, NaN/inf, очистка обоих специальных
индексов и границы uint32 таймера. Fixture находится только в build tree.

Все 11 перечисленных функций исполняются целиком. В native также работают настоящие
конструкторы/деструкторы баз событий, CReferences, CPed::IsAlive/IsPlayer, CEventHistory::
GetCurrentEvent и виртуальный GetSourceEntity настоящего SeenPanicked события-источника.
Сервисом заменено только выделение из event pool (`0x4B5570`). Игровые функции не подменены.

Scan выполняет настоящую `0x603720` с пустой активной primary-задачей, до её штатного раннего
выхода. Наблюдаются вход, лимит 16, таймер и достижение lookup. В portable callback теста
тот же путь выражен через существующую Due. Геометрия с живой машиной, новые события
столкновения и доставка в EventGroup этим oracle не доказываются; dispatch требует
соответствующего caller-адаптера. Native reference-pool layout не сравнивается с value DTO.
Новый host-код, реакция NPC в игре и Unreal не проверялись.

Пойманы 5 из 5 компилируемых намеренных ошибок:

- Clone оживления копирует старое состояние события: 24 расхождения;
- panic игнорирует отсутствие source entity: 8;
- дальность включает ровно 10 метров: 2;
- Clear выбирает неправильную дальнюю очередь: 14;
- положительные неподдерживаемые scanType запускают сканер: 674.

Общий Release/CTest и public audit приведены в PR. Алгоритмических отклонений не введено;
использованы существующие value-event, explicit-query и callback patterns ядра. Нового
архитектурного решения нет; полного автономного event scheduler модуль не заявляет.
