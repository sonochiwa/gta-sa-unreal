# Пул sequences и CTaskComplexUseSequence (#278)

## Источники и адреса

Первым прочитан `Almamu/gtasa-pc-matching` (GPL-3.0), revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskBasic.{cpp,h}`. Затем проверены инструкции собственного
`gta_sa.exe` 1.0 US (SHA-256 из AGENTS.md).
Дополнительно прочитан `gta-reversed`, revision
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskComplexUseSequence.cpp`.

Перенесены все 9 entry points issue:

- `0x635450` UseSequence constructor;
- `0x6354A0` CreateNextSubTask;
- `0x6354D0` CreateFirstSubTask;
- `0x635530` ControlSubTask;
- `0x637100` Clone;
- `0x639730` MakeAbortable;
- `0x632D90` TaskSequences::Init;
- `0x632DD0` CleanUpForShutdown;
- `0x632E00` GetAvailableSlot.

Необходимые зависимости также перенесены: `0x632C10` Flush,
`0x632C70` последовательность Next с внешними progress/repeat references,
`0x636BC0` DeRegister, `0x6396C0` UseSequence destructor и его base child
cleanup `0x61A3D0`. Constructor base: `0x61A3B0`; allocation: `0x61A5A0`.
Nested type `0x113` подтверждён `0x635490` GetTaskType.

## Поведение и особенности

Пул состоит из 64 записей по 8 задач. GetAvailableSlot ищет только в выбранной
половине: ambient 0..31, mission 32..63. Слот должен быть не opened и иметь
нулевую первую задачу. Хвост может быть непустым: IsEmpty смотрит только tasks[0].
Поиск не резервирует слот и не меняет active/opened.

Init ставит active=-1, Shutdown active не трогает. Оба обходят все 64 записи:
сначала opened=false, затем Flush. Flush вызывает уничтожение всех ненулевых
задач по порядку, очищает слот после callback, затем обнуляет progress,
repeatMode и repeatProgress. Parent, child, references и flushWhenUnused сохраняются.

UseSequence constructor сбрасывает parent/child и progress, nestedProgress=-1,
repeatProgress=0, затем увеличивает references. Clone выполняет новую allocation
и constructor, копирует только progress/nestedProgress; repeatProgress не копируется.
Все счётчики имеют ширину 32 бита, increment/decrement сохраняют native wrap.

First/Next с id=-1 возвращают null. First клонирует задачу текущего progress;
если nestedProgress != -1 и clone имеет type 0x113, его progress заменяется этим
значением, а nestedProgress становится -1. Любое другое отрицательное значение,
в том числе -2, также передаётся — в exe проверяется равенство с -1, не знак.
Repeat progress вложенного clone не меняется этой операцией.

Next увеличивает progress. Без повторения завершает на индексе 8 или дыре.
При повторении на конце/дыре возвращается к нулю и увеличивает repeatProgress;
repeatMode=1 означает forever, прочие ненулевые значения завершают только при
равенстве счётчика с repeatMode, не при >=. Первый task повторяемой записи должен
существовать. Progress записи пула при этом не меняется: используются поля
самого UseSequence. Control возвращает текущий child, не меняя его, даже при id=-1.

Abort всегда сначала вызывает child MakeAbortable. Только если он ответил true,
есть event type DAMAGE (9), healthZero и addToEventGroup, ссылка снимается и id
становится -1. Последняя ссылка при flushWhenUnused очищает этот флаг до Flush.
Destructor делает DeRegister только при id!=-1, затем base уничтожает child
и очищает его после callback. Поэтому abort и последующий destructor не снимают
одну ссылку дважды. Native MakeAbortable не проверяет null child, несмотря на
такую защиту в gta-reversed; порт не добавляет новый успешный результат.

## Контракт и consumer

Runtime state содержит host handles, а не оригинальные адреса/offsets. Host
создаёт конкретные leaf tasks, выполняет их polymorphic Clone/Abort и уничтожает
их по handle; embedded UseSequence разрешается как typed core state. Это тот же
подход explicit task ownership/services, что в PedWaitingTasks (ADR 0202).
Новых отклонений и ADR нет.

Constructor/Clone требуют id 0..63. First допускает progress 0..7, Next -1..7;
для повторения требуется ненулевой первый task. Abort требует живой child и
valid id. После полного завершения Next не вызывается ещё раз за пределами массива.
Allocation UseSequence должна вернуть свежий объект или выбросить исключение:
в оригинальном Clone null из allocator затем разыменовывается (0x637175).
Перенос поведения access violation при OOM и invalid indices не проверяется.

`TaskSequenceExecution` пока не вызывается production host. В хосте уже есть
упрощённый `ScriptTaskSequences`/`ScriptPedTaskState` из ScriptPedTasks.h;
новый пул с ним пока не объединён. Место будущего подключения —
`SaScriptWorld.cpp` и `SaScriptPlayerTasks.cpp` для OPEN/PERFORM_SEQUENCE_TASK и
управления native refcounts. Новые API сами по себе не завершают механику игры.
Unreal не собирался, игра не запускалась, производительность не измерялась.

## Проверка

`tools/prepare_task_sequence_execution_oracle.py`,
`tests/task_sequence_execution_comparison.cpp`, `SA_TASK_SEQUENCE_EXECUTION_EXE`:
1746 случаев, 0 расхождений. 327 searches, 6 init/shutdown dirty pools,
36 constructor/clone cases, 288 First, 800 Next, 256 Abort, 32 destructors,
1 released-id Next/Control. Сравниваются все моделируемые поля, refs и ordered
allocation/leaf interface traces, включая видимый слот во время destructor.

Pool/UseSequence bodies, Flush, repeat arithmetic и nested UseSequence::Clone
исполняются в exe без подмены. Для вложенного UseSequence вызывается настоящий
0x637100 и сравнивается refcount его записи пула. Обычные leaf tasks — тестовые
polymorphic объекты с управляемыми Clone/Abort, allocation/destruction serviced;
их игровая логика не входит в эту задачу. Отказ Clone обычного leaf проверен;
null allocation самого UseSequence исключён по описанному native precondition.
Fixtures содержат только синтетические данные, converted content не нужен.

`tools/task_sequence_execution_mutations.json`: пойманы 7/7 намеренных ошибок:
перестановка половин пула, проверка второго task вместо первого, очистка слота
до destructor, копирование repeat progress в clone, игнорирование отрицательного
nested progress кроме -1, остановка repeat по >=, игнорирование addToEventGroup.
Все варианты компилировались, исходники восстановлены; проверка повторена на
окончательном наборе с настоящим nested Clone.

Полная Release-сборка и DLL-interface compilation прошли.
Общий CTest: 483 passed, 0 failed, 0 skipped, 30.98 s. Остальные headless tests
использовали существующий локальный content; новый oracle content не читает.
