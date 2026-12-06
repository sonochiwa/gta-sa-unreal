# CTaskComplexFacial

Задача #302: все девять функций перенесены в `FacialTask.h/.cpp`, plain state и host handles,
без Unreal и native pointers. Первичный источник — `Almamu/gtasa-pc-matching`, GPL-3.0,
ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Task/TaskSecondary.cpp`
и `.h`; конструктор Pause — `src/Game/Task/TaskBasic.h`.
Исходник прочитан до переноса, затем проверены инструкции собственного EXE 1.0 US
SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.
Подход явных handles и host services соответствует ADR 0174/0181.

## Перенесено

| Адрес | Поведение |
| --- | --- |
| `0x690D20` Constructor | Убирает child, ставит оба request в -1, расходует один rand; chews при `int(float(rand)/32768*100) > 70`. talking/stop сбрасываются. Duration slots не трогает. |
| `0x690D80` GetTaskType | 305. |
| `0x690DA0` MakeAbortable | Только immediate priority 2 передаётся дочерней задаче; передаются исходные ped/event, результат возвращается. |
| `0x690DC0` CreateNextSubTask | Сначала dead-ped immediate abort; затем отложенный запрос, пауза после facial, жевание либо пауза. Queued request очищается до allocation. |
| `0x690F30` CreateFirstSubTask | Для игрока убирает chews, затем пауза 5000 мс, включая путь отказа allocation. |
| `0x690FC0` ControlSubTask | Dead-ped abort, stopAll, chat/talking association, завершение разговора и текущий facial request — в исходном порядке. |
| `0x691230` SetRequest | Записывает две пары type/time. |
| `0x691250` StopAll | Ставит stopAll только при текущем child type 303; иначе прежнее значение сохраняется. |
| `0x6928B0` Clone | После успешной allocation создаёт свежую randomized задачу. Не копирует запросы, флаги, child; при allocation failure не расходует RNG. |

Текущий и отложенный request — разные поля. Chat animation 12 отменяет только queued request,
ставит talkingLastFrame; если association 160 отсутствует, создаёт talking facial type 7
с duration 0. Жевание — facial type 8, duration 5000. Остальные паузы также по 5000 мс.
После неудачного abort обработка продолжается. stopAll/talking очищаются только на
соответствующих успешных путях. StopAll сам не прерывает child и не меняет запросы.

Повтор того же request для facial child обновляет start/interval/started его таймера,
оставляя timerStopped прежним. Request очищается, новая задача не выделяется.
При новом facial duration читается **после** allocation callback; запрос type уже захвачен,
а исходное поле request очищено. Child handle после виртуальных callback перечитывается
в тех местах, где его перечитывает EXE. Эти порядки включены в oracle.

Методы First/Next/Control возвращают candidate child, сами его не устанавливают в parent:
заменой и временем жизни владеет host task framework. Нулевой возвращённый handle означает
allocation failure. Для MakeAbortable/Next/Control/StopAll текущая child должна существовать,
как и в native-коде. Жизнью объекта child, освобождением и engine animation занимается host.
Неопределённые padding/vtable/pointer representations не перенесены.
Конструктор не инициализирует два duration поля EXE; Initialise сохраняет эти поля ядра.
У Clone сравниваются только поля, которые действительно пишет конструктор.

## Oracle и проверки

`tools/prepare_facial_task_oracle.py`, `tests/facial_task_comparison.cpp`,
`cmake/FacialTask.cmake`, опция `SA_FACIAL_TASK_EXE`.
Все объекты и associations синтетические; fixture остаётся в ignored build directory.
Контрольное слово x87 `0x7F`. Все девять entry points исполняются реально, включая:

- `0x61A390`/`0x61A3B0` конструкторы TaskSimple/TaskComplex;
- `0x690C70` CTaskSimpleFacial и inline-копии конструктора в parent;
- `0x48E750` CTaskSimplePause, включая перемещённое тело `0x1562630`;
- `0x5E0170` CPed::IsAlive (состояния 54/55), `0x5DF8F0` CPed::IsPlayer (типы 0/1);
- `0x48E800`/`0x690CA0` GetTaskType новых child и `0x821B40` преобразование x87.

Подменены allocation `0x61A5A0`, CRT rand `0x821B1E`, RenderWare association lookup
`0x4D68B0`, виртуальные metadata/abort операции host-owned текущей child.
Решения native parent, конструкторы новых child и ped predicates не подменены.
Behaviour дочерних ProcessPed/MakeAbortable и реальная загрузка анимаций этим oracle
не заявляются доказанными; ответ host-owned child задаётся раздельно для urgent/immediate.
Пропусков защиты и Unreal dependencies нет.

**4114 случаев, 0 расхождений**: восемь операций, случайные и граничные запросы/длительности,
все relevant ped states/types, child type facial/pause/other, queued/current requests,
stop/talking/chews, обе associations, оба приоритета abort, allocation failures,
RNG и края chew threshold. Сравниваются source state, обе child timers, описание
новой задачи, clone state, результат и точный порядок/аргументы host callback.
Callback могут менять child handle или duration источника; эти варианты проверены.
Timer cases включают unsigned now 0/INT_MAX/UINT_MAX и отрицательную duration.

`tools/facial_task_mutations.json`: **8/8 компилируемых поломок пойманы**:

1. `>=70` вместо `>70` — 14 расхождений.
2. Clone копирует source state — 1706.
3. Пропускается urgent abort вместо только immediate — 836.
4. Не очищается consumed queued request — 314.
5. stopAll очищается при отказе abort — 106.
6. Сбрасывается timerStopped при renewal — 9.
7. Duration захватывается до allocation callback — 172.
8. Chat отменяет current вместо queued request — 230.

Полная Release headless сборка, включая `sa_core_dll_interface_check`, прошла.
`ctest -j 8`: **483 passed, 0 failed, 0 skipped**, 27.89 секунды.
Public audit: **0 findings**, whitespace check staged diff — без замечаний.

## Потребители и границы

Порт пока вызывается только executable comparison; production consumer не подключён.
Названные будущие host-потребители — secondary tasks ambient peds в
`SaBootstrapAmbientPeds.cpp` и `SaBootstrapPedReactions.cpp`, speech bridge в `SaAudio.cpp`.
`AudioPedSpeechEntity::StopCurrentSpeech` должен получать текущую secondary facial task
и вызывать StopAll; здесь исправлен устаревший комментарий, но эта связь не добавлена.
Скриптовые StartFacialTalk/StopFacialTalk также остаются без реализации.
Наличие ядра не означает, что facial animations уже воспроизводятся в игре.

Новых отклонений от EXE нет, новой ADR не требуется. Не проверялись Unreal build/link,
game runtime, facial animation assets, визуальное отображение и производительность.
