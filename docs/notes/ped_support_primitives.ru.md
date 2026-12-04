# Операции поддержки педов (issue #2)

Источник: Almamu/gtasa-pc-matching, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0:
`src/Game/Peds/PedType.cpp`, `PedIntelligence.cpp`,
`src/Game/Task/cover.cpp`, `src/Game/Control/gangwars.cpp`,
`src/Game/Clothes/clothes.cpp`. Проверено по GTA SA 1.0 US,
SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.
В карте matching `0x608AE0` назван CPedType constructor, в issue — CAcquaintance:
EXE обнуляет ровно пять слов отношений; переносит это zero initialization row.

## Перенесено

- `0x608AE0`, `0x608960`, `0x608970`, `0x608980`, `0x6089A0`:
  нулевая строка отношений, установка/чтение маски, очистка выбранных битов/строки.
  Пять типов, без изменения соседних строк. Существующий PedTypes делегирует
  чтение, установку и снятие битов этим операциям.
- `0x5FF990`, `0x5FF9D0`, `0x603480`: EntityScanner с 16 entity handles,
  closest, timer start 0 и period 16. Clear очищает ссылки в порядке массива,
  затем closest; timer не меняется. Destructor вызывает тот же Clear.
- `0x698E70`, `0x698EB0`, `0x698EF0`: проверка места, резервирование и снятие
  обоих слотов укрытия. Нативная странность сохранена: vehicle (type 2) допускает
  ещё педа при пустом первом ИЛИ занятом втором слоте. Reserve прекращается при
  первом совпадении или свободном слоте, поэтому может создать дубликат, если
  этот пед уже во втором, а первый свободен. Release удаляет оба совпадения.
- `0x4439D0`, `0x443A20`: поиск загруженной модели выбранной группы банды.
  Загружено означает state == 1, не любое ненулевое значение. Pick сначала
  увеличивает общий cursor, затем проверяет модель; при полном неуспехе сохраняет
  последнюю проверенную модель и cursor, пустая группа не меняет ни один output.
  Native patch перехода в `0x40A12F` исполняется oracle без обхода.
- `0x5A8120`: выбор fat/muscular через существующий GetPlayerMotionGroupToLoad,
  поиск блоков через AnimManager, request с flags 0x12 и освобождение второго
  блока. В обычной группе сначала освобождается muscular, затем fat.
  Отсутствующий блок имеет индекс -1; model = index + 25575, как в EXE.

## Доказательство

`prepare_ped_support_primitives_oracle.py` + `ped_support_primitives_comparison.cpp`:
1024 случая: 256 отношений, 256 укрытий, 128 scanner lifecycle, 256 gang selection,
128 motion requests. Проверяются точные результаты, соседние поля, порядок и
аргументы reference callbacks, количество оставшихся нативных ссылок, сохранение
таймеров, повторный Clear, успех/неуспех поиска, пустые группы, разные layout/names
анимационных блоков и порог 500. Размеры групп 0..21, все streaming states 0..3.

Нативные RegisterReference (0x571B70) и CleanUpOldReference (0x571A00) работают
с синтетическим пулом; hooks только наблюдают вызовы, не заменяют их.
Для motion исполняются GetPlayerMotionGroupToLoad (0x5A7FB0), GetStatValue
(0x558E40) и поиск блоков (0x4D3990/0x4D3940). Заменены только streaming
RequestModel (0x4087E0), SetModelIsDeletable (0x409C10) и CRT stricmp (0x8229B6).
Последний в этой среде обращается к отсутствующему ntdll locale import;
замена сравнивает ASCII без учёта регистра. Windows locale и не-ASCII не доказаны.
Instructions защиты не пропускаются. Ожидаемые результаты берутся из EXE.

Мутации в `tools/ped_support_primitives_mutations.json`: неверная vehicle occupancy,
поиск с текущего индекса, потеря closest reference cleanup, потеря priority flag,
очистка лишних битов отношения. 5 из 5 корректно компилируемых мутаций пойманы (56, 507, 285, 52 и 30
расхождений соответственно). Полный CTest — в PR.

## Потребители и границы

Новые методы отношений вызываются существующим PedTypes, используемым host
в загрузке ped.dat: `SaBootstrapPedReactions.cpp` → PedTypeTable.Initialise →
LoadPedData → SetAcquaintances. Остальные row methods пока достигаются core API
и тестами. Это разделение
существующей логики, а не новая реакция педа. Остальные новые API пока не подключены:
будущие потребители — `SaBootstrapGangWars.cpp` для streamed gang selection,
`SaClothesContent.cpp` для streaming анимаций, сканирование и выбор укрытия
в `SaBootstrapPedReactions.cpp`/`SaBootstrapPedCombat.cpp`. PR не добавляет host wiring.

Handles вместо x86 pointers, стабильные reference fields и явные services следуют
ADR 0202; новый контракт/ADR не нужен. Scanner нельзя копировать/перемещать,
registry и referenced entities живут дольше регистрации, callbacks не бросают.
Host наполняет scanner и регистрирует ссылки; Clear/destructor только снимают их.
Cover occupancy должен оставаться по стабильному адресу до снятия регистраций.
Перенос не воспроизводит native layout/vtable, group tables получает явно.
Валидные kind — 0..4, model IDs должны индексировать loadStates, cursor —
-1..INT32_MAX-1. Повреждённые индексы/пулы, исчерпание native reference pool,
изменение population таблиц во время вызова и нечисловые stats не проверены.
Unreal, scenarios, visuals и performance не проверялись. Исходная установка
не изменялась; ни game data, ни fixture не включаются в Git.
