# StayInSamePlace, SetPedAsAutoDriver и Clone ShakeFist

## Источники и поведение

Issue #29. Сначала прочитаны все 13 функций в gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495` (GPL-3.0):
`TaskBasic.{cpp,h}`, `TaskCarAccessories.{cpp,h}`, `TaskSecondary.h`.
Затем прочитаны инструкции своего GTA SA 1.0 US и соответствующие
TaskSimpleSetStayInSamePlace, TaskSimpleSetPedAsAutoDriver, TaskSimpleShakeFist
в gta-reversed `7beed6d04dc4a113dcce06e096c1d432882896de`.

- `0x62F590` конструирует StayInSamePlace с очищенным parent и bool-параметром;
  `0x62F5B0` возвращает тип 204, `0x62F5C0` разрешает abort любого приоритета,
  `0x62F5E0` присваивает ped.bStayInSamePlace и заканчивается за один вызов.
  `0x635BD0` Clone сохраняет bool, но не parent.
- `0x648F40` AutoDriver constructor сохраняет vehicle и регистрирует ссылку,
  `0x648FC0` destructor снимает её, если vehicle ещё существует, не очищая поле.
  `0x64A2F0` Clone конструирует свежую задачу с отдельной регистрацией и без
  parent; отказ выделения возвращает null. `0x648FA0` тип 827,
  `0x648FB0` всегда отказывает в abort, включая immediate.
- `0x649020` выполняет JoinCarWithRoadSystem, затем STATUS_PHYSICS (3),
  MISSION_CRUISE (1), cruiseSpeed=10 и SetEngineOn(true). Сломанный двигатель
  остаётся **выключенным**: TEST второго байта lower flags на 2, JNE к AND
  первого байта vehicle flags на 0xEF. В прочитанном gta-reversed выражение
  инвертировано (`bEngineOn = bEngineBroken != 0`); перенос следует EXE и matching.
  Сохраняются прочие флаги. Process требует живой target: оригинал не проверяет null.
- `0x690BA0` ShakeFist::Type уже возвращал 302; добавлена точная адресная атрибуция.
  `0x6927B0` Clone добавлен в существующий jumptask::ShakeFist: новый default
  объект, parent=null, finished=false, anim=null, без копирования текущей анимации.

## Состояние и потребители

StayInSamePlaceTask получает bool-состояние ped явно. AutoDriver хранит optional
uint32 handles вместо x86 pointers. Стабильное состояние и callback-и регистрации,
очистки, allocation следуют WaitPedOutCarServices и ADR 0202; callback-и выбранной
операции обязательны. Caller владеет выделением, а удаление entity сбрасывает handle.
Нового scheduler, registry, ABI или контракта владения не создавалось.

ProcessAutoDriver использует существующие PathFind, CarAIState, AutoPilot и
VehiclePhysicsState. JoinCarWithRoadSystem не переписан и не заменён callback-ом.
Snapshot CarAIState и изменяемые physics/pilot должны описывать одну target-машину.
pilot.onRails=false — переносимая проекция того же STATUS_PHYSICS, а не новый флаг EXE.

Точный production-потребитель ShakeFist::Type — существующий путь реакций в
SaBootstrapPedReactions и PedReactions/PedCombatTasks. Новый Clone пока вызывают
только тесты. StayInSamePlace и AutoDriver также пока только core: будущие caller-ы —
ScriptShopScripts::TaskStayInSamePlace и будущий task-путь назначения водителя в
traffic/CarDrive. FSaOddJobs::CarWanderRandomly не выдаётся за вызов этой задачи.
Таким образом, issue закрывает перечисленные функции core, а не подключённую
целиком игровую механику. Unreal и игровой scheduler здесь не менялись.

## Oracle и ограничения

Набор создан tools/new_oracle.py; ExeOracle проверяет hash EXE и CW=0x7F,
OracleFixture.h читает fixture. Модуль сам регистрируется через # sa-feature,
CMakeLists.txt не менялся. Единственная подмена — CTask allocator 0x61A5A0.
RegisterReference 0x571B70, CleanUpOldReference 0x571A00, ResolveReferences
0x571A40, base constructor 0x61A390 и JoinCarWithRoadSystem 0x42F5A0 исполняются.
Hooks только наблюдают вызовы. Пустой нативный граф дорог даёт настоящий ранний
выход join, проверяя очистку area/link/count с сохранением 16-битных node indices.
Полный граф с соседями, поиском путей и случайным выбором не доказывается этим набором;
для него уже существует отдельный content-зависимый car_join oracle, здесь не запущенный.

896 случаев: 256 StayInSamePlace, 128 AutoDriver lifecycle, 256 ShakeFist Clone/type,
256 AutoDriver Process. Проверяются fresh parent/runtime, отказ allocation,
исчезновение vehicle, счётчик/порядок ссылок, оба значения bool, крайние abort priority,
engineBroken/on и остальные uint32 flags, все packed status bits, mission/cruise,
сброс маршрута без затирания node index. Bool-параметр имеет допустимые C++ значения
false/true; невалидные представления bool не являются контрактом portable API.
Nothrow allocation временно отказывает только во время Clone в comparison.

Не проверены reference-pool exhaustion/fallback, host wiring новых API,
Unreal compilation, runtime, performance или visuals. Преднамеренных отличий
от измеренного поведения нет. Результаты сборок и мутаций записываются ниже.

## Результаты

Core, DLL-interface check и все headless targets собраны. Собственный oracle:
896 случаев, 0 расхождений. Полный ctest: 396 passed, 4 skipped, 0 failed
из 400 за 65.34 s; пропущены content-зависимые timecycle, plane,
stencil_shadows и occlusion executable comparisons.

Общий mutation_check.py поймал 3/3 компилируемых мутации: наследование parent
в AutoDriver Clone (64 расхождения), включение сломанного двигателя (256),
пропуск road join с сохранением старого маршрута (1761). Код восстановлен
и пересобран перед полным прогоном. Build/test shell использует только
процессный GIT_CONFIG_COUNT=0 для вложенного Git под MSBuild; глобальные
настройки не менялись. Проверенный base — `81116452`.
