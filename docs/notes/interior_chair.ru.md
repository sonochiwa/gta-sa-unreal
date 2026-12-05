# Посадка в кресло интерьера (#259)

## Перенос

Приватная `jumptask::InteriorChair` наследует существующую `Simple` и использует
настоящие `AnimBlendAssociation`, `TaskTimer`, `CrtRandom`, математику матриц и углов.
Перенесены все семь функций issue:

| GTA SA 1.0 US | Функция |
| --- | --- |
| `0x675C30` | Конструктор |
| `0x675C80` | GetTaskType: 1407 |
| `0x675C90` | Деструктор с очисткой delete callback |
| `0x675CF0` | Clone (в backlog ошибочно назван вторым конструктором) |
| `0x675D60` | MakeAbortable |
| `0x675DD0` | FinishAnimCB |
| `0x676D30` | ProcessPed |

Источник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskInterior.cpp` и `.h`. Исполняемая спецификация — EXE 1.0 US
(`237dcd1b…e0e059`); порядок операций проверен по дизассемблеру.

## Поведение и входы

Посадка использует группу 84 и анимации in=343, out=344, loop=345. Обычная
посадка начинает in с blend 4; instant сразу запускает loop с blend 1000.
Неотрицательная duration начинает таймер при старте loop; отрицательная не
перезаписывает существующий таймер. Clone сохраняет только duration, info и
instant; parent, анимация, previousAnim, таймер и флаги получают начальные значения.

Deferred abort устанавливает aborting и возвращает false. Immediate abort
останавливает look-at, даёт текущей анимации delta=-1000, очищает её delete callback
и указатель; finished при этом не устанавливается. Deferred abort во время loop
запускает out, во время in меняет delta на -8, во время out задаёт speed=3.
Завершение out или in во время abort ставит finished; callback сохраняет signed
16-битный animId и обнуляет указатель. Finished-задача завершается лишь после
исчезновения out из clump.

Поправка позиции при loop/out использует прежнюю матрицу и chairOffset, сохраняя
исходный world Z. При loop heading разворачивается на pi, нормализуется, обновляет
current/desired heading и оси матрицы. Во время in вычисляются локальные x/y
извлеченного движения к info.position с шагом min(length,0.02), а desired heading
берётся из info.direction. Сохранены порядок сумм квадратов z/y/x, PC=24, различие
промежуточных float stores x и y/z и порядок dot products. Нулевая длина не получает
безопасного fallback: NaN извлеченного движения оригинала также сохраняется.

В loop при отсутствии look-at делается RNG-бросок [0,1000); только результат
строго >980 запрашивает ближайшую свободную type-0 точку своего интерьера в 10 м.
При найденной точке ещё один бросок выбирает длительность [10000,20000), после
чего вызывается look-at. В остальных анимациях активный look-at останавливается.

`InteriorChairServices` предоставляет animation/world queries и presentation
границы. Поиск группы и ближайшей точки остаётся обязанностью world backend;
сама задача сохраняет порядок запроса и RNG, не реализует менеджер интерьеров.
ChairInfo — стабильные host-данные, chairOffset — текущие данные мира; сервис,
RNG, info и ассоциации должны жить дольше задачи/клонов. Blend обязан вернуть
живую ассоциацию, как в native caller. Копирование и перемещение запрещены.
Существующий explicit state/service подход не требует нового ADR.

## Потребитель

Нового production вызова пока нет. Будущий потребитель — интерьерные NPC через
`SaBootstrapInteriors.cpp` и script/task dispatch в `SaScriptPeds.cpp`: требуется
адаптер ChairInfo, animation/world queries и запуск задачи на выбранном кресле.
Здесь перенесена задача ядра; видимая посадка NPC в игре не объявляется готовой.

## Исполняемая проверка

`tools/new_oracle.py` создал модуль `InteriorChair`, генератор
`tools/prepare_interior_chair_oracle.py` (`ExeOracle`) и сравнение
`tests/interior_chair_comparison.cpp` (`OracleFixture.h`).
**384 сценария, 0 расхождений**, по два ProcessPed с промежуточными callback и
abort, затем Clone и деструкторы. Сравниваются все инициализируемые поля задачи,
таймер, animation id/delta/speed/callback type/function/data, move state, current/
desired heading, extracted movement, вся матрица/позиция, RNG state и ordered trace.

Сценарии включают загруженные/незагруженные анимации, все три клипа, отсутствие
клипа, разные previousAnim и флаги, instant, duration -1/0/1 и int32-границы,
остановленный таймер, wrap времени uint32, callback до abort, разные приоритеты,
ненулевую/нулевую/малую дистанцию посадки и ненулевые z-компоненты осей.
RNG seeds специально включают первый бросок ровно 980 и больше 980.
Мир содержит отсутствие группы, пустую группу или группу с одной доступной точкой.

Без подмены выполняются native animation lookup `0x4D68B0`, AreAnimsLoaded
`0x5980F0` с настоящим поиском блока `int_house`, SetMoveState, callback setters,
TaskTimer `0x420E30`, CRT rand/RandomInRange `0x821B1E`/`0x407180`, математика
матриц/углов/позиции, GetPedsInteriorGroup `0x598240`, FindClosestInteriorInfo
`0x594A50` и interior containment `0x5913E0` на синтетических объектах.
World helper queries не подменены: C++ service в тесте отвечает из того же
простого синтетического мира; полная реализация world backend этим не доказывается.

Подменены allocation `0x61A5A0`, presentation blend `0x4D4610`, IK presentation
IsLooking/AbortLookAt/LookAt, CRT thread storage `0x827B3D` и C-locale ASCII
`_stricmp` (`0x8229B6`, native путь требует Windows locale). Сам rand не подменён.
Наблюдающие hooks лишь записывают вызовы loaded/group/association queries.
Default callback представлен принятой в ядре пустой функцией; player desired
heading зеркалирует ped-поле, как в других core-задачах.

Все **6 из 6 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Не начинать таймер при duration=0 | 47 |
| Обнулить world Z при поправке позиции | 260 |
| Не завершать in при abort callback | 119 |
| Очищать finish вместо delete callback в деструкторе | 146 |
| Игнорировать вертикальное расстояние при alignment | 60 |
| Принимать RNG roll ровно 980 | 66 |

Исходник после мутаций восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся. Реальные
клипы/позы, animation blend, IK solver, полный world backend с несколькими
интерьерами/точками, allocation failure, NaN/Inf входные координаты и полный
scheduler не сравнивались. Нулевая дистанция с получаемым NaN движения проверена.
Файлы игры/converted content не изменялись, fixture остаётся в build.

Финальная проверка Release: сборка 20,09 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 27,77 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
