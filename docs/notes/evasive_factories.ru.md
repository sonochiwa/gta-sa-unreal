# Уклонение: фабрики задач и свежие клоны

## Источник и границы

Issue #105. Основной источник — Almamu/gtasa-pc-matching,
`src/Game/Task/TaskCollisionResponse.cpp/.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0; проверено по
`gta_sa.exe` 1.0 US. Использованы существующие `Complex`, `AchieveHeading`,
`RunAnim`, `EvasiveDive`, `Pause`, `GetUp` из `PedReactionInternal.h` /
`PedJumpInternal.h`, без второй иерархии задач. Источники используются согласно
ADR 0174 и 0181; handles и владение деревом остаются существующим контрактом
`PedThreat` и `Complex::SetSubTask` (см. также `ped-reactions.ru.md`).

## Перенесено

- `0x655460` EvasiveCower constructor, `0x6554D0` Type=512,
  `0x655570` CreateSubTask, `0x6556A0` CreateNextSubTask,
  `0x6556F0` CreateFirstSubTask, `0x655700` ControlSubTask,
  `0x655CD0` Clone.
- `0x653730` EvasiveDiveAndGetUp Type=504, `0x653740` destruction,
  `0x653810` ControlSubTask, `0x653820` CreateSubTask, `0x655940` Clone.
- Для cower: сначала `AchieveHeading` 902, потом `RunAnim` 412
  (group 0, anim 143, blend 4, без hold), затем конец. Прочие типы фабрика
  отвергает, включая TASK_FINISHED=1302.
- Для dive: 902 / 503 / 202 / 205 создаются существующими классами;
  signed длительность паузы и handle машины передаются без преобразования.
  First/Next существующего дерева теперь пользуются одной фабрикой.
- Heading cower считается игровым `GetRadianAngleBetweenPoints(-x,-y,0,0)`,
  dive — `GetRadianAngleBetweenPoints(x,y,0,0)`, rate 2, tolerance 0.2.
  Прежний `atan2(-x,y)` в First dive давал другое представление угла,
  особенно на осях и для нулевого направления.
- Clone сохраняет параметры конструктора, но не parent/subtask. Управление
  удерживает текущую задачу: в native возвращает её адрес, в существующем
  portable API возвращает nullptr при `dropSubTask=false`.

## Кто вызывает

Существующий `MakeResponseTask` создаёт EvasiveDiveAndGetUp из ответа на угрозу
наезда; production host — `Source/SaUnreal/Private/SaBootstrapPedReactions.cpp`.
Исправленная фабрика направления находится на этом пути. Новый handle у простой
EvasiveDive сохраняет вход фабрики, но её ProcessPed пока его не читает:
само это поле не добавляет защиту от столкновения или новую игровую реакцию.
Cower/Clone пока вызываются только тестом; будущая точка подключения cower —
тот же диспетчер реакций. Прежняя обычная реакция Cower не заменена на EvasiveCower.

## Оракул

`prepare_evasive_factories_oracle.py`, созданный через `new_oracle.py`, исполняет
все 12 entry из issue, реальные конструкторы детей, игровой helper направления,
SetSubTask и деструкторы. Для Clone исходное дерево имеет parent и настоящего
ребёнка. Реальные `CEntity::RegisterReference` / `CleanUpOldReference` получают
синтетический список ссылок; после удаления корня/клона список пуст и каждый
удалённый ребёнок освобождён ровно один раз. Подменены только task allocation/free.
Оригинальные переходы в защищённую секцию (в частности Pause) выполняются.

136 сценариев (112 factory, 24 clone/first), 0 расхождений: четыре квадранта,
оси, signed zero, малые компоненты, произвольные конечные направления;
null/non-null цель; INT_MIN/-1/0/1/500/INT_MAX для паузы; обе ветки first;
неподдерживаемые типы, параметры детей и отсутствие у клона активного дерева.
Идентичность цели нормализована из native pointer в handle 7 (null=-1).

Четыре разные намеренные ошибки обнаружены после успешной компиляции:
направление cower к движению вместо от него; потеря машины у дочернего dive;
обнуление отрицательной паузы; наследование parent клоном. Первая версия sweep
имела только положительную длительность при выборе Pause и пропустила третью
ошибку. Добавлены 12 целевых сценариев signed длительности, повторная проверка
этой ошибки её обнаружила. Все изменения после мутаций восстановлены.

## Что не доказано

Полный цикл падения/паузы/подъёма и запись поворота в старом CreateNextSubTask
после Pause не проверены этим оракулом; соответствующая ветка не менялась.
ProcessPed детей, воспроизведение анимаций, все виртуальные методы RunAnim/Cower,
планирование клонов, Unreal build, кадры и поведение в игре не проверялись.
Это проверка фабрик и клонирования, а не всего поведения дочерних задач.

Домен доказательства — успешное выделение памяти и живые неизменные сущности.
C++ использует существующие `PedThreat` handles: native intrusive CEntity refs
не копируются. Деструктор дерева освобождает ребёнка через unique_ptr;
автообнуление handle при удалении сущности и соответствие native списка ссылок
не заявлены. Новый сервис управления сущностями не вводится. Exhaustion task/ref
pool и исключения/OOM вне сравнения. Clone с nothrow может вернуть nullptr;
обычные фабрики используют существующий make_unique.

Повтор: `tools/configure_oracles.ps1`, затем Release target
`evasive_factories_comparison` и `ctest -C Release -R evasive_factories`.
Fixture генерируется в build tree и не коммитится.
