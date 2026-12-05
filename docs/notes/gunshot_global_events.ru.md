# Global events, gunshot и knocked-over-by-car (#131)

## Источники и адреса

Первым прочитан `Almamu/gtasa-pc-matching` (GPL-3.0), revision
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Event/Events.{cpp,h}`, `EventGroup.cpp`, `src/Game/Maths/Vector.cpp`.
Затем проверены инструкции собственного `gta_sa.exe` 1.0 US (SHA-256 из AGENTS.md).
Дополнительно прочитаны headers `gta-reversed`, revision
`7beed6d04dc4a113dcce06e096c1d432882896de`,
`source/game_sa/Events/EventGotKnockedOverByCar.h`, `EventGunShotWhizzedBy.h`.

Перенесены все 13 entry points issue:

- `0x4AB8A0` GlobalGroup::AddEventsToGroup;
- `0x4AB9C0` AddEventsToPed;
- `0x4B1BD0` KnockedOver::GetEventType (43), `0x4B1BE0` GetLifeTime (0),
  `0x4B1BF0` GetLocalSoundLevel (55), `0x4B1C00` GetEventPriority (37),
  `0x4B1CA0` GetSourceEntity (водитель машины);
- `0x4B7960` KnockedOver::CloneEditable;
- `0x4AC610` GunShot constructor, `0x4AC810` IsCriminalEvent,
  `0x4B6B20` CloneEditable;
- `0x4B1FD0` WhizzedBy constructor, `0x4B5120` AffectsPed.

Зависимости: `0x4B1B60` KnockedOver constructor, `0x4AC450` editable base,
`0x420ED0` full editable Clone, `0x4B7AC0` WhizzedBy::CloneEditable,
`0x4AC720` GunShot destructor, `0x4B2070` WhizzedBy destructor,
`0x4B1C10` KnockedOver destructor, `0x59C910` CVector::Normalise.
World boundaries: `0x571B70` register reference, `0x571A00` cleanup,
`0x4B5570` event allocation, `0x4B5630` delete, `0x5F7470` group queue,
`0x4AB420` ped queue. Native scalar deleting destructors с inline CPool::Delete
также исполняются на синтетическом пуле.

## Поведение и точность

Конструкторы сбрасывают accumulatedTime/persistent, ставят witnessed=true,
response task=200 и facial task=-1. Ссылка хранится в стабильном host handle,
регистрируется после заполнения полей. WhizzedBy регистрирует ссылку ещё как
GunShot во время base constructor; type становится WhizzedBy после него.
При destruction reference cleanup также происходит в base GunShot phase.

CloneEditable вызывает новый constructor, не копирует editable response.
Full Clone дополнительно копирует только response task, facial task и witnessed;
accumulatedTime/persistent остаются сброшенными. Allocation failure CloneEditable
даёт null без регистрации ссылки. Full Clone требует успешной allocation —
native 0x420ED0 разыменовывает null, это поведение OOM не воспроизводится как
успешный результат. Destroy вызывается один раз перед освобождением; handle
может быть обнулён host registry при исчезновении entity. Типовой контракт — ADR 0202.
Поля origin/target/silent имеют смысл для GunShot/WhizzedBy, не для KnockedOver.

KnockedOver хранит reference на автомобиль, но GetSourceEntity каждый раз
возвращает текущего водителя, не автомобиль. Gunshot criminal event — только
ненулевой source с entity type PED (3) и ped type 0 либо 1; отрицательные типы
не считаются player.

WhizzedBy не действует на player и DIE/DEAD. Направление нормализуется в 3D;
нулевой вектор получает x=1, с сохранением y/z signed zero. Dot product идёт
в порядке (Z+Y)+X. Требуется t>0, без ограничения длиной исходного отрезка.
После проекции в distance остаются только X/Y; строго distance squared < 4
(порог 2 по адресу 0x8A6264), равенство не проходит. Y addition сохраняется
во float перед вычитанием, X остаётся на x87 stack.

Используется существующий `pedphys::Round24` из PedPhysicsInternal.h: мантисса
24 бита с расширенной экспонентой до реального float store. Это сохраняет
поведение очень малых/больших компонент, где преждевременный float square
underflow/overflow меняет Normalise. Порядок операций соответствует инструкциям,
включая места float stores. Новых игровых отклонений и ADR нет.

Global delivery делает Clone -> enqueue -> destruction каждого clone.
В ped queue передаётся false. Счётчик перечитывается после callbacks: изменение
count во время доставки влияет на текущий обход. Source events не уничтожаются.
Core API принимает generic event handles; host dispatches конкретные event types.
Для включённых в эту задачу классов core предоставляет настоящие typed clones.

## Consumer и ограничения

`python tools/core_host_usage.py GunshotGlobalEvents`: 0 host/core callers.
Это новые core API, пока не законченная игровая механика. Возможное подключение:
`SaBootstrapPedReactions.cpp` / `SaBootstrapAmbientPeds.cpp` для global event
queues и whizzed-by реакции; `SaBootstrapCarHitsPed.cpp` для knocked-over payload.
Существующие PedFall/PedReactions используются host, но новые functions туда
пока не подключены. Доставка в реальные очереди, принятие event и поведение
групп после enqueue не проверены. Event registry, allocation и queue services
требуют host integration. Unreal не собирался, игра не запускалась,
производительность не измерялась.

## Проверка

`tools/prepare_gunshot_global_events_oracle.py`,
`tests/gunshot_global_events_comparison.cpp`, `SA_GUNSHOT_GLOBAL_EVENTS_EXE`:
4373 случая, 0 расхождений: 36 lifecycle/clone, 70 criminal classification,
4 knocked-over properties/source, 2000 Normalise (бит в бит), 2245 whizzed-by
predicates, 18 global deliveries с изменением count.

Для delivery исполняются настоящие virtual Clone/CloneEditable/constructors и
scalar deleting destructors. Native pool free bookkeeping исполняется на
синтетическом пуле с правильным stride 68; free-bit write только трассируется.
После выравнивания synthetic pool получен побитово тот же fixture payload.
Математика, base response copying и destructors не подменены. Host services —
reference ownership, allocation и очереди. Никакого converted content не нужно.

`tools/gunshot_global_events_mutations.json`: пойманы 8/8 ошибок, все варианты
компилировались, исходники восстановлены: преждевременный float square,
перестановка суммирования Normalise, inclusive threshold, копирование старых
persistent/time, snapshot count до loop, destruction до enqueue, vehicle вместо
водителя и signed pedType<2 вместо точной проверки 0/1.

Полная Release-сборка и DLL-interface compilation прошли.
Общий CTest: 483 passed, 0 failed, 0 skipped, 44.62 s. Остальные headless tests
использовали существующий локальный content; новый oracle content не читает.
