# Ближайший свободный scripted attractor

Перенесены все восемь адресов issue #328 в `ClosestScriptedAttractor.h/.cpp`:
`0x6346F0` конструктор, `0x634710 GetTaskType`, `0x634720` деструктор,
`0x634730 CreateNextSubTask`, `0x634740 ComputeClosestFreeScriptedEffect`,
`0x634890 ControlSubTask`, `0x636F70 Clone`, `0x639530 CreateFirstSubTask`.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskBasic.cpp/.h`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан gta-reversed
(`7beed6d04dc4a113dcce06e096c1d432882896de`). Все целевые инструкции проверены по
собственной GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`; EXE остаётся эталоном.

## Поведение и контракт

Используется существующий `Scripted2dEffectsState`: active/useList и четыре пары
userTypes/userPedTypes. Координаты эффектов и HasEmptySlot предоставляет host.
Все представления живут на протяжении вызова; существующие slots не копируются
в отдельный список кандидатов. В core нет оригинальных указателей и offsets.
Возврат optional slot допускает индекс 0; nullopt означает отсутствие.

Сканируются все 64 слота по порядку. Неактивные пропускаются. При выключенном useList
допускается любой ped. Иначе сначала ищется совпадение signed 16-bit model со всеми
четырьмя int32 model entries; если его нет, ищется entry=-2 с соответствующим ped type.
Даже model=-2 может непосредственно совпасть с model entry: порядок проверок сохранён.

Расстояние считается в 3D с порядком `(z² + y²) + x²`. Используется существующий
`pedphys::Round24` для мантиссы x87 и широкого диапазона промежуточных значений.
Начальный минимум — FLT_MAX. Квадрат сохраняется во float, но сравнение выполняется
ещё с широким x87 значением против предыдущего float-минимума. HasEmptySlot вызывается
только для разрешённого более близкого кандидата. Минимум меняется только при true;
занятое ближайшее место не отсекает свободные более дальние. NaN не проходит сравнение.

При обычных равных представимых расстояниях остаётся первый кандидат. Есть измеренная
тонкость subnormal: сохранённый минимум может округлиться вверх, и следующее такое же
широкое расстояние снова оказывается меньше него. Тогда более поздний одинаковый
эффект заменяет предыдущий. В 32 направленных вызовах Compute с 64 одинаковыми точками
18 выбрали первый слот, 14 — последний. Это поведение сохранено, не исправлено на
упрощённый float-distance или правило обязательного первого tie.

Конструктор игнорирует useCoverNodesOnly, очищает parent/child и всегда задаёт WALK=4.
Тип задачи 258. Деструктор удаляет текущего child и обнуляет его. Next возвращает 0,
Control — текущего child. Clone создаёт свежий WALK, не копирует движение или child;
при allocation failure возвращает 0 и не инициализирует clone storage.

First выбирает эффект, затем посылает interesting event 3 для ped, и только после
этого читает текущий moveState. RUN=6 создаёт UseEffectRunning, SPRINT=7 — Sprinting,
любой другой — обычный UseEffect/WALK=4. Выбор варианта происходит до allocation,
поэтому callback allocation не переключает уже выбранный constructor. Entity всегда
нулевой; выбранный effect slot сохраняется. Interesting event посылается даже если
следующая allocation не удалась. State.child назначает внешний scheduler, не factory.

Backend владеет handles, child storage и ресурсами; clone storage отличается от source.
Подход соответствует ADR 0202 (`0202-ik-look-at-services.ru.md`), используются уже
существующие effect state и Round24; нового решения или намеренных отклонений нет.

## Oracle

`tools/prepare_closest_scripted_attractor_oracle.py` +
`tests/closest_scripted_attractor_comparison.cpp`: 2112 случаев, 0 расхождений:
2048 широких (по 256 на метод) и 64 направленных проверки равных subnormal расстояний.
Сравниваются все parent/clone поля, return handles/slot, точный порядок capacity queries,
interesting-event и allocation, deletion и semantic state созданного UseEffect child.
Покрыты activation/list bytes, signed models/types, четыре model/ped-type entries,
занятые и невалидные эффекты, FLT_MAX/NaN/очень большие и малые координаты, allocation
failure, движение после interesting-event callback и изменение state при allocation.

Кроме целевых тел реально исполняются `0x61A3B0`/`0x61A3D0` complex base lifecycle,
`0x5EE190` manager getter, `0x5EBB00` manager HasEmptySlot,
`0x5EB6F0` FindAssociatedAttractor, `0x5EAF10` attractor HasEmptySlot,
`0x59AED0` matrix SetScale и `0x59ACD0` matrix destructor,
`0x6321F0` UseEffect constructor, `0x636780` Running constructor,
`0x636860` Sprinting constructor. Реальный CInterestingEvents::Add `0x602590`
вызывается с выключенной камерной подсистемой; entry наблюдается, тело не заменено.
Manager использует синтетические seat attractors, два вектора пользователей и capacity.

Заменены только task allocation `0x61A5A0` и synthetic child deleting virtual.
Остальные hooks наблюдают реальные тела; interesting-event hook может обновить
родительский moveState до его чтения. Никакая целевая функция, manager query или child
constructor не заменяется; инструкции защиты не пропускаются.

`tools/closest_scripted_attractor_mutations.json`: пойманы 8 из 8 компилируемых поломок:
capacity query до distance filter (8396 расхождений), нестрогое сравнение (3198),
пропуск четвёртого model entry (2273), sentinel -1 вместо -2 (3495), движение до
interesting event (64), clone с RUN вместо WALK (128), float compare вместо широкого
сравнения (398), сканирование 63 слотов (431).

## Потребитель и границы

Новые API вызываются тестом; production host вызовов нет. Будущий потребитель —
scripted attractor/task dispatch рядом с `SaBootstrapPedAttractors.cpp` и
`SaBootstrapPedAttractorUse.cpp`, с передачей Scripted2dEffectsState и capacity backend.
Этот PR не объявляет новые очереди/UseEffect callbacks подключёнными к игре.

Не проверялись Unreal build, сцена и performance. Полное выполнение UseEffect задач,
native pool/scheduler, активное камерное interesting-event наблюдение не переносились.
Manager capacity backend проверяется на seat profiles и невалидном effect type,
не на всех attractor subclasses или concurrent queue mutation. Child constructor state
доказывает протокол factory; полного нового portable child implementation здесь нет.
Ped position в native fixture inline; matrix-backed position остаётся ответственностью
host adapter. Не сравниваются vtable/padding или исчезновение views в callbacks.
Game assets и извлечённые таблицы не копируются; fixture остаётся в build.
