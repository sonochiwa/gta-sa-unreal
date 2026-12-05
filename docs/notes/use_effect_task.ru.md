# CTaskComplexUseEffect

Issue #329. Основной источник: Almamu/gtasa-pc-matching (GPL-3.0),
`src/Game/Task/TaskBasic.{cpp,h}`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Также прочитан gta-reversed `Tasks/TaskTypes/TaskComplexUseEffect.cpp`,
ревизия `7beed6d04dc4a113dcce06e096c1d432882896de`.
Порядок обращений и float operations сверены с собственной 1.0 US:
SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Жизненный цикл и выдача задач

- `0x6321F0` constructor обнуляет parent/subtask, attractor/ped и abort,
  сохраняет effect/entity, задаёт moveState=4 и регистрирует entity reference.
- `0x632260` GetTaskType возвращает 233.
- `0x632270` destructor вызывает DeRegisterPed только при одновременно
  ненулевых ped/attractor, затем очищает entity reference, затем base
  `0x61A3D0` удаляет child и обнуляет subtask после callback.
  Отдельного cleanup ped reference здесь **нет**, как и в исходных инструкциях.
- `0x636710` Clone выделяет новую задачу и повторяет constructor по текущим
  effect/entity. Parent, child, attractor/ped, moveState и abort не копируются.
  Allocation callback может изменить исходные effect/entity до их чтения;
  отказ выделения даёт null.
- `0x632460` First сначала cleanup старой ped reference, записывает входной
  ped и регистрирует новую reference. Используется входной ped, даже если
  callback очистил хранимое поле. При ненулевом abort attractor=0. Иначе при
  entity или scripted effect index>=0 вызывается RegisterPedWithAttractor
  с текущими effect/entity/moveState. Сохранённый result attractor определяет
  GetTaskForPed либо создание None. Если attractor существует, а его задача
  null, дополнительный None **не создаётся**.
- `0x632420` Next при ненулевом attractor получает relevant attractor и
  сравнивает его с **сохранённым до callback** прежним attractor. При равенстве
  вызывает GetTaskForPed именно прежнего attractor, иначе возвращает null.

## Отмена и Control

`0x6322F0` MakeAbortable сначала вызывает child MakeAbortable(ped,priority,event).
При отказе собственное состояние не очищается. После согласия вызывает
DeRegisterPed(ped,currentAttractor), игнорирует его bool result, затем
attractor=0 и ped=0. Состояние остаётся видимым manager во время callback.

Далее только при event и типе текущего child=915 (GoToAttractor) сохраняется
reference к его attract position, **перед** virtual event-type call. Для
collision events 2/3 проверяется строгое 2D squared distance <2.25 от actor
до этой точки. Затем читается other ped из event. При его наличии такое же
строгое сравнение и moveState=1 выставляют abort=1. Z игнорируется. Имеющийся
abort не очищается при остальных исходах. Callback может сменить child handle,
но reference к сохранённой точке должна оставаться валидной.

`0x632570` Control для pedType=6 сначала запрашивает player Wanted; при level!=0
запрашивает его ещё раз для существующего WantedCanCopJoinPursuit. При true
и согласии child на срочную отмену (priority=1,event=0) вызывает DeRegisterPed
и возвращает null. В отличие от MakeAbortable этот путь **не обнуляет** поля
ped/attractor. Иначе берётся task текущего attractor или вызывается virtual
First. Optional firstSubTask service позволяет host derived override;
без него исполняется FirstUseEffect.

## Host и oracle

Effect/entity/ped/attractor/task — host handles, а не указатели exe.
State принадлежит владельцу мира, services дают reference ownership,
attractor backend, child/event virtual interface, Wanted и allocation.
Это существующий подход ADR 0202. Callbacks могут менять state, но не
инвалидировать storage и сохранённые references. Host task manager отвечает
за назначение возвращённого child handle и его полноценный destructor.
Wanted queries используют уже перенесённый WantedCanCopJoinPursuit и
полный PursuitWorld host adapter, не отдельную формулу разрешения погони.

