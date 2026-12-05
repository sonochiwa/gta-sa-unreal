# CTaskComplexHitByGunResponse

Issue #311: перенос всех восьми перечисленных функций в существующую внутреннюю
иерархию `sa::jumptask`, без нового публичного host API или scheduler.

## Источник и адреса

Сначала прочитан Almamu/gtasa-pc-matching, `src/Game/Task/TaskBasic.cpp`,
`TaskAnims.h`, ревизия `56dc8a66628fdc55817d1a0b57ecf75c76db7af8` (GPL-3.0),
затем инструкции оригинального EXE 1.0 US. Атрибуция сохранена в коде.
Применяются ADR 0181 и 0174; нового архитектурного решения нет.

| Адрес | Перенос |
| --- | --- |
| 0x631DD0 | Constructor, signed int32 hitSide, свежий Complex |
| 0x631DF0 | GetTaskType = 231 |
| 0x631E00 | MakeAbortable, только priority 1/2, ответ дочерней задачи |
| 0x631E30 | Destructor, уничтожение принадлежащей подзадачи |
| 0x631E40 | CreateNextSubTask, null |
| 0x631E50 | CreateFirstSubTask, четыре направления |
| 0x631F70 | ControlSubTask, сохранение текущей подзадачи |
| 0x636640 | Clone, только hitSide, новый parent/sub |

Направления 0/1/2/3 выбирают type 408/409/407/410 и anim 28/29/30/31,
соответственно front/left/rear/right. Группа 0, blend 4.0, обычный RunAnim.
Другой hitSide возвращает null. Native child constructors 0x62EE70/0x62EFD0/
0x62EF20/0x62F080 и RunAnim 0x61A900 выполняются в oracle полностью.
Abort при другом приоритете не обращается к child. При priority 1/2 child
обязан существовать, как в EXE; context, priority и event передаются без замены.
Клон не копирует текущую дочернюю задачу и её анимацию.

Используется уже существующий протокол `Complex::ControlSubTask`: nullptr означает
сохранить child, а не освободить его. В EXE та же операция возвращает сам pointer.
См. `PedJumpInternal.h`, `PedJumpTasks.cpp`, заметки ped-jump/ped-reactions.
Владение остаётся у unique_ptr Complex, без alias pointer или двойного удаления.

## Потребитель

Новый GunHitResponse пока вызывается только тестом. Предполагаемая интеграция:
обработка `PedIntelligence::AddDamageEvent` для NPC, куда приходит `AddEvent`
из `Source/SaUnreal/Private/SaBootstrapShotDamage.cpp`. Выбор этой задачи обработчиком
повреждения и её включение в дерево не добавлены. Это перенос ядра, а не готовая
видимая реакция персонажей в игре.

## Доказательство

Пара oracle/comparison создана через `tools/new_oracle.py`, использует ExeOracle,
Fixture и OracleFixture; x87 PC=24, исходный EXE проверяется SHA-256 локально.
Оригинальные тела восьми функций исполняются целиком. Сервисы оригинальных
адресов заменяют только task allocation/free (0x61A5A0/0x61A5B0).
В abort cases синтетический input child имеет собственные virtual receivers:
они записывают аргументы, отвечают заданным bool и учитывают разрушение.
Это не подмена реализации проверяемой функции. Отдельные destructor cases
используют реальные native animation children и CTaskSimpleAnim::~CTaskSimpleAnim
(0x61A6F0), а также оригинальный SetFinishCallback (0x4CEBE0).

205 случаев, 0 несовпадений:

- 9 constructor/factory/dirty-source Clone/control/next: четыре направления,
  отрицательные и запредельные signed int32 значения; типы, clip, group, blend bits,
  отсутствие анимации, свежий parent/sub, сохранение source child.
- 48 abort: signed границы и priority -2/-1/0/1/2/3, ответ child true/false,
  отсутствие event и события с type 9/32; передача тех же context/event и
  уничтожение ровно одного input child.
- 148 destructor: четыре реальных child типа, anim=null или живая association,
  holdLastFrame, blendAmount -1/0/0.5, blendDelta -4/-0/2, partial flag 0/16.
  Сравниваются flags, fade bits и снятие callback. Native owner также проверен
  на ровно одно освобождение child.

5/5 компилируемых мутаций пойманы:

- Clone теряет hitSide: 8 несовпадений.
- Front выбирает rear anim: 1 несовпадение.
- Leisure abort проходит к child: 27 несовпадений.
- Event заменён на null: 8 несовпадений.
- Игнорирование отрицательного ответа child: 6 несовпадений.

Общий Release/ctest/public_audit и время указаны в PR. Ни fixture, ни оригинальные
байты, ни игровые ресурсы не добавлены в Git.

## Границы

Не запускались Unreal, сценарии и проигрывание ресурсов. Не проверены подключение
к damage handler и полный цикл animation manager. Abort доказывает gate/forwarding
на input receiver, а не все внутренние ветви RunAnim::MakeAbortable для событий.
Task::IsInterruptable и отдельные Clone четырёх simple subclasses не представлены
существующим portable RunAnim API и не входят в выбранные восемь функций.
Проверены успешные выделения памяти; C++ OOM принудительно не инъецировался.
Неверный hitSide штатно возвращает null; abort 1/2 без child — вне определённой
области оригинала. Неопределённые padding/debug-name поля ABI не копируются.
