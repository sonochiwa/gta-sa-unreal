# CEventEditableResponse: копии и социальная доставка

Перенесены все девять адресов issue #224 в `EditableResponse.h/.cpp`:
`0x420ED0 Clone`, `0x420EF0 HasEditableResponse`, `0x4AC450` конструктор,
`0x4AC490 WillRespond`, `0x4AC4A0 InformVehicleOccupants`, `0x4AC5A0 TriggerLookAt`,
`0x4B2B00 InformRespectedFriends`, `0x4B57A0 ComputeResponseTaskType(CPedGroup*)`,
`0x4B7DF0 InformGroup`. Перегрузка для CPed (`0x4B56C0`) сюда не входит.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Event/Events.cpp` и `Events.h`,
ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан
`gta-reversed` (`7beed6d04dc4a113dcce06e096c1d432882896de`). Сигнатуры и выражения
проверены по собственной копии GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`.
В gta-reversed конструктор принимает аргумент типа задачи и некоторые методы имеют
другой возвращаемый тип; здесь сохранены сигнатура и поведение EXE: конструктор без
аргументов, фиксированный TASK_NONE, булев результат методов информирования.

## Состояние и контракт

В core находятся поля базового события и ответа: 32-битное время, байты valid и
witnessedFirstHand, 16-битные taskType/facialTaskType. Handle 0 означает отсутствие.
Derived payload и ссылки принадлежат фабрике host. Возвращаемый CloneEditable объект
обязан существовать: оригинал также сразу разыменовывает его. Clone копирует только
три поля ответа после вызова фабрики; время и valid остаются результатом конструктора.
Даже ненормализованный байт witnessedFirstHand копируется целиком.

Сервисы передают стабильные живые представления педов, автомобиля и nearby[16].
Callback может изменить следующий элемент/счётчик; нельзя передавать временный
snapshot или инвалидировать объект во время вызова. Максимальное количество
пассажиров допустимого автомобиля — 0..8. Backend получает actor в виртуальном
DoInformVehicleOccupants. Предикат вызывается после bInVehicle, до проверки witnessed.
После него запоминается автомобиль; его водитель идёт первым, затем текущие слоты
пассажиров. Смена actor.vehicle в callback не переключает уже выбранный автомобиль.
Водитель/пассажир, равный actor, пропускается. Для каждой доставки создаётся отдельная
копия с task=200 и witnessed=0; AddEvent получает false и копия сразу уничтожается.

Для друзей количество, радиус и собственный respect mask запоминаются один раз.
Тип actor, поля текущего соседа и позиции читаются заново. Cop информирует только cop
при нулевом wanted игрока 0; player проверяет respect mask получателя относительно
своего типа; остальные используют собственный mask относительно типа получателя.
Повторного исключения самого actor нет. Используется существующий
`PedTypes::GetPedFlag`, включая signed comparison и маскированный x86 shift.
Радиус строгий, квадрат длины складывается в порядке `(z² + x²) + y²`.
Существующий `pedphys::Round24` сохраняет 24-битную мантиссу x87 и широкий диапазон
промежуточных значений; простые float временные переменные здесь переполняются иначе.
NaN не проходит проверку. Результат — bool количества принятых копий.

addFriends/addGroup забирают владение только при true. Отказ уничтожает копию.
InformGroup возвращает true при существовании группы, даже если очередь отказала,
и не проверяет witnessed. Поиск группы и очереди — backend-сервисы, не новый перенос
их алгоритмов в core. TriggerLookAt передаёт entity target, без позиции (NULL),
причину CEventEditableResponse, 2000 ms, bone 5 для ped / -1 иначе, torso=true,
speed=0.25, blend=500, priority=3, force=false. Без source вызов IK отсутствует.

Group response ничего не делает при task != 200. Исключается только player leader
первого прохода; первый непустой follower может быть player. Если ответ всё ещё 200,
используется player leader. Сохранены повторные запросы leader и signed low-word
результата; facialTaskType не меняется. Source classifier и decision backend передаются
сервисами; избегаются задачи 1200, 1700, 300, seek=-1.

