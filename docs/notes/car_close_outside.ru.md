# CarCloseDoorFromOutside

Issue #221. Сначала прочитаны все восемь функций в gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskCarAccessories.h/.cpp` (GPL-3.0), затем проверены инструкции
собственного GTA SA 1.0 US и gta-reversed
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`TaskSimpleCarCloseDoorFromOutside.cpp`. Атрибуция сохранена в новом исходнике.

## Функции и контракты

- `0x6464F0` constructor, `0x646560` GetTaskType (806), `0x646570` destructor,
  `0x649B60` Clone: явные vehicle/utility handles и заимствованная association.
  Constructor регистрирует vehicle reference после сброса runtime; Clone
  создаёт свежий runtime и новую ссылку. Destroy сначала удаляет reference,
  затем устанавливает default **finish**, не delete callback, как в exe.
- `0x646600` ComputeAnimID: двери 8/9/10/11 дают anim 381/383/380/382, затем
  существующий VehicleAnimGroupForAnim `0x6E3B00` выбирает signed group.
- `0x64B020` MakeAbortable принимает только priority=2, ставит blendDelta=-1000
  и при существующем target вызывает ProcessOpenDoor с исходным ped и time=1.
- `0x64B080` StartAnim сохраняет точную последовательность ниже.
- `0x64DA90` ProcessPed проверяет finished/target, specialFlags bit0 (не закрывать
  дверь после выхода), запускает Start при отсутствии association, после
  запуска без association возвращает true. Иначе вызывает ProcessOpenDoor
  с currentTime association и возвращает false.
- Необходимый callback `0x646680` очищает association и ставит finished.

CarCloseOutsideTask — ограниченное стабильное состояние, не registry или
новая иерархия задач. Native parent link/layout не представлены; владение
родителем не заявляется. Host должен хранить task/callback context по
стабильному адресу, обеспечить жизнь clump и line-up utility, вызывать
Initialize/Destroy по одному разу. Allocator возвращает отдельный стабильный
объект или null. Automobile требует ненулевой DamageManager. AddAnimation
возвращает живую ненулевую association, как требует native путь.

ComputeAnimID и вызывающие его операции имеют предусловие: существующий target,
валидная дверь 8..11. Lifecycle сохраняет любые int32 door. Native seeded-output
поведение для неизвестной двери и aliasing двух output pointers не переносится
и не доказывается API, возвращающим пару значений. Это явная граница домена,
а не обещание исправить native неинициализированный выход. Сервисы/handles
следуют существующему подходу ADR 0202.

## StartAnim

Сначала вызывается настоящий core FindZCoorForPed(CollisionWorld&, Vector3&),
к которому привязан сервис, с копией позиции ped. Только при adjustedGround.z
**строго меньше** ped.z-1 задача завершается до изменения автомобиля.
Разница хранит x87 PC24 диапазон до сравнения через существующий Round24.

Затем staticFrames=0 и ко всем трём компонентам moveSpeed и turnSpeed
прибавляется float(0.001), каждый результат хранится во float. Для pedType 0/1
native выбирает соответствующий player pad, core принимает уже выбранный
снимок PadInput. NPC пропускает весь следующий блок,
включая fire/engine проверки. Player прекращает закрывание, если:

- pad не disabled, door lock не 6, и target/stick/d-pad активен; либо
- у vehicle есть fire; либо
- это automobile и unsigned engine status >=225.

Огонь и engine не блокируются disabled pad или force-shut lock. При отказе
automobile статусы двери 0/2 становятся 1/3; остальные остаются. Nudge уже
выполнен. Иначе вызывается **AddAnimation** `0x4D3AA0`, не BlendAnimation,
и устанавливается finish callback. Отличающиеся strict-height, Add/Blend и
callback-выражения gta-reversed не использованы.

## Потребитель

Новые API пока вызываются тестом. Именованный будущий потребитель —
SaBootstrapVehicle.cpp::UpdatePedCarTask, стадия CloseOutside. Она сейчас
самостоятельно делает line-up, SetDoor и проверку клипа; широкая ссылка host
на CarEnterExit не является вызовом нового lifecycle/StartAnim. Host в этой
задаче не менялся. Законченная новая игровая механика не заявляется.

