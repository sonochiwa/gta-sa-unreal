# Событие скриптовой команды (issue #287)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0.
Эталон: GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

Все восемь функций issue:

- `0x4B0A00` Constructor: timeActive/persistent обнуляются, task priority,
  handle задачи и исходный байт acceptWhenDead сохраняются.
- `0x4B0A30` GetEventType = 32.
- `0x4B0AA0` CloneScriptTask: null task не вызывает backend, иначе dispatch
  Clone выбранного типа; возвращает независимую задачу либо null.
- `0x4B0AB0` IsValid: с педом проверяет только IsAlive; без педа — persistent
  либо timeActive <= lifetime (0). acceptWhenDead НЕ делает мёртвого педа valid.
- `0x4B0AF0` AffectsPed: живой пед либо ненулевой acceptWhenDead.
  CPed::IsAlive (0x5E0170) считает неживыми ровно состояния 54 и 55.
- `0x4B0B20` GetEventPriority: 75 при acceptWhenDead; иначе 71 для named anim
  (401) с bit 1 flags, die (212), swim (1304), phone (1600), complex die (217);
  иначе 53. Сохранённый taskPriority не используется в этом вычислении.
- `0x4B0BA0` TakesPriorityOver: acceptWhenDead обходит события death (10),
  damage (9); остальные сравниваются через >=, включая равенство.
- `0x4B6490` Clone: сначала CloneScriptTask, затем event allocation; успешное
  событие копирует только конфигурацию, сбрасывая timeActive/persistent.

## Представление и владение

`ScriptCommandEvent` — переносимая запись с host handles; ни vtable, ни x86
pointer layout не воспроизводятся. ScriptCommandTask — snapshot текущего type
и named-animation flags: владелец обновляет его перед запросом приоритета.
Polymorphic CloneTask и event pool остаются у их владельцев; callbacks не бросают.
Событие не реализует scheduler или конкретные типы задач.
Это применение явных handles/services (ADR 0202), без нового ADR.

В оригинале при неудаче event allocation уже созданный task clone не удаляется.
Порядок и результат сохранены: portable result содержит отсутствующее event и
clonedTask handle, уже известный allocator. Так владелец пула может освободить
невостребованную задачу; ядро не теряет её внутри C++ heap allocation.
При успехе event.task и clonedTask обозначают одну задачу, не две регистрации
владения. Управление временем жизни task/event pools, оригинальный event
Destructor (0x4B0A50, не входит в issue) и host dispatch не перенесены этим PR.
Задачи удаляет их владелец ровно один раз; record не владеет C++ указателем.

## Проверка

`tools/prepare_script_command_event_oracle.py`,
`tests/script_command_event_comparison.cpp`: 1024 случая (768 query, 256 clone).
Проверяются signed time/priority, все ветки приоритета, flags 0/1/2/3/128/255,
accept/persistent 0/1/2/255, ped null/live/dead, равенство приоритетов,
null task, независимость конфигурации, сброс transient state, оба отказа
allocation и порядок вызовов.

Query fixtures используют синтетические task/event interface tables, указывающие
на реальные неизменённые getter тела EXE. Не заменяется ни один getter и ни одна
функция принятия решения. В clone случаях выполняется настоящий
IgnoreWeaponRangeTask constructor/Clone (0x474620 → 0x156F2E0, 0x474640);
порт вызывает существующий IgnoreWeaponRangeTask::Clone с теми же случаями отказа.
Сверяется байт успешно созданных клонов; полный byte-domain Clone самого типа
уже доказывается отдельным oracle PedFlagTasks. Другие конкретные task Clone
реализации не доказываются этим событием и не считаются перенесёнными.

Заменены только task-pool allocation (0x61A5A0, запрашивается 12 bytes) и event
pool allocation (0x4B5570). Защита не обходится, instructions не пропускаются.
Fixtures находятся только в Build и не включаются в Git.

Мутации: `tools/script_command_event_mutations.json` — нормализация accept byte,
путаница IsValid/AffectsPed, неверный named-animation bit, потеря равного
приоритета, копирование transient state в clone. 5 из 5 мутаций пойманы: 448, 56, 6, 152 и 256 расхождений соответственно.
Полный CTest — в PR.

## Потребитель и границы

Новых production вызовов нет. Будущий потребитель — task dispatcher в
`Source/SaUnreal/Private/SaScriptPlayerTasks.cpp` и события реакций в
`SaBootstrapPedReactions.cpp`: они должны хранить task handles, обновлять
snapshots и управлять владением при создании/снятии события.
Это проверенное core поведение, а не новая видимая игровая механика.
Unreal, scenarios, visuals, производительность, динамическое изменение
метаданных внутри виртуального getter и полный набор полиморфных задач/событий
не проверены. Исходная установка не менялась. Отклонений в сравниваемых решениях нет.
