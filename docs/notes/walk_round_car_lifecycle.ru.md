# WalkRoundCar: lifecycle, route task и dispatch

Issue #141. Основной источник: Almamu/gtasa-pc-matching (GPL-3.0),
`src/Game/Task/TaskCollisionResponse.{cpp,h}`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Также прочитан TaskGoTo.cpp для FollowPointRoute constructor. Имена сверены
с gta-reversed `Tasks/TaskTypes/TaskComplexWalkRoundCar.cpp`, ревизия
`7beed6d04dc4a113dcce06e096c1d432882896de`; поведение проверено по собственной
1.0 US (SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Что дополнено

Используется существующий WalkRoundCar и его PointRoute. Новая параллельная
модель обхода машин не вводится. Добавлены generic parent/child handles,
route availability, stopped timer flag и enter-car start time для lifecycle.
Существующий ambient host продолжает использовать прежний subTask enum.
Vehicle=-1 означает отсутствие согласно уже принятому core контракту;
это не native pointer/null и не меняет валидность host vehicle handle 0.

- `0x654280` GetTaskType возвращает 508.
- `0x654290` SetNewVehicle: cleanup прежней vehicle reference, запись нового
  handle и безусловная регистрация reference. После callbacks присваивается
  signed **4-bit nibble** forceDirection, newVehicle=true и route.count=0.
  Route points, target, going-for-door и route-side bits сохраняются.
  Требуются живой входной vehicle и доступный route, как у native метода.
- `0x6542E0` CreateRouteTask не выделяет ничего при count=0. Иначе allocation
  FollowPointRoute, затем чтение актуальных signed move byte, route и target
  radius. Factory получает mode=0, slowDownDistance=0, mustOvershoot=true,
  useBlending=false, standStillAfterMove=false. Изменение route до/внутри
  allocation не даёт повторной проверки прежнего count. Request хранит live
  reference к route только на время constructor adapter.
- `0x654720` GoingForDoor — going flag && vehicle exists && big-vehicle flag.
  Big flag передаётся host явно, как остальные inputs текущего WalkRoundCar.
- `0x655B00` Clone: task allocation, затем constructor `0x6541B0` по
  перечитанным move/target/vehicle/going/force. Move — signed byte, force —
  signed nibble. Parent/child и timer обнуляются, newVehicle=false,
  enterCarStartTime=-1, новый route пуст. Constructor не пишет cached geometry
  и route-side bits; initializer сохраняет их исходное состояние factory.
  Отказы task allocation и route allocation различаются: второй оставляет
  валидный task с routeStoragePresent=false.
- `0x656B00` destructor: cleanup vehicle reference, release route resource,
  затем base `0x61A3D0` удаляет child и обнуляет его handle после callback.
- `0x656B70` Next создаёт route task только после type=902 (AchieveHeading).
  После type=905 (FollowPointRoute) и остальных типов возвращает null.
- `0x657B80` ComputeRoute выбирает существующий Big/Small алгоритм по big flag.
  CreateFirstSubTask теперь использует этот dispatch вместо собственного
  ternary, поэтому новый entry point достигается существующим host path.

## Ресурсы и host

PointRoute уже был inline owned value в portable core. Так он остаётся и по
умолчанию. Optional allocateRoute/releaseRoute services моделируют ограниченный
host resource pool, в том числе native failure path Clone; исходные heap
pointers не записываются в core integers. routeStoragePresent описывает
доступность ресурса и становится false после release. После уничтожения
native оставляет dangling pointer; его адрес не является gameplay result.
Read/compute/SetNewVehicle требуют доступного route storage и count 0–8.

Reference/resource callbacks получают стабильный owner state и могут менять
его поля. Release видит ещё живой route, child deleting callback — уже
освобождённый route и ещё не обнулённый child. Task manager назначает
возвращённый child handle и вызывает полный backend constructor/destructor.
State/handles/services следуют существующему ADR 0202.

Production consumer: SaBootstrapPedAvoidance.cpp →
StartAmbientPedWalkRoundCar → WalkRoundCar::CreateFirstSubTask → ComputeRoute.
Small/Big geometry и LOS adapter остаются прежними. Новые generic lifecycle
и FollowPointRoute factories пока вызывают только тесты; для их включения
host dispatcher должен дать references/pool/child adapters. В частности,
вызывающий SetNewVehicle dispatcher обязан обработать firstSubTaskNeedsCreating
и повторить First; существующий non-player ambient Control helper эту новую
ветку сам не оркестрирует. Player enter-car quit и trailer orchestration
не входят в эту задачу и не заявляются подключёнными.

## Oracle

`prepare_walk_round_car_lifecycle_oracle.py` +
`walk_round_car_lifecycle_comparison.cpp`: 2048 случаев, 0 расхождений.
1536 lifecycle/factory cases (по 256 SetVehicle, Type/GoingForDoor,
Clone+Destroy, Destroy, CreateRouteTask и Next) и 512 geometry dispatch cases.

Проверяются signed byte/nibble boundaries, null/existing/replaced vehicles,
route counts 0–8, сырые target bits, clone route-side preservation, reference
callbacks, оба allocation failures, Route/count/radius/move mutations при
allocation, порядок cleanup/release/child deletion, timer reset и enter time.
Сравниваются все значимые state fields, route point slots после SetVehicle
и factory paths, factory requests и trace со снимками state в момент вызова.
Unwritten cached geometry/unused constructor payload не считаются результатом.

В 512 dispatch cases выполняются настоящие `0x657B80`,
`0x6544F0` Small и `0x656BB0` Big вместе с geometry analyser. Синтетические
cars имеют поворот/наклон, разный bounding box и world position. Есть
big/going/force combinations, blockers и LOS hits. Проверяются точные float
bits результата, target adjustment, route side, active route points, число и
полный порядок LOS segments/ответов. Reuse shared AvoidanceOracle setup
не подменяет Small/Big bodies. CMake отслеживает transitive Python imports.

Исполняются все восемь тел, настоящий constructor `0x6541B0` с patched
переходом `0x4010A8`, FollowPointRoute constructor `0x671510`
(переход `0x401D9D`), CPointRoute copy `0x63A040` и base
`0x61A3B0`/`0x61A3D0`. FollowPointRoute получает отдельный успешный route
resource, вызывает настоящий copy active points и устанавливает свои поля;
его дальнейшее исполнение и полный backend state не заявляются портированными.
Защитные инструкции не пропускаются.

Обслуживаются только ownership/allocation `0x571B70`/`0x571A00`,
`0x61A5A0`, `0x41B7C0`/`0x41B7D0`, synthetic child type/deletion virtuals
и world LOS `0x56BA00`. Geometry input/model/route records синтетические,
оригинальные assets или таблицы не извлекаются.

Восемь compiling mutations проверяют signed nibble/byte, ранний route clear,
clone running state, порядок release/reference cleanup, snapshot factory
inputs до allocation, неверный Next type и перепутанный Big/Small dispatch.
Результаты мутаций, Release/DLL сборки и всего ctest приведены в PR.

## Непроверенное

Нет Unreal build, новых host lifecycle/factory adapters, сцены игры или
performance proof. Не заявляются child FollowPointRoute execution, player
quit/enter-car и trailer orchestration, полные native pools/reference manager
или недопустимые handles/counts/storage. Geometry проверена на конечных
world coordinates, не на NaN/Inf или float overflow. Существующие ограничения
ambient Control/CreateFirst описаны также в ped-avoidance.ru.md. Новых
намеренных отклонений от алгоритма нет. Fixtures находятся только в build.
