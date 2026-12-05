# Слоты и жизненный цикл полицейской рации (#281)

## Перенос

Общее состояние вынесено из static globals в `PoliceScannerState`, аппаратные
load/query и frontend output — в `PoliceScannerServices`. Остановка использует
настоящий core `AudioSound::StopSoundAndForget`. Все девять функций issue:

| GTA SA 1.0 US | Функция |
| --- | --- |
| `0x4E6B60` | PopulateScannerDialogueLists |
| `0x4E6BC0` | PrepSlots |
| `0x4E6C00` | CanWePlayNewScannerDialogue |
| `0x4E6C30` | FinishedPlayingScannerDialogue |
| `0x4E6CD0` | LoadSlots |
| `0x4E6DB0` | EnableScanner |
| `0x4E6DC0` | StopScanner |
| `0x4E6E00` | Деструктор scanner entity: остановка при владении общим scanner |
| `0x4E6E90` | Reset |

Источник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Audio/AEPoliceScannerAudioEntity.cpp` и `.h`. Исполняемая спецификация —
EXE 1.0 US (`237dcd1b…e0e059`); порядок/ширины проверены по дизассемблеру.

## Сохранённое поведение

Populate работает только при playback=0. В каждой из пяти итераций сначала
копируется first, затем second; это существенно при алиасах входов с собственными
массивами. PrepSlots при null current ничего не меняет; иначе отрицательный bank
или sound даёт UNUSED=1, остальные EMPTY=0.

LoadSlots проходит все пять слотов по порядку. EMPTY с валидными signed int16 ID
делает LoadSound в hardware slot 33+i только когда streaming не занят (forced
busy выключен и signed requestedModels <=5). Новый запрос становится LOADING=2
и не опрашивается в том же вызове. LOADING передаёт исходные **unsigned слова**
bank/sound в IsSoundLoaded, даже если исходный signed ID отрицателен. Успех даёт
LOADED=3; pending запрос оставляет общий allLoaded=false. Остальные состояния,
включая неизвестные, не блокируют allLoaded. Если всё готово, playback=4.
После hardware callback следующий слот видит актуальный current/streaming state.

CanPlay требует idle, unsigned now >= nextDialogue, отсутствие widescreen и
disabled. Это обычное абсолютное uint32-сравнение, не wrap-aware elapsed-time.
Finished сначала отправляет noise-stop event 48 (volume=0, speed=1), затем читает
now/gap, вычисляет deadline с uint32 wrap, очищает controller/current/stopping/
volume и оба списка, ставит slotState=UNUSED. Он **не очищает sound**, section или
playbackStart/abortPlayback.

Stop при idle ничего не меняет. Deferred Stop лишь ставит stopping=1. Immediate
Stop сначала останавливает/забывает звук и обнуляет sound, затем вызывает Finished.
Reset вызывает Stop(true), а потом Finished ещё раз: при активном scanner два
frontend уведомления — исходное поведение. Деструктор entity останавливает scanner
лишь при совпадении controller identity; idle по-прежнему остаётся без изменений.

## Представление и потребитель

Controller представлен стабильным ненулевым uint32 host ID (0=null), как в
существующем подходе explicit handles (ADR 0202). current — обычный x64 указатель
на массив из пяти записей; массив и inputs/services должны жить дольше операций.
State/Entity не копируются и не перемещаются: current может указывать на свои
first/second. Sound — существующий core AudioSound, не указатель EXE в uint32.
Нативные offsets есть только в oracle. Нового архитектурного решения/ADR нет.

Portable State по умолчанию idle/empty; это удобное явное начальное состояние
API, не перенос native StaticInitialise. PoliceScannerEntity — facade для owner
destructor над общим состоянием. Native inherited scratch CAESound destructor
проверен только с пустым physical reference; generic scratch lifetime не добавляется
и не заменяет существующий core AudioEntity/SoundManager.

Новых production вызовов пока нет. Будущие потребители: `SaAudio.cpp`/`AudioEngine`
для загрузок и frontend событий и `SaBootstrapWanted.cpp` для CanPlay/постановки
полицейских реплик. Здесь перенесены helper/lifecycle функции; PlayLoadedDialogue,
Service, генерация текста реплик и слышимая рация в игре не объявляются готовыми.

## Исполняемая проверка

`tools/new_oracle.py` создал модуль `PoliceScannerSlots`, генератор
`tools/prepare_police_scanner_slots_oracle.py` (`ExeOracle`) и сравнение
`tests/police_scanner_slots_comparison.cpp` (`OracleFixture.h`).
**384 сценария, 0 расхождений**. Каждый проверяет CanPlay до/после Enable,
Populate/Prep, два прохода LoadSlots с изменённой ready mask и одну из операций
Finished/deferred Stop/immediate Stop/Reset/destructor первого или второго owner.
Сравниваются все общие поля, оба списка, состояния слотов, sound flags/owner/stop,
время и busy state, ordered hardware/frontend trace.

Есть алиасы first/second/external входов, signed int16 границы ID и неизвестные
slot/playback states, uint32 deadline/gap wrap и equality, raw disabled/stopping,
streaming count 5/6. Hardware callbacks могут переключить current или forced busy;
frontend callback может сдвинуть now, чтобы проверить порядок чтения времени.

В Unicorn заменены **только** hardware LoadSound/IsSoundLoaded (`0x4D8ED0`,
`0x4D8EF0`) и frontend audio output (`0x506EA0`). Все девять native helper bodies,
IsVeryBusy (`0x4076A0`, US body `0x156D7A0`), StopSoundAndForget (`0x4EF850`) и
inherited scratch destructor (`0x4EF660`, physical=null) выполняются без подмены.
Синтетический sound не зарегистрирован с physical entity: общий reference
bookkeeping этой ветки повторно не доказывается.

Все **5 из 5 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Поменять порядок aliased first/second записей | 1396 |
| Сравнивать now/deadline как signed int32 | 27 |
| Не опрашивать LOADING при отрицательном bank ID | 575 |
| Убрать второе уведомление активного Reset | 146 |
| StopSound вместо StopSoundAndForget | 251 |

Исходник после мутаций восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся. Реальные
sound banks, hardware/backend output, полная scanner playback state machine,
связанные physical references и inherited scratch lifetime вне указанной пустой
ветки не сравнивались. Файлы игры/converted content не изменялись; fixture только
в build, без оригинальных звуков или таблиц реплик.

Финальная проверка Release: сборка 29,46 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 26,99 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
