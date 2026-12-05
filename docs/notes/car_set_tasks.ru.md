# Задачи SlowDraggedOut и CarSetTempAction

## Источники и поведение

Issue #226. Сначала прочитаны gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495` (GPL-3.0),
`src/Game/Task/TaskCarAccessories.{cpp,h}` и `TaskCar.{cpp,h}`, затем инструкции
своего GTA SA 1.0 US и gta-reversed
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`TaskSimpleCarSetPedSlowDraggedOut.cpp`, `TaskSimpleCarSetTempAction.cpp`.
Атрибуция сохранена в CarJack.cpp. Полный hash EXE проверяет ExeOracle.

В существующие CarJack.h/.cpp добавлены следующие функции:

- `0x6483B0` SlowDraggedOut constructor, `0x648410` GetTaskType (822),
  `0x648420` MakeAbortable (всегда false, включая immediate),
  `0x648430` destructor и `0x64A0B0` Clone. Конструктор очищает parent,
  сохраняет vehicle/door и регистрирует ссылку; Clone повторяет конструирование,
  а не копирует parent. Destructor снимает регистрацию, не обнуляя vehicle.
- `0x63D6F0` TempAction constructor, `0x63D720` GetTaskType (723),
  `0x63D730` destructor и `0x63DF10` Clone. База CarDrive конструируется прежде
  производных action/duration; Clone создаёт свежую базу. Destructor передаёт
  очистку базе, включая её ссылки и анимационное состояние.
- `0x63D740` MakeAbortable передаёт priority/event базе. Только успешный abort
  при существующем target обнуляет действие автомобиля и ставит finish=now.
- `0x645370` ProcessPed лениво получает vehicle пешехода и регистрирует ссылку
  **до** CarDrive::ProcessPed. Завершившаяся база при существующем target
  очищает действие и возвращает true. Иначе ненулевое int32 action записывается
  в uint8 AutoPilot, finish=now+duration с uint32 переполнением, action задачи
  обнуляется, результат false. Поэтому action=256 тоже расходуется, хотя
  записывает нулевой байт. При уже нулевом action задача заканчивается, когда
  у target нет временного действия; отсутствие target возвращает false.

## Состояние и потребитель

Core хранит optional uint32 handles вместо x86 pointers. Стабильное состояние
и reference/allocator callbacks следуют WaitPedOutCarServices и ADR 0202;
отдельного registry, пула задач или scheduler нет. Удаление vehicle сбрасывает
handle и исключает повторную unregister. Callback-и, используемые выбранной
операцией, обязательны. Размещение и владение выделенной задачей задаёт caller.

CarDrive как целая игровая подсистема здесь не переносится. Её initialize,
destroy, process и makeAbortable передаются явно; caller владеет состоянием
базы и захватывает ped/анимации. Event передаётся базе без изменения. Это
граница композиции core, а не разрешение подменять gameplay в native oracle.

Новые API пока **не вызываются production host**. SaBootstrapCarJack.cpp уже
вызывает соседнюю SlowDraggedOutPosition из ProcessPed `0x64C220`; это не
доказательство вызова новых lifecycle API. Будущий caller — его этап завершения
вытаскивания и будущий task-путь traffic/CarDrive. FSaOddJobs::SetTempAction
редактирует AutoPilot напрямую и не выдаётся за потребителя этой задачи.
Подключение новых задач к host, полный CarDrive и оставшаяся геометрия
SlowDraggedOut не входят в этот перенос.

## Oracle

Набор создан tools/new_oracle.py, использует ExeOracle, OracleFixture.h и
саморегистрируемый `# sa-feature` модуль. CMakeLists.txt не менялся.
CW=0x7F. Подменён только allocator CTask `0x61A5A0`, включая отказ.
Native RegisterReference/CleanUpOldReference/ResolveReferences выполняются
на синтетическом списке; наблюдающие hooks не меняют результаты.

Настоящие CarDrive constructor `0x63C340`, destructor `0x63C460`,
ProcessPed `0x644470` и MakeAbortable `0x63C670` выполняются при входе в
полные функции производной задачи. Для process заданы mission NPC,
пустые task manager и animation clump/list, вертикальная матрица машины,
ped не является ни driver, ни passenger. Состояние inVehicle позволяет
получить оба результата настоящей базы; даже поиск анимации исполняется.
Её измеренный результат затем является входом делегата portable comparison.
Так проверяется производная логика, а не обещается перенос всего CarDrive.

2126 строк: 192 lifecycle, 1696 одиночных ProcessPed, 196 abort,
6 SlowDraggedOut abort, 30 шагов последовательностей и 6 завершающих abort.
Проверяются parent, конфигурация Clone, отказ allocation, исчезновение vehicle,
порядок регистрации/базовых вызовов/очистки, int32 action и uint8 запись,
края uint32 времени. Последовательности проверяют позднее появление vehicle,
однократное расходование action, продолжающееся действие, внешнюю очистку и abort.
Отдельная portable проверка подтверждает identity ненулевого event/priority.

Native область не включает player, driver/passenger, bike event-specific abort,
непустые анимации/IK, resource streaming и fallback при исчерпании reference pool.
Событие в native abort-наборе null; ненулевое событие проверено только на передачу.
Не выполнялись Unreal build, runtime, performance и визуальные проверки.

## Результаты

Core, DLL-interface check и все headless targets собраны. Полный ctest:
396 passed, 4 skipped, 0 failed из 400, 88.97 s. Пропущены content-зависимые
timecycle, plane, stencil_shadows и occlusion executable comparisons.
Собственный oracle: 2126 случаев, 0 расхождений.

Пять компилируемых мутаций пойманы общим tools/mutation_check.py:
копирование parent в Clone (48 расхождений), вызов базы до регистрации
ленивой ссылки (1287), проверка action после uint8 усечения (213), насыщение
таймера вместо uint32 переполнения (286), очистка действия при отказе abort (78).
Все мутации отменены, исходный код пересобран перед полным прогоном.

Build/test процессы используют GIT_CONFIG_COUNT=0: MSBuild иначе теряет пустое
унаследованное GIT_CONFIG_VALUE_0 во вложенном Git. Глобальные настройки не менялись.
Базовый commit — `41173f33`; после начала работы main добавил только запись bugs,
не затрагивающую эти исходники, правила или CMake. Финальный публичный аудит
проверяет отслеживаемое дерево перед push.
