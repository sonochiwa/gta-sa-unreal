# CarShuffle и CarSlowDragPedOut: жизненный цикл

Issue #132. Сначала прочитаны все 13 функций в gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskCarAccessories.h/.cpp` (GPL-3.0), затем проверены инструкции
собственного GTA SA 1.0 US и gta-reversed
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`TaskSimpleCarShuffle.cpp`, `TaskSimpleCarSlowDragPedOut.cpp`.
Атрибуция сохранена в новом исходнике.

## Перенос

- Shuffle: `0x646810` constructor, `0x646880` GetTaskType (808), `0x646890`
  destructor, `0x646900` MakeAbortable, `0x646970` FinishAnim callback,
  `0x649C40` Clone, `0x64DC40` ProcessPed.
- SlowDragPedOut: `0x647FE0` constructor, `0x648060` GetTaskType (820),
  `0x648070` destructor, `0x648180` FinishAnim callback, `0x649FD0` Clone,
  `0x64BFB0` MakeAbortable.

Два ограниченных состояния хранят optional uint32 handles автомобиля и
line-up utility, дверь int32, finished и заимствованную анимационную ассоциацию;
SlowDrag также сохраняет quitAfterDragging. Конструкторы регистрируют ссылку
после сброса runtime, Clone создаёт свежий runtime и независимо регистрирует
новую ссылку. Родительская ссылка native CTask в этих состояниях отсутствует;
проверка её владения не заявляется. Vtable и x86 layout не переносятся.

Destroy сначала удаляет ссылку, затем возвращает ассоциации default callback.
Анимация принадлежит clump; task и его callback context должны иметь стабильный
адрес, а ассоциация должна жить до Destroy либо finish callback. Host отвечает
за явный Initialize/Destroy и хранение выделенных Clone состояний. Нельзя
вызывать Destroy повторно или перемещать живое зарегистрированное состояние.
Это тот же подход явных сервисов/handles, что ADR 0202 и WaitPedOutCar.

Обе задачи abort принимают только priority=2, выставляя blendDelta=-1000.
Shuffle callback изменяет сохранённую ассоциацию, а не переданный аргумент;
затем очищает указатель и выставляет finished. Он допускает null association,
в отличие от assertion gta-reversed. ProcessShuffle завершён при finished либо
исчезнувшем автомобиле; иначе запускает StartAnim `0x64B3E0` один раз.
Group вычисляется существующим VehicleAnimGroupForAnim, а BlendAnimation —
сервис rendering, возвращающий ненулевую ассоциацию, как требует native путь.

SlowDrag finish сначала выставляет finished и очищает animation, затем вызывает
обработку двери с null ped. После вызова повторно читает targetVehicle;
у автомобиля меняет только статусы 0->1 и 2->3. Abort передаёт исходный ped,
но не выставляет finished и не делает этой дополнительной смены статуса.
Использованы SlowDragPedOutAnim `0x648100`, VehicleAnimGroupForAnim `0x6E3B00`
и существующий DamageManager с явным переводом node 8..11 в door index.
При существующем target для SlowDrag abort/finish допустимы только двери
8..11: иначе native ComputeAnimID читает неинициализированный выход. Lifecycle
сохраняет любые int32 значения двери без искусственной нормализации.

## Потребитель

Новые API пока вызываются только тестом. Именованный будущий потребитель —
SaBootstrapVehicle.cpp::UpdatePedCarTask, стадии PullOut и Shuffle; они сейчас
выполняют собственные проверки окончания клипа. Наличие широкого CarJack API
в host не является вызовом этих новых функций. Host не изменялся, новый
планировщик или registry не добавлялся. Поэтому это core-порт жизненного цикла,
а не заявление о новой законченной игровой механике.

## Oracle и границы

Scaffold создан tools/new_oracle.py, используются ExeOracle/OracleFixture,
SHA-256 проверенного exe и x87 0x7F. 2816 случаев, по 256 на 11 операций:
два constructor, два Clone, два destructor, два abort, два callback и Shuffle
ProcessPed. Оба GetTaskType вызываются также в native exe. Проверены отказ
task allocation, свежесть Clone, неизменность источника, signed door/group,
битовые float delta, аргументы/порядок вызовов, повторный запуск и ранний выход.

RegisterReference `0x571B70`, CleanUpOldReference `0x571A00` и ResolveReferences
`0x571A40` выполняются без подмены на синтетическом свободном списке. Проверены
количество активных ссылок, сохранность всех четырёх свободных/активных узлов,
очистка target у source/Clone при исчезновении entity и отсутствие регистрации
для null target. Native-объекты и данные в памяти синтетические.

Выполняются также настоящие StartAnim/ComputeAnimID/GetGroup,
CVehicle::ProcessOpenDoor **`0x6D56C0`**, CAutomobile::IsDoorMissing `0x6A2330`,
CAutomobile::OpenDoor `0x6A6AE0`, boat ProcessOpenDoor `0x6F0190` и damage
get/set `0x6C2250`/`0x6C21E0`. Исходные model nodes отсутствуют, поэтому
Automobile::OpenDoor выходит без поворота frame; core delegate в сравнении
фиксирует вызов и его аргументы, без имитации геометрии. Это доказывает
границу вызова и изменение damage predicate, но не движение физической двери,
renderer/audio или host-реализацию processOpenDoor. Подменены только task
allocator `0x61A5A0` и rendering BlendAnimation `0x4D4610`. Native callback setter
`0x4CEBE0` выполняется, его события лишь наблюдаются.

В существующем CarEnterExit.h имеется другая ссылка на `0x6DF3F0` как
ProcessOpenDoor. По matching и инструкциям правильный адрес для этого порта —
`0x6D56C0`; чужой модуль в данной задаче не менялся.
Unreal, runtime, физические двери, производительность, slow ProcessPed и
SetPedPosition задач не проверялись.

## Результат проверки

Core, DLL-интерфейс с новым public header и все headless targets собраны.
Oracle: 2816 случаев, 0 расхождений. Общий ctest: 396 passed, 0 failed,
4 skipped из 400, 82.41 с; пропуски без контента — timecycle, plane,
stencil_shadows и occlusion executable comparisons.

Манифест tools/car_shuffle_drag_mutations.json через tools/mutation_check.py
поймал 3 из 3 компилируемых поломок: наследование finished в Clone (64
расхождения), сброс callback раньше удаления reference (128), повторное
увеличение уже swinging door status (8). Исходник восстановлен и пересобран
перед общим прогоном.

После общего прогона добавлен только coverage-assert oracle: наблюдатель
настоящего SetDoorStatus подтверждает оба положительных перехода 0->1 и 2->3
для всех четырёх дверей. Регенерация дала идентичный SHA-256 fixture; повторное
собственное сравнение осталось 2816/0. Gameplay и набор входов не менялись,
поэтому общий прогон и мутации не повторялись.
