# StealCar: lifecycle, угон и переход к автопилоту

Перенесены все восемь адресов issue #326 в `StealCarTask.h/.cpp`:
`0x63B7D0` конструктор, `0x63B840 GetTaskType`, `0x63B850` деструктор,
`0x63D980 Clone`, `0x640F30 CreateSubTask`, `0x6440B0 CreateNextSubTask`,
`0x644210 CreateFirstSubTask`, `0x644250 ControlSubTask`.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskCar.cpp/.h`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан gta-reversed
(`7beed6d04dc4a113dcce06e096c1d432882896de`). Все целевые инструкции проверены по
собственной GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`; EXE остаётся эталоном.

## Состояние и lifecycle

State хранит handles parent/child/vehicle/originalDriver, существующий TaskTimer
и отдельный stopped. В portable state нет адресов/offsets или native pointers.
Конструктор очищает parent/child/originalDriver/таймер и затем регистрирует vehicle.
Тип задачи — 702. Деструктор снимает vehicle reference, затем текущую originalDriver
reference, затем удаляет текущего child и обнуляет child. Callbacks могут изменить
поля между этими операциями. Остальные поля деструктор сам не обнуляет.
Clone выделяет новый parent и после allocation читает vehicle источника; running
таймер, child и originalDriver не копируются. Allocation failure возвращает 0.

## Factory и переходы

Фабрика поддерживает четыре типа: EnterCarAsDriver=701, SetPedAsAutoDriver=827,
Pause=202 (интервал 0), CarDriveMissionFleeScene=726 (target=NULL, mission=1,
style=2, cruise=40.0). Для 701 сначала снимается ссылка на originalDriver,
потом при наличии target vehicle и его driver запоминается и регистрируется driver.
Снятие ссылки само по себе не очищает поле. Когда замены нет, сохраняется значение
после callback cleanup, включая прежнего водителя. Это подтверждено и исходником
CEntity::CleanUpOldReference `0x571A00`: он удаляет запись из списка ссылок, а не
зануляет указатель владельца. Автоматического исправления этого поведения нет.

После preparation выделяется child, затем читается актуальный vehicle для constructor.
Отказ allocation возвращает 0; подготовительные операции уже произошли. Неизвестный
тип возвращает 0. Finished=1302 не выделяет child и включает usesCollision только
для переданного ненулевого ped, находящегося вне машины.

First без vehicle создаёт Pause, а не Finished. При наличии vehicle записывает
now/10000/started, сохраняя stopped, и создаёт EnterCarAsDriver.
Next при отсутствии target создаёт Finished с ped=NULL, без запроса типа child.
После EnterCarAsDriver он требует и ненулевой ped.vehicle, и ped.inVehicle, но не
сравнивает ped.vehicle с target. Сначала создаётся AutoDriver, затем для criminal
(type=20) передаётся Say(MUGGING=146), затем для текущего originalDriver, если он
не player type 0/1, Say(MUGGED=145). Эти действия выполняются и при отказе allocation.
После первого Say originalDriver читается заново.

После AutoDriver сначала создаётся FleeScene; только после constructor/callbacks
проверяется актуальный тип actor. Для criminal у его текущей машины ставится madDriver,
а у ped — wantedByPolice. После FleeScene при ped.inVehicle у его текущей машины
задаются mission=1 и byte cruiseSpeed=10, затем создаётся Finished с ped=NULL.
Это не обязательно target vehicle. После Pause также создаётся Finished с ped=NULL.
Неизвестный тип завершает задачу без дополнительных действий. Во всех ветках Next
используется NULL вместо ped в Finished, поэтому collider actor там не меняется.
Порядок PC отличается от gta-reversed, где часть эффектов происходит до factory.

Control запоминает child до virtual GetTaskType. Только для типа 701 проверяется
started-таймер: stopped возобновляется с start=now, затем unsigned
`now >= start + interval` с исходным переполнением. После deadline child пытаются
прервать с urgent=1/event=NULL; при true создаётся Pause. Во всех остальных случаях
возвращается первоначально запомненный child, даже если callbacks заменили state.child.
В отличие от соседних timed-задач здесь нет раннего guard отсутствующего vehicle.

Backend владеет ресурсами и предоставляет стабильные живые views ped/vehicle.
Metadata reads наблюдают состояние; clock может измениться в callbacks. State.child
назначает scheduler, не factory. Clone storage отличается от source. Сервисы ссылок
получают owner handle и вид поля, не адрес поля. Подход соответствует ADR 0202
(`0202-ik-look-at-services.ru.md`); нового решения или намеренных отклонений нет.

## Oracle

`tools/prepare_steal_car_task_oracle.py` + `tests/steal_car_task_comparison.cpp`:
2560 случаев, 0 расхождений: 2048 широких (256 на метод), 256 directed Next и 256 Control.
Сравниваются все parent/clone поля, return handles, clock, semantic поля трёх ped
и двух автомобилей, порядок ownership/metadata/abort/allocation/constructors/speech,
а также semantic поля созданного child и его настоящий GetTaskType через vtable.
Native asserts дополнительно проверяют сохранность соседних битов ped/vehicle flags.
Есть отсутствующие handles, allocation failure, разные current/target vehicles,
player/non-player driver, criminal/non-criminal и callbacks, меняющие ссылки, actor,
clock и child. Child storage в профилях обнулён; padding/неинициализированные биты не
объявляются новым переносом child implementation.

Кроме целевых тел реально исполняются complex lifecycle `0x61A3B0`/`0x61A3D0`,
simple constructor `0x61A390`, EnterCarAsDriver constructor `0x6402F0`, EnterCar
constructor `0x63A220`, AutoDriver constructor `0x648F40`, Pause constructor `0x48E750`
(тело `0x1562630`), FleeScene constructor `0x4B8920`, CarDriveMission constructor
`0x63CC30`, CarDrive constructor `0x63C940` (переход `0x403E05`), IsPlayer `0x5DF8F0`.
Заменены только task allocation `0x61A5A0`, reference register/cleanup
`0x571B70`/`0x571A00`, speech `0x5EFFE0` и synthetic child metadata/abort/deletion.
Ни одна целевая функция или child constructor не заменяется; инструкции защиты
не пропускаются. Constructor hooks только наблюдают аргументы.

`tools/steal_car_task_mutations.json`: пойманы 8 из 8 компилируемых поломок:
очистка originalDriver без замены (14 расхождений), передача actor в Finished при
отсутствии target (21), возврат child после callbacks (120), речь до AutoDriver factory
(787), criminal check до FleeScene factory (21), cruise на target вместо текущей машины
(99), копирование driver/timer в clone (414), исключение deadline equality (786).

## Потребитель и границы

Новые API вызываются тестом; production host вызовов нет. Будущий потребитель —
NPC vehicle-theft task scheduling рядом с `SaBootstrapAmbientPeds.cpp` и
`SaBootstrapCarJack.cpp`, с backend существующей посадки и автопилота.
Этот PR не объявляет NPC угон подключённым к игре.

Не проверялись Unreal build, сцена, звук и performance. Полное выполнение детей,
native pools/reference manager, scheduler и engine wiring не переносились.
Next/Control требуют child там, где оригинал его разыменовывает. В AutoDriver-ветке
criminal actor должен иметь существующий current vehicle; в FleeScene-ветке он нужен
при inVehicle=true. Не моделируется исчезновение объектов внутри callbacks, в том
числе после снятия originalDriver reference. Game assets и извлечённые таблицы
не копируются; fixture остаётся в build.
