# Звук водомёта (#282)

## Перенос

`WaterCannonAudio` — переносимый `AudioEntity` с четырьмя указателями на настоящие
core `AudioSound`. Перенесены все девять функций:

| GTA SA 1.0 US | Функция |
| --- | --- |
| `0x502EF0` | UpdateParameters |
| `0x502F20` | ClearSplashInfo |
| `0x502F50` | SetSplashInfo |
| `0x502F80` | UpdateGenericWaterCannonSound |
| `0x503060` | Initialise |
| `0x5030A0` | Terminate |
| `0x5030D0` | Service |
| `0x728A90` | Конструктор |
| `0x728AB0` | Деструктор |

Источник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Audio/AEWaterCannonAudioEntity.cpp`, `.h`, `src/Game/Renderer/watercannon.h`.
Рецепты и порядок подтверждены дизассемблером/исполнением EXE 1.0 US (`237dcd1b…e0e059`).

## Поведение

Service сначала требует initialised, затем банки 59/slot 0 и 39/slot 2 по порядку.
При отсутствии первого банка второй не запрашивается. Squirt включён только при
used[closestPoint]!=0 и ненулевом cannon id. Два канала струи: slot/id 0/0,
frequency=1,78, volume=6; slot/id 2/3, frequency=0,5, volume=-9. Два канала брызг:
slot/id 2/3, frequency=1/0,5, volume=-3/-9. Roll-off у всех равен 2.
Сила брызг сохраняется, но не масштабирует native громкость.

Отсутствующий активный канал запрашивает новый звук с request-updates flag=4,
owner=this, doppler=1, нулевыми delay/playtime/speedVariance и clientVariable=-1.
Отказ Request оставляет канал пустым. Уже существующий звук обновляет только
volume/frequency/position: roll-off и bank/id не перезаписываются.
Вызовы звукового backend могут менять source/splash state; второй squirt читает
актуальный closestPoint, но использует squirt bool, вычисленный до первого Request.

Stop использует существующий `AudioSound::StopSound`, сохраняя request-updates и
owner. Terminate останавливает все четыре указателя, включая повторяющиеся, но
не очищает их и не сбрасывает initialised. Callback playTime=-1 очищает **все**
каналы с совпавшим sound, остальные значения времени ничего не меняют.
Initialise меняет source, очищает splash state, выставляет initialised, но не
обнуляет существующие sound slots. Деструктор вызывает Terminate.

## Представление и потребитель

`WaterCannonAudioSource` — явные id, signed closestPoint и 32 точки/used flags;
closestPoint должен быть в [0,31], как требует native вызывающий код.
Native массив скоростей капель здесь не нужен: аудиофункции его не читают.
Source, services и возвращённые звуки живут дольше entity. Задачи завершения
callback должны быть доставлены или owner должен быть отсоединён host-кодом
до освобождения entity; native StopSound в деструкторе также не забывает owner.
Класс не копируется и не перемещается. Нового архитектурного решения/ADR нет:
использованы существующие AudioEntity/AudioSound и explicit host-service подход.

`WaterCannonAudioServices::Request` принимает `AudioPlayParams`; production adapter
может делегировать `AudioSoundManager::PlaySound`, который инициализирует scratch
и запрашивает звук. Обновления позиции и остановка используют настоящие core
методы. Их camera-distance/clock history принадлежат SoundManager.

Portable constructor даёт безопасное пустое состояние полям, которые native
конструктор не записывает; oracle до Initialise сравнивает только initialised.
Native inherited scratch destructor выполнен с physical=null; generic scratch
ownership вне этой ветки не является новой частью данного API.

Новых production вызовов нет. Будущие потребители: водомёт автомобиля через
`SaBootstrapVehicle.cpp` и audio adapter в `SaAudio.cpp`. Здесь перенесена логика
аудиосущности, не полный CWaterCannon и не слышимый звук водомёта в игре.

## Исполняемая проверка

Через `tools/new_oracle.py` созданы `cmake/WaterCannonAudio.cmake`,
`tools/prepare_water_cannon_audio_oracle.py` (`ExeOracle`) и
`tests/water_cannon_audio_comparison.cpp` (`OracleFixture.h`).
**352 случая, 0 расхождений**:

- 256 Service/lifecycle: initialised, splash, оба bank gates, used/id, отказы
  Request, существующие/повторяющиеся указатели, callback с -1 и другими signed
  значениями, Initialize/Clear/Set, повторный Terminate и destructor. Request
  может изменить nozzle point и splash state, чтобы проверить повторное чтение.
- 96 прямых UpdateSound: все четыре типа, playing/present, отрицательные signed
  bank/id, разные volume/frequency/roll-off, NaN payload frequency и allocation failure.

Сравниваются scalar state entity, identity всех четырёх указателей, параметры
scratch-запроса, поля восьми синтетических sound объектов, текущая/предыдущая
позиция, frame/time history, flags, stop/owner, порядок bank queries/Request.

В EXE без подмены выполняются все девять функций, CAESound::Initialise `0x4EFE50`,
SetPosition `0x4EF880`, StopSound `0x4EF1C0`, UpdateParameters и inherited scratch
destructor `0x4EF660` с physical=null. Подменены только hardware IsBankLoaded
`0x4D88C0` и RequestNewSound `0x4EFB10` (выдача или отказ синтетического sound).
Последний получает уже инициализированный **native scratch**; игровые helper
функции не подменены.

Тестовый C++ Request создаёт sound из тех же AudioPlayParams; camera-distance
поля исключены, поскольку тестовые core sounds не привязаны к SoundManager.
Frame/time в этих сценах равны 0; их реальные переходы проверяются существующим
sound-manager oracle, не повторяются здесь. Native null callback сравнивается
как отсутствие observable изменения; core интерфейс принимает AudioSound&.

Все **5 из 5 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Очистить только первый совпавший callback slot | 15 |
| StopSoundAndForget вместо ожидания callback | 306 |
| Перезаписывать roll-off уже существующего звука | 24 |
| Масштабировать splash volume по splashStrength | 45 |
| Использовать старый nozzle point после Request | 18 |

Исходник после мутаций восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся. Реальные
sound banks, hardware/backend output, sound allocation policy, physical reference
cleanup и inherited scratch lifetime вне указанной пустой ветки не сравнивались.
Frame/camera-distance переходы и положение вне допустимого point index не
проверялись этой новой группой. Файлы игры/converted content не изменялись;
fixture в build, без оригинальных звуков/таблиц.

Финальная проверка Release: сборка 30,99 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 29,87 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
