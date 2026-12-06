# CVehicle: вспомогательное состояние и callbacks компонентов

Задача #148: все 14 функций в `VehicleAuxiliary.h/.cpp`, переносимое ядро без Unreal.
Первичный источник — `Almamu/gtasa-pc-matching`, GPL-3.0, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, `src/Game/Vehicles/Vehicle.cpp`.
Он прочитан до переноса; ветвления, байтовые/word поля и порядок float-операций
проверены по собственному EXE 1.0 US SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

| Адрес | Поведение |
| --- | --- |
| `0x6D2330` ChangeLawEnforcerState | Бит 0 флагов меняется и счётчик обновляется только при переходе. Аргумент — младший байт, счётчик оборачивается в 32 битах. |
| `0x6D2450` ShufflePassengersToMakeSpace | Всегда true; перестановка пассажиров не выполняется и в EXE. |
| `0x6D2460` ExtinguishCarFire | Не-wrecked здоровье поднимается минимум до 300, включая NaN → 300. Script-флаг CFire очищается до Extinguish, fire link убирается. Для automobile engine status от 225 становится 215, burn timer обнуляется. |
| `0x6D24F0` ActivateBomb | Timed 1 → 4, fuse 7000 и inflictor текущего игрока; ignition 2 → 5. В обоих случаях GA_12 на 3000 мс, остальные состояния ничего не меняют. |
| `0x6D2570` ActivateBombWhenEntered | Первый водитель при mode 5 ставит fuse 1000, копирует bomb owner в inflictor и регистрирует ненулевую ссылку. bDriverLastFrame устанавливается после callback; при отсутствии водителя очищается. |
| `0x6D2600` HeightAboveCeiling | Flight models 1/2: границы 500/950/1500 и исходное `(height - 1000) + 500`; остальные модели — граница 800. |
| `0x6D2690` SetVehicleAtomicVisibilityCB, object | При ненулевых младших двух битах atomic id записывает flags ровно 4 или 0 по сравнению с полным int32 selection. Для id с нулевыми младшими битами флаги не меняются. Возвращает исходный atomic. |
| `0x6D26D0` SetVehicleAtomicVisibilityCB, frame | Обрабатывает объекты frame, затем рекурсивно его children. Возвращает исходный frame. |
| `0x6D2950` SetCompAlphaCB | Только alpha материала: младший байт аргумента без clamp; возвращает исходный материал. |
| `0x6D2960` SetComponentAtomicAlpha | Geometry flags OR 0x40, затем alpha всех указанных материалов; RGB и прочие флаги сохраняются. |
| `0x6D29E0` UpdatePassengerList | Ненулевой count обнуляется, только если все восемь мест пусты. Ни подсчёта заново, ни исправления count при занятом месте нет. |
| `0x6D3000` SetGettingInFlags | OR младшего байта. |
| `0x6D3020` SetGettingOutFlags | OR младшего байта. |
| `0x6D3040` ClearGettingInFlags | AND с инверсией младшего байта; исполняется и patched load `0x403844`. |

В `CarDamageState` добавлены `bombOwner` (entity handle) и `fireSlot` (индекс FireManager),
для обоих -1 означает null. Существующие health/status из `VehiclePhysicsState`,
`CarDamageState::bombAndLights/bombTimer/whoDetonatedMe`, `DamageManager`, `FireManager`
и `garages::Garages::TriggerMessage` переиспользованы. Отдельных копий тушения огня,
damage manager или гаражного message state нет.

Timed activation не вызывает RegisterReference. Entered activation вызывает его только
для ненулевого owner и уже после установки fuse/inflictor, но до driver-last-frame.
Callback может очистить inflictor или изменить другие флаги; последующая запись
driver-last-frame сохраняет эти изменения. Аналогично player lookup видит уже armed
bomb type и fuse, а inflictor на этой точке ещё прежний.

Порт не исправляет quirks CFire: inactive fire сохраняет остальные поля после удаления
script-флага; активный fire очищает связь с entity, но fire-поле объекта типа 4 не обнуляет.
Wrecked vehicle сохраняет исходное здоровье. Burn timer и engine status меняются только
для base vehicle type 0. `fireParticle` CAutomobile — другое поле, его wrapper не меняет.

## Oracle

`tools/prepare_vehicle_auxiliary_oracle.py`, `tests/vehicle_auxiliary_comparison.cpp`,
`cmake/VehicleAuxiliary.cmake`; опция `SA_VEHICLE_AUXILIARY_EXE`.
**9432 случая, 0 расхождений**:

- 1024 L: полный flags word, старое состояние и любые low-byte значения нового,
  INT_MIN/INT_MAX/0/-1 счётчика; сохранение остальных битов и uint32 wrap.
- 1536 F: все восемь occupancy bits, byte counts до 255, три операции с посадочными
  флагами и их последовательность, аргументы с ненулевыми старшими байтами, Shuffle stub.
- 3288 H: flight model -1/0/1/2/3/65537, соседи всех порогов, signed zero, infinities,
  два NaN payload/sign варианта, большие высоты и обе чётности significand при шаге float32 16.
