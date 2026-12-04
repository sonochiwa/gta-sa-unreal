# События преследования, бегства и команды группе (issue #251)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0.
Эталон: GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесено

Все 15 функций issue:

- `0x4AF130`, `0x4AF240`: constructors PedToChase/PedToFlee, нулевые
  timeActive/persistent и зарегистрированный ненулевой target.
  Одинаковая lifetime-логика объединена в PedDirectiveEvent с явным kind.
- `0x4AF190`, `0x4AF2A0`: type 25/26; `0x4AF1A0`, `0x4AF2B0`: lifetime 0;
  `0x4AF1B0`, `0x4AF2C0`: priority 1/2.
- `0x4AF220`, `0x4AF330`: AffectsPed зависит только от alive, а не наличия
  target. Исчезновение цели НЕ запрещает событию влиять на живого педа.
- `0x4B7360`, `0x4B73D0`: Clone сохраняет kind и текущий target, создаёт
  отдельную регистрацию, сбрасывает time/persistent, может вернуть null.
- `0x5FEE40` PlayerCollisionWithPed constructor вызывает base `0x4AC990`:
  pieceType uint16, impulse/normal/position побитово, ссылка otherPed;
  два move state параметра int32 сохраняются младшими 16 битами со знаком.
- `0x4B23D0` PlayerCommandToGroup constructor: свежий editable response
  (time/persistent 0, witnessed 1, task 200, facial -1), command int32 и target.
- `0x4B24D0` AffectsPedGroup: непустой лидер является player, каждый из семи
  существующих followers имеет тот же byte area code, что лидер.
  Пустые слоты игнорируются; группа с player leader без followers подходит.
  Command ID и event target в этом условии не участвуют.

Поддерживающие destructors: `0x4AF1C0`, `0x4AF2D0`, `0x4B2470`, base collision
`0x4ACA70`. Они снимают оставшиеся регистрации. Resolver может обнулить handle
раньше; при destructor такой field больше не снимается.

Handles вместо x86 pointers, стабильные reference fields и явные services
следуют ADR 0202 и существующим core event classes. Новый ADR не нужен.
Registry и сущности живут дольше регистраций, callbacks не бросают, не перемещают
объект и не изменяют чужие поля. Владельцы регистраций не копируются и не
перемещаются. Kind принимает только Chase/Flee. Factory Clone получает всю
конфигурацию, default path использует nothrow new.

## Доказательство

`prepare_ped_directive_events_oracle.py`, `ped_directive_events_comparison.cpp`:
1024 случая — 512 chase/flee lifecycle, 256 group commands, 256 player collision
constructors/lifetime. Сверяются exact state/float bits, metadata, применимость,
current target, свежие clone поля, allocation failure, исчезновение сущности
до/после clone, обе последовательности destructor, trace reference calls и
количество оставшихся registrations. Default Clone сверяется с доказанным
factory результатом. Collision cases покрывают signed/unsigned границы move
states, усечение pieceType и произвольные 32-битные float payloads без арифметики.
Group cases включают обоих player types, NPC/нет лидера, пустую группу,
свободные слоты и несовпадение area code в каждом follower slot, включая седьмой.

Native RegisterReference (0x571B70), CleanUpOldReference (0x571A00), ResolveReferences
(0x571A40), CPed::IsAlive (0x5E0170), IsPlayer (0x5DF8F0), GetLeader (0x5F69A0),
GetMember (0x5F69B0), collision base constructor/destructor и подписанные move
getters (0x4B7F80/0x4B7FA0) исполняются без подмены. Hooks только наблюдают вызовы.
Заменён только event pool allocator (0x4B5570). Защита не обходится, instructions
не пропускаются. Synthetic inputs и Build fixtures не содержат игровых assets
или скопированных таблиц; fixtures не включаются в Git.

Мутации в `tools/ped_directive_events_mutations.json`: неверная зависимость
AffectsPed от target; сохранение transient state клоном; пропуск последнего
follower; сужение move state до byte; потеря collision reference cleanup.
5 из 5 мутаций пойманы: 160, 1398, 8, 186 и 258 расхождений соответственно.
Полный CTest и audit — в PR.

## Потребители и границы

Новых production вызовов нет. Будущие потребители:
`SaBootstrapPedReactions.cpp` для chase/flee и collision events,
`SaBootstrapPlayerGroup.cpp` для команд группе. Host должен подавать alive и
snapshot group areas, а также обеспечивать registry lifetime и обнуление
зарегистрированных handles. Этот PR не добавляет scheduler, dispatch команд
или новую видимую игровую механику.

Не проверены Unreal, scenarios, visuals и performance, исчерпание native reference
pool, реальный отказ процессной C++ памяти (проверен явный factory failure).
Layout/vtable/allocator размеры не воспроизводятся. Из PlayerCollisionWithPed
и PlayerCommandToGroup перенесены перечисленные в issue constructor/predicate
и supporting cleanup, а не весь набор virtual методов этих event families.
Конфигурация и условия целевых операций сохранены. Исходная установка не менялась.