## Доказательство и ограничения

Scaffold создан tools/new_oracle.py; используются ExeOracle/OracleFixture,
SHA-256 проверенного exe и x87 CW=0x7F. 2560 случаев, все восемь функций плюс
callback. Первые 2048 — восемь операций по 256; ещё 512 — Start с полным
декартовым набором player0/player1/NPC4 × disabled × force-shut × fire ×
engine224/225 × input (96 комбинаций). Сохраняются проверки geometry branch
меньше/равно/больше по фактическим float-результатам FindZ и наблюдаемому PC
`0x64B0DE`, а не по итоговому finished, который может поставить fire.
Проверены все четыре двери для обоих переходов 0->1 и 2->3.

В Unicorn реально выполняются FindZ `0x616920`, CWorld::ProcessVerticalLine
`0x5674E0`, collision sphere routines, IsPlayer `0x5DF8F0`, GetPad `0x53FB70`,
GetTarget `0x540670`, damage helpers, ComputeAnimID/GetGroup, ProcessOpenDoor
`0x6D56C0`, Automobile::OpenDoor `0x6A6AE0` и boat no-op `0x6F0190`.
Register/Cleanup/ResolveReferences `0x571B70`/`0x571A00`/`0x571A40` тоже
настоящие: проверяются disappearing target и сохранность четырёх reference nodes.
Подменены только task allocation `0x61A5A0` и rendering AddAnimation.
Callback setter `0x4CEBE0` лишь наблюдается. Native ctor patch `0x406F6C`
исполняется. Function-static матрицы collision заранее отмечены constructed.

Ground world — либо пустой, либо одна синтетическая CBuilding со sphere
radius=50, centre=(0,0,-50), поверхность 0, identity matrix и позицией 0.
Вручную заполнен один sector 60,60; никакой framework world/pool не добавлялся.
Core callback выполняет существующий FindZ по эквивалентному CollisionWorld.
Сравниваются реальные returned point bits, а не аналитическое floor+1.
Наблюдатель сохраняет аргумент FindZ при входе: native callee повторно использует
его stack slot для TestEntity, поэтому читать прежний указатель из stack после
возврата было бы неверно. Никакая collision-математика ради порта не менялась.

Model nodes автомобиля отсутствуют: настоящий OpenDoor выходит без поворота
frame; core delegate фиксирует вызов/аргументы, без имитации геометрии. Это
доказывает границы вызова, currentTime, damage gates и порядок, но не движение
физической двери, renderer/audio и будущий host processOpenDoor delegate.
Покрыты base types 0/5, конечные скорости/время и pedType 0/1/4; не заявляются
все коллизии, транспорт, произвольные IEEE-входы, неизвестные player kinds,
line-up/SetPedPosition, streaming. Unreal, host integration, runtime и
производительность не проверялись.

## Результаты

Core, DLL-интерфейс с новым public header и все headless targets собраны.
Собственное сравнение: 2560 случаев, 0 расхождений. Общий ctest: 397 passed,
0 failed, 4 skipped из 401, 65.44 с. Пропущены сравнения timecycle, plane,
stencil_shadows и occlusion, требующие контента. Native coverage: 48 low-ground
ранних выходов и 356 AddAnimation; все 96 player-gate комбинаций и положительные
damage-переходы по всем четырём дверям проверены asserts.

tools/mutation_check.py с tools/car_close_outside_mutations.json поймал 5 из 5
компилируемых поломок: inclusive ground cutoff (4316 расхождений), engine-fire
только после 225 (state/trace и event-count), подавление fire/engine disabled pad
(state/trace и event-count), наследование finished в Clone (58), пропуск turn.z
nudge (584). Для двух дополнительных анимаций нарушается также ожидаемая длина
event trace; это отказы сравнения поведения, не ошибки компиляции. Исходник
восстановлен и пересобран перед общим прогоном. Fixture мутаций и итогового
CTest идентичен по SHA-256. Никаких изменений core collision для порта нет.
