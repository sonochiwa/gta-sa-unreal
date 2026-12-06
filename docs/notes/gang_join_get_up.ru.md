# GangJoinRespond и GetUpAndStandStill (#268)

Источники: Almamu/gtasa-pc-matching, `src/Game/Task/TaskGangs.cpp` и
`TaskJumpFall.cpp`, ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0;
затем оригинальные инструкции GTA SA 1.0 US. Атрибуция сохранена, ADR 0174/0181.

## Перенос

| Адрес | Функция / представление ядра |
| --- | --- |
| 0x6616F0 | Constructor: response byte, animsReferenced=false |
| 0x661720 | Destructor: ReleaseAnimation до уничтожения child планировщиком |
| 0x661790 | MakeAbortable: всегда true, без передачи child |
| 0x6617A0 | CreateNextSubTask: Next |
| 0x6618D0 | CreateFirstSubTask: First |
| 0x661950 | ControlSubTask: ControlGangJoin |
| 0x662290 | Clone: только response, без resource reference |
| 0x678130 | Constructor GetUpStandStill, свежие scheduler handles |
| 0x678170 | CreateSubTask: GetUpStandStillChild |
| 0x678240 | CreateNextSubTask: NextGetUpStandStill |
| 0x6782A0 | CreateFirstSubTask: FirstGetUpStandStill |
| 0x6782B0 | ControlSubTask: ControlGetUpStandStill |

Дополнительно перенесён ShouldLoadGangAnims 0x65E7F0: запрет при быстром движении
машины игрока или CStreaming::IsVeryBusy. Порог — 0.2f*0.2f, bits 0x3D23D70B;
обычный литерал 0.04f имеет другие биты и изменяет граничный результат.

Next после child type 400 завершает ответ. Иначе при загруженных анимациях
response==1 выбирает group 52, anim 306, любой другой byte — 307; blend=4.
Без ссылки attempts инкрементируется с 32-битным wrap, затем signed <=10
выбирает StandStill(250, false, false, 8). First сбрасывает attempts и запрашивает
TurnToFaceEntityOrCoord к игроку (rate .5, tolerance .2). Native constructor/Clone
не инициализирует attempts; до First это поле не сравнивается.

Control поворачивает ped к игроку: вычесть позиции, обнулить z, Normalise,
GetRadianAngleBetweenPoints, LimitRadianAngle; затем запросить, удержать или
освободить gangs. Loaded byte должен быть ровно 1. GetUp sequence начинает
GetUp (205), после ненулевого gotUp переходит в StandStill(0,false,false,8),
иначе завершается; после StandStill тоже завершается. Control сохраняет child.

## Контракт и потребитель

Это перенос состояния, ветвлений и запросов, как value API ScriptPedTasks.
ResponseChild не является исполняемой task и не владеет ею. Полное создание,
parent/target reference, выполнение и уничтожение child остаётся планировщику.
ReleaseAnimation — явная проекция тела destructor, не автоматический C++ destructor.
Контракт выполнения actions и порядка cleanup описан в
[ADR](../adr/new-gang-join-child-requests.ru.md).

В production новых вызовов нет. Будущий потребитель GangJoinResponse —
`Source/SaUnreal/Private/SaBootstrapPlayerGroup.cpp`, путь ответа NPC на приглашение;
GetUpStandStill — реакция после вставания в `SaBootstrapPedReactions.cpp`.
Видимой новой механики этот PR ещё не подключает.

## Доказательство

949 сценариев, 0 несовпадений: 4 constructor/dirty-source Clone/First,
224 Next (response 0/1/2/255, referenced 0/1, attempts от INT_MIN до INT_MAX,
child 400/203/920/999), 7 abort, 672 Control+Release и 42 GetUp случая.
GetUp flag проверен как 0/1/2/255. Control охватывает восемь направлений/нулевое
расстояние, z-разницу, движение автомобиля около порога, null vehicle,
busy flag, requests 5/6, loaded 0/1/2 и child null/non-null.

Сравниваются биты heading, состояние, тип/handle/параметры созданных child,
resource actions, реальные изменения native refcount и сохранение child identity.
Исполняются целые native тела выбранных функций и настоящие constructors
RunAnim 0x61A8B0, StandStill 0x62F310, TurnToFaceEntity 0x66B890 и GetUp.
Нормализация 0x59C910, heading 0x53CBE0/0x53CB50, FindPlayerPed 0x56E210,
ShouldLoadGangAnims и protected IsVeryBusy 0x4076A0 -> 0x156D7A0 выполняются
оригиналом. Защитные инструкции не пропускались.

Сервисы: task allocation/free; resource-name lookup gangs (вместо недоступного
внешнего CRT); streaming request с проверкой model=0x63E7/flag=8. AddAnimBlockRef
0x4D3FB0 и RemoveAnimBlockRef 0x4D3FD0 не заменяются, observer только записывает
действие. CEntity registration в TurnToFace constructor также исполняется.
Ожидания приходят только из EXE; Fixture/OracleFixture созданы через new_oracle.py,
x87 control word 0x7F. Fixture и игровые байты остаются вне Git.

Пойманы 6/6 компилируемых мутаций: Clone сохраняет referenced (4 несовпадения),
response!=0 вместо ==1 (42), попытка 10 отклоняется рано (36), литерал 0.04f
вместо квадрата 0.2f (288), Release не сбрасывает ownership (960), gotUp==1
вместо !=0 (4). Результаты общего Release/ctest/public_audit указаны в PR.

## Границы

Не подключены scheduler, actual resource loading/playback, приветствия группы,
спавн и уничтожение живых task, deletion/reference lifetime в игре. В destructor
oracle input child отвязан harness перед вызовом: доказан ресурсный cleanup,
а не родительское владение и порядок уничтожения живого дерева. ABI padding,
debug strings, неопределённые поля constructor не воспроизводятся.

Проверены заданные конечные координаты, без экстремальных FP/NaN/Inf и OOM;
счётчики ссылок начинаются со 100. Данные педа/машины — синтетические.
Unreal не собирался, игровые сценарии не запускались. Не выдавать совпадение
проекции за доказательство полной игровой механики.
