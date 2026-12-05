# Отход назад и прыжок (#319)

## Перенос

Приватная `jumptask::MoveBackAndJump` использует существующую иерархию `Complex`,
настоящие `RunAnim` и `ComplexJump`. Все восемь функций перенесены:

| GTA SA 1.0 US | Функция |
| --- | --- |
| `0x655340` | Конструктор |
| `0x655360` | GetTaskType: 511 |
| `0x655370` | Деструктор через Complex с уничтожением текущего ребёнка |
| `0x655380` | ControlSubTask: сохранить текущего ребёнка |
| `0x655390` | CreateSubTask |
| `0x655C80` | Clone: новая задача без parent/child |
| `0x657770` | CreateNextSubTask |
| `0x6577C0` | CreateFirstSubTask |

Источник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskCollisionResponse.cpp`, `TaskAnims.h`, `TaskJumpFall.cpp`.
Поведение подтверждено дизассемблером и исполнением EXE 1.0 US (`237dcd1b…e0e059`).

Первая задача — обычный untimed RunAnim с рецептом HitWall: type=411, group=0,
animId=38, blend=4, holdLastFrame=false. После неё создаётся ComplexJump с
forceClimb=0 и **usePlayerLaunchForce=false**, как задаёт native конструктор.
После прыжка — null. Неизвестный тип ребёнка завершает последовательность;
CreateSubTask возвращает null для неизвестных запросов и TASK_FINISHED=1302.
CreateNext предполагает установленного ребёнка, как и оригинал.

У задачи нет дополнительного состояния; Clone не переносит дерево задач или
parent. Владение обеспечивается обычными x64 unique_ptr, native offsets есть
только в Python oracle. ControlSubTask использует уже существующий core-контракт:
null означает «оставить ребёнка», тогда как EXE возвращает указатель на него.
Тест сопоставляет эту проекцию и проверяет сохранение идентичности/parent.
Clone и дочерние фабрики используют nothrow allocation; отказ выделения в C++
не инъецировался. Нового архитектурного решения и ADR нет.

## Потребитель

В matching-исходнике `EventHandler.cpp` эта задача создаётся при лобовом
столкновении с доступным для прыжка препятствием, если ped движется быстрее walk.
Нового production вызова пока нет. Будущий потребитель — collision-response
dispatch через `SaBootstrapPedReactions.cpp` и движение NPC в
`SaBootstrapAmbientPeds.cpp`: после geometry/response решения он должен создать
эту задачу. Здесь перенесена последовательность ядра, а не весь обработчик
столкновений или видимое преодоление препятствий в игре.

## Исполняемая проверка

`tools/new_oracle.py` создал модуль `MoveBackJump`, генератор
`tools/prepare_move_back_jump_oracle.py` (`ExeOracle`) и сравнение
`tests/move_back_jump_comparison.cpp` (`OracleFixture.h`).
**104 случая, 0 расхождений**:

- 32 recipe-случая: два допустимых типа, finished и пять неизвестных запросов,
  четыре начальных заполнения памяти. Сравниваются только инициализируемые поля;
  верхние неинициализированные биты native animation flags исключены.
- 72 lifecycle-сценария: первая анимация, переход к прыжку, неизвестный ребёнок
  Pause, занятый parent/child при Clone, идентичность ControlSubTask, следующий
  тип, реальные параметры прыжка, cleanup первой анимации при замене и cleanup
  вложенной анимации при уничтожении прыжка. Разные blendAmount/delta/flags
  проверяют fade и callback reset; native вложенный ребёнок освобождается раньше
  ComplexJump, что дополнительно проверяется в генераторе.

В EXE заменены **только allocation/deallocation** (`0x61A5A0`, `0x61A5B0`).
Настоящие конструкторы RunAnim (`0x61A900`), ComplexJump (`0x67A030`) и Pause
(`0x48E750`, US body `0x1562630`), native vtables/GetTaskType/IsSimple,
SetSubTask (`0x61A430`), finish callback setter (`0x4CEBE0`) и scalar destructors
выполняются без подмены. Callback, привязанный к синтетической ассоциации,
не исполняется: здесь проверяются владение и отсоединение, а не playback.
Default callback представлен принятой в ядре пустой функцией.

Все **3 из 3 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Использовать player launch force для reaction jump | 52 |
| Повторять HitWall вместо перехода к прыжку | 422 |
| Отпустить unique_ptr без уничтожения ребёнка | 168 |

Тест проверяет тип перед подключением вложенной задачи, поэтому ошибка перехода
сообщается без неверного downcast. После мутаций исходник восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся. Полные
ProcessPed/abort дочерних задач, отдельный HitWall IsInterruptable query,
geometry obstacle query, animation playback, реальные ресурсы и allocation
failure не сравнивались. Существующий RunAnim используется в поддерживаемом
core-интерфейсе; полный native scheduler не заявляется перенесённым.
Файлы игры/converted content не изменялись, fixture остаётся в build.

Финальная проверка Release: сборка 33,24 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 27,24 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
