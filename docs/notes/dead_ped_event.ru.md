# Замечание мёртвого педа (issue #285)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0.
Эталон: GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

Все девять функций:

- `0x4ADEA0` constructor: свежий editable response (time/persistent 0,
  witnessed 1, task 200, facial -1), deadPed handle, raw drowned byte,
  переданный timestamp; регистрация ненулевой ссылки.
- `0x4ADF20`, `0x4ADF30`, `0x4ADF40`, `0x4ADF50`, `0x4ADF60`:
  type 11, lifetime 0, source = deadPed, local sound level 60, priority 15.
- `0x4ADF70` destructor снимает оставшуюся регистрацию.
- `0x4B6E70` CloneEditable копирует текущий source, drowned и исходное время,
  регистрирует отдельную ссылку, сбрасывает изменяемый response; может вернуть null.
- `0x4B4830` AffectsPed отклоняет отсутствующий source, сам источник, неживого
  наблюдателя, уже направленный на это тело взгляд и тело с physical in-water flag.
  Сохранённый drowned byte НЕ заменяет physical water state.

Для скрытного убийства нужен неотрицательный dot с forward наблюдателя и
squared distance <= 8². После этого всегда требуется squared distance < 20².
Таким образом, граница 8 принимается, 20 — нет. Обе дальности — исходные
`static const float` (20 и 8), новых настроек/опций не добавлено.
Высота участвует в расстоянии и dot. Нормализации forward здесь нет.

## Точная арифметика

Повторяется порядок x87 PC=24: deltas, (z²+y²)+x², запись distance в float,
затем для stealth (dz*fz+dy*fy)+dx*fx. Промежуточные значения сохраняют широкий
диапазон экспоненты через существующий `pedphys::Round24` из PedPhysicsInternal.h.
Float store повторяет FSTP dword оригинала. Dot < 0 отклоняется; unordered dot
не отклоняет сам по себе, но итоговый normal-range test остаётся ordered/strict.

## Представление и lifetime

Handles вместо x86 pointers, стабильные reference fields и явные services
следуют ADR 0202 и существующим core event classes. Новый ADR не нужен.
Registry/сущности живут дольше регистрации, callbacks не бросают, не перемещают
объект и не изменяют чужие поля. Registry обнуляет field при исчезновении цели.
Reference owner не копируется и не перемещается. Factory получает конфигурацию,
default Clone использует nothrow new. Host подаёт согласованные observer/subject
snapshots: identity, alive, IK query state, positions/forward, physical flags.
LookAtEntity игнорируется, когда looking false. При stealth forward берётся
из существующей matrix наблюдателя, как в оригинале.

## Доказательство

`prepare_dead_ped_event_oracle.py`, `dead_ped_event_comparison.cpp`:
1024 случая — отдельный геометрический набор и набор фильтров/lifecycle.
Сверяются response/configuration bits, metadata, применимость, independent
registrations, исчезновение цели до/после clone, обе последовательности destructor,
allocation failure и оставшиеся native references. Default Clone сверяется с
доказанным factory результатом.

Геометрия: точные и соседние границы 8/20, вертикальная дистанция, направление
перед/за наблюдателем, tiny/huge/infinite/NaN data, dot cancellation и NaN forward.
Scaled synthetic basis отдельно проверяет исходный порядок dot без изменения
констант notice ranges. Фильтры включают существующий source при мёртвом
наблюдателе, self, null source, physical water независимо от drowned, отсутствие
IK manager/task, взгляд на null/другую сущность/это тело. Флаги фильтров генерируются
отдельно от геометрии, чтобы один запрет не скрывал другой.

Native RegisterReference (0x571B70), CleanUpOldReference (0x571A00), ResolveReferences
(0x571A40), CPed::IsAlive (0x5E0170), IsLooking (0x6181A0, включая patch 0x401F69),
GetLookAtEntity (0x6181D0), secondary-task query (0x681810), IK-manager lookup
(0x6339B0) и look-at target getter (0x634120) исполняются без подмены.
Для IK подготовлены минимальные query slots; полный scheduler не моделируется.
Hooks только наблюдают reference calls. Заменён только event pool allocator
(0x4B5570). Защита не обходится, instructions не пропускаются. Synthetic inputs
и Build fixtures не содержат игровых assets/скопированных таблиц; fixtures
не включаются в Git.

Мутации в `tools/dead_ped_event_mutations.json`: подмена physical water флагом
события; игнорирование Z; обратный порядок dot; включение normal boundary;
сохранение response в clone. 5 из 5 пойманы: 445, 21, 40, 43 и 7656
расхождений соответственно. Полная сборка, CTest и audit — в PR.

## Потребители и границы

Новых production вызовов нет. Будущие потребители — `SaBootstrapBodies.cpp`
для body events и `SaBootstrapPedReactions.cpp` для perception. Host должен
подключить создание/снятие события и актуальные physics/IK snapshots. Этот PR
не добавляет dispatch, scheduler или видимую игровую реакцию.

Не проверены Unreal, scenarios, visuals и performance, исчерпание native reference
pool, реальный отказ процессной C++ памяти (проверен явный factory failure),
полный IK task lifetime, изменение snapshots во время вызова и нестандартный
FP rounding mode. Layout/vtable/allocator размеры не воспроизводятся.
Измеренное поведение целевых операций сохранено. Исходная установка не менялась.
