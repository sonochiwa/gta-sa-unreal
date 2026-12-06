# Вспомогательные функции Population

Задача #117. Перенос в переносимое ядро и quick-path oracle без Unreal и converted content.
Первичный источник: `Almamu/gtasa-pc-matching`, GPL-3.0, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Peds/Population.cpp`;
для вызываемых функций — `src/Game/Peds/Gangs.cpp` и `src/Game/Renderer/streaming.cpp`.
Источники прочитаны до переноса, ветвления и ширины сверены с собственным EXE 1.0 US
SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесённое поведение |
| --- | --- |
| `0x611550` ChooseGangOccupation | Передаёт знаковое младшее слово аргумента существующему выбору модели банды. |
| `0x611560` AddExistingPedInCar | Возвращает исходный ped; vehicle не читает, посадку не выполняет. В ядре это явные host handles. |
| `0x611570` UpdatePedCount | Нулевой байт действия добавляет, ненулевой удаляет; флаг предотвращает повторный учёт. Пятнадцать счётчиков `uint32` переполняются без ограничения. Патч загрузки флагов `0x407005` тоже выполняется oracle. |
| `0x6116A0` MoveCarsAndPedsOutOfAbandonedZones | Пустая функция, как в EXE. |
| `0x6116B0` DealWithZoneChange | Пустая функция с аргументами old/new level и atStart, как в EXE. |
| `0x611760` IsSunbather | Существующий `PopulationGroups::IsSunbather`: pedStat равен 38 или 39; добавлены адрес, атрибуция и отдельное доказательство. |
| `0x611780` CanSolicitPlayerOnFoot | Всегда false, даже для model ID, который нельзя разыменовать. |
| `0x611790` CanSolicitPlayerInCar | pedType равен 22. |
| `0x6117B0` CanJeerAtStripper | pedType равен 4. |
| `0x6117F0` LoadSpecificDriverModelsForCar | Фиксированные модели, один cab provider или обе модели Freeway; RequestModel с флагами 10, в исходном порядке. RNG для Freeway здесь не вызывается. |
| `0x611900` FindSpecificDriverModelForCar_ToUse | Фиксированные модели или cab provider; Freeway расходует один rand и имеет три исхода: 247, 248, -1. |
| `0x6119D0` RemoveSpecificDriverModelsForCar | Для каждой модели сначала освобождается модель, потом TXD. Cab выбирается один раз и удерживается через оба callback. |
| `0x611B20` IsCorrectTimeOfDayForEffect | Типы эффекта 0/1/2/8 доступны строго после 8 и до 20; остальные типы не ограничены часом. Оба входа — байты. |

UpdatePedCount считает типы 4/20 как male, 5/22 как female, 6 как cop,
7–16 как десять gang, 17 как dealer, 18/19 как emergency. Для остальных типов меняется
только counted flag. В первом сравнении oracle обнаружил ошибочную классификацию
dealer как 21: исправлено по таблицам переходов EXE, тип 21 счётчики не меняет.
Флаг ядра — отдельный bool вместо бита 4 поля CPed; остальные биты остаются у host.
Счётчики отделены от существующих вычисляемых `PopCycle` counts: изменение mutable
списка host-пешеходов не превращается автоматически в событие native lifetime.

## Потребители

- `TrafficOccupants::FindSpecificDriverModelForCar` и `LoadSpecificDriverModelsForCar`
  используют общие функции; алгоритм cab cache остаётся существующим адаптером.
  Реальный host-потребитель загрузки — `SaBootstrapTraffic.cpp`; выбор также входит
  в цепочку `SetUpDriverAndPassengersForVehicle` из `SaBootstrapTrafficOccupants.cpp`.
  Выбор банды в `TrafficOccupantModels.cpp::VehiclePed` вызывает новый wrapper.
- `PedAttractors.cpp::GeneratePedsAtAttractors` использует общую проверку времени;
  путь через `Population::Update` обслуживает ambient population. Sunbather уже
  используется в civilian occupation и добавлении пешеходов в population.
- Отдельный native учёт, solicitation/jeer, remove-driver и identity/no-op entry points
  пока вызываются только сравнением. Будущие потребители: lifetime пешеходов в
  `Population`/`SaBootstrapAmbientPeds.cpp`, реакции в `SaBootstrapPedReactions.cpp`,
  освобождение трафика в `SaBootstrapTraffic.cpp`. Полный игровой цикл этих функций
  в данном PR не заявляется реализованным.
- Unreal не собирался, подключение в игре визуально не проверялось.

## Доказательство

`tools/prepare_population_helpers_oracle.py`, `tests/population_helpers_comparison.cpp`,
`cmake/PopulationHelpers.cmake`; опция `SA_POPULATION_HELPERS_EXE`.
Сравнение дополнительно получает тот же EXE для стандартного runtime `LoadExeTables`:
таблица перевода ped groups не копируется в исходники или fixture; используются ADR 0134/0181.

Oracle исполняет все 13 entry points, реальный `CGangs::ChooseGangPedModel` `0x5DE5A0`,
`CCarCtrl::InitSequence`/`FindSequenceElement` `0x421740`/`0x421770` с перемещённым кодом
`0x15616E0`/`0x1565130`, `CStreaming::GetDefaultCabDriverModel` `0x407D50`,
`CGeneral::GetRandomNumberInRange` `0x407180` и преобразование x87 `0x821B40`.
Контрольное слово x87 — `0x7F`. Пропусков защиты и подмен gameplay-функций нет.
Подменены только CRT rand `0x821B1E`, RequestModel `0x4087E0`, SetModelIsDeletable
`0x409C10`, SetModelTxdIsDeletable `0x409C70` как границы CRT/host streaming.

Все ped/model/group/streaming данные синтетические. Проверяются:

- stateful add/add/remove/remove/add/remove, байтовое усечение 256/257, все типы
  счётчиков, неизвестные типы, ноль и края 32 бит; результат каждого шага и все счётчики;
- полные 32-битные stat/type с соседними значениями, неизменный false без model lookup;
- все 256 типов эффекта, все 256 часов для ограниченных типов и края для остальных;
- три операции с driver models, все cab indices 0–5, уровни 0–3 и состояния стриминга
  0/1/2/4, точная трасса model/flags/TXD, итоговый RNG и cab cache;
- изменение cab cache прямо в resource callback: удержанный результат остаётся прежним;
- три исхода Freeway и точные границы rand 10922/10923, 21845/21846, 0/32767;
- все десять банд и три зоны, override, ненулевые base counts 1–21 и отличающиеся
  текущие counts, загруженные/незагруженные модели, знаковое усечение gang;
- identity для нулевого/полного/случайных handles и отсутствие эффекта двух native no-op.

Первый mutation run не ловил удаление третьего исхода Freeway: последовательные seed
0–511 давали только нижнюю часть rand. Набор расширен случайными seed и явно
построенными границами. Поломка duplicate-count сначала отвергалась компилятором
как константное условие; заменена компилируемой поломкой, это не считалось обнаружением.
Повторяемые восемь поломок: `tools/population_helpers_mutations.json`.

Финальный результат: **11 098 случаев, 0 расхождений** (1800 C, 2351 D, 64 F,
720 G, 96 H, 1767 M, 4300 T); **8/8 компилируемых поломок пойманы**
(450, 72, 557, 4, 183, 393, 786, 308 расхождений соответственно).
Полная Release headless сборка, включая `sa_core_dll_interface_check`, прошла;
`ctest -j 8`: **483 passed, 0 failed, 0 skipped**, 27.62 секунды.

## Границы и отклонения

Новых отклонений в определённом native-домене нет. Действуют прежние проверки
`PopulationGroups::ChooseGangOccupation`: gang 0–9, world zone 0–2 и ненулевой base
count. Native при нулевом count делит на ноль, существующее ядро возвращает -1 без RNG;
эта ранее существовавшая защита не изменена и не объявляется совпадением с EXE.
Недопустимые указатели model info для трёх читающих свойств функций не проверялись;
host передаёт разрешённый `PopulationModel`, а не native pointer. Cab adapter сохраняет
существующую защиту от некорректного cache index/level; oracle доказывает native-домен.

Host services/handles следуют существующему образцу core (ADR 0174/0181); новая ADR
не требуется. Нет game assets, converted content, UE build, GPU launch или изменений main.
