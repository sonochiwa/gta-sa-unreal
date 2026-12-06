# Heading IK, AffectSecondaryBehaviour и ArrestPed (#26)

Источники: Almamu/gtasa-pc-matching, `src/Game/Task/TaskGoTo.cpp`,
`TaskSecondary.cpp`, `TaskPolice.cpp`, `TaskAnims.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0; затем оригинальный GTA SA
1.0 US. Атрибуция сохранена; ADR 0174/0181.

## Перенос

| Адрес | Функция |
| --- | --- |
| 0x61A6C0 | CTaskSimpleAnim constructor, SimpleAnimationState |
| 0x667E60 | AchieveHeading GetTaskType = 902 |
| 0x667E80 | QuitIK |
| 0x667F20 | SetUpIK |
| 0x66CCF0 | AchieveHeading Clone |
| 0x68B690 | ArrestPed destructor lifecycle helper |
| 0x68B740 | ArrestPed MakeAbortable |
| 0x691270 | AffectSecondaryBehaviour constructor |
| 0x6912A0 | GetTaskType = 306 |
| 0x6912B0 | MakeAbortable = false |
| 0x691320 | ProcessPed |
| 0x692910 | Clone |

Дополнительно перенесён AffectSecondaryBehaviour destructor 0x6912C0 для владения
prototype. В constructor SimpleAnim определены anim=null, finished=false,
dontInterrupt=false, holdLastFrame=low bit аргумента; unused upper flag bits
оригинала не моделируются.

Heading не запускает IK для управляемого focus-player, невидимого ped, уже
занятого look-at/secondary IK, doingIk и родителей 917/939. Look-at point:
position.x + rounded(2*sin(heading)), y + rounded(2*cos(heading)), z+0.61;
FSIN/FCOS исполняются до float store/сложения. Запрос: null entity, bone=-1,
5000 ms, no torso, speed .25, blend 500, priority 3. После запроса doingIk=true
независимо от результата provider. QuitIK вызывает abort(250) только если doingIk
и IsLooking, но флаг не сбрасывает. Clone копирует heading/rate/tolerance,
сбрасывает parent/doingIk.

AffectSecondaryBehaviour владеет prototype. Add при пустом slot или успешном
urgent abort клонирует prototype и устанавливает копию. Remove просит leisure abort
и возвращает false, пока slot занят, даже при ответе true. Clone wrapper сначала
клонирует prototype; исходное владение не передаётся в slot. Null prototype при
Add/Process — вне определённой области EXE; remove и Clone его допускают.

Arrest immediate abort: delta=-1000, callback default, anim=null, true. Любое damage
событие возвращает true; state/beingArrested меняются лишь при двух флагах
calculated/fatal. Тогда state=driving (50) в машине или none (0) снаружи.
Destructor снимает callback, очищает reference и лишь затем переводит NPC из
arrested (63) в driving, если есть anim, живая цель и машина. Для player этого нет.

## Потребитель и контракт

AchieveHeading уже исполняется в ядре для PedReactions; host вызывает реакции из
`Source/SaUnreal/Private/SaBootstrapPedReactions.cpp` и heading checks из
`SaBootstrapPedAvoidance.cpp`. Новые IK/Clone методы не включены в существующий
ProcessPed и пока вызываются тестом. Новые secondary/arrest helpers также test-only.
Будущие потребители: secondary task owner в PedReactions и arrest path CopPed.
Новой видимой механики в игре PR не подключает.

Сервисы per-ped, handles вместо ABI pointers. Host владеет slot tasks; wrapper —
prototype. Arrest view/association должны пережить unregister helper. Существующий
IkLookAtInfo/ADR 0202 переиспользован; новый контракт владения:
[ADR](../adr/new-secondary-prototype-lifecycle-services.ru.md).

## Доказательство

694 случая, 0 несовпадений: 264 SetUpIK (gates, parents, IK slot kinds, восемь
углов около [-pi,pi]), 8 QuitIK, 3 dirty-source Clone (включая -0/NaN/Inf payload
без arithmetic), 18 SimpleAnim init (hold byte 0/1/2/3/128/255, garbage padding),
84 secondary lifecycle/clone/process, 5 non-abortable priority, 312 arrest
release/abort. Параметры, float bits, callbacks, delta, state и ordered trace
сравниваются с целыми native телами.

Oracle/fixture/comparison созданы через new_oracle.py, ExeOracle/OracleFixture;
x87 control word 0x7F. Native TaskManager GetTaskSecondary/SetTaskSecondary,
IK predicates GetLookAtEntity/IsLooking, FSIN/FCOS, SetFinishCallback,
CEntity Register/CleanUp и CPed::SetPedState выполняются оригиналом.
Защитные инструкции не пропускались. Сервисы оригинальных адресов: allocation,
render-camera visibility (534540), IK presentation request/abort (618970/618280).
Virtual Clone/Abort/Delete синтетического input task дают контролируемые ответы;
реализация произвольного prototype за этим интерфейсом не доказывается.
Reference cleanup observer записывает callback/state ДО unregister, не заменяя его.
Fixture и байты игры не коммитятся. Пойманы 7/7 компилируемых мутаций:
Clone заменяет tolerance на rate (3 несовпадения), IK допускает parent 939
(trace shape), slot получает исходный prototype (trace shape), remove возвращает
успех занятого slot (6), cleanup идёт до reset callback (18), fatal игнорирует
calculated flag (32), QuitIK сбрасывает doingIk (4). Общие проверки — в PR.

## Границы

Не запускались Unreal/renderer/animation playback; настоящие IK chains не создаются.
Snapshot условий IK должен соответствовать текущему ped; визуальное определение
onScreen предоставлено host. Проверены заданные конечные heading/position для IK,
не огромные/неопределённые углы. NaN/Inf проверены только при копировании Clone.

Не доказаны C++ provider implementation, live entity deletion, general task scheduler,
allocation failure и дополнительные эффекты произвольных prototype tasks. Arrest
helper не реализует intrusive CEntity graph, его unregister остаётся host; target
state view — только читаемые/изменяемые поля выбранных функций. Parent/vtable/padding
и debug-string metadata standalone wrappers не воспроизводят. Не считать локальное совпадение доказательством
полной игровой механики или подключения к существующему ProcessPed.
