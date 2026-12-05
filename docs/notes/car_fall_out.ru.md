# Выпадение из машины: CTaskSimpleCarFallOut

Issue #337. Основной источник: Almamu/gtasa-pc-matching (GPL-3.0),
`src/Game/Task/TaskCarAccessories.{cpp,h}`, `TaskCarUtils.cpp`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Также прочитан gta-reversed `Tasks/TaskTypes/TaskSimpleCarFallOut.cpp`,
ревизия `7beed6d04dc4a113dcce06e096c1d432882896de`.
Инструкции сверены с собственной 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## State и lifecycle

- `0x648D60` constructor задаёт parent=0, finished=0, animation=null,
  сохраняет vehicle/door/utility и регистрирует vehicle reference.
- `0x648DD0` GetTaskType возвращает 834.
- `0x648DE0` destructor только очищает vehicle reference. Ассоциация,
  finished и utility не изменяются; utility не удаляется.
  Finish callback **не снимается**, как в 1.0 US. Не включён optional
  destructor bugfix из gta-reversed. Host обязан согласовать lifetime
  task/services с анимацией и не вызывать callback на уже мёртвом storage.
- `0x64A280` Clone повторяет constructor по текущим vehicle/door/utility,
  перечитанным после allocation callback. Parent, finished и association
  не копируются; при отказе выделения возвращается null.

Используется существующий AnimBlendAssociation из AnimBlendClump.h,
VehicleAnimationGroup/VehicleAnimGroupForAnim и DamageManager. Vehicle и
utility — стабильные host handles, association — принадлежащий clump объект.
State/services следуют существующему ADR 0202; дублирующих представлений
анимации и DamageManager не вводится.

## Анимация, положение и дверь

- `0x648E90` ComputeAnimID: node door 10/11 выбирает fallout LHS=387,
  все остальные значения — RHS=388. Group берётся существующим
  VehicleAnimGroupForAnim по animation flags машины; IDs групп sign-extended
  из bytes, в том числе значения 128–255.
- `0x648E40` SetPedPosition всегда возвращает true. Без vehicle ничего
  не делает. При finished=0 и (нет animation или blendAmount==0) вызывает
  position-in-car. Иначе вызывает line-up utility с текущими ped/vehicle/anim.
  Проверка — равенство нулю, а не <=: отрицательное значение и NaN идут в
  utility, +0/-0 — в position-in-car. Bool результата utility игнорируется.
- `0x64CCE0` StartAnim сначала выполняет `0x64F680` RemoveCarSitAnim:
  все associations с flags &0x1000 получают AUTO_REMOVE (0x4) и blendDelta=-1000.
  Затем blend idle id=3 из motion group с delta=1000. После этого вычисляется
  fallout group/id по **актуальному** vehicle/door, делается blend с delta=1000,
  association сохраняется в task и получает finish callback с этим task.
  Backend blend должен вернуть валидный association.
- `0x64CC60` MakeAbortable принимает только priority=2. При animation задаёт
  blendDelta=-1000, устанавливает default finish callback и затем обнуляет
  task.animation. При vehicle вычисляет group/id и вызывает ProcessOpenDoor
  с time=1. Возвращает true, но finished не выставляет. Остальные priorities
  ничего не меняют и возвращают false.
- `0x648EE0` FinishAnimFallOutCB сначала finished=1 и animation=null,
  независимо от переданного association (exe его не читает). Для vehicle
  baseType=0 (automobile) преобразует door node 10/8/11/9 в damage door 2/3/4/5.
  Только status 0 или 2 увеличивается на один: intact/bashed становится
  swinging free/bashed swinging free. Остальные/invalid doors не меняются.
- `0x64E2C0` ProcessPed возвращает true без vehicle или при любом ненулевом
  finished. Без animation запускает StartAnim и возвращает false, даже если
  ped уже вне машины. С animation и inVehicle вызывает ProcessOpenDoor на
  **currentTime** ассоциации и возвращает false; вне машины — true.

Пустой std::function при callbackType=Finish — существующее portable
представление default callback (`0x4D1390`), как в AnimBlendAssociation.
Start устанавливает настоящий closure, который вызывает FinishCarFallOut;
sequence tests исполняют его и сравнивают state/door effect, а не только
наличие function pointer.

## Oracle

`prepare_car_fall_out_oracle.py` + `car_fall_out_comparison.cpp`:
2048 случаев, 0 расхождений. По 256 lifecycle/clone/destructor, Compute,
Position, Finish, Abort, Start, Process и full-cycle sequences.
Полный цикл: Process запускает anim, Position, следующий Process, вызов
установленного finish callback, terminal Process и destructor.

Сравниваются все значимые task fields, 3 association states (blend amount,
delta, currentTime, flags, callback type/presence), оба массива door statuses,
inVehicle и trace reference/allocation/blend/position/open-door services со
снимками state в момент обращения. Есть null vehicle/animation, разные raw
finished bytes, signed/invalid door IDs, signed anim-group IDs и flags,
нулевые/отрицательные/NaN/subnormal blend amounts, разные frame times,
все door statuses, reference cleanup/register, allocation success/failure
и мутации vehicle/door/utility/finished/animation/inVehicle внутри callbacks.

Исполняются все десять целевых тел и настоящий `0x64F680` RemoveCarSitAnim
с патченным переходом `0x40A1FD`, native list traversal
`0x4D6A70`/`0x4D6AD0`, SetFinishCallback `0x4CEBE0`,
GetAnimGroup `0x6E3B00`, damage getter/setter `0x6C2250`/`0x6C21E0`
и base `0x61A390`/`0x61A3A0`. Group records и linked associations только
синтетические; оригинальные таблицы и clips не извлекаются.
Защитные инструкции не пропускаются.

Обслуживаются task allocation `0x61A5A0`, entity references
`0x571B70`/`0x571A00`, engine blend `0x4D4610`, physical positioning
`0x5DF910`/`0x6513A0` и virtual ProcessOpenDoor. В этих границах проверяются
аргументы, порядок, owner/association state и реакция на backend mutations;
полная physics/root-motion/door presentation этим oracle не заявляется.
Ни одно из десяти целевых тел и RemoveCarSitAnim не заменено service.

Восемь compiling mutations проверяют clone running state, ошибочный detach
в destructor, отрицательный blend, сторону left-rear door, прогресс уже
swinging doors, priority, полный fade списка и current animation time.
Результаты мутаций, Release/DLL сборки и всего ctest приведены в PR.

## Потребители и непроверенное

Новые task APIs пока вызывают только тесты. Named host caller для подключения —
SaBootstrapCarJack.cpp с существующими CarLineUp/CarDamage/animation adapters
и dispatcher car-exit tasks. Наличие работающих car-jack/leave-car механик
само по себе не подключает CarFallOut.

Нет host wiring, Unreal build, сцены игры или performance proof. Не проверены
полный engine blend, root motion/physical placement, door presentation,
удаление association и finish callback после разрушения task. Последний
lifetime сценарий должен предотвращать host; он не исправляется скрыто.
Handles, utility и ассоциации должны быть валидными в соответствующих ветках,
а task/services должны жить до последнего возможного callback. Новых
намеренных отклонений от алгоритма нет. Fixtures находятся только в build.