Используется существующий подход world-owned state, explicit handles, host services
(ADR 0202), существующий Round24. Нового архитектурного решения и намеренных
алгоритмических отклонений нет.

## Oracle

`tools/prepare_editable_response_oracle.py` + `tests/editable_response_comparison.cpp`:
3200 синтетических случаев, 0 расхождений. 2304 широких случая (по 256 на каждый
метод), 768 направленных проверок друзей и радиуса, 128 проверок выбора представителя.
Сравниваются все поля ответа, параметры и порядок доставки/очередей/IK/решений,
запросы leader/member/source, состояния всех копий, payload source/radius, освобождение
native pool slots, принятые entries обеих очередей и состояние CRT RNG.

Кроме целевых тел реально исполняются Danger CloneEditable/constructor/destructor
`0x4B7C10`/`0x4B2600`/`0x4B26A0`/`0x4B6AD0`, GetType `0x4B2670`, GetSourceEntity
`0x4B2700`, friends/group Add `0x4AC1E0`/`0x4B7CD0`, GetPedsGroup `0x5F7E80`,
GetLeader/GetMember `0x5F69A0`/`0x5F69B0`, source classifier `0x4ABAC0`,
group MakeDecision `0x606F80`, CDecision/CDecisionSimple `0x6040D0`/`0x6007A0`,
IsPlayer `0x5DF8F0`, FindPlayerPed `0x56E210`, GetAcquaintances `0x608970`,
GetPedFlag `0x608830`, IsThreatenedBy/IsFriendlyWith `0x601C30`/`0x601BC0` и
singleton getter `0x4684F0`. Тела, на которые указывают переходы защиты, также
исполняются; инструкции защиты не пропускаются.

Заменены только pool allocator `0x4B5570`, reference register/cleanup
`0x571B70`/`0x571A00`, доставка в event bus `0x4AB420`, IK `0x618970`,
CRT rand `0x821B1E` и синтетический derived virtual policy. Hooks очередей,
деструктора, metadata и решений только наблюдают и не заменяют тела EXE.
C++ backend для очередей моделирует использованные профили принятия, дубликата
того же Danger и полной очереди; он не заявляется как новый перенос очередей.
Native queue остаётся источником ожидаемых результатов. Проверены callbacks,
меняющие оригинал при allocation, пассажиров при доставке и nearby/type/position
при передаче владения очереди. Непринятые копии удаляются настоящим native destructor.

`tools/editable_response_mutations.json`: пойманы 8 из 8 компилируемых поломок:
копирование time/valid; witnessed до предиката; пропуск удаления временной копии;
snapshot количества пассажиров; нестрогий радиус; float вместо широкого диапазона
x87; неправильное направление player respect; исключение player follower.

## Потребитель и границы доказательства

Новые API пока вызываются тестом, production host вызовов нет. Будущий потребитель —
социальная диспетчеризация событий PedIntelligence/AddReaction/AddDamageEvent и
CarJack через `SaBootstrapPedReactions.cpp` и связанные adapters. Уже существующие
PedFall/CarJack сами выбирают task через decision maker; этот PR не подключает к ним
полную event bus, очереди, групповую intelligence и IK. Нельзя считать новые методы
проверенными в игре.

Не проверялись Unreal build, сцена, производительность, полный event bus, reference
manager, настоящие пулы и визуальный IK. Derived payload доказан на Danger, не на
каждом виде события. Очереди проверяются на профилях Danger: особые задержки событий
36/37 и их рекурсивное вычисление ответа сюда не входят. Group decision backend
проверен на синтетическом slot 0, не на default/mission selection или файлах decision
makers. Сами backend-алгоритмы не являются частью этого переноса. Не моделируются
невалидные handles, исчезновение объектов внутри callback, allocation failure
CloneEditable (оригинал не умеет продолжать после NULL) или повреждённые структуры.
Fixture содержит только синтетические данные и остаётся в build; game assets не копируются.
