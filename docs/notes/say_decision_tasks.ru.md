# Say, ScratchHead, SetCharDecisionMaker

Задача #163: перечисленные функции трёх простых задач перенесены в
`SayDecisionTasks`. Источник — Almamu/gtasa-pc-matching,
ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0:
`src/Game/Task/TaskSecondary.h`, `TaskAnims.h`, `TaskBasic.h/.cpp`,
`src/Game/Peds/PedIntelligence.cpp`. Эталон — GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x48E360` → `0x15655E0` | Say: ID, длительность, пустой таймер |
| `0x48E390` | Say::Clone: только ID/длительность, новый пустой таймер |
| `0x48E420` | Say::GetTaskType: 301 |
| `0x48E430` | Say::MakeAbortable: true |
| `0x48E440` | Say::ProcessPed: установка/возобновление таймера, запрос речи, проверка срока |
| `0x48E4E0` | Say::~Say: собственных ресурсов нет |
| `0x48DF30` → `0x1562470` | Дополнительно: ScratchHead constructor recipe |
| `0x48DF60` | ScratchHead::Clone: свежий recipe, не копия текущей анимации |
| `0x48DFD0` | ScratchHead::IsInterruptable: false |
| `0x46A470` → `0x1565670` | SetCharDecisionMaker constructor |
| `0x46A490` | SetCharDecisionMaker::Clone: тот же type |
| `0x46A4F0` | GetTaskType: 271 |
| `0x46A500` | MakeAbortable: false |
| `0x46AF10` | Destructor: собственных ресурсов нет |
| `0x635430` | ProcessPed: SetPedDecisionMakerType, затем true |
| `0x600B50` | Дополнительно: сам переход состояния decision maker |

Issue ошибочно называет `0x48DF60` конструктором ScratchHead. Matching source
и инструкции показывают allocation и Clone; настоящий конструктор — `0x48DF30`.
Перенесены оба. Recipe: animGroup 0, animId 135, blendDelta 4.0f,
taskType 421, finished/dontInterrupt/holdLastFrame=false. Inherited RunAnim
processing, callbacks, association ownership этим PR не переносятся.

Say на каждом ProcessPed вызывает CPed::Say даже после истечения срока.
Контекст — zero-extended младшие 16 бит ID, delay=0, probability=1.0f,
остальные три флага false. При первом шаге start берётся до аудиозапроса;
проверка срока читает часы после него. Таймер со stopped возобновляется
с текущего времени, stopped сбрасывается, длительность сохраняется.
Сумма start+duration оборачивается по модулю 2^32, сравнение unsigned `now >= sum`.
Поэтому переполнение не заменяется сравнением elapsed time или насыщением.
Отрицательная duration сохраняет свои исходные 32 бита.

Decision maker типа 0 — режим участника группы: если текущий type равен 0,
вход записывается только в inGroup. При переходе ненулевого type в 0 старое
значение сохраняется в inGroup. Остальные ненулевые входы заменяют type.
Если итоговый type равен 7, respectedFriendCount/range становятся 15/5.0f;
иначе эти поля не меняются.

## Контракт и потребитель

Используется существующий подход явного состояния и host services (ADR 0202).
SayTaskServices предоставляет часы и аудиозапрос; часы могут продвинуться внутри
Say, но callback не меняет task/timer. Scheduler может загрузить состояние
таймера явно через Timer(). Destructor Say/DecisionMaker не владеет внешними
ресурсами. Clone(allocationAvailable) принимает исход host task-pool allocation:
false даёт null, true создаёт объект порта; это не gameplay-переключатель.
Native x86 layout, vtable и parent pointer не переносятся.

Новые классы пока не вызываются production host. Имеющийся ScriptWorldStory
достижим через ScriptVm/ScriptWorld и объявляет TaskScratchHead, но это не
доказывает вызов нового recipe. Будущие потребители — диспетчер задач
в SaScriptPlayerTasks.cpp / SaScriptPeds.cpp и реализация ScriptStory::TaskScratchHead.
Say требует адаптера к ped speech/audio, decision maker — к состоянию интеллекта,
ScratchHead — к scheduler RunAnim. Подключение этих границ к host отдельно;
новая завершённая видимая механика этим PR не заявляется.

## Проверка

`tools/prepare_say_decision_tasks_oracle.py`,
`tests/say_decision_tasks_comparison.cpp`: **832 сценария, 0 расхождений**:

- 512 последовательностей Say: произвольный ID/длительность, active/stopped,
  значения до/на/после срока, unsigned wrap, продвижение часов внутри Say,
  повторный ProcessPed, Clone success/failure и запуск клона с нуля;
- 256 переходов decision maker: текущие/входные 0, 7 и другие signed значения,
  сохранённый inGroup, произвольные count/range bits, повторение через Clone;
- 64 конструктора/Clone ScratchHead с заполненной мусором native памятью;
  исходный native recipe перед Clone изменяется, клон остаётся свежим;
- сравниваются состояния, результаты, все шесть аргументов аудиозапросов.

В oracle заменены только task allocation (`0x61A5A0`) и CPed::Say (`0x5EFFE0`)
как граница audio. Decision maker setter (`0x600B50`) и RunAnim constructor
(`0x61A900`) выполняются без подмены. Защищённые конструкторы идут по своим
jmp; пропускать push ss/pop ss здесь не понадобилось. EXE/fixture/таблицы игры
в Git не входят.

Обнаружены 5 из 5 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Расхождений |
| --- | ---: |
| Signed expiry вместо unsigned | 421 |
| Возобновление stopped без нового start | 924 |
| Копирование таймера при Clone | 1106 |
| Обрезание speech context до восьми бит | 644 |
| Потеря старого decision maker при входе в группу | 40 |

Итоги общего build/CTest/audit публикуются в PR.

Unreal не собирался, игра не запускалась. Не проверены слышимость/выбор реплики,
анимация ScratchHead, host scheduler, доставка скриптовых задач и поведение
decision maker после передачи состояния остальным системам AI.
