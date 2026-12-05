# Очередь и владение задачами ped attractor

Issue #239. Источник: Almamu/gtasa-pc-matching, GPL-3.0,
`Game/Peds/PedAttractor.{cpp,h}`, ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесённые функции

- `0x5EB5B0` GetTailOfQueue: последний arrived ped, либо 0 для пустого списка.
- `0x5EC410` destructor: сначала очистка entity reference, затем освобождение
  массивов pairs, arrived, attracted именно в этом порядке. Задачи не удаляются,
  общий ms_tasks не меняется. Само поле entity не обнуляется сверх действий
  callback очистки. В исходнике это три raw vector deallocation, не Flush пар.
- `0x5EC500` GetTaskForPed: первая matching ped pair. Если task ещё не выдана,
  только первое её вхождение удаляется из общего списка pending; затем
  usedTask=true, в том числе для null task. Повторная выдача общий список не меняет.
- `0x5EECA0` SetTaskForPed: для существующей пары невыданная ненулевая старая
  задача сначала удаляется из pending, затем вызывается virtual delete.
  После callback записываются только task и usedTask=false; изменения других
  полей пары callback-ом сохраняются. Новая задача, включая null, добавляется
  в pending. Для новой пары slot=-1, matchId=0, usedTask=false.
- `0x5EC5B0` DeRegisterPed: удаляется только первая matching pair, без удаления
  её task. Если ped найден в attracted, удаляется только первое вхождение и
  возвращается true; иначе вызывается виртуальный BroadcastDeparture.
- `0x5EEF80` BroadcastArrival: новый ped добавляется в arrived, его первое
  вхождение удаляется из attracted. Каждому оставшемуся attracted ped выдаётся
  GoToAttractor с одним и тем же текущим arrived count, новой позицией/heading,
  queueTime и moveState=4. Уже прибывший ped не запускает этот проход повторно,
  но всё равно получает свою задачу. Head получает UsePaired только для type=7,
  иначе Use; остальные — Wait со своим queue slot. Отказ выделения записывает
  null через обычный SetTaskForPed. Для Wait slot вычисляется после успешного
  выделения; параметры GoTo вычисляются до выделения. Возвращается true.

## Границы и существующие зависимости

AttractorQueueState хранит handles и переносимые векторы. AttractorPendingTasks
явно заменяет общий ms_tasks. Адрес entity должен оставаться стабильным;
delete callback может менять текущую TaskPair, но не инвалидировать хранилища
пар и очередей. Методы factory разделены на allocate/initialize для точного
порядка и отказов выделения. В initialize callback хост знает свой attractor.
Использован существующий подход ADR 0202; нового решения/отклонения от exe нет.

Виртуальные операции вынесены в сервисы: тип, IsAtHeadOfQueue, ComputeAttractPos,
ComputeAttractHeading и BroadcastDeparture. Их следует привязать к нужному
конкретному attractor, а не угадывать по одному типу очереди. Существующие
ped_attractor::ComputeAttractPos/Heading и GetQueueSlot используются тестовым
backend; ShelterAttractor предоставляет свою геометрию и departure. Полный
базовый BroadcastDeparture (`0x5EF160`) этой задачей заново не переносится:
здесь доказан его виртуальный вызов из DeRegisterPed, не его внутренний AI.

Зависимости oracle: `0x5EB530` базовый IsAtHeadOfQueue, `0x5E9680` вариант
Shelter (всегда true), `0x5EA110` ComputeAttractPos, `0x5EA1C0` ComputeAttractHeading,
`0x5EB550` GetQueueSlot. Настоящие конструкторы задач: `0x66B640` GoToAttractor,
`0x6326F0` UseAttractor, `0x6331A0` UsePairedAttractor, `0x6325F0` WaitAtAttractor,
с базовым `0x61A3B0`. RNG `0x821B1E` задаётся тем же CRT LCG, что CrtRandom.

## Доказательство

`prepare_attractor_queue_tasks_oracle.py` исполняет все шесть целевых функций,
их vector insert/erase, перечисленную геометрию и конструкторы задач в Unicorn.
Векторы синтетические и заранее имеют свободную ёмкость. Allocator,
`0x8214BD` освобождение памяти, `0x571A00` очистка entity reference,
произвольный virtual task delete и virtual departure обслуживаются callback.
Getter типа возвращает заданное свойство. Для head проверены исходные
base/Shelter тела; это проверка интерфейса dispatch, не полная интеграция
всех классов attractor.

3072 случая, 0 расхождений: по 512 для Tail, Get, Set, DeRegister, Arrival,
Destructor. Проверены состояния обеих очередей, всех пар и pending list,
seed RNG, поля созданных задач и порядок callbacks. Есть дубликаты ped/task
в списках, null/used задачи, все четыре типа выделения и маски его отказов,
повторное прибытие, scripted/head/не-head, изменение пары внутри delete.

Мутации в `tools/attractor_queue_tasks_mutations.json` проверяют tail/head,
повторное удаление уже выданной задачи, удаление всех дубликатов, удаление
used task, delete до удаления из pending, пропущенное удаление пары,
предыдущий arrived count для GoTo и неверный type для UsePaired. Результат
мутаций, полной Release-сборки и всего ctest указан в PR. Фикстура синтетическая
и находится только в build.

## Потребитель и что не проверено

Новый API пока не вызывается production host. Имеющиеся PedAttractors,
PedAttractorUse и ShelterAttractor уже используются хостом; будущие потребители
очереди — SaBootstrapPedAttractors.cpp, SaBootstrapAmbientPeds.cpp и адаптер
ped tasks. Существующая регистрация ped сама новый API не подключает.

Не подключены scheduler, выполнение созданных задач и полное владение ими
в host. DeRegister проверен с заданным virtual departure; полный базовый
departure, перераспределяющий sequence-задачи, здесь не доказан. Перераспределение
памяти при переполнении native vector не сравнивается: это граница аллокатора,
в core контейнеры растут стандартно. Вычислительные сервисы должны записывать
позицию/heading для живого effect; исходные неинициализированные outputs при
отсутствии effect не являются поддерживаемым входом BroadcastArrival.
Unreal, сцены игры и производительность не проверялись (quick path).
