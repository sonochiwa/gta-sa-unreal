# Жизненный цикл DecisionMaker

Issue #112. Источник: Almamu/gtasa-pc-matching (GPL-3.0),
`Game/Peds/PedIntelligence.{cpp,h}` и `Game/Core/Init_overlay.cpp`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US (SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Decision и каталог

- `0x600530` SetDefault и `0x6040C0` constructor: шесть task=-1, все
  вероятности и флаги нулевые. `0x4650A0` CDecisionMaker constructor
  (`0x1564280`) инициализирует 41 такой decision.
- `0x600600` Add использует первую ячейку, у которой одновременно task=-1,
  четыре probability=0 и оба flags=false. Task копируется как int32;
  вероятности преобразуются исходным `__ftol2` (`0x821B40`) в signed qword,
  сохраняется AL. В core учитываются truncation, modulo 256 и integer-indefinite
  при нечисловых/слишком больших значениях. Входные int flags нормализуются
  через !=0, как SETNE в exe.
- `0x6006B0` From копирует все значимые поля, в том числе при self-copy;
  исполняется исходный патченный переход через `0x40394C`.
- `0x600710` HasResponse возвращает false **только если все tasks=200**.
  Поэтому default decision с tasks=-1 возвращает true, независимо от probabilities.
- `0x4684F0` GetInstance создаёт instance только при null, допускает отказ
  выделения, сохраняет результат в host-owned slot. Настоящий constructor
  `0x4650F0` (`0x1567930`) создаёт 20 makers и пять default makers,
  count=0, active=false, types=0, script reference ids=1. Незаписанные поля
  исходного event map не считаются результатом конструктора.

Native metadata static arrays перенесены в принадлежащий миру каталог
PedDecisionMakers. Общий process-global singleton не требуется; host передаёт
свой pointer slot и factory. Event indices и makers уже были в том же классе;
нового параллельного решения для выбора task не вводится.

## Удаление, события, группа

- `0x6043A0` RemoveDecisionMaker ничего не делает для inactive slot. Для type=0
  обходит ped pool в обратном порядке и передаёт совпавшим peds signed int8
  default из PedStats. Для остальных типов обходит восемь active groups
  вперёд и задаёт -1 совпавшим владельцам. Затем active=false, type=0,
  count уменьшается с 32-битным wrap. Сами makers и script ids не очищаются.
  Состояние metadata остаётся исходным во время callback setter-ов; count
  перечитывается после них.
- `0x604490` FlushDecisionMakerEventResponse и `0x6044C0` AddEventResponse
  сначала преобразуют event через существующий eventIndices, затем меняют
  соответствующий decision указанного maker. Flush использует SetDefault.
- `0x606F80` — групповой overload MakeDecision, а не ped overload `0x606E70`.
  Для type=-1 выбирается default mission group только при createdBy=1,
  иначе default random group. Для остальных допустимых indices используется
  конкретный maker. Работает существующий MakeDecision с исходным RNG;
  результат sign-extended из int16, facial output здесь не возвращается.

PedDecisionOwnerServices содержит снимки/стабильные views владельцев и setter
callbacks. Они отвечают за полный эффект PedIntelligence/GroupIntelligence;
само удаление не подменяется заранее изменённым полем type. Это существенно
для ped с текущим GROUPMEMBER=0: исходный setter меняет in-group type.
Подход соответствует существующему ADR 0202 (handles и явные services).

## Файловые обёртки и default data

- `0x600860` GetPedDMName копирует имя из предоставленного host массива.
  Оригинальная таблица имён не извлекается и не включается в порт. Допустимы
  plain labels без printf substitutions, как исходные имена; index должен
  указывать на элемент.
- `0x607A70` Unload вызывает lazy GetInstance и Remove. Для этих обёрток
  factory должна успешно предоставить instance, как требует исходный dereference.
- `0x607D00` ReStart выгружает слоты **10–19**. Это отличается от диапазона
  выделения mission=true в AddDecisionMaker: там **15–19**. Остальные
  AddDecisionMaker используют **0–14**. Разные диапазоны не унифицированы.
- `0x607D30` LoadDecisionMaker создаёт default temporary maker, вызывает
  существующий parser и затем `0x607050` AddDecisionMaker, даже при отсутствии
  файла. Выделяется первый inactive slot нужного диапазона; flags, type и
  count меняются, все 41 decisions копируются. Патченный stack allocation
  через `0x40168C` выполняется в oracle.

Имеющийся LoadDefaults расширен для свежего host: загружаются три ped defaults,
RANDOM.grp/MISSION.grp defaults, восемь ped slots и RANDOM.grp/RANDOM2.grp
slots. Metadata теперь отражает 10 занятых built-in slots, включая type=1
для group slots. Отсутствующий файл оставляет default maker, но слот занят.
Это проверено против `0x5BF400` на свежем каталоге. Полный runtime reload с
живыми владельцами не заявляется: orchestration Remove/services должна
выполняться хостом. Event-map loading проверяется существующим parser path,
а в новых fresh-default сценариях его file boundary задаёт synthetic map.

## Доказательство

`prepare_decision_maker_lifecycle_oracle.py` +
`decision_maker_lifecycle_comparison.cpp`: 3771 случай, 0 расхождений:
2560 decision operations, 256 event operations, 4 maker constructors,
4 lazy instances, 360 Remove/Unload/Restart, 512 group selections,
8 names, 64 file-load/add и 3 fresh-default loads.

Исполняются все 15 целевых тел, настоящий constructor каталога, AddDecisionMaker,
оба owner setter-а (`0x600B50`, `0x5F7340`), исходные `0x6076B0` parser,
`0x600570` Set, From, MakeDecision `0x6040D0` и MakeSimpleDecision `0x6007A0`,
а также fresh-default loader `0x5BF400`. В fresh-default сценариях сравниваются
все значимые поля всех 25 makers, metadata и порядок запросов файлов.

Обслуживаются allocation `0x82119A`, CRT rand `0x821B1E` (исходный LCG),
file services `0x5387D0`/`0x538900`/`0x5389B0`/`0x5389D0`, ASCII plain-label
sprintf `0x821BB5` и sscanf `0x8220AD` на полных generated CSV records.
`0x600840` event-map file load задаётся отдельно. Game parser, conversion,
копирование, алгоритмы выбора и удаления не подменены. Owner tests также
проверяют тип/in-group type после setter-ов и callback-изменение count.
Защитные переходы исполняются без пропуска инструкций.

Восемь мутаций в decision_maker_lifecycle_mutations.json и
decision_defaults_mutations.json проверяют порядок пустых ячеек, HasResponse,
отрицательные probabilities, порядок ped pool, signed stats default,
диапазон Restart, default group selection и group metadata при загрузке.
Итог мутаций, полной Release-сборки и всего ctest указан в PR.

## Потребители и ограничения

SaBootstrapPedReactions.cpp создаёт PedDecisionMakers и вызывает LoadDefaults;
SaBootstrapCarJack.cpp и PedReactions используют существующий выбор событий.
Новые lifecycle APIs и group MakeDecision пока вызывают только тесты;
будущие consumers — PedGroups/ScriptWorldStory и adapter владельцев.

Remove/Unload, maker и event indices должны быть в допустимых диапазонах;
для mapped events требуется index 0–40. В owner callbacks storage не должна
инвалидироваться. Тестовые файлы полные и синтетические; не заявляются
malformed/locale CSV и printf format strings в именах. Live-world reload,
встраивание lifecycle callbacks в host, Unreal, сцены игры и performance
не проверены. Fixtures находятся только в игнорируемом build.
