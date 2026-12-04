# Контекстные события педов (issue #214)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0.
Эталон: GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

Все 15 функций issue, плюс необходимое для их lifetime окружение:

- `0x6090E0` DontJoinPlayerGroup constructor: нулевые time/persistent,
  ped handle, регистрация ненулевой ссылки. Destructor `0x609140` снимает её.
- `0x4AD2E0`, `0x4AD2F0`, `0x4AD300`, `0x4AD310`: DraggedOutCar type 7,
  lifetime 0, source = dragging ped (не vehicle), local sound level 100.
- `0x4AD3A0`: влияет на живого педа, только пока dragging ped существует.
  `0x4AD3C0`: group leader == текущий player; null == null также true.
- `0x4B6DC0` CloneEditable: новый объект с текущими ссылками и raw-byte
  wasDriver, но свежим editable response, без копирования времени/response task.
  Supporting constructor/destructor `0x4AD250`/`0x4AD330`: сначала vehicle,
  затем dragging ped и при регистрации, и при снятии ссылок.
- `0x4AD320` priority = 40 выделена в общий getter: существующий
  PedEventPriority(7) вызывает его вместо собственного литерала 40.
- `0x4B2580` Escalator AffectsPed: живой NPC, standing entity существует,
  его model совпадает с одним из двух model globals. Entity model расширяется
  со знаком, globals — без знака: model -1 не совпадает с global 65535.
- `0x4B1F50`, `0x4B1F60`, `0x4B1F70`: FireNearby type 59, lifetime 0, priority 17.
  `0x4B1F90`: живой пед без active ExtinguishFires task.
  `0x4B1FC0` TakesPriorityOver всегда true, другой event не читается.
- `0x4B7A70` CloneEditable FireNearby: свежий editable response и побитовая
  копия position, либо отсутствие объекта при отказе event pool.
  MakeFireNearbyEvent следует constructor `0x4B1F10`.

Handles вместо x86 pointers, стабильные reference fields и явные services
следуют ADR 0202 и существующему GunAimedAtEvent; нового решения/ADR нет.
Registry и сущности живут дольше регистраций, callbacks не бросают, не меняют
чужие поля и не перемещают объект. Registry обнуляет поля исчезнувших сущностей.
Классы с регистрациями не копируются и не перемещаются. Каждый клон имеет
собственные регистрации, в том числе когда оба поля обозначают одну сущность.

## Доказательство

`prepare_ped_context_events_oracle.py`, `ped_context_events_comparison.cpp`:
1024 случая — 256 DraggedOutCar lifecycle, 128 DontJoin constructors/lifetime,
256 FireNearby, 384 Escalator. Сверяются response, source, sound bits,
условия применимости, signed/unsigned model IDs, null equality, raw-byte flag,
успех/отказ allocation, обнуление ссылок при исчезновении сущности до/после clone,
порядок destructor, trace reference calls и оставшиеся native registrations.
Default nothrow Clone также сравнивается с доказанным factory clone.

Native RegisterReference (0x571B70), CleanUpOldReference (0x571A00), ResolveReferences
(0x571A40), CPed::IsAlive (0x5E0170), IsPlayer (0x5DF8F0), GetLeader (0x5F69A0),
FindPlayerPed (0x56E210) исполняются без подмены. Hooks только наблюдают вызовы.
Для FireNearby исполняется настоящий FindTaskActiveByType (0x681740), включая
primary/secondary slots с синтетическим leaf-task interface, указывающим на
native GetTaskType ExtinguishFires (0x6975E0) и GetSubTask (0x43E300).
Ни один predicate или getter не заменяется. Подменён только event pool allocator
(0x4B5570). Защита не обходится, instructions не пропускаются. Synthetic inputs
и локальные fixtures не происходят из игровых assets/tables и не попадают в Git.

5 из 5 намеренных ошибок в `tools/ped_context_events_mutations.json` пойманы:
порядок регистраций (630 расхождений), clone response (1884), sign extension
model (24), фильтр пожарного (192), null leader comparison (32).
Полный CTest, время сборки и audit — в PR.

## Потребители и границы

Общий priority getter используется цепочкой
PedIntelligence::PriorityOf (PedFallEvents.cpp) → PedEventPriority →
DraggedOutCarEventPriority. Этот путь уже принадлежит используемым реакциям
педов. Значение осталось 40; новой реакции этот рефакторинг не добавляет.
Новые event objects/predicates пока не подключены к production host.
Будущие потребители: `SaBootstrapCarJack.cpp` для lifetime/queries вытаскивания,
`SaBootstrapPedReactions.cpp` для fire/escalator predicates,
`SaBootstrapPlayerGroup.cpp` для DontJoin lifetime.

Не проверены Unreal, scenarios, visuals и performance, исчерпание native reference
pool, полное дерево полиморфных задач (проверены leaf slots), реальный отказ
процессной C++ памяти (проверен явный factory failure). Layout/vtable/allocator
размеры не воспроизводятся; host подаёт alive/player, standing model globals,
leader/player handles и результат active task query явно. Измеренное поведение
целевых операций сохранено. Исходная установка не менялась.
