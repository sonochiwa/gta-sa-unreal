# Потенциальные препятствия и команды группе

Задача #87: перенесены конструкторы событий потенциального столкновения, событие огня,
команды attack/gather и проверки приоритета/применимости в `PedObstacleEvents.h/.cpp`.
Данные принадлежат значению, по существующему образцу `PedEventHistory`: identities —
uint32 host handles, ноль означает null. Новый модуль не меняет layout или пул оригинала.

## Источник и адреса

Адаптировано из [Almamu/gtasa-pc-matching](https://github.com/Almamu/gtasa-pc-matching),
`src/Game/Event/Events.cpp/.h`, ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
GPL-3.0. Сверено с инструкциями `gta_sa.exe` 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

| Адрес | Перенос |
| --- | --- |
| `0x4B2530` GroupAttack AffectsPedGroup | Лидер-игрок, все участники в одной области, есть слушающий follower |
| `0x5F6340` Attack Constructor | Свежий response, command 0, sourcePed |
| `0x609250` Gather Constructor | Свежий response, command 2, sourcePed |
| `0x4AE1A0` PotentialGetRunOver Constructor | Свежий response и vehicle |
| `0x4AE210` GetEventType | 12 |
| `0x4AE220` GetLifeTime | 0 |
| `0x4AE250` GetLocalSoundLevel | 100 |
| `0x4B6F40` CloneEditable | Новая response и та же машина, не копия старой response |
| `0x4B1E20` PotentialWalkIntoFire Constructor | Координаты, strength, move state, рассчитанный радиус |
| `0x4B6890` AffectsPed | Живой, moveState != 1, активная go-to задача, пересечение пути со сферой |
| `0x4AE5D0` PotentialWalkIntoObject Constructor | Свежий response, object и move state |
| `0x4AE6E0` PotentialWalkIntoPed Constructor | Свежий response, other ped, target и move state |
| `0x4AE950` TakesPriorityOver | Temporary событие либо ownPriority >= otherPriority |
| `0x4AE320` PotentialWalkIntoVehicle Constructor | Свежий response, vehicle и move state |

## Поведение и контракты

Editable response начинает с timeActive = 0, valid = false, witnessedFirstHand = true,
task = 200, facialTask = −1. CloneRunOver сохраняет только исходную машину; результат
отказа event-pool allocation задан явно. Состояние/приоритет остальных событий этой
задачей не добавляется. В PotentialPed native безусловно регистрирует other ped:
вызывающий код обязан передать ненулевой handle существующего педа.

Радиус огня: strength < 1 → 0.7, strength < 2 → 1.0, иначе 1.5; после этого отдельно
прибавляется float 0.35. NaN попадает в последнюю ветку. AffectsPed переиспользует
существующую `pedgeometry::SphereIntersectEdge` (`0x4100E0`), а не приблизительную
проверку расстояния. Результат IsGoToTask и актуальная цель передаются вызывающим кодом.

Команда attack сначала требует лидера-игрока и сравнивает area всех семи followers с
area лидера. Даже если уже есть слушающий участник, другой follower в иной области
отклоняет событие. После этой проверки нужен хотя бы один присутствующий follower без
флага игнорирования команд. Лидер сам не считается follower. Снимок membership должен
соответствовать одному вызову; функция не владеет педами.

Приоритет PotentialWalkIntoPed использует существующий IsTemporaryPedEvent (`0x4BC370`)
и signed int32 сравнение приоритетов. Данные событий и результаты запросов мира явные,
как в существующих event-summary/query API. Нативное автоматическое обнуление указателей
при удалении сущности в value DTO не воспроизводится: владелец мира разрешает handles
перед употреблением. Нового архитектурного решения и алгоритмического отклонения нет.

## Доказательство

`prepare_ped_obstacle_events_oracle.py` + `ped_obstacle_events_comparison.cpp`: 612 случаев,
0 расхождений: 96 конструкторов/clone, 256 событий огня, 256 составов группы и 4 проверки
приоритетов реальных типов событий. Есть null/live identities (кроме other ped), signed
границы move state, грязная response источника Clone, отказ выделения, strength непосредственно
перед/на порогах 1 и 2 и NaN, отсутствующая/не go-to/реальная GoToPoint, живой/мёртвый пед,
разные области и флаги участников. Fixture находится только в build tree.

Все 14 перечисленных входов исполняются целиком. В native также выполняются настоящие
конструкторы/деструкторы событий, CReferences, CPed::IsAlive, GetSimplestActiveTask,
IsGoToTask, установка сферы, IntersectEdge, GetLeader/GetMember, IsPlayer и проверки
приоритета. Для geometry подготовлена настоящая GoToPoint либо StandStill, а для priority
использованы настоящие события RunOver, SeenPanicked, Fire и WalkIntoPed. Нет замен
игровых функций: сервисом заменено только event-pool allocation (`0x4B5570`).

Пойманы 5 компилируемых намеренных ошибок:

- слушающий follower в другой области ошибочно допускается: 11 расхождений;
- команда attack игнорирует отказ слушаться: 8;
- порог strength <= 1 вместо < 1: 32;
- CloneRunOver копирует старую response: 32;
- temporary событие теряет безусловный приоритет: 2.

Первый вариант мутации области не скомпилировался из-за константного false в условии:
он не считается пойманной ошибкой. Вместо него выполнена компилируемая мутация выше.
Общий Release/CTest и public audit приведены в PR.

## Что ещё не подключено

Нового production-вызова нет. Будущие потребители: препятствия в
`Source/SaUnreal/Private/SaBootstrapAmbientPeds.cpp` и команды группы в
`Source/SaUnreal/Private/SaBootstrapPlayerGroup.cpp`. Само событие огня не создаёт задачу
обхода: её диспетчеризация остаётся отдельной интеграцией.

Не проверены EventGroup delivery/реальный scheduler, удаление цели при живом portable
событии, произвольные типы и динамические приоритеты всех событий, исчерпание памяти
вне CloneRunOver, большая область всех float32 геометрии, Unreal и реакция NPC в игре.
Новые конструкторы не заявляют переноса AffectsPed для object/ped/vehicle/run-over:
эти отдельные проверки уже частично есть в соответствующих системах и не входят в #87.
