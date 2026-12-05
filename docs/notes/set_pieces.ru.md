# Set pieces, vehicle scanner и остаток Wanted (#4)

## Источники и адреса

Первым прочитан byte-matching `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495` (GPL-3.0):

- `src/Game/Control/setpieces.cpp`, `setpieces.h`: `0x4994F0 Init`
  (body `0x1562350`), `0x499500 AddOne`, `0x49AA00 Update` (body `0x1569C50`).
- `src/Game/SaveLoad/savegame_overlay.cpp`: `0x5D3C70 Save`, `0x5D3CA0 Load`.
- `src/Game/Core/Wanted.cpp`: `0x561F30 AreMiamiViceRequired`,
  `0x561FD0 ResetPolicePursuit`, `0x562400 Reset`.
- `src/Game/Peds/PedIntelligence.cpp`: `0x5FFE60 ScanForVehiclesInRange`.

Затем прочитаны инструкции собственного `gta_sa.exe` 1.0 US (SHA-256 из
AGENTS.md). Дополнительно прочитан `gta-reversed`, revision
`7beed6d04dc4a113dcce06e096c1d432882896de`, `source/game_sa/VehicleScanner.cpp`.
Новые тела адаптированы из matching, не из gta-reversed. Адрес `_ftol`:
`0x821B40`; native storage boundaries: `0x5D1270`, `0x5D1300`.

## Поведение и границы

- Init обнуляет только count/debug; массив не очищается. AddOne сохраняет время
  активации и padding записи, принимает до 210 записей. Min/max сравниваются
  до компрессии. Координаты умножаются на 4 с float32 precision, `_ftol`
  отбрасывает дробную часть, сохраняется младшее signed 16-bit слово.
  NaN, infinity, переполнение int64 дают integer-indefinite с младшим словом 0.
- Update вызывает callback для `[batch*count/8, (batch+1)*count/8)`, где
  batch = frame & 7, count перечитывается после callback. Это только dispatcher.
  Сам `CSetPiece::Update` со спавном полиции, collision и cooldown не перенесён.
  Обязательный callback не имеет пустой реализации по умолчанию.
- Save/Load передают count (4 байта) и все 210 записей (6720 байт) двумя
  отдельными вызовами. Даже inactive tail и три padding bytes каждой записи
  сохраняются. Кодировка явно little endian, без зависимости от C++ layout.
  Debug не сериализуется. Возвращается true; результат native storage не проверяется.
  Read получает текущее содержимое, поэтому непрочитанные байты сохраняются.
  В рабочем состоянии count должен быть 0..210; проверка целостности повреждённого
  сохранения относится к storage host, как и в оригинале.
- AreMiamiViceRequired использует signed SETGE с порогом 3. ResetPolicePursuit
  действительно RET, список не очищает. Reset является jump на уже перенесённый
  WantedInitialise. Исправлена его существовавшая ошибка: exe очищает
  leavePlayerAlone, но сохраняет chase counters и payload неактивных crimes;
  прежний порт делал наоборот. Отдельные R cases и последовательности Wanted
  проверяют повторную инициализацию на непустом состоянии.
- Сканер игнорирует DIE/DEAD, для mission ped в машине сначала вызывает scan,
  затем очищает старую closest reference, записывает машину и регистрирует
  новую reference. Для живого ped вне машины вызывается scan. Сервисы могут
  изменить closest при scan. Регистрация получает стабильный адрес handle;
  владелец обеспечивает его lifetime. Native указатели в core не сохраняются.

Используется существующий контракт обязательных world queries/handles и
references: ADR 0191 (PedList scanner) и ADR 0202 (stable reference slots).
Storage callbacks — граница файлового хоста; byte layout — формат native save,
а не runtime layout. Новых игровых отклонений и ADR нет.

## Consumer и что не проверено

Новые entry points пока не вызываются production host. Существующий Wanted
используется `Source/SaUnreal/Private/SaBootstrapWanted.cpp` (обновление розыска),
`SaBootstrapTraffic.cpp`, `SaBootstrapRoadBlocks.cpp` (требуемые силы полиции).
Возможные будущие callers: set-piece dispatcher в фиксированном world tick
`SaBootstrapGameMode.cpp`, запись/чтение блока `kSetPieces` в save host,
vehicle scanner в `SaBootstrapAmbientPeds.cpp`. Это только предложения;
подключение и полноценная механика set pieces этой задачей не доказаны.
Unreal не собирался, игра не запускалась, производительность не измерялась.
Внутренности world scan/reference/storage сервисов не сравниваются.

## Проверка

`tools/prepare_set_pieces_oracle.py`, `tests/set_pieces_comparison.cpp`,
`SA_SET_PIECES_EXE`. Синтетические записи и ped state, без игровых таблиц.
Для Update исполняется оригинальный CSetPiece::Update с недавним временем
активации (возврат без спавна), hook только записывает порядок вызовов.
В protection helper пропущена пара push ss/pop ss `0xCB73F2`; helper и
остальные инструкции исполняются. Для scanner заменены world scan и
управление reference; IsAlive исполняется в exe. Storage returns намеренно
равны 0, а wrapper всё равно возвращает true.

Также расширен существующий Wanted oracle: reset, reset_pursuit, vice внутри
последовательностей преступлений и изменений розыска. Отдельные случаи
нового oracle проверяют signed границы vice, неизменность pursuit list и
повторную инициализацию, включая payload crime и chase counters.

- Новый oracle: 997 случаев, 0 расхождений (500 AddOne, 170 dispatch,
  288 scanner, Init/Save/Load/partial reads/Wanted boundaries).
- Wanted oracle: 4097 шагов в 120 последовательностях, 0 расхождений.
- `tools/set_pieces_mutations.json`: пойманы 5/5 ошибок — округление вместо
  truncation, перестановка generation2/helper1, округлённый вверх конец batch,
  пропуск последней inactive save-записи, cleanup reference до mission scan.
- `tools/wanted_reset_mutations.json`: пойман возврат прежнего Initialise
  (1/1; 15 несовпадений). Всего 6/6, все варианты компилировались, исходники
  восстановлены.
- Полная повторная Release-сборка после устранения ошибки окружения MSBuild
  заняла 60.1 s. Первая сборка не прошла из-за потерянных пустых значений
  GIT_CONFIG_VALUE_*; повторный процесс запускался без GIT_CONFIG_* в своём
  окружении. Git configuration и game/content directories не изменялись.

- Финальный headless CTest: 483 passed, 0 failed, 0 skipped, 48.76 s. Доступный локальный converted content был обнаружен конфигурацией и использован существующими headless tests; Unreal не требовался.
