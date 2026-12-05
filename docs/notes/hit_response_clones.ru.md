# Реакция на удар и свежие клоны воды/прыжка

Задача #12. Добавлена приватная `HitResponse` в существующей иерархии `Complex` и методы
Clone существующих `ComplexInWater`/`ComplexJump`. Новых production-вызовов нет. Вода и
прыжок уже используются host через PedIntelligence/PedJump; новые Clone пока достигаются
только тестами. Будущий потребитель HitResponse — диспетчер реакций на удар в
`Source/SaUnreal/Private/SaBootstrapPedReactions.cpp`.

## Источник и адреса

Адаптировано из [Almamu/gtasa-pc-matching](https://github.com/Almamu/gtasa-pc-matching),
`src/Game/Task/TaskBasic.cpp/.h`, `TaskAnims.h`, `TaskJumpFall.h`, ревизия
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`, GPL-3.0. Сверено с инструкциями
`gta_sa.exe` 1.0 US, SHA-256 `237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

| Адрес | Перенос |
| --- | --- |
| `0x631D70` HitResponse Constructor | Сторона удара int32, свежая Complex |
| `0x631D90` GetTaskType | 230 |
| `0x631DA0` Destructor | Уничтожение принадлежащей sub через базовый Complex |
| `0x631DB0` CreateNextSubTask | Null |
| `0x631DC0` ControlSubTask | Сохранение имеющейся sub |
| `0x6350D0` InWater Constructor | Свежая Complex |
| `0x6350F0` GetTaskType | Существующий InWater id 268 |
| `0x635100` Destructor | Уничтожение sub |
| `0x635420` ControlSubTask | Сохранение имеющейся sub |
| `0x6365E0` HitResponse Clone | Та же сторона, свежие parent/sub |
| `0x6370B0` InWater Clone | Новая пустая задача, не копия дерева плавания |
| `0x638040` HitResponse CreateFirstSubTask | Один из четырёх RunAnim, иначе null |
| `0x67C5A0` Jump Clone | Тот же forceClimb и usePlayerLaunchForce, свежие parent/sub |

## Поведение и границы

HitResponse выбирает реальные объекты существующего `RunAnim`, а не DTO будущих задач:

| Сторона | Тип child | Anim id |
| --- | --- | --- |
| 0 front | 404 | 32 |
| 1 left | 405 | 33 |
| 2 back | 403 | 34 |
| 3 right | 406 | 35 |

Группа 0, blend 4, не timed, holdLastFrame = false. Другие int32-значения не создают child.
В соглашении портированной Complex nullptr из ControlSubTask означает «оставить sub»;
оригинал возвращает её указатель. Владение не дублируется. Clone не копирует parent,
анимационное состояние, дочернюю задачу или состояние прохождения дерева.

Используется существующий RunAnim для recipe и базовой анимационной логики. Полная
специфика native-классов HitFrom*, включая отдельный IsInterruptable(false) для scheduler,
этим переносом не добавляется: в текущей приватной иерархии такой scheduler-запрос не
представлен. Нельзя считать проверку фабрики доказательством всех виртуальных методов
child или уже подключённой реакции педа в игре.

## Проверка

`prepare_hit_response_clones_oracle.py` + `hit_response_clones_comparison.cpp`: 21 сценарий,
0 расхождений. Восемь HitResponse: стороны 0–3, −1, 4 и края int32; один InWater с активной
sub; 12 Jump со значениями forceClimb INT_MIN/−1/0/1/2/INT_MAX и обоими launch flags.
Источники клонов имеют parent и настоящую дочернюю RunAnim. Сравниваются свежесть клонов,
конфигурация, типы/параметры child, удержание той же sub и возврат null из next.

Все 13 входов исполняются целиком. В native выполняются настоящие конструкторы HitFrom*,
RunAnim и Complex, SetSubTask `0x61A430` и деструкторы. Наблюдается единственное освобождение
каждой установленной дочерней задачи. Только task allocation/free (`0x61A5A0`, `0x61A5B0`)
заменены сервисами; игровые функции не подменены. В C++ владение обеспечивает уже
существующий unique_ptr в Complex. Fixture остаётся в build tree.

Пойманы 4 из 4 компилируемых намеренных ошибок:

- левая сторона выбирает правую анимацию: 1 расхождение;
- недопустимая сторона создаёт front child: 28;
- HitResponse Clone сохраняет parent: 8;
- Jump Clone теряет usePlayerLaunchForce: 6.

Общий Release/CTest и public audit приведены в PR. Не запускались child ProcessPed,
анимационное проигрывание, полный прыжок/плавание, новые Clone в production scheduler,
Unreal или игра. Нехватка памяти не проверена: native Jump Clone после отказа выделения
пишет в null, перенос возвращает null при nothrow failure; область доказательства требует
успешного выделения. Поведение при исчерпании пула не заявляется как совпадающее.

Нового архитектурного решения нет: применяется существующая иерархия задач и RunAnim
(см. `docs/notes/ped-reactions.ru.md`, `ped-jump.ru.md`, `ped-swim.ru.md`). В поддерживаемой
области входов алгоритмических отклонений не введено.
