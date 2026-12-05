# Ожидание подкрепления

Issue #333. Основной источник: Almamu/gtasa-pc-matching (GPL-3.0),
`src/Game/Task/TaskThreatResponse.{cpp,h}`, `TaskTimer.h`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`.
Дополнительно прочитан gta-reversed `TaskComplexWaitForBackup.{cpp,h}`,
ревизия `7beed6d04dc4a113dcce06e096c1d432882896de`.
Порядок обращений и ветвления проверены по инструкциям собственной 1.0 US:
SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Перенесённое поведение

- `0x697290` constructor обнуляет parent/subtask и timer, сохраняет дистанцию,
  aggressor и backup. Регистрирует сначала aggressor, потом backup; callback
  первого обращения может обнулить вторую ссылку. Порядок соответствует exe
  и matching, а не порядку SafeRegisterRef в gta-reversed.
- `0x697320` GetTaskType возвращает 602. `0x6973A0` ControlSubTask возвращает
  существующий subtask, не проверяя расстояние, оружие или таймер.
- `0x697330` destructor снимает ссылки в том же порядке и вызывает base
  destructor `0x61A3D0`: удаляет child и затем обнуляет subtask.
- `0x697740` Clone выделяет новую задачу и повторяет constructor по текущим
  aggressor/backup/distance. Parent, child и работающий timer не копируются;
  при отказе выделения возвращается null.
- `0x6980C0` First ставит start=now, duration=20000, active=true. Флаг stopped
  сохраняется, даже если исходный task был остановлен. Создаётся pause.
- `0x6973B0` CreateSubTask поддерживает pause (202), leave car (704), heading
  (902) и gun control (1020); finished (1302) и неизвестный тип дают null.
  Pause=0 без машины или inVehicle, иначе один исходный rand и диапазон
  [1000,2000). Выход: дверь=0, delay=0, sensible=true, force=false.
  Heading использует позицию aggressor минус actor, существующие
  GetRadianAngleBetweenPoints/LimitRadianAngle. AimingRotation меняется
  **до** выделения child и сохраняется при отказе. Rate/tolerance читаются
  после выделения; так же после него читаются vehicle и gun target.
  Gun control получает target=aggressor, нулевые target/move vectors,
  firingTask=1, burstLength=100, duration=2000.
- `0x697F10` Next после pause выбирает leave car только при наличии машины
  и inVehicle, иначе heading. После leave — heading. После heading — gun
  только для fireType=1 активного оружия при skill=1, иначе finished.
  После gun — finished при пропавшем/dead backup или истёкшем timer;
  иначе сравнивается горизонтальная дистанция. Строгое distanceSquared <
  waitDistanceSquared завершает задачу, **равенство и большая дистанция**
  снова дают heading. Это подтверждает matching; выражение <= с обратным
  результатом в прочитанном gta-reversed не используется.

Alive — проверка state !=54 && state !=55 (`0x5E0170`), а не health.
Task timer (`0x420E30`, исходное тело `0x156D5D0`) не истекает, пока inactive.
Если active/stopped, проверка ставит start=now и stopped=false, затем проверяет
unsigned now >= uint32(start+duration). Замена на now-start меняет поведение
на границе переполнения. При отсутствующем/dead backup timer не затрагивается.

## Границы host

World-owned state, фиксированные handles и services следуют ADR 0202.
Новые callbacks отвечают за регистрацию ссылок, lifetime child, выделение
и constructor adapter. Позиции, ped state, active weapon fire type и globals
передаются явно; core не обращается к native offsets или original pointers.
Reference callbacks могут очистить обе ссылки; их storage должна оставаться
стабильной. Heading требует существующего aggressor. Child initializer должен
исполнить полный constructor выбранного backend task, включая его reference
registration. Удаление child должно выполнить его полный destructor.

Новый task пока используется только тестами. Будущий host consumer —
`SaBootstrapPedCombat.cpp` вместе с dispatcher в `SaBootstrapPedReactions.cpp`:
он должен дать cop/backup handles, weapon data, world positions и адаптеры
pause/leave/heading/gun. Отдельные существующие heading, leave и gun mechanics
не означают, что ожидание подкрепления уже подключено к игре.

## Oracle

`prepare_wait_for_backup_oracle.py` + `wait_for_backup_comparison.cpp`:
2560 случаев, 0 расхождений. 256 lifecycle sequences включают constructor,
GetTaskType, Control, Clone, destruction clone/original, сброс ссылок callback-ами,
отказ allocation и ненулевые parent/child/timer перед clone.
Ещё 2304 случая: по 768 прямых CreateSubTask, First и Next; каждый из шести
Next input types проверяется 128 раз. Сравниваются все значимые поля task,
aiming rotation, RNG state, используемые globals, результат factory и полный
упорядоченный callback trace со снимками состояния в момент обращения.

Есть axis/zero heading, placement/matrix позиции, разные fire types,
backup state=0/53/54/55/56/-1, отсутствующий backup, горизонтальная и вертикальная
дистанция, точное равенство и соседний float, отрицательная waitDistance,
inactive/stopped timers, нулевая duration, deadline equality/wrap, отказ child
allocation и изменение target/vehicle/rate/tolerance в allocation callback.

Все восемь тел исполняются в Unicorn. Также исполняются настоящие child
constructors `0x48E750` pause (protected body `0x1562630`), `0x63B8C0` leave,
`0x667E20` heading, `0x61F3F0` gun, base `0x61A3B0`/`0x61A390`/`0x61A3D0`,
`0x407180` random range, `0x53CBE0`/`0x53CB50` heading math,
`0x743C60` weapon-info lookup на synthetic record, `0x5E0170` IsAlive,
`0x420E30` timer и `0x40FE00`/`0x406DA0` vector math. Constructor entry hooks
только записывают аргументы: исходные тела не подменены. Защитные переходы
выполняются без пропуска инструкций.

Обслуживаются только allocator `0x61A5A0`, reference ownership
`0x571B70`/`0x571A00`, synthetic child virtual type/deletion и CRT rand
`0x821B1E` с исходным LCG. Тип текущей host подзадачи — вход для Next,
а удаление backend child — обязанность его владельца. Тестовые positions,
weapon record и labels синтетические; оригинальные таблицы не извлекаются.

Восемь compiling mutations в `tools/wait_for_backup_mutations.json` пойманы:
порядок регистрации ссылок, clone всего running state, лишний RNG вне машины,
потеря heading при allocation failure, 3D вместо 2D, нестрогая граница distance,
elapsed subtraction вместо deadline и отсутствие restart stopped timer.
Результаты полной сборки/ctest и счётчики приведены в PR.

## Не проверено

Нет подключения нового task к production host, Unreal build, сцены игры или
performance proof. Векторы/heading проверены на конечных мировых координатах;
NaN/Inf и диапазоны с overflow float квадратов не заявляются. Не проверены
внутреннее исполнение дочерних tasks, полный allocator/reference manager,
изменяющий gameplay virtual GetTaskType, некорректные handles и storage,
инвалидируемая callback-ом. Новых намеренных отклонений от алгоритма нет.
Fixtures находятся только в игнорируемом build.
