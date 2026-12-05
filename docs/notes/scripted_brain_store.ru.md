# Scripted brain store и классификация задач

Задача #277: 11 функций перенесены в `ScriptedBrainStore`.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskBasic.cpp/.h`, `Task.cpp`, `TaskTypes.cpp`, GPL-3.0.
Oracle исполняет GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x62EC40` | Entry constructor: пустые ped и task |
| `0x635720` | SetTask: заменить существующую задачу, занять первый свободный слот либо удалить вход при полном store |
| `0x6357C0` | GetTask: первое совпадение ped, в том числе null |
| `0x6357F0` | Clear(task): первое совпадение task, в том числе null |
| `0x635850` | Clear(ped): первое совпадение ped, в том числе null |
| `0x421180` | CTask::StopTimer: базовый no-op |
| `0x61A360` | IsGoToTask: типы 900 и 926, с short circuit |
| `0x61A4B0` | IsTaskPtr: поиск среди занятых слотов пула, в порте IsTaskHandle |
| `0x6985E0` | IsKillPedTask: типы 1019..1021 включительно, player=false |
| `0x698610` | IsFollowPedTask: оба output=false, task не читается |
| `0x698680` | ComputeTaskCategory: три проверки IsKillPedTask, как в EXE |

Store содержит 48 entries. Удаление ped через reference resolver обнуляет
только ped slot, оставляя принадлежащую store задачу. При повторном
использовании такого слота сначала регистрируется новый ped, затем удаляется
старая задача. При замене существующего ped reference не регистрируется повторно.
Clear сначала уничтожает задачу, затем очищает reference и ped.
При полном store входящая непустая задача уничтожается, результат — null.
SetTask(ped, null) может занять слот и возвращает null даже при успехе.
GetTask(null), ClearPed(null) и ClearTask(null) сохраняют native first-match
поведение; пустые значения не отбрасываются заранее.

ComputeTaskCategory в EXE трижды вызывает kill-проверку, хотя исходные имена
второй/третьей веток говорят про follow/flee. Промежуточные категории 4, 2, 4
и три virtual getter calls сохранены. Для постоянного типа 1019..1021 итог 4,
для остальных валидных задач — 1. Native null не поддержан: после начального
теста ComputeTaskCategory всё равно разыменовывает task. IsKillPedTask и
IsGoToTask тоже требуют валидную непустую задачу; IsFollowPedTask допускает null.

## Контракт и потребитель

Применён существующий подход явных handles/services (ADR 0202). BrainPed и
BrainTask — uint32, 0 означает null, не адрес процесса. Store владеет переданными
задачами; повторная передача уже принадлежащей ему задачи не поддержана:
native replacement сначала удалит старую. Владелец передаёт уникальные task
handles и держит сервис живым до завершения всех операций store.

Reference slots должны иметь стабильные адреса; store нельзя копировать или
перемещать. Сервис регистрации очищает ped slot при исчезновении ped, но не
трогает task. Callbacks не бросают исключения и не входят повторно в store.
Native entries статические, их destructor не делает flush; порт также требует
явно Clear всех принадлежащих задач/references перед уничтожением host store.
Неинициализированные native name[8], x86 stride и указатели не переносятся.

IsTaskHandle получает span всех слотов host pool: явная идентичность и allocated.
Проверяет занятые слоты в обратном порядке, игнорирует нулевую идентичность.
Равенство handles соответствует native равенству адресов; проверка геометрии
native pointer/stride остаётся в адаптере. TaskTypeSource сохраняет виртуальные
чтения типа, включая их число и short circuit; getters не подменены константой
внутри логики классификации.

Production host пока не вызывает новый store. Будущий потребитель — scripted
brain task dispatch и `FSaScriptTaskRecords::BrainTask` в
`Source/SaUnreal/Private/SaScriptTaskRecords.cpp` (сейчас возвращает 0), связанный
с `ScriptedTaskRecords` stage 5. Сам по себе перенос не подключает scripted
brains в игре и не является завершённой видимой механикой.

## Проверка

`tools/prepare_scripted_brain_store_oracle.py`,
`tests/scripted_brain_store_comparison.cpp`: **764 сценария, 0 расхождений**:

- 588 последовательностей store: все заполнения 0..48, замена существующего
  ped, новый ped, null task/ped, исчезновение ped и reuse stale slot,
  четыре варианта Clear; сравниваются 48 entries, allocated flags 64 задач
  и упорядоченные reference/destruction traces;
- 176 query cases: реальные vtables/getters 11 native классов (включая все
  три kill-типа, нижнего соседа и оба go-to), значения category/flags,
  число virtual getter calls, null Follow и StopTimer;
- membership пула размера 0..8: случайные flag bytes, занятые/свободные slots,
  null, отсутствие задачи и указатель внутрь слота вместо его начала.

Подменённых callees нет. Native Say задачи конструируются, настоящие deleting
destructors и CTask::operator delete обновляют синтетический task pool;
CEntity::RegisterReference/CleanUpOldReference/ResolveReferences
(0x571B70/0x571A00/0x571A40) исполняются на синтетическом reference pool.
Memory/code hooks только наблюдают вызовы и frees. Query-объекты используют
настоящие native vtables и constant getters, без исполнения ненужного gameplay
этих задач. EXE/fixture/таблицы игры в Git не входят.

Обнаружены 5 из 5 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Расхождений |
| --- | ---: |
| Выбор последнего свободного слота вместо первого | 84741 |
| Полный store не удаляет входящую задачу | 16 |
| Stale task удаляется до регистрации нового ped | 479 |
| Исключена нижняя граница kill-type | 32 |
| Pool membership принимает freed slot | 46 |

Итоги Release build, полного CTest и аудита публикуются в PR. Unreal не
собирался и игра не запускалась. Не проверены host pool adapter, script opcode
wiring, scheduling/execution scripted-brain tasks и invalid/aliased ownership.
