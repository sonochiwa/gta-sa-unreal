# LeaveBoat: lifecycle и CarSetPedOut

Перенесены все восемь адресов issue #315 в `LeaveBoat.h/.cpp`:
`0x63BB60` конструктор, `0x63BBC0 GetTaskType`, `0x63BBD0` деструктор,
`0x63BC30 CreateNextSubTask`, `0x63BC40 ControlSubTask`, `0x63BC50 CreateSubTask`,
`0x63DA60 Clone`, `0x642270 CreateFirstSubTask`.

Первым прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskCar.cpp/.h`, ревизия
`b9840f3f9d4783aeb12f178732f70dabe4159495`, GPL-3.0. Также прочитан gta-reversed
(`7beed6d04dc4a113dcce06e096c1d432882896de`). Все целевые инструкции проверены по
собственной GTA SA 1.0 US, SHA-256 `237dcd1b…e0e059`; EXE остаётся эталоном.

## Поведение и контракт

В core находятся handles parent/child/vehicle и 32-битная delay. Handle 0 — отсутствие.
Конструктор обнуляет parent/child и записывает vehicle/delay до регистрации ссылки.
Деструктор сначала снимает vehicle reference, затем удаляет текущего child и обнуляет
его; сам vehicle и delay не обнуляются. Callback cleanup может заменить child,
которого затем нужно удалить. Parent allocation освобождается отдельно.

Тип задачи — 716. Next всегда возвращает 0; Control возвращает текущего child.
CreateSubTask принимает только 816 (CarSetPedOut), выделяет память, затем читает
актуальный vehicle и вызывает child constructor с door=0, switchOffEngine=true.
Неизвестный тип и allocation failure возвращают 0. First вызывает именно эту фабрику.
Результат фабрики не присваивается state.child: присваивание выполняет scheduler.

Clone выделяет новый parent до чтения source vehicle/delay, затем вызывает свежий
конструктор: parent/child оригинала не копируются. При allocation failure clone
не инициализируется. Storage clone должен отличаться от source и оставаться доступным
на время callbacks. Delay хранится и клонируется целиком, не запускает ожидание:
в этих методах оригинала таймера нет. Handles и ресурсы принадлежат host;
конструктор child, reference manager, pool и scheduler предоставляются сервисами.
Стабильные world-owned views/handles и callbacks соответствуют существующему
ADR 0202 (`0202-ik-look-at-services.ru.md`); нового решения или намеренных отклонений нет.

## Доказательство

`tools/prepare_leave_boat_oracle.py` + `tests/leave_boat_comparison.cpp`:
2048 синтетических случаев (по 256 на каждый метод), 0 расхождений.
Проверены null/разные vehicle и child, все комбинации allocation failure и изменений
state при allocation/register/cleanup, signed delay с границами int32, неизвестные
типы factory. Сравниваются все semantic поля parent/clone, return handles, порядок
allocation/reference/deletion, а для созданного CarSetPedOut — parent, vehicle,
door и шесть инициализированных байтов флагов/счётчиков.

Кроме целевых тел реально исполняются complex base constructor/destructor
`0x61A3B0`/`0x61A3D0`, CarSetPedOut constructor `0x6478B0` (переход `0x401D02`)
и simple base constructor `0x61A390`. У child реально выполняются запись параметров,
инициализация switchOffEngine и остальных пяти байтов, регистрация reference.
Заменены только task allocation `0x61A5A0`, reference register/cleanup
`0x571B70`/`0x571A00` и synthetic child deleting virtual. Ни одна целевая функция
или child constructor не заменяется; инструкции защиты не пропускаются.
Layout/offsets существуют только в oracle, в portable state их нет.

`tools/leave_boat_mutations.json`: пойманы 6 из 6 компилируемых поломок:
копирование parent/child в clone (155 расхождений), удаление child до cleanup (523),
чтение vehicle до allocation (298), сужение delay до int16 (81), выключение
switchOffEngine (158), First создаёт тип 815 вместо 816 (1104).

## Потребитель и границы

Новые API вызываются тестом; production host вызовов нет. Будущий потребитель —
boat exit/task dispatch рядом с логикой выхода пассажиров/водителя в
`SaBootstrapCarJack.cpp` и состоянием транспортного средства. Существующий host
ещё не запускает этот lifecycle и не получает новый CarSetPedOut backend через PR.

Не проверялись Unreal build, сцена, анимации, работа двигателя и performance.
Полное выполнение CarSetPedOut::ProcessPed, task manager, native reference manager
и task pool не переносились. Constructor fields проверяются как результат запроса
parent к тестовому backend; это не заявление о новом полном переносе child task.
Не сравниваются vtable/padding, не моделируется исчезновение объектов в callbacks.
Game assets и извлечённые таблицы не копируются; fixture остаётся в build.
