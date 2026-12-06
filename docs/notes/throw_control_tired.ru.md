# ThrowControl, Clone ThrowProjectile и Tired (#23)

Источники: Almamu/gtasa-pc-matching, `src/Game/Task/TaskAttack.cpp/.h` и
`TaskBasic.cpp`, ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0;
затем оригинальные инструкции GTA SA 1.0 US. Атрибуция сохранена, ADR 0174/0181.

## Перенос

| Адрес | Функция |
| --- | --- |
| 0x61F6F0 | ThrowProjectile GetTaskType = 1018 |
| 0x623030 | ThrowProjectile Clone, свежие flags/anim/startTime=now |
| 0x61F8B0 | ThrowControl constructor, optional position |
| 0x61F940 | ThrowControl GetTaskType = 1021 |
| 0x61F9B0 | ThrowControl MakeAbortable |
| 0x61F9F0 | ThrowControl ProcessPed |
| 0x6230B0 | ThrowControl Clone, свежие finished/started |
| 0x630F20 | Tired constructor, signed duration, пустой timer/anim |
| 0x630F60 | Tired destructor, без fade/reset callback |
| 0x630F70 | Tired StartAnim |
| 0x630FF0 | Tired MakeAbortable |
| 0x637970 | Tired ProcessPed |

У finished controller нет побочных действий. Иначе он ставит still, создаёт
ThrowProjectile только в пустом secondary slot и только если сам его ещё не
запускал. Чужую задачу просит MakeAbortable(urgent,null), возвращая false.
Heading задаётся FPATAN(-dx,dy); цель entity имеет приоритет над position.
Zero vector не передаётся в ControlThrow. Только started controller обновляет
throw через существующий ControlThrow(false,null,position); результат не теряется.
Abort controller передаёт priority/event и ответ secondary, только если GetThrow
находит throw. Clone сохраняет payload, а не прогресс; throw Clone берёт новое now.

Tired ставит still, вызывает SetMoveAnimation, затем записывает таймер без
отбрасывания отрицательной duration и запрашивает anim 10 с blend 4. Group 76
выбирается только для focus-player с default motion group 55, иначе group 0.
Timer stopped сбрасывается при Process, deadline сравнивается как unsigned
start+interval <= now с wrap, без замены на elapsed-time. При anim=null StartAnim
повторяется, в том числе если provider не смог дать клип. Abort устанавливает
blendDelta=-4 только при identity с найденной сейчас association. Destructor не
сбрасывает callback и не трогает fade, как в EXE.

## Контракт и потребитель

ThrowProjectile уже используется `ProcessPlayerThrow` из
`Source/SaUnreal/Private/SaBootstrapWeaponEffects.cpp`. Новые Type/Clone,
ThrowControlTask и TiredTask пока вызываются тестом. Будущий потребитель контроллера
для NPC и tired response — `SaBootstrapPedReactions.cpp`, вместе с weapon services
в `SaBootstrapWeaponEffects.cpp`. Готовой новой игровой механики PR не подключает.

Сервисы per-ped, без singletons. Установка secondary slot синхронная, host владеет
throw; target handle использует прежний null=-1. Инвалидация цели, включая клоны,
остаётся host. Event pointer и association заимствованы. Детали:
[ADR](../adr/new-throw-control-slot-host.ru.md). Native intrusive references
не моделируются самим C++ constructor/Clone; не выдавать сравнение их scalar
состояния за доказательство live entity lifetime.

## Доказательство

1160 случаев, 0 несовпадений:

- 32 constructor/dirty-source Clone: null/live target, null/non-null position,
  zero/-0/nonzero payload, now=0/UINT_MAX, fresh flags/association/time и source flags.
- 192 Process controller: finished/started, пустой/чужой/throw slot, aborted throw,
  target entity/point, обновление position и результат, still/heading bits.
- 60 abort controller: нет/чужой/throw slot, priority -1/0/1/2/3,
  null/non-null event, ответы true/false, точная передача аргументов.
- 876 Tired: constructor/destructor, Start/Process/abort, duration INT_MIN/-1/0/1/
  100/INT_MAX, now около deadline и UINT_MAX, stopped/started, anim отсутствует/
  есть/blend failed, lookup null/same/other, focus NPC/player, normal/fat/muscle,
  загруженный/незагруженный clothes block. Сравнивается состояние и ordered trace;
  MoveAnimation observer также видит таймер ДО его переустановки.

Oracle создан через new_oracle.py, ExeOracle/Fixture; comparison — OracleFixture.
Исходный EXE проверяется SHA-256; x87 control word 0x7F. Whole task bodies,
CTaskManager SetTaskSecondary 0x681B60, GetTaskSecondary 0x681810, GetTaskThrow
0x600FB0, CEntity Register/CleanUp и constructor ThrowProjectile 0x61F660
выполняются оригиналом. В Process обновление ControlThrow native inline,
в C++ вызывается существующий метод. Association lookup 0x4D68B0 исполняется на
синтетическом списке; Clothes GetDefaultPlayerMotionGroup 0x5A81B0 и stats работают
нативно, включая fallback при незагруженном блоке. Защита не пропускалась.

Оригинальные адреса заменены сервисами только для task allocation и animation
blend. Виртуальные receivers синтетического input ped и input secondary task
регистрируют SetMoveAnimation/abort; реальные CPed::SetMoveAnim и произвольная
чужая task не подменены и не проверены этим receiver. Fixture/игровые байты не
коммитятся. Пойманы 6/6 компилируемых мутаций: Clone сохраняет старое время (32
несовпадения), controller теряет отказ child (10), обновляет чужой started-state
(20), elapsed-сравнение вместо deadline меняет fixture/trace shape (exit 2),
abort затухает другую association (132), fat group используется не для focus ped
(18). Для timer-мутации отдельно подтверждён нормальный exit 2 comparison,
а не падение процесса. Общие Release/ctest/public_audit результаты указаны в PR.

## Границы

Не проверены live reference graph в C++, уничтожение target в мире, полный
animation manager, проигрывание ресурсов, OOM, вложенные task trees и Unreal.
Heading покрыт заданными конечными координатами; extreme/NaN/Inf не проверены.
SetMoveAnimation доказывает dispatch/order на выбранном virtual input, а не
реальную механику переходов CPed. Существующие физика броска/проигрывание клипа
этим новым тестом не доказываются; остаются отдельные projectile comparisons.
