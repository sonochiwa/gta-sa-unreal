# Поворот и осмотр перед переходом дороги (#296)

## Перенос

`jumptask::CrossRoadLook` — приватная `Complex` на существующей иерархии задач.
Она создаёт настоящие core `AchieveHeading` и `RunAnim`, а не описания задач.
Перенесены все девять функций `CTaskComplexCrossRoadLookAndAchieveHeading`:

| GTA SA 1.0 US | Функция |
| --- | --- |
| `0x631AE0` | Конструктор с duration и target heading |
| `0x631B10` | GetTaskType: 227 |
| `0x631B20` | MakeAbortable: только urgent/immediate, ответ дочерней задачи |
| `0x631B50` | Деструктор с уничтожением дочерней задачи через Complex |
| `0x631B60` | CreateSubTask |
| `0x631C40` | CreateNextSubTask |
| `0x631C90` | CreateFirstSubTask |
| `0x631CB0` | ControlSubTask: сохранить текущую задачу |
| `0x636500` | Clone: новая задача без parent/child |

Источник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskBasic.cpp` и `.h`. Чтение исходника предшествовало
дизассемблеру EXE 1.0 US (`237dcd1b…e0e059`).

Первая задача — AchieveHeading (902) с сохранённым heading и текущими
`ms_fHeadingChangeRateFrac`/`ms_fHeadingTolerance` (обычно 0,5/0,2).
После неё создаётся RunAnim с task type **400**, текущей группой движения педа,
animId 4 (`ROADCROSS`), blend 4 и holdLastFrame=false. После анимации — null;
для неизвестного типа дочерней задачи также null. Неизвестные запросы
CreateSubTask, включая TASK_FINISHED=1302, не создают задачу.

Duration копируется конструктором и Clone, но не используется для таймера:
оригинал создаёт обычную, а не timed-анимацию. Это сохранено без «исправления».
Значения heading, включая signed zero и NaN payload, не нормализуются при создании.
Clone и создание дочерних задач используют nothrow allocation; отказ выделения
в C++ oracle не инъецировался.

## Представление и потребитель

`CrossRoadLookInputs` — явное текущее представление host/world данных: группа
движения и настройки поворота. Читается при создании ребёнка, не снимком в
конструкторе; оно должно жить дольше задачи и клонов. Группа — полный int32.
Применён существующий подход ядра с явными входами, нового ADR не требуется.

В соответствии с уже существующим контрактом `Complex`, core ControlSubTask
возвращает null («оставить ребёнка»); native возвращает указатель на того же
ребёнка. Oracle проверяет эту проекцию и сохранение идентичности/parent.
Обычные x64 `unique_ptr` обеспечивают владение, native offsets остаются только
в oracle. Входное представление передаётся клону, игровые duration/heading
копируются, прогресс и владение ребёнком не копируются.

Нового production вызова пока нет. Будущий потребитель — wandering прохожих
из `SaBootstrapAmbientPeds.cpp` через `PedWander`: остановка у дороги должна
создать эту задачу и обновлять её входы из группы движения/настроек поворота.
Здесь закончена реализация задачи ядра, а не видимое поведение перехода дороги.

## Проверка

Через `tools/new_oracle.py` созданы `cmake/CrossRoadLook.cmake`,
`tools/prepare_cross_road_look_oracle.py` (`ExeOracle`) и
`tests/cross_road_look_comparison.cpp` (`OracleFixture.h`).
**360 случаев, 0 расхождений**:

- 216 recipe-сценариев: все допустимые типы и несколько неизвестных, signed
  duration, int32 группы на границах int16, текущие rate/tolerance, копирование
  float bit patterns, реальные поля созданных AchieveHeading/RunAnim.
- 144 lifecycle-сценария: первая задача, переход к анимации, неизвестный ребёнок
  Pause, изменение группы после конструктора, Clone занятой задачи без переноса
  parent/child, ControlSubTask, urgent/immediate и отклонённые приоритеты,
  реальный ответ AchieveHeading=false на urgent, состояние поворота и анимации,
  освобождение ребёнка и fade/callback cleanup при уничтожении родителя.

В Unicorn заменены **только allocation/deallocation** (`0x61A5A0`, `0x61A5B0`).
Исполняются настоящие child constructors (`0x667E20`, `0x61A8B0`, `0x48E750`),
GetTaskType/IsSimple через native vtables, SetSubTask (`0x61A430`), abort
AchieveHeading (`0x667EB0`) / RunAnim (`0x61A790`), RestoreHeadingRate
(`0x5DFD60`), finish callback setter (`0x4CEBE0`) и реальные scalar destructors.
У Pause конструктор в US EXE переходит на `0x1562630`; эта функция исполняется
без подмены. Abort/ProcessPed Pause не входят в доказательство.

В тестах abort анимация partial, event=null; это позволяет выполнить дочерний
abort целиком без presentation blend. IK-флаг AchieveHeading выключен.
Core headingRateMultiplier сопоставлен с отношением native heading rate к
синтетическому базовому rate; дополнительное зеркало player heading не является
отдельным полем EXE. Default callback представлен принятой в ядре пустой функцией.

Все **4 из 4 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Сузить текущую группу движения до int16 | 105 |
| Вернуть true при отказавшем ребёнке | 8 |
| Отпустить unique_ptr без уничтожения ребёнка | 113 |
| Повторять поворот вместо перехода к анимации | 1333 |

Для последней мутации тест проверяет тип перед подключением ассоциации,
чтобы сообщать расхождения без неверного downcast. Исходник после мутаций
восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся.
Не сравнивались полный ProcessPed дочерних задач, IK, неполные анимации/idle
blend, специальные event-зависимые ветки inherited RunAnim abort, реальные
клипы/позы, scheduler и allocation failure. Ресурсы игры не изменялись;
fixture со всеми синтетическими сценариями остаётся только в build.

Финальная проверка Release: сборка 21,04 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 29,13 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
