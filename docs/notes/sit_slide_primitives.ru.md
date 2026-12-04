# SitIdle и SlideToCoord: состояние и жизненный цикл

Issue #228. Сначала прочитаны все 12 функций списка в gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Task/TaskBasic.h/.cpp`
и `TaskGoTo.h/.cpp` (GPL-3.0). Затем проверены инструкции GTA SA 1.0 US и
gta-reversed `7beed6d04dc4a113dcce06e096c1d432882896de`,
`TaskSimpleSitIdle.h/.cpp`, `TaskSimpleSlideToCoord.h/.cpp` и
`TaskSimpleRunNamedAnim.h/.cpp`. Атрибуция сохранена в новых исходниках.

## Что добавлено

- `0x631160` SitIdle constructor, `0x6311A0` GetTaskType (221), `0x636280`
  Clone: отдельное состояние PedSitIdleState. Clone сохраняет длительность
  int32 и выбор ступеньки, создаёт пустой таймер и не наследует ассоциацию.
  Родительской ссылки в этом переносимом состоянии нет.
- `0x66C3E0` SlideToCoord basic constructor: копирует координаты, направление
  и скорость, firstTime=true, runningAnimation=false. Оригинал не записывает
  endTime; переносимый конструктор принимает предыдущие биты явно.
- `0x66C450` named constructor: сохраняет clip/block, полные uint32 flags,
  blend, длительность int32 и runInSequence, выставляет оба флага и
  endTime=0xFFFFFFFF.
- `0x66C440` GetTaskType возвращает 934.
- `0x66D300` Clone выбирает конструктор по runningAnimation, сохраняет
  конфигурацию, но не текущие firstTime/endTime. Для basic clone передаются
  биты нового хранилища, отличные от исходного объекта.
- `0x66C4D0` MakeAbortable без анимации возвращает true, иначе передаёт
  priority/event и результат существующей анимационной задаче.

Basic constructor в проверенном exe проходит через патч-переход `0x4016A2`,
который только устанавливает vtable. Он выполняется в oracle. Исправление
неинициализированного таймера, предлагаемое опцией gta-reversed, не включено.
Прочие биты упакованного байта флагов — не состояние gameplay: представлены
только firstTime/runningAnimation. Неприсвоенные именованные поля basic
варианта не читаются. x86 vtable, padding и размещение указателей не переносятся.

## Потребители и сохранённые ограничения

PedSitSequence теперь непосредственно содержит PedSitIdleState вместо пары
animation/timer; его старт анимации читает конфигурацию этого состояния.
Последовательность вызывается через существующий SaBootstrapPedAttractorUse.
Её прежние ProcessSitIdle, переходы, callback и abort-поведение сохранены.
Существующие `0x6311B0` destructor, `0x6311E0` MakeAbortable,
`0x631260` StartAnim и `0x637A60` ProcessPed просмотрены, но не расширены.
В частности, прежнее отсутствие IK-glances не выдаётся за законченный порт.

В SaScriptPlayerTasks::PlayerTaskWalk существующая инициализация скольжения
игрока использует named constructor: начальные first/running/endTime и flags
clip берутся из core. Host по-прежнему самостоятельно выполняет ProcessPed
`0x66C4E0`, который не входит в issue; его алгоритм не менялся. Basic ctor,
Clone и MakeAbortable пока не имеют нового production-вызова. Общий реестр
задач и новая иерархия не добавлялись.

## Доказательство

Scaffold создан `tools/new_oracle.py`, используются ExeOracle и OracleFixture.
Оригинальный exe проверяется по SHA-256, x87 control word 0x7F. Native тела
базовых конструкторов, строкового копирования и CTaskSimpleAnim::MakeAbortable
`0x61A790` выполняются без подмены. Подменены только task allocation `0x61A5A0`
и поиск отсутствующего animation-block ресурса `0x4D3940`.

2048 случаев: 512 SitIdle constructor/Clone/type, 1024 Slide constructor/Clone/type,
512 abort. Полные IEEE-биты координат/heading/speed/blend копируются без
вычислений; проверены знаковые края длительности, полные флаги, строки
включая 23 символа clip, отказ выделения task-объекта, свежесть Clone и
неизменность исходного состояния. Хранилище, возвращаемое allocator-service,
заполнено независимо от исходного объекта. Для abort проверены точный вызов
делегата, priority, результат и изменения ассоциации/finished/holdLastFrame.
Отдельная проверка передаёт ненулевой event без изменения его идентичности.

Нативные abort-случаи ограничены null event и partial association; вызываемый
существующий RunAnim не доказывается этим набором для других событий или
full-body animation. Поиск/streaming клипов, базовый ProcessPed анимации и
Unreal не проверены. Отказ выделения самого task проверен; исключения при
выделении памяти внутри std::string не моделировались и не обещаются как
возврат null. Host использует свои существующие clip lookup/animation code.

Явные входы и делегирование существующей логике следуют ADR 0202. Нового
контракта host и преднамеренного отклонения от измеренного поведения нет.
Core, DLL-интерфейс с обоими новыми public headers и все headless targets
собраны. Собственное сравнение: 2048 случаев, 0 расхождений; существующий
ped_attractor_use_behavior и sit_sequence_lifecycle comparison также прошли.
Общий ctest: 396 passed, 0 failed, 4 skipped из 400, 81.42 с. Без контента
пропущены timecycle, plane, stencil_shadows и occlusion executable comparisons.

`tools/mutation_check.py` с `tools/sit_slide_primitives_mutations.json` поймал
4 из 4 компилируемых поломок: перезапись basic endTime (384 расхождения),
усечение flags до 16 бит (384), наследование firstTime/endTime в Clone (192),
подмена priority на immediate (нарушение передачи priority и нативных эффектов).
Два первых варианта заменений вызвали unused-parameter warning-as-error;
они не засчитывались. В окончательном манифесте все четыре замены компилируются.
Исходник после мутаций восстановлен и пересобран до общего прогона.
Unreal, runtime и производительность не проверялись.
