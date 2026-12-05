# Именованные script brains, ресурсы и дополнения Shopping

Issue #13. Источник: Almamu/gtasa-pc-matching (GPL-3.0),
`Game/Control/script{9,10,11}.cpp` и `shopping.cpp`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US (SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Именованные brains

- `0x46AA80` RequestAttractorScriptBrainWithThisName (`0x156D980`): поиск type=5;
  при незагруженном script запрос с PRIORITY_LOAD=16, затем 8-битное увеличение
  числа пользователей с переполнением. Перед увеличением индекс script
  перечитывается из найденной записи, как после внешнего Request в exe.
- `0x46AAE0` MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded (`0x156D940`):
  уменьшение users только при users>0. Отдельного streaming-release здесь нет.
- `0x46AB20` HasAttractorScriptBrainWithThisNameLoaded (`0x1561650`): false при
  отсутствии записи; иначе проверка loaded для первого совпадения type=5.
- `0x46B390` StartAttractorScriptBrainWithThisName (`0x156A340`): ped уже имеет
  brain или ждёт его — ранний возврат, иначе поиск type=5 и существующий
  StartNewStreamedScriptBrain с исходным createdAtAttractor.
- `0x46CED0` StartOrRequestNewStreamedScriptBrainWithThisName (`0x1562360`):
  поиск заданного attach type и делегирование существующему StartOrRequest
  с addToWaitingArray=true.

Используются имеющиеся ScriptBrains и ScriptVm::streamedScriptUsers, без
параллельного счётчика. Именованные записи должны содержать допустимый script
index в users; StartAttractor требует живого ped, а возможность начать script
должна быть обеспечена caller. Имена в проверке ASCII, lookup наследует
имеющуюся CompareNoCase. PriorityRequest — явный сервис с flags, поскольку
старый ScriptGame::RequestStreamedScript не имеет аргумента flags; значение
16 не теряется при адаптации.

## Resource manager

`0x470480` Initialise (`0x1565710`) очищает 75 записей: index=-1, owner=0,
type=0. `0x4704B0` Add (`0x156ACE0`) сначала ищет точный дубль и сохраняет
последний свободный слот (type=0), не первый. Сравнение type использует полный
входной uint32; запись сохраняет младшие 16 бит.

`0x470510` Remove (`0x156B210`) сканирует все записи, запоминает последнее
совпадение этого owner и считает совпадения других owner. Удаляется только
последняя собственная запись; возвращается отсутствие других владельцев,
даже если собственного совпадения не было. `0x470620` HasRequested
(`0x156F2A0`) сравнивает index и полный входной type, независимо от owner.
Owner — 32-битный running-script handle. Padding исходных записей не является
данными ядра; oracle проверяет, что исходник его не затрагивает.

## Shopping и searchlight

- `0x49AF90` FindSectionInSection последовательно вызывает FindSection для
  parent и child, только при успехе parent. LoadPrices/LoadShop используют
  эту функцию с существующим LineFile/FindSection; порядок и курсор сохраняются.
- `0x49AFD0` IncrementStat2 игнорирует только stat=-1, умножает change на 10
  для 66/80 с 32-битным wrap, затем преобразует int32 во float и передаёт
  stat как uint16 в CStats::ModifyStat. Existing IncrementStat делегирует ему;
  тем самым исключён signed-overflow UB при большом change без изменения
  арифметики exe.
- `0x49B1F0` SetCurrentProperty сохраняет handle, включая 0. Init и
  ShutdownForRestart не обнуляют его, как и исходный gpCurrentProperty.
- `0x493900` (`0x156C000`), названный в backlog CSearchLight::IsSpottedEntity,
  в matching имеет имя CTheScripts::IsEntityWithinSearchLight. Сначала
  разрешается script thing type=2; только при неотрицательном index копируется
  позиция entity и вызывается IsPointWithinSearchLight. Позиция копируется
  побитово из matrix либо локального transform. Полный resolver и геометрия
  луча — явные сервисы; новым API не заявлен весь механизм searchlight.

## Доказательство

`prepare_script_runtime_extras_oracle.py` + `script_runtime_extras_comparison.cpp`:
4305 случаев, 0 расхождений: 2400 resource operations, 1600 именованных brains,
72 stat change, 4 nested section, 205 property, 24 searchlight.

Все 13 тел выполняются в exe. Для brains также выполняются GetIndex
`0x46AA30`, StartNewBrain `0x46B270`, StartOrRequest `0x46CD80`, waiting-array
операции и настоящий CStreamedScripts::StartNewStreamedScript `0x470890`.
Последний сам увеличивает users и заполняет созданный script; модель
счётчика в oracle его не подменяет. Новое создание running-script памяти
`0x464C20`, streaming RequestModel `0x4087E0`, release `0x409C90`, entity
reference calls `0x571B70`/`0x571A00` и ASCII CRT compare `0x8229B6` обслуживаются.
Синтетические pool headers позволяют исполнять исходное преобразование entity
pointer в handle. Сравниваются users, две brain-записи, entity flags,
waiting slots, созданный script и порядок streaming calls.

В остальных сценариях обслуживаются границы FindSection `0x49AE70`,
ModifyStat `0x55D090`, GetActualScriptThingIndex `0x4839A0` и
IsPointWithinSearchLight `0x493280`. Реальный FindSection и его LineFile
адаптер дополнительно достигаются существующими shops comparisons всей suite.

Resource Remove проходит исходный helper `0xCB73E0`; пропускается только
сбалансированная пара PUSH SS/POP SS `0xCB73F2`, без изменения stack/flags,
как предписывает ONBOARDING. Иная защита и ветви алгоритмов не пропускаются.

Восемь компилируемых мутаций пойманы: первый свободный slot; первое удаляемое
совпадение owner; преждевременное усечение type; чтение позиции до проверки
handle; отсутствие множителя 10; пропуск любого отрицательного stat;
насыщение users вместо wrap; потеря PRIORITY_LOAD. Спецификации разделены
по трём cpp: script_runtime_extras, shopping_runtime, script_brain_names.
Полная Release-сборка, весь ctest и аудит дерева выполняются перед PR;
конечные результаты указаны там.

## Потребители и ограничения

Shopping::IncrementStat2 уже вызывается через IncrementStat из Buy/UpdateStats;
FindSectionInSection — из LoadPrices/LoadShop. Эти пути достигаются
ScriptCommandsShops::BuyItem/LoadPrices с BuyingPlayer из SaBootstrapShops.cpp;
SaBootstrapInteriors.cpp также вызывает LoadShop. Новые именованные wrappers,
resource manager, setter property и searchlight wrapper пока имеют только
тестовых callers; будущие consumers — SaBootstrapBrains.cpp и SaScriptWorld.

Сохранён существующий подход handles/host services ADR 0202, нового решения
или намеренного отклонения от exe нет. Не перенесены full searchlight kernel,
полный ScriptResourceManager lifecycle в VM и flagged streaming backend хоста.
Существующее ограничение object brain type=4 (exe пишет ped fields в object)
остаётся в прежнем ScriptBrains; эти зависимости не заявлены доказанными новым
oracle. StartAttractor без загруженного script в исходнике может разыменовать
null; такой вход не используется. Не проверены не-ASCII locale comparisons.
Unreal, сцены игры и производительность не запускались (quick path).
Fixture синтетическая, хранится только в игнорируемом build.
