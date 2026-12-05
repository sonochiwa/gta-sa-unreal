# Условия ожидания лидера и посадки ped (#266)

## Источники и адреса

Первым прочитан `Almamu/gtasa-pc-matching` (GPL-3.0), revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`:
`src/Game/Task/TaskBasic.{cpp,h}`, `TaskCarAccessories.{cpp,h}`.
Затем проверены инструкции собственного `gta_sa.exe` 1.0 US (SHA-256 из AGENTS.md).

- Leader: `0x5F67F0 Clone`, `0x5F6870 GetTaskType` (0x116),
  `0x6356A0 MakeAbortable`, `0x6356C0 ProcessPed`.
- PedInCar: `0x649620 Constructor`, `0x649680 GetTaskType` (0x341),
  `0x649690 MakeAbortable`, `0x6496A0 Destructor`, `0x649700 ProcessPed`,
  `0x64A520 Clone`.
- Дополнительно перенесены необходимые lifetime/base branches:
  `0x5F67B0` leader constructor, `0x635540` base constructor,
  `0x6355E0` base destructor (`0x5F67E0` leader destructor),
  `0x635640` WaitUntilAreaCodesMatch::ProcessPed и специализированная ветвь
  `0x62F370` StandStill(1000, true, false, 8.0).
- Используется существующий core `DuckTask::ControlDuckMove`, `0x6923F0`.
  Queries/boundaries: `0x681740` active task, `0x6010A0` GetTaskDuck(false),
  `0x571B70` register reference, `0x571A00` cleanup, `0x61A5A0` allocation,
  `0x4D4610` BlendAnimation. `0x5DEC00` SetMoveState — простая запись move state;
  `0x5DF8F0` IsPlayer исполняется oracle без подмены.

## Поведение

Leader сначала выполняет base condition: отсутствие target завершает задачу
даже во время entry/exit. Иначе ждать окончания перехода, затем равенства
байтов area codes. В машине при ожидании StandStill не вызывается.
На ногах сохраняются timer start, move/animation state, нулевой player blend,
idle animation и обе пары GetTaskDuck/ControlDuckMove. Forever=true делает
StandStill result false; другие варианты generic StandStill не входят в этот API.
Действительный DuckTask::ControlDuckMove вызывается и в core, и в exe oracle;
сравниваются его итоговые moveX/moveY/inControl, а не только вызов сервиса.

При завершении collision включается. Иначе при первом обнаружении собственной
активной задачи collision выключается и ставится latch. После этого active task
больше не запрашивается, даже если host отдельно изменил collision flag.
Abort с priority ровно 2 включает collision и возвращает true; другие priorities
ничего не меняют. Abort не сбрасывает latch.

PedInCar всегда сначала ставит move state STILL (1), даже при null target.
Наличие GO_TO_CAR_DOOR_AND_STAND_STILL (0x320) защёлкивает walkingToDoor.
После исчезновения этой задачи ожидание завершается. До её первого появления
проверяется CAR_GET_IN (0x327), затем stuckUnderCar только для не-player ped,
затем inVehicle. При наличии door task остальные ранние условия не проверяются:
в том же кадре вернуть true можно лишь по inVehicle. Abort всегда true.

Clone получает новую allocation и новый reference-slot; parent, timer/progress
и flags не копируются. Allocation failure возвращает null без регистрации.
Destructor очищает reference только при ненулевом target; слот не обнуляется
самостоятельно. Initialize вызывается на свежем объекте, Destroy ровно один раз
перед освобождением. State нельзя копировать/перемещать: reference-slot должен
оставаться по стабильному адресу. Host может обнулить target при удалении ped.

Контракты handles, allocation и stable reference slots следуют ADR 0202 и
существующему WaitPedOutCar. Активные задачи и duck pointer разрешает host;
арифметика duck не заменяется callback. Новых игровых отклонений и ADR нет.

## Consumer и ограничения

`python tools/core_host_usage.py PedWaitConditions`: 0 host, 0 core callers.
Это изолированный core port, не законченная игровая механика.
Будущее подключение leader wait — `SaBootstrapPlayerGroup.cpp` /
`SaBootstrapPedGroupMembership.cpp` при смене interior лидера;
car wait — `SaBootstrapCarJack.cpp` или `SaBootstrapAmbientPeds.cpp` в очереди
посадки пассажира. Их wiring этой задачей не выполнен и не проверен.
Unreal не собирался, игра не запускалась, производительность не измерялась.
Внутренности allocation, task lookup, reference registry и animation host
не сравнивались. Generic StandStill с другими constructor arguments не портируется.

## Проверка

`tools/prepare_ped_wait_conditions_oracle.py`,
`tests/ped_wait_conditions_comparison.cpp`, `SA_PED_WAIT_CONDITIONS_EXE`:
1245 случаев, 0 расхождений. 1024 комбинации leader state/input flags,
192 комбинации car state/input, 21 abort boundary, 8 lifecycle/clone случаев.
Сравниваются результаты, timer/progress, collision/movement/player blend,
duck movement и ordered service trace. Клонирование выполняется исходными
constructors, failure path также проверен. Reference адреса сравниваются с
собственными слотами source/clone. В Unicorn пропущена только неподдерживаемая
пара push ss/pop ss protection helper `0xCB73F2`; ProcessPed и ControlDuckMove
не подменяются. Duck timeStep проверен на 0, 0.5, 1, 2, 4.

`tools/ped_wait_conditions_mutations.json`: пойманы 6/6 намеренных ошибок:
игнорирование entry/exit, collision latch, walking latch, player guard при
stuckUnderCar, копирование walking progress в clone, пропуск второго duck control.
Все варианты компилировались, исходники восстановлены.
Release-сборка всего core и DLL-interface compilation прошли.
Общий CTest: 483 passed, 0 failed, 0 skipped, 29.99 s.
После расширения timeStep cases повторены все 6 мутаций, снова 6/6 пойманы;
после восстановления targeted CTest проходит.
Существующий локальный converted content использован другими headless tests;
новому oracle он не нужен.
