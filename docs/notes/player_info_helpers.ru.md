# Оставшиеся helpers CPlayerInfo

Issue #205. Источник: Almamu/gtasa-pc-matching (GPL-3.0),
`src/Game/Core/player.cpp`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Также прочитан gta-reversed `PlayerInfo.cpp`, ревизия
`7beed6d04dc4a113dcce06e096c1d432882896de`; FindObjectToSteal там —
неперенесённый вызов original address. Сверены инструкции собственной GTA SA
1.0 US, SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Target, remote, motion и состояния

- `0x56DA80` SetLastTargetVehicle сначала снимает прежнюю reference, затем
  записывает новое vehicle и регистрирует его. Даже одинаковый target не
  разрешает пропустить cleanup/register. Callback может очистить reference.
- `0x56DAB0` IsPlayerInRemoteMode возвращает true при ненулевом remote
  vehicle или after-remote-explosion byte; значения byte 128/255 нормализуются.
- `0x56DF50` GetSpeed и `0x56DFB0` GetPos возвращают vector **по значению**.
  Vehicle выбирается только при одновременных inVehicle и ненулевом vehicle,
  иначе используются ped данные. Oracle выполняет патченный переход GetPos
  через `0x4013C9` и проверяет matrix/inline placement без арифметики vector.
- `0x56E550`/`0x56E560`/`0x56E570` IsRestartingAfterDeath/Arrest/MissionFailed
  проверяют playerState==1/2/3 соответственно. Используется существующее
  поле `GameLogic::playerState`, второго независимого state не вводится.
- `0x56E830` PlayerFailedCriticalMission работает только из playerState=0:
  выставляет playerState=3, GameLogicState::MissionFailed, timeOfLastEvent=now,
  **затем** вызывает host resetDarkel. Полный mission-failed путь Update
  CGameLogic этой функцией не реализуется.
- `0x56E860` CancelPlayerEnteringCars намеренно пуст, как RET 4 в 1.0 US.
- `0x56EA30` BlowUpRCBuggy ничего не делает без remote или при entity flags
  &0x800 (remove-from-world). Иначе вызывает takeRemoteControl(causeExplosion),
  и при causeExplosion повторно читает remote vehicle, получает focused
  player ped, вызывает его BlowUpCar(player,false). Callback release может
  сменить remote target; кэширование старого handle меняет результат.

Host обязан выполнять полный remote release и Darkel reset. Эти алгоритмы
не заменены пустыми core implementations: новые функции вызывают services,
а существующие конкретные backend реализации подключаются владельцем мира.
После release при causeExplosion должен оставаться валидный remote handle,
как требует native dereference. Clear/register callbacks хранят стабильную
reference именно к lastTargetVehicle.

## Поиск предмета для кражи

`0x56DBD0` FindObjectToSteal принимает ped position/right/forward. Native ped
для этого вызова должен иметь matrix; core получает готовые направления.
Target position = position + (forward*0.5)*3 с отдельными float operations.
Search rectangle — target x/y ±3; сектор определяется floor(float(c*0.02+60)).
Left/bottom ограничены снизу нулём, right/top сверху 119; обратные границы
не clamp-ятся. Возможен пустой прямоугольник за пределами карты.

ScanCode — uint16. Обычный вызов увеличивает его; при 65535 сначала очищает
scan codes всех world entities, затем присваивает 1. Это происходит даже при
пустом search rectangle. Обход — y вперёд, затем x вперёд, потом исходный
порядок repeat-sector object list. Координаты repeat sectors: x&15, y&15.
Повторы в списках сохраняются.

Объект допускается при stealable, object.scanCode != current и строгом
3D squared distance <4.5. Object scan code **не меняется** при поиске.
Dot/squared операции суммируются в порядке z, y, x по native x87 с PC=24.
Value = abs(dot(offset,right))*3 + (dot(offset,forward)<0 ?
10-dot(offset,forward) : dot(offset,forward)). Проверяется value<1000.
Исходный best value никогда не обновляется: возвращается **последний**
подходящий объект, а не ближайший и не minimum value. Quirk сохранён.

World adapter даёт ordered spans handles и stable object views, а при wrap
очищает scan codes всех сущностей своего мира. Нового пространственного
индекса не вводится. Host handles/state и services следуют ADR 0202.

## Oracle и границы

`prepare_player_info_helpers_oracle.py` + `player_info_helpers_comparison.cpp`:
1536 случаев, 0 расхождений. 512 helper sequences проверяют все десять
малых entry points, snapshots reference/reset/release/explosion callbacks,
все byte player states, разные raw after-explosion flags, focused player,
remove flag, release mutation, inVehicle/vehicle combinations и побитовое
копирование произвольных vector bits. Positions берутся из matrix или
placement, намеренно заполненного другими значениями.

1024 поиска используют synthetic objects и реальные native linked lists:
world edges, отрицательные координаты, соседние/repeated sectors, пустой
rectangle, нулевая/предельная/случайная scan code, wrap clearing, неподходящие
scan stamps, stealable flags, radius equality/соседний float, vertical offsets,
разные ориентации/оценки, дубликаты и порядок списков. Сравниваются результат,
scanCode, все object stamps и порядок запросов секторов/clear callback.

Исполняются все 11 целевых тел и настоящий `0x563470` ClearScanCodes
(патч через `0x408258`), CRT floor `0x8219F0`, conversion `0x821B40`,
`0x43DC10` Darkel::ResetOnPlayerDeath (неактивный frenzy) и `0x45AE80`
TakeRemoteControlledCarFromPlayer (protected body `0x1562160`, non-mission
remote vehicle). Entry hooks reset/release только наблюдают аргументы/порядок;
release hook в части случаев меняет wrapper target, затем original body
продолжает работу. Защитные инструкции не пропускаются.

Обслуживаются только reference ownership `0x571A00`/`0x571B70`, HUD message
boundary `0x588BE0` и virtual vehicle explosion. Полный world scan reset и
его обход не подменены: native очищает stamps через synthetic lists.
Содержимое game files, таблиц и assets в fixture не извлекается.

Мутации в `tools/player_info_helpers_mutations.json` проверяют пропуск
reference callbacks при одинаковом target, vehicle speed вне машины,
ранний Darkel reset, старый remote target после release, выбор первого
предмета, запись object scan stamp, включение radius equality и wrap без clear.
Результаты мутаций, полной Release-сборки и всего ctest приведены в PR.

## Потребители и непроверенное

GameLogic уже используется SaBootstrapPlayerDeath.cpp; новые helpers пока
вызывают только тесты. Named callers для подключения: SaLocalPlayer.cpp
(target/remote/motion), SaBootstrapPlayerDeath.cpp (critical mission/state)
и SaBootstrapBreakObjects.cpp вместе с world object-list adapter (stealing).
Наличие существующих Hud/LeaveCar consumers не означает подключения этих API.

Не проверены host wiring, Unreal, сцены игры и performance. Не заявляется
active-frenzy weapon restoration, mission-owned remote cleanup, выполнение
vehicle explosion или полный reference manager. Helper proof проверяет
протокол вызовов этих backend-ов, а не их полный эффект. Поиск проверен на
конечных мировых координатах; NaN/Inf, переполнение преобразования sector
в int32 или квадратов/dot вне float range и изменяющий storage callback
не входят в контракт. Новых намеренных отклонений от алгоритма нет.
Fixtures находятся только в игнорируемом build.
