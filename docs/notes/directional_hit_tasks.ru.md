# Рецепты ударов слева, справа, о стену и конструктор HitHead

Issue #19, десять перечисленных функций. Адаптирован
Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskAnims.h` и `TaskCollisionResponse.cpp` (GPL-3.0).
Прочитаны инструкции EXE 1.0 US. Источники разрешены ADR 0174/0181.
Новых сервисов, отклонений и решений, требующих ADR, нет.

## Адреса и поведение

| Вид | Constructor | Clone | IsInterruptable | task type | anim ID |
| --- | --- | --- | --- | --- | --- |
| Left | 0x62ED10 | 0x62ED40 | 0x62EDB0 | 405 | 33 |
| Right | 0x62EDC0 | 0x62EDF0 | 0x62EE60 | 406 | 35 |
| Wall | 0x652F90 | 0x652FC0 | 0x653030 | 411 | 38 |

Три рецепта представлены внутренним `jumptask::DirectionalHit : RunAnim`.
У всех group=0, blend=4, finished/dontInterrupt/holdLastFrame=false,
parent и anim=null. IsInterruptable всегда false и не зависит от
изменённого флага dontInterrupt. Clone реконструирует рецепт по виду,
не копируя parent, anim или изменённые параметры воспроизведения.
Отказ выделения возвращает null.

`0x653060` — отдельный конструктор HitHead: parent=null через базовый
конструктор, finished=false, anim=null. Он явно определён у существующего
`jumptask::HitHead`, используемого `ComplexJump::CreateSubTask`.
Внешнее поведение этого пути не меняется: его прежняя нулевая инициализация
теперь сопоставлена с настоящим конструктором EXE.

Оракул выполняет исходные конструкторы, Clone и IsInterruptable, включая
`0x61A390` (base task constructor) и `0x61A900` (RunAnim constructor).
Единственная подмена — allocation `0x61A5A0`. Нет подмен gameplay, ресурсов,
анимационных библиотек или загрузки настоящих клипов.

## Доказательство

`tools/prepare_directional_hit_tasks_oracle.py`,
`tests/directional_hit_tasks_comparison.cpp`: **27 случаев, 0 расхождений**.
24 строки — 3 вида × 4 истории исходной задачи × 2 исхода allocation.
Истории меняют parent, running association, флаги, group, anim ID, blend,
и task type. Проверяется исходный объект после Clone, а не только копия.
Три строки HitHead запускают конструктор поверх разных заполнителей памяти EXE.

Сравниваются только инициализированные поля: младшие три бита SimpleAnim,
parent, association и параметры рецепта. Верхние биты байта SimpleAnim и
padding оригинальный конструктор сохраняет из pool memory; они не являются
доказанными полями портируемого контракта. Дополнительный таймер общего
core RunAnim не представлен в нативном объекте этих задач и не сравнивается.
Для HitHead неинициализированное выравнивание также исключено.

Пойманы 3/3 различные намеренные ошибки, все компилировались:
- Clone переносит parent исходной задачи: 6 расхождений.
- Right использует anim 33 от Left вместо 35: 12.
- HitHead создаётся уже finished и пропускает реакцию: 3.

После проверок исходник восстановлен. Фикстура, спецификация поломок и
журналы находятся только в игнорируемом Build/headless. Полная Release-сборка,
CTest и public audit приведены в PR.

## Потребитель и границы

HitHead уже создаётся `ComplexJump::CreateSubTask` в `PedJumpTasks.cpp`.
Существующий игровой путь обновления игрока через PedIntelligence/PedJump
используется `ASaBootstrapGameMode::UpdatePed` (`SaBootstrapGameMode.cpp`).

Left/Right/Wall пока вызываются только сравнением; будущие потребители —
задачи HitResponse/HitByGunResponse в обработчике реакций на повреждения,
достигаемом из `SaBootstrapBodies.cpp`/`SaBootstrapPedReactions.cpp`.
Этот PR не добавляет их выбор в диспетчер повреждений.

Проверены именно перечисленные constructor/Clone/query, а не унаследованные
RunAnim ProcessPed, MakeAbortable, деструктор и жизненный цикл RenderWare.
Работа анимации, прерывание в живой игре, Unreal-сборка и визуальный результат
не проверялись. Новая форма задачи не означает готовую новую игровую механику.
