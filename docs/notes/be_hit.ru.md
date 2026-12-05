# CTaskSimpleBeHit (#335)

## Источник и перенос

Приватная `jumptask::BeHit` наследует существующую `Simple` и работает с настоящей
`AnimBlendAssociation`. Перенесены все восемь функций задачи:

| Адрес GTA SA 1.0 US | Функция |
| --- | --- |
| `0x620780` | Конструктор: регистрация атакующего, начальные поля |
| `0x620800` | GetTaskType: 1008 (`0x3F0`) |
| `0x620810` | Деструктор: fade -4, default finish callback, затем cleanup ссылки |
| `0x620890` | MakeAbortable |
| `0x620900` | FinishAnimBeHitCB |
| `0x620910` | StartAnim |
| `0x620A20` | ProcessPed |
| `0x623290` | Clone |

Основной исходник: Almamu/gtasa-pc-matching, GPL-3.0, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskAttack.cpp` и `.h`. Исполняемая спецификация — EXE 1.0 US
с SHA-256 `237dcd1b…e0e059`; порядок, ширины и константы прочитаны в дизассемблере.

Для фронтального удара комбо атакующего используется при signed byte combo >= 4
и signed byte move <= 2; отрицательные move также проходят проверку оригинала.
Иначе chest выбирает front, направления 1/2/3 — left/back/right, оставшиеся
направления — walk при power > 5 и front в остальных случаях. Выбранные ранее
animId/group не вычисляются заново. Новый blend имеет скорость смешивания 8
и сбрасывается на время 0. Для animAdded выполняется поиск по animId;
отсутствие ассоциации завершает задачу.

Clone переносит animId, group и animAdded, но не finished, parent или anim pointer.
Ссылка на атакующего регистрируется заново. Native Clone после отказа allocation
всё равно разыменовывает null; порт требует успешного выделения, обычный
`make_unique` при отказе бросает исключение, не имитирует безопасный null-result.

Urgent/immediate принимаются только без event или при event priority >= 62:
callback сбрасывается, anim pointer обнуляется, finished устанавливается.
Прочие приоритеты возвращают false; остановленная анимация получает флаг
blend auto remove и delta -4. Finish callback обнуляет anim pointer и завершает
задачу. Как в EXE, callback должен вызываться по контракту жизненного цикла
ассоциации, пока его task data живы; это не многократное уведомление после удаления.

ProcessPed при direction=0 поворачивает неигрового педа к живому атакующему.
Вычитания имеют PC=24, но без промежуточного float store, затем выполняется
FPATAN `atan2(-x,y)`. Ядро повторяет их через существующий `pedphys::Round24`.
`ped.aimingRotation` зеркалируется в `player.aimingRotation`, как в других
задачах этой иерархии. Перед первой анимацией воспроизводится pain low (345);
для gang2 (pedType 8), атакованного игроком, сначала disable/enable speech и
контекст 16 с delay 1000, с fallback к pain low при отрицательном **int16** Say.
Установленный StartAnim флаг finished возвращается только на следующем ProcessPed.

## Граница сервисов и потребитель

Использован существующий ADR 0202: стабильный `uint32_t` handle, 0=null,
регистрация его адреса, независимые ссылки клонов. Копирование и перемещение
задачи запрещены; сервисы и ассоциации живут дольше задачи. Native offsets
используются только в Python oracle. Fighting предоставляет состояние настоящей
fight-задачи или nullopt, ComboGroups — данные групп с индексом combo-4.
Проверки combo/move, выбор анимации, речи и последовательность вызовов остаются
в ядре. Blend обязан вернуть живую ассоциацию, как требует native вызывающий код.

Прямого нового вызова из игры нет. Существующий `PedIntelligence::RespondToDamage`
в `PedFallEvents.cpp` уже выделяет ветку melee hit reaction, но пока оставляет её
анимацию host-коду. Следующее подключение — создание BeHit в этой ветке и адаптеры
через `SaBootstrapPedReactions.cpp`/`SaBootstrapBodies.cpp` для entity lookup,
fight state, анимаций и речи. Здесь перенесена задача ядра; видимая игровая реакция
не объявляется завершённой. Нового архитектурного решения и ADR нет.

## Исполняемая проверка

`tools/new_oracle.py` создал модуль `cmake/BeHit.cmake`, генератор
`tools/prepare_be_hit_oracle.py` и тест `tests/be_hit_comparison.cpp`.
Они используют `ExeOracle` и `OracleFixture.h`, fixture остаётся в build.

**768 сценариев, 0 расхождений**: оба состояния атакующего, его исчезновение
до обработки или после клонирования, разные зоны/направления/power около 5,
combo/move на signed-byte границах, отсутствие/неверный тип fight task,
предвыбранные ID/group, поиск существующей или отсутствующей ассоциации,
player/NPC/gang2, положительный/отрицательный low int16 речи, finished на входе,
обычный и matrix placement, совпадающие/случайные/малые/большие позиции,
прерывания на 61/62/65, finish callback, деструктор и ordered service trace.
Проверяются все инициализируемые поля task и clone, регистрация/cleanup,
anim delta/time/flags/callback type/function/data, desired heading и результаты вызовов.

В EXE без подмены исполняются:

- цепочки ссылок `0x571B70` / `0x571A00` / `0x571A40`;
- GetTaskFighting `0x600F30`, GetTaskSecondary `0x681810`, native type getter;
- IsPlayer `0x5DF8F0`, FPATAN, сравнения полей и чтение синтетической combo table;
- поиск ассоциации `0x4D68B0`, SetCurrentTime `0x4CEA80`,
  UncompressAnimation `0x4D41C0` на пустой uncompressed иерархии,
  SetFinishCallback `0x4CEBE0`, native finish callback;
- getters приоритетов InAir/InWater/Damage (`0x4B0CF0`, `0x4B13B0`, `0x4AD950`).

Подменены только allocation `0x61A5A0`, presentation blend `0x4D4610`,
audio output DisableSpeech/EnableSpeech/Say (`0x5EFF60`, `0x5EFF70`, `0x5EFFE0`).
Hooks на reference routines и animation lookup только наблюдают вызовы.
Аудиобэкенд, реальный animation blend и данные клипов этим oracle не доказываются.

Все **6 из 6 компилируемых мутаций** обнаружены:

| Ошибка | Расхождений |
| --- | ---: |
| Unsigned вместо signed fight move | 20 |
| Отклонить событие с priority ровно 62 | 457 |
| Не перенести animAdded в Clone | 751 |
| Не сбросить время после blend | 964 |
| Оставить anim pointer после finish callback | 294 |
| Переставить операнды FPATAN | 23 |

После мутаций исходник восстановлен и пересобран.

## Не проверено

Unreal не собирался, игра не запускалась, host wiring не добавлялся.
Реальные ресурсы анимаций, speech backend, pose и полное выполнение scheduler
не сравнивались. Позиции в сценариях конечны; NaN/Inf и allocation failure
не инъецировались. Данные игры и converted content не изменялись.

Финальная проверка Release: сборка 22,03 с; полный CTest — 395 тестов,
387 passed / 0 failed / 8 skipped за 29,16 с. Пропущены сравнения timecycle,
plane, stencil_shadows, stats, fx, occlusion, vehicle_fx, weapon_fx из-за
отсутствующих локальных данных. `public_audit.py --tree --summary`: 0 findings.
