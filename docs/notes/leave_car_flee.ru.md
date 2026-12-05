# LeaveCarAndFlee

Issue #316. Основной источник: Almamu/gtasa-pc-matching (GPL-3.0),
`Game/Task/TaskCar.{cpp,h}`, ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US (SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Адреса и поведение

- `0x63BF90` constructor: базовые parent/subTask обнуляются, vehicle, flee point,
  signed door/delay и waitUntilSlowed копируются до регистрации ссылки.
  Патченный переход через `0x403A25` исполняется oracle без пропуска инструкций.
- `0x63C020` GetTaskType: 706. `0x63C090` ControlSubTask возвращает текущую подзадачу.
- `0x63C030` destructor: очистка vehicle reference до удаления текущей подзадачи
  через базовый `0x61A3D0`, затем subTask=null. Parent сохраняется.
- `0x63DB40` Clone вызывает новый конструктор, но **всегда с waitUntilSlowed=false**.
  Flee point копируется текущая, parent/subTask сбрасываются. Возможен null при
  отказе выделения памяти.
- `0x63C0A0` CreateSubTask: LeaveCar (704) получает waitUntilSlowed как sensible
  и forceGetOut=true. SmartFleePoint (910) после успешного выделения получает
  текущую позицию target vehicle при waitUntilSlowed, иначе сохранённую flee point;
  scream=false, safeDistance/fleeTime берутся из явного tuning. GoToPoint (900)
  получает moveState RUN=6, сохранённую точку, targetRadius, slow=false,
  overshoot=false. Прочие type, включая Finished=1302, дают null.
- `0x6424C0` First: inVehicle ? LeaveCar : SmartFleePoint.
- `0x642390` Next: после LeaveCar проверяет нынешнюю ped vehicle, не обязательно
  target vehicle и без дополнительного inVehicle. При baseType BOAT=5 задаёт
  flee point = boat position - 2*boundRadius*forward, затем GoToPoint; иначе
  SmartFleePoint. После GoTo — SmartFleePoint. После SmartFlee — Finished и
  новая default Wander в primary slot 4, flag=false, даже при null от фабрики.
  Для остальных типов возвращается null. Сам Next не меняет subTask.

## Округление точки лодки

Scale radius*(-2) остаётся 24-битным x87 значением с расширенной экспонентой.
Произведения для x/y сохраняются в float до сложения с позицией; z остаётся
на стеке до сложения. Каждая арифметическая операция округляется до 24 бит,
не до диапазона float. Используется существующий PedPhysicsInternal::Round24.
Flee point обновляется до попытки выделить GoTo, в том числе при отказе.

## Переносимый контракт

State содержит 32-битные handles и собственные параметры. Vehicle snapshot
предоставляет нынешнюю машину ped, её base type, matrix position/forward и
bound radius. Для лодки исходник требует существующую matrix. Tuning явно
заменяет globals `0xC18CE8` safeDistance, `0x86F66C` fleeTime, `0x86FC78`
GoTo targetRadius. Их значения не зашиты в API.

Allocate/initialize разделены: позиция target vehicle запрашивается только
после успешного выделения SmartFlee. При waitUntilSlowed нужен живой target
vehicle в этой ветке. Адрес зарегистрированного vehicle handle стабилен;
Destroy вызывается один раз. Next требует текущую подзадачу. Вызывающий
scheduler устанавливает возвращённую подзадачу и владеет заменой старой.
Подход соответствует ADR 0202; нового решения или отклонения от exe нет.

## Доказательство

`prepare_leave_car_flee_oracle.py` исполняет все восемь тел, базовые конструкторы
`0x61A3B0`/`0x61A390`, деструктор `0x61A3D0`, настоящий LeaveCar constructor
`0x63B8C0`, SmartFleePoint constructor `0x65BD20` и GoToPoint constructor
`0x667CD0`. Поля matrix и model/col-model для bound radius синтетические.
Обслуживаются аллокатор `0x61A5A0`, reference calls `0x571B70`/`0x571A00`,
virtual task delete, фабрика Wander `0x673D00` и default installation `0x681AF0`.
Getter типа синтетический; сам планировщик и лодочная арифметика не подменены.

1308 случаев, 0 расхождений: 72 lifecycle, 24 CreateSubTask, 8 First,
1200 Next, 3 Control, 1 type. Проверены состояние и ordered trace, raw float
копирование точки при Clone, крайние int32 door/delay, оба wait-флага,
null vehicle в lifecycle, отказы выделения и фабрики Wander. Есть лодочная
точка с конечной z после компенсации расширенного промежуточного значения,
matrix нынешней машины отдельно от target vehicle и обновление точки при отказе
GoTo. Tuning backend в этих сценариях: safeDistance=60, targetRadius=0.5,
fleeTime=-1; полный изменяемый домен globals не заявляется.

Восемь мутаций в `tools/leave_car_flee_mutations.json`: wait-флаг Clone,
forceGetOut, преждевременный запрос позиции, знак лодочного смещения,
float-сохранение z, base type лодки, RUN и flag default installation.
Итог мутаций, полной Release-сборки и всего ctest указан в PR.

## Потребитель и ограничения

Production host пока не вызывает новый API. Будущие потребители:
SaBootstrapAmbientPeds.cpp и SaBootstrapCarJack.cpp с адаптером ped tasks.
Не подключены scheduler, владение и исполнение фабричных задач. Выбор варианта
Wander и его поведение остаются host-сервисом; полные ProcessPed LeaveCar,
SmartFleePoint и GoToPoint этим не доказаны. Не заявляется полный домен NaN
в лодочной арифметике. Fixture синтетическая и лежит только в build.
Unreal, сцены игры и производительность не проверялись (quick path).
