# LeaveCarAndWander

Issue #317. Источник: Almamu/gtasa-pc-matching (GPL-3.0),
`Game/Task/TaskCar.{cpp,h}`, ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US (SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

Адреса: `0x63BDD0` constructor, `0x63BE40` type=707,
`0x63BE50` destructor, `0x63BEB0` ControlSubTask,
`0x63BEC0` CreateSubTask, `0x63DAD0` Clone,
`0x6422C0` CreateNextSubTask, `0x642340` CreateFirstSubTask.

Конструктор обнуляет parent/subTask, копирует vehicle, signed door/delay,
sensible и регистрирует стабильный адрес ссылки на ненулевую машину.
Clone вызывает новый конструктор, без текущего scheduler state, и допускает
отказ выделения. Destructor очищает ссылку до удаления подзадачи через
базовый `0x61A3D0`, затем subTask становится null; parent сохраняется.

First проверяет только inVehicle: LeaveCar (704) либо None (200).
CreateSubTask передаёт исходные параметры в LeaveCar с forceGetOut=false,
либо создаёт None; остальные type, включая Finished (1302), дают null.
Control возвращает текущую подзадачу. Next реагирует только на 200/704:
если default slot пуст либо содержит задачу другого типа, чем Wander (912),
выбирается Wander по типу ped и устанавливается в primary slot 4 с flag=false.
Даже отказ фабрики Wander передаётся как null в установку. Существующий
Wander сохраняется. Сам Next возвращает null и не изменяет subTask.

Внешние сущности и задачи — 32-битные handles, 0=null. Хост предоставляет
фабрики и операции менеджера; defaultTask передаётся снимком intelligence.
Next требует существующую текущую подзадачу. State нельзя перемещать между
регистрацией и очисткой ссылки; Destroy вызывается один раз. Подход соответствует
ADR 0202, нового отклонения или архитектурного решения нет.

Oracle исполняет все восемь тел, базовые конструкторы `0x61A3B0`/`0x61A390`,
деструктор `0x61A3D0` и настоящий LeaveCar constructor `0x63B8C0`.
Обслуживаются аллокатор `0x61A5A0`, reference calls `0x571B70`/`0x571A00`,
virtual task delete, фабрика Wander `0x673D00` и установка default task
`0x681AF0`. Синтетический getter предоставляет заданный task type.
Полный выбор/исполнение вариантов Wander и LeaveCar ProcessPed этим не доказаны.

Состав синтетической fixture: 496 случаев — 128 lifecycle, 288 CreateSubTask,
72 Next, 4 First, 3 Control, 1 type. Проверяются состояние и ordered trace,
крайние int32 door/delay, null vehicle, обе sensible, отказы выделения и
выбора Wander, существующий Wander и другие default tasks. Шесть мутаций
проверяют порядок cleanup/delete, свежий Clone, forceGetOut, First,
сохранение default Wander и primary slot. Конечные результаты сравнения,
мутаций и полной Release-сборки/ctest записываются в PR.

Production host пока не вызывает новый API. Будущие потребители:
SaBootstrapAmbientPeds.cpp и SaBootstrapCarJack.cpp с адаптером ped tasks.
Не подключены scheduler, владение фабричными задачами и их исполнение.
Unreal, сцены игры и производительность не проверялись (quick path).
