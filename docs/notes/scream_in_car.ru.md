# ScreamInCarThenLeave: таймер, речь и переход к выходу

Перенесены все девять методов issue #323: `0x63C240` конструктор,
`0x63C2B0 GetTaskType`, `0x63C2C0` деструктор, `0x63C320 MakeAbortable`,
`0x63DBB0 Clone`, `0x642510 CreateSubTask`, `0x6442D0 CreateNextSubTask`,
`0x644320 CreateFirstSubTask`, `0x644360 ControlSubTask`.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskCar.cpp/.h`,
ревизия `b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан
`gta-reversed` (`7beed6d04dc4a113dcce06e096c1d432882896de`). При расхождениях
сохранён собственный GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`: проверены инструкции
всех целевых функций, включая переход CreateSubTask `0x40228C`.

## Поведение и контракт

`ScreamInCarState` хранит handles parent/child/vehicle, 32-битную дверь,
существующий `TaskTimer` и отдельный stopped. Конструктор обнуляет lifecycle/таймер
и регистрирует vehicle после инициализации полей. Деструктор сначала снимает ссылку,
затем удаляет текущего child и обнуляет только child; callback cleanup может заменить
его перед удалением. MakeAbortable делегирует только immediate=2. Нужен валидный child
для методов, в которых оригинал без проверки обращается к его virtual.

Clone выделяет новый parent и после allocation читает vehicle/door оригинала,
затем вызывает свежий конструктор. Текущие parent, child и таймер не копируются.
При отказе allocation возвращается 0. Handles и ресурсы принадлежат host;
перенос не хранит оригинальные указатели или offsets.

Factory 709 (CarDrive) устанавливает now/5000/started до allocation и сохраняет
stopped. Backend constructDrive обязан вызвать конструктор с utility=NULL,
driveAnyCar=false. Factory 706 создаёт LeaveCarAndFlee с текущей позицией vehicle,
дверью 0, задержкой 0 и wait=true только вне миссии, когда `(rand() & 1023) <= 512`.
Это точный порог EXE, включая 512, а не упрощённый coin flip. Даже при отказе
allocation проверки миссии и RNG уже выполнены. Vehicle/position читаются после
allocation. Допустимая успешная ветка 706 требует существующий vehicle.
Factory 1302 создаёт Wander по типу ped и передаёт результат в task-manager
SetTask: primary default=4, force=false, в том числе при NULL от фабрики.
Неизвестный тип возвращает 0. Factory не присваивает результат state.child:
это работа внешнего scheduler.

First выбирает 706 на миссии и 709 иначе. Создание 706 отдельно спрашивает миссию
ещё раз. Next переводит 709→706 и 706→1302, неизвестный child завершает задачу.

Control сначала обновляет остановленный started-таймер: start=now, stopped=false.
Сравнение unsigned `now >= start + interval` сохраняет переполнение суммы, без
замены на сравнение elapsed. Даже когда child не CarDrive, эта операция таймера
происходит первой. При истёкшем таймере, child=709 и существующем vehicle:
отсутствие driver сразу ведёт к 706; иначе последовательно проверяются
CanPedStepOutCar(false), затем при отказе CanPedJumpOutCar(ped). При обоих отказах
передаётся Say(PAIN_PANIC=347). В остальных случаях CarDrive передаёт TRAPPED=227.
Если истёкший таймер проверил другой child, его тип запрашивается ещё раз в else.
При речи handle возврата запоминается до callback Say, даже если callback меняет child.
Параметры Say: delay=0, volume=1, override=false, force=false, frontend=false.

Сервисы metadata и фабрик обязаны возвращать валидные стабильные представления,
синхронно выполнять запросы; позиция существует до завершения конструктора.
Владелец освобождает parent allocation отдельно от его деструктора. Подход explicit
handles/stable host services соответствует ADR 0202 (`0202-ik-look-at-services.ru.md`);
нового архитектурного решения и намеренных отклонений нет.

## Oracle

`tools/prepare_scream_in_car_oracle.py` + `tests/scream_in_car_comparison.cpp`:
3008 случаев, 0 расхождений: 2304 широких (по 256 на каждый метод),
512 направленных комбинаций deadline/resume/driver/exit, 128 проверок порога RNG
и 64 случая изменения child в callback речи. Сравниваются все поля parent/clone,
handle возврата, порядок и параметры allocation/references/child virtuals/конструкторов/
mission/RNG/speech/default task delivery, успех allocation, точные bits всех move/turn
скоростей обоих автомобилей после настоящего CanPedJumpOutCar.

Кроме целевых тел реально исполняются `0x61A3B0`/`0x61A3D0` базовые lifecycle,
`0x63C340` CarDrive constructor и `0x61A390` simple base constructor,
`0x63BF90` LeaveCarAndFlee constructor (переход `0x403A25`),
`0x673D00` GetWanderTaskByPedType, `0x48E4F0` WanderStandard constructor
(тело `0x156B180`) и `0x66F450` Wander base constructor,
`0x464D50` IsPlayerOnAMission (тело `0x156AA10`),
`0x6D1F30` CanPedStepOutCar, `0x6D2030` CanPedJumpOutCar. Автомобиль использует
оригинальную CAutomobile vtable. Никакая из целевых функций или этих конструкторов/
проверок движения не заменяется; инструкции защиты не пропускаются.

Host boundaries: task allocation `0x61A5A0`, reference register/cleanup
`0x571B70`/`0x571A00`, синтетические child GetTaskType/MakeAbortable/deletion,
CRT rand `0x821B1E`, speech `0x5EFFE0`, task-manager delivery `0x681AF0`.
Остальные hooks только наблюдают вход в реальные тела. Mission hook задаёт
синтетическое значение глобальной переменной перед реальным чтением; поддерживаются
разные ответы двух последовательных запросов. Прочие callbacks меняют vehicle/door
при allocation, child при cleanup/type query/speech и поля при register.

`tools/scream_in_car_mutations.json`: пойманы 8 из 8 компилируемых поломок:
копирование running state в clone; удаление child до cleanup vehicle; неправильный
restart остановленного таймера; строгий deadline вместо включённого; исключение RNG
512; step query до проверки отсутствия driver; возврат child после callback речи;
чтение vehicle до allocation. Случай callback речи добавлен после того, как первая
проверка мутаций обнаружила недостаточное покрытие; окончательный набор ловит ошибку.

## Потребитель и границы

Новые API пока вызываются тестом; production host вызовов нет. Потребитель уже
называет эту задачу в core: `ComputePedEnteredVehicleResponse` (`CarJack.cpp`) выдаёт
Kind::ScreamInCarThenLeave (708). Будущий host adapter — обработчики пассажиров в
`SaBootstrapCarJack.cpp` (два места с ComputePedEnteredVehicleResponse). Сейчас они
переводят ответ в существующую анимацию выхода/бегство, не запускают новый scheduler.
Этот PR не объявляет крик/таймер в игре работающими.

Не проверялись Unreal build, сцена, звук и performance. Полное выполнение детей
CarDrive/LeaveCarAndFlee/Wander, task manager, reference manager и task pool не
переносились. У детей проверяются запрос конструктора и протокол parent, а не каждый
байт внутреннего состояния. Wander backend проверен с pedType=4 (Standard), не со
всеми subclasses. Проверки движения исполняются на конечных синтетических профилях,
не на NaN/Inf. Поиск позиции через matrix проверен как вход фабрики; inline-position
backend не заявляется как новый перенос. При невалидном vehicle в успешном 706,
инвалидированных views или отсутствующем child продолжение не гарантируется:
оригинал тоже разыменовывает их. Fixture синтетическая, остаётся в build; game assets
или извлечённые таблицы не коммитятся.
