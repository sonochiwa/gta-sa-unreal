# CWorld: запросы игрока и перестановка динамических объектов

Задача #158: все 11 функций плюс вызываемая `RepositionOneObject` перенесены
в `WorldPlayerQueries.h/.cpp`. Первичный источник — `Almamu/gtasa-pc-matching`, GPL-3.0,
ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Core/player.cpp`
и `src/Game/Core/World.cpp`. Источник прочитан первым, затем проверены инструкции
собственного EXE 1.0 US SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенос |
| --- | --- |
| `0x56B9C0` RepositionCertainDynamicObjects | Обходит dummy-pool с конца, свободный слот определяется старшим битом байта. Нулевой handle пропускается. Флаги ещё не посещённых слотов перечитываются после callback. |
| `0x56E090` FindPlayerSpeed | Скорость машины, только если ped помечен inVehicle и vehicle существует; иначе скорость ped. Возвращается ссылка на исходный вектор. |
| `0x56E0D0` FindPlayerVehicle | Нужны существующий ped и inVehicle. Remote возвращается только при отдельном флаге запроса и его наличии. |
| `0x56E120` FindPlayerEntity | Машина при inVehicle и ненулевом vehicle, иначе ped; remote здесь не участвует. |
| `0x56E160` FindPlayerTrain | Только обычная машина игрока с base vehicle type 6, remote не учитывается. |
| `0x56E210` FindPlayerPed | Указанный ped, отрицательный индекс означает player in focus. |
| `0x56E230` FindPlayerWanted | Wanted выбранного player info, независимо от ped. |
| `0x56E250` FindPlayerCentreOfWorld | Камера при generatedAroundCamera, затем remote выбранного игрока, затем обычная машина **игрока в фокусе**, затем ped выбранного игрока. |
| `0x56E320` FindPlayerCentreOfWorld_NoSniperShift | Камера, remote, машина и ped переданного игрока; при отсутствии ped — NullVec. Первое обращение к player info не заменяет отрицательный индекс фокусом. |
| `0x56E400` FindPlayerCentreOfWorldForMap | Копия обычного centre и существующий `EntryExitManager::PositionRelativeToOutside` по стеку интерьеров. |
| `0x56E450` FindPlayerHeading | Remote, обычная машина или ped; placement heading без матрицы, `atan2(-forward.x, forward.y)` с матрицей. Первый индекс также читается напрямую. |
| `0x569850` RepositionOneObject | Полная вызываемая логика: классификация моделей, прижатие к земле, опора фонарей и высота буя. |

Отрицательные индексы обрабатываются как любые значения меньше нуля, а не только -1.
Снимок содержит два player info, focus — байт 0/1. NoSniperShift/Heading принимают
неотрицательный индекс: native сначала обращается к массиву напрямую, поэтому отрицательные
значения для них не объявляются поддерживаемыми. Null guards сохранены только там,
где есть в EXE; методы, требующие ped, не подставляют нулевую позицию вместо него.
Ссылки Position/Speed должны переживать запрос, как и host-owned снимок.

## RepositionOneObject

Классификация выполняется ядром по переданным runtime model indices: 21 модель наземных
объектов, 12 фонарей и buoy. Значения индексов из EXE не копируются в код. Подписанный
16-битный model index сравнивается с нулерасширенными uint16 globals. Tree определяется
через `(atomicFlags & 0x7800) == 0x800/0x1000`, как `GetIsAnyTree`
`0x4212C0` → `0x156C780`. Одновременно подходящие категории сохраняют native приоритет.

Наземные объекты/деревья запрашивают землю с текущим z плюс высота COL, минимум 2,
затем вычитают minimum z модели. Native MAX сохраняет NaN высоты, а не заменяет его на 2;
это проверено отдельными случаями с двумя payload/sign вариантами.

Для фонаря одна box даёт середину x/y и нижний z, преобразованные матрицей.
Иначе используется самая низкая sphere ниже sentinel 1000, с native правилом ничьей;
при отсутствии подходящей sphere x/y остаются исходными. При отсутствии collision data
ветка фонаря не меняет позицию. Количества геометрии соответствуют native COL-домену
(неотрицательный signed16 sphere count, uint16 box count).

Матрица представления обновляется только при render object, затем вызывается обновление
frame. Буя касается отдельная проверка: результат запроса земли не используется,
z равен `(6 - 0.5 * height) + 0.2 * height` с исходными округлениями, дополнительного
render sync после этой записи нет. Матрица объекта уже материализована в снимке;
native matrix pool и RenderWare pointers остаются у host.

## Oracle

`tools/prepare_world_player_queries_oracle.py`, `tests/world_player_queries_comparison.cpp`,
`cmake/WorldPlayerQueries.cmake`, опция `SA_WORLD_PLAYER_QUERIES_EXE`.
**2059 сценариев, 0 расхождений**:

- 1024 P: две независимые player slots, focus/camera, ped/vehicle/remote/null,
  все сочетания matrix/placement, соседние train types, разные wanted handles;
  индексы INT_MIN/-2/-1/0/1 для focus-resolved методов и 0/1 для прямых обращений.
  Сравниваются и векторы побитно, и происхождение возвращённой ссылки.
  Map case исполняет полный стек глубины 0–4 с link/area и большими координатами,
  отменяющимися при сложении/вычитании; Heading включает оси, signed zero и случайные направления.
- 261 D: пустой пул и размеры до 64, все биты generation/free flags, нулевая база для
  нулевого слота, обратный порядок и изменение следующего флага прямо из callback.
  Наблюдатель вызова RepositionOneObject не заменяет его: native callee исполняется.
- 774 O: реальные ветки RepositionOneObject, каждый runtime model-index slot обеих
  категорий, варианты tree flags, перекрывающиеся категории, render object/null,
  COL data/null, boxes/spheres, высоты вокруг минимума и большие значения, NaN.
  Проверяются вся матрица, точки ground probe и точный порядок render callbacks.

Для земли используются как пустые sector lists, так и синтетическое building с box COL
на высоте -500/-250/-100. Исполняется настоящий `CWorld::ProcessVerticalLine` `0x5674E0`,
включая столкновение с box: запрос мира не подменён константным ответом. На стороне ядра
groundZ — host world service этого синтетического окружения. Последующий запрос буя
может не попадать в площадку; его ответ, как и в EXE, намеренно ни на что не влияет.

Для координат карты исполняются `0x43F150` → `0x1566880` и `0x43EA00`, для матриц —
`0x411990` и `0x59C890`. Нет замен player queries, classification, gameplay-веток,
interior transforms или world collision. Подменены только RenderWare output
`CMatrix::UpdateRwMatrix` `0x59AD70` и `CEntity::UpdateRwFrame` `0x532B00`.
Native wrapper UpdateRwMatrix `0x446F90` → `0x1569BF0` выполняется.
Контрольное слово x87 — `0x7F`, пропусков защиты нет.

Все entity/model/pool/portal/sector/COL данные синтетические. Fixture остаётся в ignored
build directory; ни original assets, ни runtime model-index values не попадают в Git.

`tools/world_player_queries_mutations.json`: **8/8 компилируемых поломок обнаружены**:

1. Remote разрешён без inVehicle — 2876 расхождений.
2. Обычный centre берёт выбранную, а не focused машину — runtime failure на допустимом
   native состоянии (выбранный ped отсутствует, focused vehicle существует).
3. Убран минус у forward.x в heading — 781 расхождение.
4. Пропущен interior stack для карты — 9097.
5. Пул обходится вперёд — 7674.
6. Ground result игнорируется после запроса — 748.
7. Выбрана верхняя sphere фонаря — 92.
8. Формула буя заменена на `6 - 0.3 * height` — 58: математическое упрощение меняет биты.

Полная Release headless сборка, включая `sa_core_dll_interface_check`, прошла.
`ctest -j 8`: **483 passed, 0 failed, 0 skipped**, 27.86 секунды.

## Потребители и границы

Новые функции пока вызывает только executable comparison. Существующий production
EntryExitManager переиспользован, но новые world snapshots из Unreal ещё не подаются.
Названные будущие потребители: подготовка player facts для радара в `SaInterface.cpp`,
ambient/traffic centre в `SaBootstrapGameModeStreaming.cpp`/`SaBootstrapTraffic.cpp`,
reposition dummy placements при загрузке IPL. Порт ядра не означает, что эти host paths
уже переключены на него.

Новых отклонений в определённом native-домене нет. Действуют существующие решения
о явных host facts/handles и использовании reverse-engineering источников (ADR 0174/0181).
Чтение runtime model indices следует ADR 0134; новых executable tables в исходниках нет.
Новая ADR не требуется. Не проверены Unreal build/link/runtime, визуальный результат,
производительность, native matrix allocation и invalid pointer/index states.
