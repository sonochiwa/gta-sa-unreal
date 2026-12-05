# CTaskSimpleCarSlowBeDraggedOut: жизненный цикл

Задача #222: восемь функций, без ProcessPed и подключения нового scheduler к Unreal.
Источники: Almamu/gtasa-pc-matching, `src/Game/Task/TaskCarAccessories.cpp/.h`,
ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0;
затем инструкции оригинального GTA SA 1.0 US. Код сохраняет атрибуцию.

## Перенесено

| Адрес | Функция |
| --- | --- |
| 0x648230 | конструктор, регистрация ссылки |
| 0x6482B0 | GetTaskType = 821 |
| 0x6482C0 | деструктор |
| 0x6483A0 | FinishAnim callback |
| 0x64A040 | Clone |
| 0x64C080 | MakeAbortable |
| 0x64C0E0 | SetPedPosition |
| 0x64C190 | StartAnim |

Clone всегда сбрасывает draggedBySelf в false, даже если исходное поле true.
Клон заново регистрирует собственный стабильный адрес ссылки; состояние анимации
и finished/frontAnim не копируется. Деструктор сначала очищает ссылку машины,
затем снимает finish callback. Приоритет abort только 2: blendDelta=-1000,
открытие двери до времени 1. Finish callback ставит finished и очищает anim.
StartAnim удаляет сидячую анимацию, выбирает существующими CarJack/VehicleAnimGroups
помощниками группу и клип, запрашивает blend=1000, регистрирует callback и читает 0x800.
SetPedPosition сохраняет порядок ветвей и временно заимствует найденную ассоциацию,
не оставляя её в anim после выравнивания. Допустимые двери: 8/9/10/11.

В зависимости CarLineUp исправлен HeadingOf: прямая ветвь оригинала сохраняет
результат FPATAN без прибавления нуля. Прежнее `heading + 0` теряло знак -0.
В исходном прогоне было 176 несовпадений из 352, после исправления — 0.
Это восстановление поведения EXE, без переключателя отклонения.

## Контракт и потребитель

Стабильные handles и сервисы следуют ADR 0202. Специфический контракт borrowed
utility/association и привязанного к ped host описан в
[ADR](../adr/new-slow-dragged-host-services.ru.md).
`SlowDraggedHost` принимает операции размещения, двери, клипов и ссылок.
Новый SlowDraggedTask пока вызывается только сравнительным тестом; будущий
потребитель — `Source/SaUnreal/Private/SaBootstrapCarJack.cpp`. Полная игровая механика
не подключена. Исправленный существующий CarLineUp уже используется host,
в том числе `SaBootstrapVehicle.cpp`.

## Доказательство

`prepare_slow_dragged_task_oracle.py` создан через new_oracle.py и использует
ExeOracle; C++ comparison использует OracleFixture. EXE читается локально,
fixture и игровые байты не коммитятся. x87 control word 0x7F.
352 сценария: 32 constructor/dirty-source Clone, 160 abort, 32 StartAnim/callback,
128 SetPedPosition. Сравниваются поля, порядок Register/CleanUp/сервисов,
callback state и биты матрицы, скорости, поворотов и line-up utility.
Callback вызывается через реально зарегистрированный указатель EXE / функцию C++.
Выполняются оригинальные тела восьми функций, CEntity refs, выбор группы,
поиск ассоциации и LineUp (0x6513A0) с RenderWare math.

Пойманы 5/5 компилируемых мутаций:

- Clone сохраняет draggedBySelf: 16 несовпадений.
- Reset callback перед CleanUp: 120 несовпадений.
- FinishAnim сохраняет anim: 32 несовпадения.
- Переворот finished в SetPedPosition: сравнение проваливается.
- Возврат `heading + add` в CarLineUp: 176 несовпадений.

## Границы проверки

Сервисы EXE ограничены выделением памяти, blend/ресурсами анимации, ground query
и дверными asset offsets. Входной virtual OpenDoor записывает аргументы: физика
двери не доказывается. PutPedInCar (0x5DF910) действительно вызывается, но replay
flag заставляет оригинал немедленно вернуться; доказана маршрутизация, а не
геометрия посадки. RemoveCarSitAnim исполняется на пустом clump; FindAnimation —
на синтетическом списке. Выравнивание проверено на заданных automobile-матрицах,
не на всех моделях, лодках, байках, игровых клипах и крайних FP-входах.

Не проверены ProcessPed, запуск/проигрывание ресурсов, OOM, удаление сущностей
в живом мире, полный animation manager и Unreal. После FinishAnim original
оставляет callback в ассоциации при anim=null: host обязан соблюдать single-shot
дисциплину менеджера и не вызывать его после разрушения задачи. Utility должна
существовать при LineUp; BlendAnimation должен вернуть живую ассоциацию.
Точные результаты общего Release/ctest/public_audit приведены в PR.
