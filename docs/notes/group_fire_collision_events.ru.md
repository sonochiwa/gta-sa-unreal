# События группы, огня и столкновения с объектом

Issue #90. Основной источник: Almamu/gtasa-pc-matching, GPL-3.0,
`Game/Event/Events.{cpp,h}`, ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`.
Сверены инструкции собственной GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

- `0x43E1C0` LeaderEntryExit constructor: переход в `0x1566D50`, вызов
  AreaCodes constructor `0x4B2190`, затем смена класса. Во время регистрации
  ссылки событие ещё AreaCodes. В этом пути нет неподдерживаемой пары push ss/pop ss,
  oracle не пропускает инструкции защиты.
- `0x4B8300` LeaderExitedCarAsDriver constructor: editable response с исходными
  witness/task/facial-полями, патченная запись vtable через `0x4020C5`.
- `0x63A110` LeaderQuitEnteringCarAsDriver constructor: обычный CEvent,
  патченная запись vtable через `0x408C81`. Это не editable response.
- `0x4B0F80` LeaderExitedCarAsDriver::AffectsPedGroup: семь followers по порядку.
  Достаточно ненулевой машины, флага inVehicle и совпадения машины с машиной
  лидера, либо задачи ENTER_CAR_AS_PASSENGER (`0x2BC`), либо PASSENGER_WAIT
  (`0x2CE`). Первая найденная причина завершает обход. Лидер требуется там,
  где исходный код его разыменовывает; наличие только vehicle pointer без
  inVehicle недостаточно.
- `0x4B1010` LeaderQuitEnteringCarAsDriver::AffectsPedGroup: существует текущее
  групповое событие, а тип его base event равен 54. При существующем wrapper
  base event должен существовать — как в exe.
- `0x65DAF0` LeanOnVehicle constructor: источник и signed time копируются до
  регистрации ссылки. `0x4B16C0` IsValid с ненулевым ped возвращает IsAlive,
  независимо от возраста/постоянства события; без ped — persistent либо
  accumulatedTime <= lifetime (нулю).
- `0x4B0EA0` LowAngerAtPlayer::AffectsPed: только IsAlive. Метаданные:
  `0x5FF5F0` тип 50, `0x5FF600` lifetime 0, `0x5FF910` приоритет 33.
  `0x5FF610` CloneEditable создаёт новые editable-поля, не копирует старые;
  отказ выделения памяти возвращает null.
- `0x608F70` NewGangMember constructor: регистрация ненулевой ссылки.
- `0x4ACCF0` ObjectCollision constructor: pieceType uint16, moveState int16,
  float impulse, normal и position копируются побитово до регистрации ссылки.
  В moveState сохраняются младшие 16 бит входного int32 с signed-интерпретацией.
- `0x4B1050` OnFire::AffectsPed: fire pointer, отсутствие flame immunity,
  active task != ON_FIRE (250), secondary partial animation task != PLAYER_ON_FIRE
  (255), затем IsAlive. При раннем отказе последующие запросы не выполняются.

Дополнительные зависимости: `0x4ABFC0` CEvent constructor, `0x4AC450`
editable-response constructor, `0x4AC010` базовый деструктор,
`0x5E0170` IsAlive, `0x5F69A0` GetLeader, `0x5F69B0` GetMember,
`0x65DC10`, `0x609080`, `0x4ACDD0`, `0x4B2210` деструкторы ссылочных событий.
ObjectCollision destructor исполняет исходный переход `0x406A96`.
LeanOnVehicle использует исходный виртуальный getter lifetime.

## Переносимый контракт

GroupExitQuery — снимок семи участников и машины лидера. Внешние handles
32-битные, 0 означает null. Сервисы поиска задач, типов активной/вторичной
задачи и IsAlive задаются явно. nullopt текущего группового события и типа
задачи означает отсутствие объекта. Возвращаемый optional типа исключает
необходимость переносить адреса и vtable исходной игры в ядро.

Инициализация получает свежую стабильную память, очищает собственное состояние
и регистрирует адрес поля source. Память с зарегистрированной ссылкой нельзя
перемещать. Destroy вызывается один раз до освобождения; для EntryExit очистка
идёт в фазе AreaCodes. Padding и неопределённые поля других классов не являются
данными переносимого состояния. Используется существующий подход ADR 0202;
нового архитектурного решения или отклонения от exe нет.

## Доказательство

`prepare_group_fire_collision_events_oracle.py` исполняет исходные конструкторы,
деструкторы, CloneEditable и предикаты в Unicorn; обычные и перенесённые/патченные
ветки выполняются без замены проверяемого поведения. IsAlive, GetLeader и GetMember
тоже исполняются из exe. Только аллокатор, reference services и world/task lookup
заменены ответами; синтетические getter-ы задач и base event читают заданный тип.
Сравниваются значимые поля и порядок внешних вызовов.

1836 случаев, 0 расхождений: 84 конструктора/очистки, 2 клонирования, 1 набор
метаданных, 8 LowAnger, 60 LeanOnVehicle, 432 OnFire, 6 текущих групповых событий,
1243 группы. Проверены каждый из семи индексов, пустые и случайные группы,
ранние возвраты, обе задачи входа, неверный inVehicle, граница возраста 0,
крайние signed-времена и moveState за пределами int16.

Восемь мутаций в `tools/group_fire_collision_events_mutations.json` проверяют
последнего участника, порядок passenger lookup, флаг inVehicle, тип active fire,
порядок active/secondary, возраст ровно 0, усечение moveState и готовность
payload к моменту регистрации ссылки. Результат мутаций, полной Release-сборки
и всего ctest указан в PR. Фикстура синтетическая и хранится только в build.

## Потребитель и ограничения

Новый API пока не вызывается production host. Будущие потребители:
SaBootstrapPedReactions.cpp и SaBootstrapAmbientPeds.cpp; групповые события
требуют адаптера PedGroupMembership/интеллекта группы. Наличие существующего
PedWalkRoundObject в host не подключает эти API автоматически.
Не перенесены остальной диспетчер событий, исполнение найденных задач и
полный групповой AI. World/task/reference services остаются ответственностью
host. Для ObjectCollision перенесены конструктор и очистка, не AffectsPed.
Unreal, сцены игры и производительность не проверялись (quick path).
