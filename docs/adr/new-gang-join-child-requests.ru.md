# ADR NNNN: запросы подзадач и ресурса для GangJoinResponse

- **Статус:** предложено
- **Дата:** 2026-12-06
- **Группа:** архитектура

## Контекст

Issue #268 объединяет GangJoinRespond и GetUpAndStandStill. EXE создаёт task objects,
а GangJoinRespond также получает/снимает ссылку блока gangs. В ядре пока нет
подключённого общего обработчика приглашений и TurnToFaceEntity в этом пути.
Возврат фиктивной исполняемой task с пустым ProcessPed скрывал бы отсутствие интеграции.

## Решение

Как в ScriptPedTasks, переносить ветвления как состояние и типизированный ResponseChild:
тип, handle цели и параметры существующих task constructors. Планировщик материализует
запрос, владеет дочерней задачей, устанавливает parent и уничтожает её.
StandStill всегда имеет looped=false/useIdleStance=false, RunAnim — timed=false,
holdLastFrame=false. TurnToFaceEntity хранит handle, который его настоящий constructor
должен зарегистрировать; ResponseChild не является живой task или владеющей ссылкой.

GangAnimAction относится к одному блоку gangs. Потребитель немедленно выполняет Request
с force-load flag 8, AddRef или RemoveRef. Перед уничтожением либо заменой состояния
он вызывает ReleaseAnimation и выполняет результат ДО разрушения child. Clone создаёт
новое состояние без ссылки на ресурс. Состояние нельзя считать владельцем ресурса,
если потребитель проигнорировал действие. Контроль возвращает исходный opaque child
handle без передачи владения. Это явный контракт будущей интеграции, а не RAII facade.

## Отвергнутые варианты

- Копировать layout, vtable и 32-битные pointers EXE — не подходит x64.
- Создавать placeholder child с пустым ProcessPed — выдаёт запрос за работающую механику.
- Автоматический destructor value state — не знает resource provider и владельца child.

## Измеренный результат

949 случаев original EXE против value projection: 0 несовпадений; биты heading,
resource actions, реальные изменения native refcount и параметры созданных task
сравниваются. Время/видимая реакция в игре не измерены. Детали и мутации — в заметке/PR.

## Как вернуть поведение exe / выключить

Переключателя изменения поведения нет. Модуль ещё не подключён к игре; удалить его
cmake feature и вызовы достаточно для отключения. Будущий host обязан выполнить
описанные действия и использовать полные task implementations перед подключением.

## Где код

`Source/SaGameCore/Public/GangJoinGetUp.h`, `Private/GangJoinGetUp.cpp`,
[заметка](../notes/gang_join_get_up.ru.md). Номер и merge commit назначит maintainer.