`prepare_use_effect_task_oracle.py` + `use_effect_task_comparison.cpp`:
2304 случая, 0 расхождений. 256 lifecycle sequences: constructor/type,
мутация running state, Clone, destruction clone/original, сброс references,
allocation failure и изменение source при allocation. Ещё 2048 случаев
(по 512 Abort/Next/First/Control): sticky abort byte, null/matching/different
attractor, scripted/non-scripted/last/out-of-range effects, registration success
и failure, null task при действующем attractor, wanted level/backoff/capacity,
child abort acceptance, priority/events, virtual First override, callback mutations,
2D boundaries/соседние floats, разные Z и matrix/placement positions.
Сравниваются все значимые task fields, результаты и полный упорядоченный
trace обращений со снимками state в момент каждого вызова.

Все восемь тел исполняются в Unicorn. Attractor manager не подменён:
исполняются `0x5EE190` GetManager на готовом instance, `0x5EFCA0` Register,
`0x5EF980` его template body, `0x5EEE30` RegisterPed,
`0x66B640` GoToAttractor constructor, `0x5EECA0` SetTaskForPed,
`0x5EC500` GetTaskForPed, `0x5EBF50`/`0x5EB7B0` GetRelevantAttractor,
`0x5EBD70`/`0x5EBCB0` registration queries,
`0x5EC850`/`0x5EC740`/`0x5EC5B0` DeRegisterPed и внутренние обходы/erase vectors.
Используется существующий seat с дополнительным ped, чтобы удаление
проверяемого ped не требовало уничтожения seat. Реальная регистрация
создаёт GoToAttractor, помещает его в pending tasks, GetTaskForPed отмечает
used и удаляет из pending vector. C++ test adapter воспроизводит ответы
этого backend profile; проверяется контракт самого UseEffect, а не новый порт
полного manager. Backend containers не заявляются отдельным результатом.

Также исполняются `0x6F9F60` scripted index lookup на синтетических effect
records, `0x4AF460` active-effect query для model без 2dfx,
`0x56E230` FindPlayerWanted, `0x562FB0` CanCopJoinPursuit с пустым pursuit list,
`0x5EA110`/`0x5EA1C0` attractor position/heading,
`0x53CBE0` heading math, `0x40FE00`/`0x406DA0` vector math,
base constructors `0x61A3B0`/`0x61A390` и destructor `0x61A3D0`.
Новые seat allocations проверяются с исчерпанным host attractor pool;
существующий seat и GoTo task проходят настоящий успешный путь.

Обслуживаются только task allocation `0x61A5A0`, attractor-pool allocation
`0x5EA9F0` (отказ), entity references `0x571B70`/`0x571A00` и synthetic
backend child/event virtual calls: abort/type/deletion/derived First.
Manager entry hooks только наблюдают аргументы; в mutation scenarios меняют
owner state и продолжают исходное тело. Защитные инструкции не пропускаются.
Оригинальные effect tables и assets не извлекаются; records перезаписаны
синтетическими входами только в памяти Unicorn.

Восемь compiling mutations проверяют default move state, clone running state,
sticky abort, очистку до согласия child, collision radius equality,
moveState collision ped, cache прежнего attractor и сохранение полей Control.
Результаты мутаций, Release/DLL сборки и всего ctest приведены в PR.

## Потребители и непроверенное

Новые APIs пока вызывают только тесты. Named host consumers для подключения —
SaBootstrapPedAttractors.cpp (manager/registry adapter) и dispatcher
SaBootstrapPedReactions.cpp. Уже работающие population/seat-use сценарии
сами по себе не подключают общий CTaskComplexUseEffect.

Нет Unreal build, host wiring, игровой сцены или performance proof.
Не заявляются полное создание/удаление attractor backend, остальные его типы,
active model-effect enumeration, displacement полной cop pursuit list,
исполнение дочерних tasks и реальных событий. Проверены finite world
coordinates; NaN/Inf, float overflow и невалидные handles/storage не входят
в контракт. Новых намеренных отклонений от алгоритма нет. Fixtures находятся
только в игнорируемом build.
