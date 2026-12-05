# CEventGroupEvent: событие для группы педов

Задача #286: десять функций CEventGroupEvent перенесены в `GroupEvent`.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Event/Events.cpp`, `Events.h`, GPL-3.0. Oracle исполняет GTA SA 1.0 US
(SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`).

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x4ADFD0` | Конструктор: нулевой возраст, persistent=false, ссылка на distressed ped, владение base event |
| `0x4AE030` | GetEventType: 47 |
| `0x4AE040` | GetLifeTime: 0 |
| `0x4AE050` | GetLocalSoundLevel: 100.0f |
| `0x4AE060` | GetEventPriority: 41 |
| `0x4AE070` | Деструктор: очистить ссылку, затем удалить base event |
| `0x4AE0D0` | AffectsPed: всегда false, в том числе для null |
| `0x4AE0E0` | AffectsPedGroup: distressed ped входит в membership группы |
| `0x4AE100` | BaseEventTakesPriorityOverBaseEvent: особый приоритет команд, иначе виртуальное сравнение base event |
| `0x4B6EE0` | Clone: сначала выделить wrapper, потом клонировать base event и зарегистрировать новую ссылку |

Команды типов 54, 55, 57, 71, 76, 7 и 77 берут приоритет над любым событием,
включая другую такую команду. Если командой является только другое событие,
результат false. В остальных случаях вызывается виртуальное TakesPriorityOver
вложенного события; оно не заменено общим сравнением чисел в порте wrapper.

Сохранён порядок callback: при неудаче выделения wrapper base event вообще
не клонируется. Если wrapper выделен, а base clone вернул null, результатом
остаётся wrapper с null-base. Его можно безопасно уничтожить; сравнение
приоритетов и дальнейший Clone требуют непустого валидного base handle.
Возраст/persistence wrapper при Clone сбрасываются, а не копируются.

## Контракт и потребитель

Используется существующий подход сервисов и handles (ADR 0202), новой ADR нет.
Base event — принадлежащий wrapper 32-битный handle, 0 означает null. Ped —
script handle int32 с -1 для пустого, как у существующего `PedGroups`.
`AffectsPedGroup` вызывает уже перенесённый `PedGroups::IsMember` (0x5F6A10):
проверяются семь followers и лидер, пустой ped не считается участником.

GroupEventServices живёт дольше wrapper и всех его клонов. Он владеет payload
пула и предоставляет регистрацию/очистку ped-reference, уничтожение/Clone
base event, его тип/виртуальное сравнение и выделение свежего пустого wrapper
с теми же services. Его callbacks не бросают исключения и не входят повторно
в wrapper. При удалении ped сервис пишет -1 в зарегистрированные slots.
Wrapper нельзя копировать или перемещать: адрес зарегистрированного поля
должен оставаться стабильным. Два сравниваемых wrapper используют один пул.

Нового прямого вызова из `Source/SaUnreal` в этой задаче нет. Будущий потребитель —
`ASaBootstrapGameMode::ComputePedMouseTarget` в `SaBootstrapMouseTarget.cpp`
и передача события через `SaBootstrapPedReactions.cpp` в интеллект группы.
Core `MouseTarget` уже выдаёт `aimEventToGroup`, но этот PR не подключает новый
GroupEvent к host. Это перенос недостающего контейнера, а не новая завершённая
видимая механика. Доставка/обработка групповых событий остаётся отдельной задачей.

## Проверка

`tools/prepare_group_event_oracle.py`, `tests/group_event_comparison.cpp`:
**612 сценариев, 0 расхождений**:

- 512 последовательностей создания, изменения возраста/persistence, Clone,
  удаления ped до/после Clone, уничтожения оригинала/клона в обоих порядках;
- все восемь membership-slots и отсутствие ped в группе;
- успешное выделение, отказ wrapper и отказ base clone;
- сравнение wrapper/payload состояния, результатов запросов, количества ссылок
  и упорядоченных traces регистрации, очистки, выделения, Clone и удаления;
- все 100 пар реальных классов семи команд и трёх обычных событий
  (Death, InAir, OnFire), в обе стороны; сравниваются также вызовы делегата.

В oracle подменён только allocator `0x4B5570`, чтобы воспроизводить оба отказа.
Исполняются настоящие конструкторы и виртуальные методы, Death::Clone
(0x4B6E30), Death scalar deleting destructor (0x4B5DB0), CEntity reference
registration/cleanup/resolve (0x571B70/0x571A00/0x571A40), membership search
(0x5F6A10). Пулы и ped/group состояния синтетические. Pool flags и code hooks
лишь наблюдают удаления/вызовы; логика события не подменяется. Точные значения
типов и приоритетов вложенных событий для comparison берутся из их настоящих
виртуальных getters; таблица игры в Git не копируется.

Обнаружены 5 из 5 компилируемых намеренных ошибок:

| Изменение | Результат |
| --- | --- |
| Команда проигрывает другой команде | 98 расхождений |
| Membership проверяет только лидера | 370 расхождений |
| Clone копирует возраст и persistent wrapper | 1024 расхождения |
| Base клонируется до выделения wrapper | Не совпадают состояние payload и trace выделений |
| Деструктор удаляет payload до очистки ped-reference | 580 расхождений |

Изменения отменены. Финальные build/CTest/audit публикуются в PR. Unreal не
собирался и поведение в движке не проверено. Не переносились интеллект группы,
очередь доставки и реализация всех разновидностей вложенных payload; последние
остаются за сервисом. Текущий oracle доказывает dispatch на перечисленных классах,
а не каждую реализацию виртуального TakesPriorityOver всей игры.
