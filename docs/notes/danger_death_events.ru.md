# События опасности, смерти и создания партнёрской задачи (issue #253)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0.
Эталон: GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

Все 15 функций issue и supporting lifetime:

- `0x5F6260`, `0x5F6270`, `0x5F6410`: CreatePartnerTask type 70, lifetime 0,
  priority 6. `0x5F62F0` AffectsPed всегда true, ped не читается.
- `0x5F6280` Clone сохраняет type, текущий partner, исходный byte isLeader,
  meetDistance bits; сбрасывает time/persistent и имеет отдельную регистрацию.
  Constructor/destructor `0x5F6190`/`0x5F6200` регистрируют/снимают partner.
- `0x4B2600` Danger constructor: свежий editable response, опасная сущность,
  radius bits и ненулевая зарегистрированная ссылка. Destructor `0x4B26A0`
  снимает оставшуюся регистрацию; registry может обнулить field раньше.
- `0x4B2700` GetSourceEntity: у vehicle (low type bits 2) с водителем возвращает
  водителя, иначе саму опасную сущность; при потерянной ссылке возвращает null.
- `0x4B5470` AffectsPed: сущность существует, не равна own vehicle педа, XY
  расстояние не больше radius squared, пед alive. Отрицательный radius также
  возводится в квадрат. Высота игнорируется.
- `0x4B54E0` AffectsPedGroup: возвращаемый source имеет ped type (low bits 3),
  лидер существует и входит в XY radius от ОПАСНОЙ сущности, не от её водителя.
  Alive лидера не проверяется. Source может совпадать с entity handle.
- `0x4ADDF0` Death constructor копирует current time bits в signed timestamp
  и сохраняет исходный drowned byte; time/persistent нулевые.
  `0x4ADE20`, `0x4ADE30`, `0x4ADE40`: type 10, lifetime 0, priority 73;
  `0x4ADE80` AffectsPed всегда true.
- `0x4B6E30` CloneDeathEvent сохраняет drowned и ИСХОДНОЕ время смерти,
  а не обновлённый timer; сбрасывает transient поля, может вернуть null.

## Арифметика и представление

Обе danger проверки выполняют subtraction, два square, sum и radius square
в том же порядке с x87 PC=24. Мантисса округляется до 24 бит, экспонента остаётся
широкой до сравнения. Использован существующий `pedphys::Round24` из
PedPhysicsInternal.h: простое float multiplication неверно на очень больших
и субнормальных значениях. Ветвление оригинального FCOMPP принимает равенство
и unordered (NaN): перенос использует `!(distance > radiusSquared)`.

Typed snapshots вместо x86 object offsets; handles вместо pointers, stable
references и явные services следуют ADR 0202. Новый ADR не нужен: используется
существующий exponent-preserving helper и прежний reference/factory pattern.
Registry/сущности живут дольше регистрации, callbacks не бросают, не перемещают
объект и не изменяют чужие поля. Reference owners не копируются и не перемещаются.
Host обновляет DangerEntityView перед запросом: entity/driver type, driver handle,
позиция исходной опасной сущности; удаление driver и его vehicle link — у их владельца.

## Доказательство

`prepare_danger_death_events_oracle.py`, `danger_death_events_comparison.cpp`:
1024 случая — 512 Danger, 256 partner lifecycle/clone, 256 Death.
Сверяются response/configuration bits, GetSource, applicability, independently
registered clones, исчезновение сущности до/после clone, обе последовательности
cleanup, event allocation failure, raw-byte flags и timestamp при изменившемся timer.
Default nothrow partner Clone сверяется с доказанным factory clone.

Danger cases включают equality/nextafter radius, negative/zero/NaN/infinite radius,
NaN coordinates, subnormals, maximum float и результаты, чьи squares выходят за
float exponent range; Z не влияет. Проверяются matrix/placement position paths,
null/vehicle/ped/other source types, type flags старших битов, driver/null/self alias,
own vehicle exclusion, отсутствие лидера и мёртвый лидер. Driver position содержит
намеренно другие координаты, чтобы не подменить исходную опасную позицию.

Native RegisterReference (0x571B70), CleanUpOldReference (0x571A00), ResolveReferences
(0x571A40), CPed::IsAlive (0x5E0170), GetLeader (0x5F69A0), весь GetSource и обе
range проверки исполняются без подмены. Hooks только наблюдают reference calls.
Подменены allocator 0x4B5570 для Death и 0x4B5620 для partner (native запрос 28 bytes).
C++ object size с native size не сравнивается. Защита не обходится, instructions
не пропускаются. Synthetic inputs и Build fixtures не содержат игровых assets/
скопированных таблиц; fixtures не включаются в Git.

5 из 5 мутаций в `tools/danger_death_events_mutations.json` пойманы:
Z distance (37 расхождений), strict/ordered comparison (30), потеря driver source
(13), сужение radius-square exponent (12), потеря death timestamp (128).
Полная сборка, CTest и audit — в PR.

## Потребители и границы

Новых production вызовов нет. Будущие потребители: `SaBootstrapPedReactions.cpp`
для Danger, `SaBootstrapBodies.cpp` для Death, `SaBootstrapPlayerGroup.cpp`
для partner events. Host подаёт actor alive/own vehicle, свежие позиции/типы и
текущий timer. PR не добавляет scheduler, dispatch или видимую игровую механику.

Не проверены Unreal, scenarios, visuals и performance, исчерпание native reference
pool, реальный отказ процессной C++ памяти (проверен явный factory failure),
изменение snapshots внутри вызова и нестандартный FP rounding mode. Layout/vtable/
allocator размеры не воспроизводятся. Измеренное поведение целевых операций
сохранено. Исходная установка не менялась.
