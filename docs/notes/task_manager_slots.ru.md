# CTaskManager: слоты, владение и запросы дерева

Issue #133. Перенесены все 12 перечисленных функций в внутренний
`jumptask::TaskManagerSlots`. Общий LastOf уже используется действующим
исполнителем PedJumpTask; теперь он делает виртуальный GetSubTask так же,
как EXE, и проверяется тем же оракулом. Это не полный ManageTasks.

## Источник и адреса

Адаптирован Almamu/gtasa-pc-matching,
revision `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskManager.cpp` (GPL-3.0). Прочитаны инструкции EXE 1.0 US.
Источники разрешены ADR 0174/0181. Используются существующие классы
Task/Simple/Complex, Context и unique_ptr, без новых host services или ADR.

- 0x6816A0 — constructor: пять primary и шесть secondary слотов, ped context.
- 0x6816D0 — destructor: primary по порядку, затем secondary.
- 0x6817D0 — FindTaskByType: только дерево указанного primary priority.
- 0x681810 — GetTaskSecondary: указанный secondary slot.
- 0x681820 — HasTaskSecondary: сравнение корней, null совпадает с пустым слотом.
- 0x681850 — Flush: удаление и обнуление всех слотов.
- 0x6818A0 — FlushImmediately: immediate abort, удаление только согласившихся.
- 0x681970 — статический GetLastTaskOf, общий LastOf.
- 0x6819A0 — StopTimers: вызовы только primary roots, не secondary и не descendants.
- 0x681A00 — GetLastTaskOf для указанного priority.
- 0x681B60 — SetTaskSecondary: identity no-op, замена владельца, AddSubTasks,
  отбрасывание дерева, которое не закончилось simple task.
- 0x681BD0 — ClearTaskEventResponse: удалить temporary slot 1, иначе slot 2.

Повторно используются уже имеющиеся AddSubTasks/SetNextSubTask (0x681A30 /
0x681920), Complex::SetSubTask (0x61A430) и Task::StopTimer (0x421180).
Внутренний Task получил виртуальные GetSubTask и StopTimer: Simple возвращает
null, Complex — имеющийся sub, базовый StopTimer пустой как в оригинале.
LastOf используется PedJumpTask при создании и обработке дерева задачи.

## Существенные детали

Управляемый слот остаётся наблюдаемым, пока заканчиваются деструктор и
освобождение задачи. Поэтому Destroy сначала делает delete slot.get(), а
затем release. unique_ptr::reset очистил бы слот до деструктора, что
отличается от EXE. Всё остальное владение остаётся обычным unique_ptr.
Деструкторы задач и освобождение памяти не должны бросать исключения.

FindTaskByType берёт первый совпадающий тип, но запрашивает GetSubTask даже
у совпавшего узла. Порядок виртуальных запросов проверяется трассой.
GetLastTaskOf возвращает последний узел независимо от его IsSimple: проверка
простоты принадлежит вызывающему. Null возвращает null.

FlushImmediately передаёт исходный ped context, priority=2 и null event.
Отказ от отмены сохраняет задачу и её слот. Flush и деструктор не спрашивают
разрешения. ClearTaskEventResponse не очищает оба response slot за один вызов.
SetTaskSecondary с тем же указателем ничего не удаляет и не создаёт заново.

Предусловия: priority 0..4, secondary slot 0..5, ациклическое дерево,
один владелец каждого объекта и context, живущий дольше менеджера.
Передача уже принадлежащего другому слоту указателя не поддерживается,
как и в EXE. Это перенос вычислений/владения, не x86 object layout.

## Оракул

`tools/prepare_task_manager_slots_oracle.py`,
`tests/task_manager_slots_comparison.cpp`: **236 случаев, 0 расхождений**:
160 lifecycle, 64 запросов и 12 установки secondary дерева.

Единственная подмена в EXE — task allocation 0x61A5A0. Настоящие Pause,
IgnoreWeaponRange и Sequence исполняют constructors, virtual getters,
MakeAbortable, StopTimer, создание subtask и деструкторы. Оракул наблюдает
записи освобождения task pool, а не заменяет delete пустой функцией.
Трасса содержит все слоты в момент удаления. В тесте ядра wrappers лишь
наблюдают виртуальные вызовы и deallocation, затем делегируют имеющимся
реализациям Pause/Sequence/IgnoreWeaponRange. Они не заменяют их поведение.

Проверены пустые/полные наборы, отказ immediate abort, обе response slots,
HasTaskSecondary(null) при наличии и отсутствии пустого secondary slot,
пять priority и шесть secondary indexes, глубина дерева 0..3, type match
в корне/листе, отсутствие типа, event identity и передача ped context.
Установка secondary проверяет простой task, пустой complex (удаляется),
complex с созданным Pause child и повторную установку того же указателя.

Для complex fixture EXE Sequence клонирует шаблон Pause, а существующий
one-shot core Sequence передаёт заранее подготовленную дочернюю Pause.
Идентичности нормализованы; проверяется установка, построение и проверка
листа менеджером, не клонирование или полное владение шаблонами Sequence.
Удаление таких деревьев после этой проверки не входит в её результат;
удаление primary/secondary roots проверяется отдельно на настоящих leaf tasks.
Прочие типы complex tasks, отказы allocation во время построения дерева и
сложное завершение через родителей этим оракулом не доказаны.

Пойманы 5/5 разных намеренных ошибок, все компилировались:
- Слот очищается до деструктора: 676 расхождений.
- Immediate flush удаляет отказавшиеся задачи и пропускает abort: 1585.
- StopTimers включает secondary: 1325.
- ClearTaskEventResponse удаляет оба response slot: 40.
- FindTaskByType ищет соседний priority: 466.

Поломки отменены, вывод оракула снова совпадает. Фикстуры, спецификация
поломок и журналы остаются в игнорируемом Build/headless. Игровые ресурсы
не нужны, bytes/tables EXE не записываются в Git. Общая Release-сборка,
полный CTest и public audit приведены в PR.

## Потребитель и границы

Общий LastOf вызывается действующим PedJumpTask при инициализации и
Process. Игровой путь PedIntelligence/PedJump достигается из
ASaBootstrapGameMode::UpdatePed (SaBootstrapGameMode.cpp).
Новый контейнер TaskManagerSlots пока используется только сравнением:
будущий потребитель — общие primary/secondary slots в PedIntelligence и
script/event adapters, достигаемых из SaBootstrapPedReactions.cpp и
SaBootstrapGameMode.cpp. Он не заменяет текущий dispatcher этим PR.

Не перенесён полный CTaskManager::ManageTasks. StopTimer проверен с настоящим
пустым базовым поведением: особые таймеры других task subclasses требуют
их собственных overrides. Общая игровая реакция на очистку задач, Unreal,
visuals и производительность не проверялись. На quick path игра не запускалась.
