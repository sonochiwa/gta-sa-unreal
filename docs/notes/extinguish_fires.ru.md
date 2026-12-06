# Выбор и тушение пожаров персонажем

Issue #301, `CTaskComplexExtinguishFires`: `ExtinguishFires.h/.cpp`.
Перенесены все восемь функций issue и необходимый им
`FireManager::FindNearestFire`. Тушение переиспользует существующий
`FireManager::Extinguish`, а не отдельную реализацию CFire.

## Источник и адреса

Сначала прочитан `Almamu/gtasa-pc-matching`, revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskThreatResponse.cpp` и `src/Game/Core/Fire.cpp` (GPL-3.0).
Затем инструкции собственной GTA SA 1.0 US (SHA-256 `237dcd1b…e0e059`) и
`gta-reversed`, revision `7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Tasks/TaskTypes/TaskComplexExtinguishFires.cpp`.
Применяются ADR 0001/0002/0006/0072/0174/0181.

| Адрес | Функция | Перенос |
| --- | --- | --- |
| 0x6975C0 | Constructor | пустой parent, fire = null |
| 0x6975E0 | GetTaskType | 0x25C |
| 0x6975F0 | Destructor | удаляет child и очищает его handle |
| 0x697600 | GetNearestFire | manager XY selection, затем 3D range filter |
| 0x6977B0 | Clone | новая пустая задача; отказ выделения |
| 0x698110 | CreateNextSubTask | подход → Gun/Stand; Gun/Stand → тушение и следующий пожар |
| 0x698290 | CreateFirstSubTask | ближайший пожар и подход бегом |
| 0x698330 | ControlSubTask | смена цели подхода, abort стрельбы при смене пожара |
| 0x538F40 | CFireManager::FindNearestFire | общая выборка из 60 слотов |

Нативно используются также 0x5393F0 Extinguish;
0x61A3B0/0x61A3D0 base task lifecycle; 0x668120 GoToPointAndStandStill
constructor с SetTarget, 0x46FE60 его отдельный SetTarget;
0x61F3F0 GunControl constructor; 0x62F310 StandStill constructor.

## Поведение

Manager просматривает слоты 0…59. Нужен Active; необязательные аргументы
исключают CreatedByScript и BeingExtinguished. Пожары на ped (entity type 3)
всегда исключаются. Поиск идёт по `dx² + dy²`, z не участвует. Только строго
меньшее расстояние обновляет результат: при равенстве сохраняется первый
слот. Исходный предел — FLT_MAX, NaN-кандидат не выигрывает.

Parent вызывает manager с обоими фильтрами false. Только после выбора
проверяется полный квадрат расстояния в порядке **(z² + x²) + y²**.
Предел 20² включён. Если горизонтально ближайший пожар слишком высоко,
результат null: другой 3D-пожар не ищется. NaN в выбранном z не отбрасывается
сравнением `distance > 400`, в отличие от формы `distance <= 400` из
прочитанного gta-reversed. Константа range = 20 подтверждена как static const
в matching `PedIntelligence.cpp`.

Первый child — GoToPointAndStandStill с moveState 6 (run), radius 1.5,
slowDownDistance контекста (по умолчанию 2), двумя false flags. Fire handle
записывается **до выделения** child, поэтому остаётся даже при allocation failure.
После подхода, если ближайший пожар тот же, weapon 0x2A выбирает GunControl:
entity null, target point = позиция пожара, move target null, command 5,
burst 1, duration −1. Иное оружие выбирает StandStill 2000 ms с flags false
и blend 8. После Gun/Stand тот же пожар тушится и заново выбирается цель.
Персонаж без огнетушителя тоже тушит его после ожидания — это поведение EXE.
Script flag при Extinguish отдельно не очищается.

Control у Gun делает urgent abort (priority 1, event null) при смене пожара;
только согласие позволяет создать первый child заново. У GoTo отсутствие
пожара завершает parent; новая цель записывается в parent и передаётся
SetTarget с radius 1.5 / текущим slowDownDistance / force false. Неизменная
цель не обновляется. Прочитанный gta-reversed не записывает parent fire в
этой ветке; здесь сохранён EXE. Виртуальный ChildType вызывается в исходном
порядке, без переноса поиска пожара перед проверкой типа.

Handles — явные int32, −1 означает отсутствие; адреса/offsets только в oracle.
World владеет созданием/удалением и выполнением child tasks; parent не
присваивает себе возвращённый handle. Construct — на свежем состоянии,
Destroy — один раз, Clone не переносит child/пожар. Next/Control требуют
существующего child; Next известных рабочих фаз требует назначенного fire.
В нативной Next при обоих null поиск/сохранённая цель могут совпасть, после
чего EXE разыменует null. Oracle генерирует валидную фазу и не скрывает эту
ошибку синтетическим «исправлением» gameplay.

## Потребитель

Новый parent и FindNearestFire пока вызывают тесты. Предполагаемая точка
интеграции — NPC TaskManager из
`ASaBootstrapGameMode::StepAmbientPedPhysics` (`SaBootstrapAmbientPeds.cpp`),
с fire pool / FireWorld существующего `FExplosionHost` в
`SaBootstrapExplosions.cpp`. Хост уже тушит пожары из оружия через
`WeaponExtinguish`, но это не исполнение AI пожарного. Нужны выбор NPC-задачи,
World adapter, child runtime и доступ к тому же FireManager. Полностью
подключённая механика пожарного здесь не заявляется готовой.

## Проверка

`prepare_extinguish_fires_oracle.py` + `extinguish_fires_comparison.cpp`:
7424 случая, 0 расхождений; только сгенерированные данные, x87 PC=24.

| Набор | Случаи | Покрытие |
| --- | ---: | --- |
| C / D / K | 256 каждый | reset, child deletion, clone/allocation failure |
| G | 512 | manager, оба фильтра, burning-ped exclusion, ties |
| R | 1024 | task range, z-nearest trap, NaN, float32 round order |
| F | 1024 | первый GoTo и allocation failure |
| N | 2048 | Gun/Stand/GoTo transitions, Extinguish, следующий пожар |
| P | 2048 | retarget, abort refusal, потеря/смена/сохранение пожара |

На случай генерируются шесть записей в разных слотах полного пула 60.
Все остальные слоты неактивны. Для половины Next входная назначенная цель
получается отдельным нативным GetNearestFire; если результата нет, выбирается
валидный ненулевой старый слот. Это кондиционирование входа покрывает ветку
«тот же пожар» и избегает нативного null dereference, не вычисляет ответ из порта.
Есть matrix/no-matrix позиции CPed, произвольные fire flag bytes и raw entity
type bytes (используются low 3 bits), все слоты, finite float32 и соседние
точки сферы 20 m, quiet NaN в XY/Z, совпадающие XY, отказ allocation/abort.

В oracle полностью исполняются обе функции выбора, Extinguish, все target
entry points, child constructors и SetTarget. Constructors/SetTarget
наблюдаются hook-ами для настоящих аргументов, но не заменяются.
Host boundaries: 0x61A5A0 allocation; 0x571B70/0x571A00 reference management;
virtual child type/abort/delete; 0x4AA3F0 FX kill. Пропусков защиты нет.
Сравниваются все представленные поля parent/fire/ссылок сущностей, параметры
constructors, retarget и порядок сервисов. Полное внутреннее состояние и
runtime GoTo/Gun/Stand — ответственность child tasks, здесь проверяются
запросы parent; алгоритм SetTarget не дублируется в test host.

`fire_nearest_mutations.json`: 3/3 обнаружены — включение Z в manager (4153
несовпадения), исключение objects вместо peds (3961), последний слот при tie
(303). `extinguish_fires_mutations.json`: 5/5 — исключение ровно 20 m (342),
перестановка float-суммы (15), другой weapon (149), потеря записи новой цели
(95), игнорирование отказа abort (718). Итого 8/8 компилируемых поломок.

Полная сборка Release и DLL interface check прошли. Итоговый ctest:
483 passed, 0 failed, 0 skipped, 31.46 секунды. Публичный аудит: 0 findings. Unreal
не собирался и не запускался; live NPC task dispatch, движение/струя/оружие,
child runtime, анимация и производительность не проверены. Отклонений от
измеренных вычислений и порядка EXE нет; новая архитектурная ADR не требуется.
