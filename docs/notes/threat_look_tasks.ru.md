# TogglePedThreatScanner и TriggerLookAt

Задача #264: десять функций двух простых задач перенесены в `ThreatLookTasks`.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskBasic.h`, `TaskBasic.cpp`, GPL-3.0. Oracle исполняет GTA SA
1.0 US (SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Адреса

| Адрес | Перенесено |
| --- | --- |
| `0x492D10` → `0x15622B0` | Конструктор TogglePedThreatScanner: три байта активации |
| `0x492D50` | Clone: новая задача с теми же тремя байтами или null при отказе allocation |
| `0x492DD0` | GetTaskType: 1301 |
| `0x492DE0` | MakeAbortable: false при любом priority |
| `0x6337A0` | ProcessPed: записать три поля threat scanner и завершиться |
| `0x634440` | Конструктор TriggerLookAt: параметры запроса, reference на entity, исходное наличие entity |
| `0x6344F0` | GetTaskType: 269 |
| `0x634560` | Clone: исправление пустой цели с заданной костью и новый reference |
| `0x634610` | MakeAbortable: true |
| `0x634620` | ProcessPed: пропустить исчезнувшую исходную цель, иначе передать запрос IK LookAt |
| `0x634500` | Дополнительно: деструктор очищает оставшийся reference |

Три флага scanner и useTorso сохраняются как uint8, без нормализации: EXE
копирует их побайтно. priority конструктор обрезает до младшего signed byte;
ProcessPed и Clone знаково расширяют его до int32. Float-параметры переносятся
без вычислений и без изменения битов, включая signed zero, infinity и NaN.

Если при Clone offsetBone > -1, а entity пуста, кость становится -1,
время — 100. Значение -1 уже означает координатную цель и время не меняется.
Оригинал с ранее существовавшей, но удалённой целью завершается без LookAt.
Его клон заново вычисляет исходное наличие entity, поэтому может запросить
взгляд в координату. Оригинал при Clone не изменяется.

## Контракт и потребитель

Применён существующий подход сервисов/handles (ADR 0202), как у IkLookAtTask.
Entity и ped — переносимые uint32 handles, 0 означает null. Сервис регистрации
живёт дольше всех задач и очищает зарегистрированный slot при удалении entity.
Слоты имеют стабильные адреса: TriggerLookAtTask нельзя копировать или перемещать.
Callbacks не бросают исключения и не входят повторно в задачу.

`Clone(allocationAvailable)` принимает исход выделения памяти host task pool:
false возвращает null без новой задачи/reference. Это вход внешнего ресурса,
не переключатель игрового поведения. При true порт создаёт собственный C++
объект; физический native task pool, parent pointer и x86 layout не переносятся.

ToggleThreatScannerTask::ProcessPed получает состояние scanner явно и меняет
только три флага. TriggerLookAtServices::LookAt передаёт параметры на границу
IKChainManager_c::LookAt с меткой TaskTriggerLookAt и force=false, не реализует
сам менеджер IK. Прямых production callers новых классов пока нет.
Будущие потребители — диспетчер скриптовых задач в SaScriptPeds.cpp /
SaScriptPlayerTasks.cpp, LookAtChar/Vehicle/Coord/Object и существующий
FSaPedLookAt::LookAt (SaIkLookAt.h, SaBootstrapIkLookAt.cpp). Подключение этих
задач к host scheduler и threat scanner — отдельная работа. Перенос сам по себе
не является завершённой новой видимой механикой.

## Проверка

`tools/prepare_threat_look_tasks_oracle.py`,
`tests/threat_look_tasks_comparison.cpp`: **1120 сценариев, 0 расхождений**:

- 256 scanner cases: все восемь обычных комбинаций, случайные byte-values,
  произвольное старое состояние scanner, успешный и неуспешный Clone;
- 864 последовательности TriggerLookAt: entity/null, отказ Clone, удаление
  entity до/после Clone, оба порядка удаления задач;
- все сочетания этих состояний с offsetBone INT_MIN, -2, -1, 0, 5, INT_MAX;
  signed-byte границы priority, широкий time/blendTime, float bit patterns;
- сверяются параметры оригинала/клона, история entityExisted, getters/abort/process
  results, активные references и порядок регистрации/очистки/LookAt requests.

Подменены только task allocation (`0x61A5A0`) и граница запроса анимации LookAt
(`0x618970`): oracle записывает её аргументы, включая label, ped, force=false.
Решение вызывать/не вызывать сервис, параметры и время вызова вычисляет EXE.
CEntity::RegisterReference/CleanUpOldReference/ResolveReferences
(`0x571B70`, `0x571A00`, `0x571A40`) исполняются без подмены на синтетическом
reference pool. Защищённый конструктор выполняется по своему jmp; пропускать
push ss/pop ss здесь не потребовалось. Fixture остаётся в build tree.

Обнаружены 5 из 5 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Результат |
| --- | --- |
| Переставить vehicle/script activation scanner | 756 расхождений |
| Zero-extend priority вместо signed byte | 3204 расхождения |
| Clone исправляет offsetBone == -1 | 180 расхождений |
| Исчезнувшая цель оригинала всё же вызывает LookAt | Не совпадают размер и содержимое trace |
| Clone копирует entityExisted оригинала | 288 расхождений |

Финальная сборка, полный CTest и аудит публикуются в PR. Unreal не собирался,
в игре не проверялось. Oracle не доказывает принятие запроса менеджером IK,
работу цепей/скелета, переключение scanner в host и исполнение скриптовых opcode
через новые классы. Не проверены невалидные handles и reentrant callbacks.
