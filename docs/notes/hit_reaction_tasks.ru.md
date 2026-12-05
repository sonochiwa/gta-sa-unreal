# Пять задач реакции на попадание

Задача #262: конструкторы, Clone и IsInterruptable пяти RunAnim derivatives
перенесены в `HitReactionTask` с явным `HitReactionKind`.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskAnims.h`, GPL-3.0. Эталон — GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и параметры

| Вид | Constructor | Clone | IsInterruptable | Anim ID | Task type |
| --- | --- | --- | --- | ---: | ---: |
| HitByGunFromRear | `0x62EF20` | `0x62EF50` | `0x62EFC0` | 30 | 407 |
| HitByGunFromRight | `0x62F080` | `0x62F0B0` | `0x62F120` | 31 | 410 |
| HitFromBack | `0x62EC60` | `0x62EC90` | `0x62ED00` | 34 | 403 |
| HitFromBehind | `0x652EE0` | `0x652F10` | `0x652F80` | 40 | 414 |
| HitFromFront | `0x637250` | `0x637290` | `0x637280` | 32 | 404 |

У всех animGroup=0, blendDelta=4.0f, нет association,
finished/dontInterrupt/holdLastFrame=false. При этом виртуальный
IsInterruptable всегда false: он не заменён чтением base dontInterrupt.
Названия Back и Behind не синонимы: у них разные animation ID и task type.
Native debug name конструктор RunAnim не сохраняет; поле в порт не добавлялось.

Clone создаёт свежий экземпляр исходного derived kind, а не копию текущего
RunAnim state. Изменённые animGroup/ID/blend/task type, флаги и association
не переходят в клон; оригинал остаётся неизменным. Отказ host task-pool
allocation даёт null без новой задачи.

## Контракт и потребитель

Используется существующий подход явного состояния/handles (ADR 0202).
Kind должен быть одним из пяти enumerators. association — host-owned uint32
handle, zero=null, не process pointer. Этот объект описывает только перенесённые
constructor/Clone/noninterruptibility операции. Он не владеет association,
не реализует inherited playback, abort, finish/delete callbacks или destructor
RunAnim: это обязанности существующего/будущего host scheduler.

State() даёт scheduler доступ к runtime состоянию; Clone реконструирует recipe
по неизменяемому kind. Clone(allocationAvailable) принимает исход host pool
allocation, это не переключатель игрового поведения. x86 layout, padding,
неинициализированные старшие bits base flags и parent pointer не переносятся.

Production caller нового класса пока отсутствует. Будущие потребители —
обработка damage/melee hit tasks в SaBootstrapShotDamage.cpp /
SaBootstrapPedCombat.cpp и диспетчер задач PedIntelligence. Новые задачи
нужно подключить к RunAnim scheduler; этот PR не меняет реакцию педов в игре
и не заявляет завершённую видимую механику.

## Проверка

`tools/prepare_hit_reaction_tasks_oracle.py`,
`tests/hit_reaction_tasks_comparison.cpp`: **40 сценариев, 0 расхождений**.
Все пять видов × два результата allocation × четыре состояния оригинала:
генерируются произвольные group/ID/blend bits/type/flags и presence association.
Память native оригинала и клона заранее заполнена мусором. Сверяются recipe
после конструктора, noninterruptibility для null/nonnull ped, отсутствие
изменения оригинала и чистое состояние клона.

Oracle исполняет настоящие constructors, Clone и IsInterruptable, включая
общий RunAnim constructor `0x61A900`. Подменён только allocator `0x61A5A0`,
который возвращает синтетическую память либо null. Инициализированные bits
0..2 flags проверяются отдельно; неустановленные padding/high bits исключены.
Fixture и EXE не входят в Git.

Обнаружены 3 из 3 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Расхождений |
| --- | ---: |
| Clone копирует runtime state и association | 121 |
| Back выбирает animation Behind | 12 |
| Clone игнорирует allocation failure | 220 |

Итоги Release build, полного CTest и аудита публикуются в PR.

Unreal не собирался, игра не запускалась. Не проверены воспроизведение клипа,
урон/направление удара в host, унаследованная RunAnim обработка/деструктор,
время реакции и владение реальной animation association.
