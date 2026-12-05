# Удар лежащего ped и закрытие двери изнутри

## Источники и функции

Первым прочитан gtasa-pc-matching `b9840f3f9d4783aeb12f178732f70dabe4159495`
(GPL-3.0), `src/Game/Task/TaskAttack.{cpp,h}` и `TaskCarAccessories.{cpp,h}`.
Затем проверены инструкции собственного `gta_sa.exe` 1.0 US (полный SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059` проверяет
ExeOracle), прочитан gta-reversed `7beed6d04dc4a113dcce06e096c1d432882896de`.
В нём BeKickedOnGround ещё вызывает исходный exe, а close-door имеет два неверных
поведения: immediate abort возвращает true и destructor ставит delete callback.
Matching и exe требуют соответственно **false** и **finish callback**.
Порядок источников — ADR 0181/0174; core/host и services — существующий ADR 0001.

Перенесены все 13 функций issue #179:

- BeKickedOnGround: `0x61FC40 GetTaskType` (1007), `0x61FCC0 MakeAbortable`,
  `0x61FD10 FinishAnimBeKickedOnGroundCB`, `0x61FD20 StartAnim`, `0x61FE00 ProcessPed`,
  `0x623120 Clone`.
- CarCloseDoorFromInside: `0x646300 Constructor`, `0x646370 GetTaskType` (805),
  `0x646380 Destructor`, `0x646410 ComputeAnimID`, `0x649AF0 Clone`,
  `0x64AF50 MakeAbortable`, `0x64D9A0 ProcessPed`.
- Необходимые зависимости: `0x61FC50` destructor удара (blend delta -4 и замена
  callback), `0x64AFB0` StartAnim двери и `0x646490` finish callback двери.

Urgent/immediate abort удара снимает callback и связь с association; другие
приоритеты только ставят blend-auto-remove и -4, сохраняя finish callback.
CLocalisation::KickingWhenDown (`0x56D270`) в данном US exe всегда true: здесь
нет искусственного переключателя региона. Start выбирает HIT_FLOOR (36) либо
HIT_FLOOR_FRONT (39) по flag 0x800 на clump, время 0, Playing установлен,
FinishAutoRemove снят. Process возвращает false на кадре запуска.

Immediate abort двери выставляет -1000 и принудительный последний door-step,
но всё равно возвращает false. Process проверяет finished/vehicle, затем special
flag «не закрывать», и только после него arrested (63) при отсутствии association.
Callback завершения вызывает дверь с null ped, временем 1, выставляет -1000,
очищает указатель association и отмечает finished.

## Состояние, потребитель и lifetime

`PedTaskAnimations.h/.cpp` — обычные task states и функции, без scheduler/registry.
Vehicle/parent/line-up представлены optional uint32 handles, association заимствована
у clump. Reference/typed allocation services повторяют паттерн WaitPedOutCar.
Clone создаёт свежее состояние без parent/animation/completion; line-up двери
заимствован и передаётся дальше, а не копируется и не удаляется.

Callback-bound task, таблица групп и захваченный service context должны жить
дольше association либо running callback должен быть снят Destroy перед teardown.
Оба Destroy helper проверены против native destructor. Completion очищает task
pointer; удалением association после этого владеет clump. Нельзя перемещать живое
callback-bound состояние или освобождать context только потому, что task finished.

Точный production-потребитель новой части ComputeAnimID — `SaBootstrapVehicle.cpp`:
старый CloseDoor front-door путь теперь получает anim из CloseDoorInsideAnimId.
Сохранены те же две ветки 8/10 и результат 368/367; rear-door wiring не добавлялся.
Остальные новые task API пока только core. Будущий потребитель удара — обработчик
PedDamage/PedFall/reactions, двери — существующий CloseDoor state host.
Наличие broad CarEnterExit вызовов не доказывает полноценный новый task lifecycle.
Unreal compilation/runtime этой заменой не проверялись.

ComputeAnimID сохраняет caller-seeded anim для неизвестной двери и поддерживает
alias group/anim выходов. Для остальных door-task методов требуются двери 8..11:
у native локальный anim при другой двери не инициализирован. После просмотра
реального `0x6D56C0 CVehicle::ProcessOpenDoor` исправлена старая ошибочная ссылка
`0x6DF3F0` в CarEnterExit.h; вычисления старой геометрии не менялись.

## Oracle, измеренная ширина и границы

Общие ExeOracle/OracleFixture.h и `# sa-feature` scaffold созданы new_oracle.py.
Подменены только CTask allocator, создание animation resource BlendAnimation и
renderer hierarchy lookup. Исполняются настоящие SetCurrentTime/SetFinishCallback,
clump query, RegisterReference/CleanUpOldReference, GetGroup, localisation,
RpHAnimIDGetIndex (`0x7C51A0`), GetMatrixArray и RwV3dTransformPoints (`0x7EDD90`).
Synthetic RW dispatch ведёт на исходный SSE routine `0x80D070`, а не math stub;
в hierarchy одна head bone с identity matrix и translation (1,2,3).
Вычисленная head position native не используется; core передаёт этот renderer
query service и также не использует результат.

Реальный automobile vtable вызывает `0x6D56C0 ProcessOpenDoor`, затем настоящий
`IsDoorMissing` на damage status 4. Это доказывает порядок/аргументы dispatch,
**не** обычные door-angle dynamics, audio и model-node обновление.
Сравниваются flags, float bits (-0/qNaN включены в копируемые поля), callback
kind/context, task fields, clone/ref lifecycle, приоритеты, arrested, special flags,
selection четырёх дверей и seeded/alias ComputeAnimID. R-траектории вызывают
сохранённый native callback после Start и следующий Process.

Первоначальная resource fixture ошибочно писала anim id по +0x28: 41 расхождение
аргументов двери исчезло после исправления setup по инструкциям +0x2C.
Затем отдельный width probe нашёл **6 настоящих core расхождений**: поле portable
association — int, но native `0x64DA3A/0x64DA6A` читает signed word через MOVSX.
В task consumer добавлено int16 narrowing, без изменения глобального animation API.
Permanent W cases включают raw 65535/65536/65903/131071 → -1/0/367/-1; raw65903
проверяет также смену выбранной группы 12→25. Полный int16 диапазон, включая
32767/-32768, не заявлен доказанным: проба 32767 ушла в неподготовленную CRT/TLS
ветку native pow. Fixture не расширялась CRT framework и не подменяет этот math.

Финальный набор: 4552 cases (K1344, C2240, G960, R2, W6), 0 mismatches.
Пять компилируемых мутаций пойманы (128/160/281/64/225): stale clone completion;
сброс finish callback при неurgent abort; потеря Playing; неверный true-return
immediate close abort; ped вместо null в callback двери. Исходник восстановлен.
На исходном base `81116452` core, DLL-interface и все headless targets собраны;
полный ctest: 396 passed, 4 skipped, 0 failed из 400, 134.64 s. Пропущены
timecycle, plane, stencil_shadows и occlusion executable comparisons.
Перед PR main обновил CMake и добавил WorldSlod. На чистой рабочей ветке
слиты 8 коммитов до `29894e0e`, без конфликтов и без изменения кода этой задачи.
Повторные configure, core/DLL/all-target build и полный ctest прошли:
397 passed, 4 skipped, 0 failed из 401, 86.86 s; добавленный world_slod_behavior
также passed. Пропущены те же четыре content-зависимых сравнения.
Собственный ground_kick_close_door остаётся 4552 cases / 0 mismatches.
Мутации отменены до общих проверок; исходник при слиянии не менялся, поэтому
мутационный набор повторно не запускался. Build/test shell устанавливает
GIT_CONFIG_COUNT=0 только для процесса, глобальные настройки не менялись.
Unreal, runtime, performance и визуальные проверки не выполнялись; converted
content проверки намеренно выключены quick configuration.