- 1024 E: status 0/4/5/31, base type 0/1/5/9, здоровье вокруг 300 и NaN, engine 224/225,
  fire/null, active/inactive/script flags, FX/null и entity типов 2/3/4 либо сам автомобиль.
  На стороне ядра перебраны все 60 fire slots; synthetic native fire pointer нормализуется
  в индекс конкретного случая. Проверяются изменённые поля и состояние при KillFx.
- 1536 B: все сочетания bomb flag byte × arm/entered/arm+entered × focus 0/1, owner/driver/player/null,
  focused player, first-driver gate, WORD fuse, reference callback и garage message state
  на границах 500 мс и uint32 clock wrap. Callback меняют inflictor, посторонние флаги,
  время и bomb flags для проверки порядка чтения/записи.
- 512 V: настоящие RW frame/object linked lists с деревом до семи frames и 16 atomics,
  plugin ids uint16, исходные object flags и полный int32 selection; проверены оба callback
  и идентичность возвращаемых объектов.
- 512 M: пустые/непустые material lists, общие и неиспользуемые материалы, RGBA,
  geometry flags и Alpha INT_MIN/-1/0/1/255/256/257/INT_MAX; native material walker исполняется.

Кроме всех 14 entry points исполняются:

- `CFire::Extinguish` `0x5393F0`;
- `CDamageManager::GetEngineStatus/SetEngineStatus` `0x6C22C0`/`0x6C22A0`;
- `FindPlayerPed` `0x56E210`;
- `CGarages::TriggerMessage` `0x447B80` → `0x156CC60`;
- `CVisibilityPlugins::GetAtomicId` `0x732370`;
- `RwFrameForAllObjects` `0x7F1200`, `RwFrameForAllChildren` `0x7F0DC0`;
- `RpGeometryForAllMaterials` `0x74C790`.

Подменены только FX destruction `0x4AA3F0`, host reference registry RegisterReference
`0x571B70` и CleanUpOldReference `0x571A00`. Intrusive native reference-list layout
не переносится в x64; host handles и registry остаются внешним контрактом.
Game logic и RW walkers не подменены. Визуализация и реальные ресурсы RenderWare не нужны.
Все car/fire/player/frame/geometry/material данные синтетические.

При первом вызове garage message Unicorn остановился на pop ss `0xCB73F3`.
Прочитан protection helper `0xCB73E0`: пропущена только пара push ss/pop ss
`0xCB73F2..0xCB73F3` (2 байта, TF=0) согласно разрешённому образцу ONBOARDING.
Расчёт адреса строки, TF-проверка и остальной код helper/message исполняются. Контрольное
слово x87 — `0x7F`. Нового workaround или изменения алгоритма нет.

`tools/vehicle_auxiliary_mutations.json`: **8/8 компилируемых поломок пойманы**:

1. Повторный law-enforcer state снова меняет счётчик — 517 расхождений.
2. Script flag огня не очищается — 304.
3. Wrecked здоровье поднимается — 163.
4. Fuse 7000 усекается до byte — 256.
5. Ignition повторно запускается при уже сидящем водителе — 144.
6. RC expression заменён на height - 500 — 12.
7. Visibility сохраняет чужие object flags вместо записи ровно 0/4 — 3013.
8. Alpha clamped вместо low-byte wrap — 328.

Первый набор не ловил поломку 6: все конечные высоты были ниже binade 2^27, где
первое вычитание ещё не теряет нужные биты. Добавлены соседи высот выше этой границы
с обеими чётностями significand, затем все восемь поломок выполнены заново.

Финальная Release headless сборка, включая `sa_core_dll_interface_check`, прошла.
`ctest -j 8`: **483 passed, 0 failed, 0 skipped**, 40.45 секунды.

## Потребители и границы

Новые функции пока вызывает только executable comparison. Существующие FireManager,
DamageManager и Garages переиспользованы, но host не переключён на новый facade.
Будущие потребители: `SaBootstrapGarages.cpp::SetBomb` (сейчас сообщает Missing),
vehicle/fire lifecycle, `SaVehicleDamage.cpp` и `SaVehicle.cpp` для component visibility/alpha.
`VehiclePhysicsControl.cpp` пока выставляет driver-last-frame без bomb activation;
комментарий уточнён, эта связь в данном PR не добавлена. Для подключения нужно заменить
безусловную запись driver-last-frame вызовом ActivateBombWhenEntered с исходными флагами
и актуальным CarDamageState.
Сохранение/восстановление новых связей fireSlot/bombOwner также не подключено.

Новых отклонений от EXE нет. State/handle и host-service pattern соответствуют существующим
ADR 0174/0181; дополнительная ADR не требуется. Не проверены Unreal build/link/runtime,
native reference-list ownership, визуальное отображение, реальные assets и performance.
Ссылки на frames/materials должны жить во время прохода; дерево frames должно быть
ацикличным, fireSlot — допустимым индексом либо -1. Никаких game assets в Git нет.
