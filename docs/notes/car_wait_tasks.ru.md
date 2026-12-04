# Ожидание свободной двери и замедления автомобиля

## Источники и перенос

Сначала прочитан gtasa-pc-matching `b9840f3f9d4783aeb12f178732f70dabe4159495`
(GPL-3.0), `src/Game/Task/TaskCarAccessories.{cpp,h}`, затем инструкции своего
`gta_sa.exe` 1.0 US (SHA-256 `237dcd1b…e0e059`, полный hash проверяет ExeOracle).
Также прочитаны TaskSimpleCarWaitForDoorNotToBeInUse.cpp и
TaskSimpleCarWaitToSlowDown.cpp в gta-reversed
`7beed6d04dc4a113dcce06e096c1d432882896de`. Порядок источников — ADR 0181/0174.

В существующие `LeaveCar.h/.cpp` добавлены:

- `0x646B70` constructor DoorWait: родитель очищается, сохраняются vehicle и обе двери;
- `0x646BE0` GetTaskType = 810, `0x646BF0` MakeAbortable всегда true;
- `0x646C00` destructor: снимает регистрацию, но не очищает поле vehicle;
- `0x646C90` ProcessPed: нет vehicle либо обе двери свободны;
- `0x646CC0` SetPedPosition: размещение в сиденье запрашивается только для того же
  vehicle и установленного inVehicle, результат задачи всегда true;
- `0x649D20` Clone: новый конструктор, а не копирование parent;
- `0x646990` constructor SlowWait: родитель очищается, сохраняются vehicle и slowType;
- `0x6469F0` GetTaskType = 809, `0x646A00` destructor;
- `0x646A60` MakeAbortable: immediate (2) разрешён; urgent (1) разрешён для Damage (9)
  с healthZero и witnessedFirstHand. Иначе false **и** slowType становится DontWait;
- `0x649CB0` Clone: повторное конструирование с текущим slowType.

Общий IsCarDoorInUse (`0x64EC90`) уже находится в CarJack. Сохранены int32 дверей,
включая неизвестные значения, и uint8 getting-in/out flags. Исходный `0x646AD0`
ProcessPed SlowWait и CanPedStepOut/JumpOut не переписаны: их существующий oracle
`leave_car` продолжает проверять вычисления. AI autopilot ветка остаётся вне переноса.

## Состояние, ссылки и потребитель

`CarWaitTask` содержит явные optional uint32 handles, а не native pointers.
Reference/allocate callbacks следуют существующему `WaitPedOutCarServices`, без
нового registry. Стабильное состояние регистрируется после конструктора, clone
имеет отдельную регистрацию, destructor снимает её, если vehicle ещё существует.
Исчезновение entity сбрасывает optional; повторная unregister не вызывается.
Vptr, layout, native padding и неиспользуемое поле SlowWait +0xC не переносятся.
Нового решения об ABI нет: применён существующий контракт explicit handles/services
(ADR 0001, пример WaitPedOutCar).

Точный production-потребитель: `SaBootstrapVehicle.cpp`, Begin и WaitToSlowDown
в текущем vehicle session. Begin конструирует состояние, переход из задачи его
завершает; Process использует сохранённый slowType/наличие target и общий запрос
позиции. Handle 0 обозначает единственный автомобиль, которым владеет этот session;
отдельный reference registry здесь не нужен — состояние имеет ту же область жизни.
Геометрию по-прежнему выполняет существующий PedPositionInCar/PlaceBikeRider.

DoorWait пока **только core**: точного вызова из enter-car host нет. Будущий
потребитель — GoToDoor/enter-car путь в SaBootstrapVehicle.cpp. Clone и обработка
abort также не подключены к новому host scheduler; новый scheduler не создавался.
Наличие broad LeaveCar вызовов в других host файлах не доказывает эти конкретные API.

## Oracle и границы доказательства

`new_oracle.py` создал shared scaffold: ExeOracle (CW `0x7F`), OracleFixture.h,
`# sa-feature` модуль. CMakeLists.txt не изменён. Подменён только CTask allocator
`0x61A5A0`, включая отказ. Исполняются настоящие CTaskSimple base constructors,
`RegisterReference` (`0x571B70`), `CleanUpOldReference` (`0x571A00`) и
`ResolveReferences` (`0x571A40`) на синтетическом непустом free-list.
Сравниваются количество ссылок и порядок вызовов при init/clone/destroy, parent,
оба door inputs, slowType, тип и отказ allocation. Exhaustion/fallback обходы
всех entity pools не проверены: эти пулы не входят в контракт данной задачи.

Abort использует исходные CEventDamage/InAir vtables и выполняет реальные virtual
GetEventType. ProcessPed выполняет настоящий IsCarDoorInUse. Gameplay callees не
заменены константами fixture. Cases: 128 lifecycle, 840 abort, 25088 door,
24 position dispatch — всего 26080. Door inputs включают крайние int32,
неизвестные ids, windscreen, обе стороны и занятость high bits.

Для SetPedPosition выполняется настоящая CPed::SetPedPositionInCar (`0x5DF910`)
с replay mode 1: её собственная ранняя ветка возврата. Hook только наблюдает вход,
не подменяет выполнение. Это доказывает условие dispatch и true task result,
**не** обычное размещение. Независимый существующий traffic_drivers oracle
проверяет 300 вариантов native seat geometry; это композиционная проверка,
не доказательство всех моделей/анимаций под новой задачей. Engine wiring не запускался.

Пять мутаций в `tools/car_wait_tasks_mutations.json`: копирование parent в clone;
пропуск witnessedFirstHand; неверный slowType после отказа abort; игнорирование
opposite door; игнорирование идентичности ped vehicle при position dispatch.
MSVC Release: core, DLL-interface и все headless targets собраны. Собственный
oracle: 26080 случаев, 0 расхождений. Пять компилируемых мутаций пойманы
(64 / 9 / 355 / 1917 / 1 расхождения), исходник восстановлен и пересобран.
Полный ctest на проверенной базе `20e6d11c`: 482 теста, 482 passed, 0 skipped,
0 failed, 495.96 с. Fetch перед PR показал только несвязанное обновление
`docs/bugs.ru.md` (`41173f33`); проверенная база сохранена.

Настройка выполнена configure_oracles.ps1: новый cache option появился только
после его первого configure, поэтому понадобился второй запуск helper. Включены
219 SA_*_EXE cache options. Первая all-target сборка завершилась ошибками восьми
существующих генераторов при чтении pinned Git HEAD: MSBuild потерял пустой
GIT_CONFIG_VALUE_0. Инкрементальная сборка прошла с process-local
`GIT_CONFIG_COUNT=0`, без изменения глобального Git. Pathfind был перегенерирован;
готовые fixture outputs остальных генераторов MSBuild использовал повторно.
Не утверждается, что все вспомогательные identity metadata были перезаписаны.
Собственный oracle задачи не вызывает Git.
Unreal, runtime, performance и визуальные проверки не выполнялись.
