# SeekEntityAnyMeansXYOffset

Задача #260: пять функций task wrapper перенесены в SeekAnyMeansOffsetTask.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskSeekEntity.h`, GPL-3.0. Эталон — GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x695690` | GetTaskType: 922 |
| `0x6956A0` | CreateNextSubTask: null |
| `0x696030` | Clone: entity и offset, остальные параметры — constructor defaults |
| `0x6960B0` | CreateFirstSubTask: seek point, scan timer, DriveToPoint |
| `0x696160` | ControlSubTask: LeaveAnyCar при исчезновении entity, иначе timed retarget |

Поддерживающий constructor `0x695600` регистрирует reference, устанавливает
period/radius, пустой timer и нулевой offset. Порт использует готовый
OffsetEntitySeekPosition (`0x6946A0`): world-axis offset прибавляется к позиции,
после чего вызывается обязательная корректировка точки по миру `0x5F5D80`.
Это не поворот offset по heading целевого объекта.

Clone копирует entity и offset, но **не** пользовательские period/radius:
новый экземпляр получает 1000 ms и 8.0f. Timer и child сбрасываются.
В native Clone после неуспешного new всё равно записывается offset по null+0x28.
Такая ошибка allocation не имеет определённого игрового результата и не
включена в fixture. Порт использует обычную семантику C++ allocation failure,
без придуманного null fallback и без эмуляции повреждения низкой памяти.

CreateFirst требует непустую entity. Сначала вычисляется/корректируется точка,
затем сохраняется текущее время и период, после чего запрашивается
DriveToPoint(vehicle=null, point, speed=30.0f, style=0, model=-1, radius, mode=0).
При отказе allocation возвращается null, но timer уже установлен.

Control при null entity запрашивает LeaveAnyCar(delay=0, sensible=true, force=false),
не изменяя timer/старый child. Иначе при активном timer обрабатывается stopped:
start=now, stopped=0. Срок проверяется как unsigned `now >= start+duration`
с modulo-2^32 сложением. Если срок истёк, timer сбрасывается **до** вычисления
новой точки, затем DriveToPoint получает target. При остальных условиях
возвращается текущий child без изменения target.

## Контракт и потребитель

Применён существующий подход handles/services (ADR 0202). Entity/task handles
uint32, 0=null. Entity reference имеет стабильный slot; service живёт дольше
wrapper и всех его клонов, при удалении entity очищает зарегистрированные slots.
Wrapper нельзя копировать или перемещать. Callbacks не изменяют/reenter wrapper;
world adjustment может продвинуть внешние часы, что учтено в порядке операций.

Host scheduler владеет дочерними задачами, устанавливает child и отвечает за
замену/удаление. Wrapper владеет только entity reference; его destructor очищает
reference. В native inherited complex destructor ещё удаляет child: в oracle он
явно отсоединяется перед destructor, чтобы сравнить одинаковую границу владения.
DriveToPoint child обязан быть валидным при expired retarget. First нельзя
вызывать с null entity; Control после неуспешного First в fixture не вызывается.

Production caller нового wrapper пока отсутствует. Будущий потребитель —
group leader following/vehicle follow в SaBootstrapPlayerGroup.cpp и scripted
seek/drive task dispatch в SaScriptPlayerTasks.cpp. Уже готовый core calculator
переиспользован, но это не доказывает host wiring новой задачи. PR не заявляет
завершённое новое поведение следования в игре.

## Проверка

`tools/prepare_seek_any_means_offset_oracle.py`,
`tests/seek_any_means_offset_comparison.cpp`: **576 сценариев, 0 расхождений**:

- 512 последовательностей First → Clone → Control, плюс 64 отказа First allocation;
- simple-transform/matrix позиция, произвольные offset, signed period и radius bits;
- deadline до/на/после срока, unsigned wrap, active/stopped;
- удаление entity до/после Clone, успешный и неуспешный LeaveAnyCar allocation;
- сравнение wrapper/clone состояния, полей native DriveToPoint, reference counts
  и упорядоченных adjustment/create/retarget/register/cleanup traces;
- world adjustment двигает часы: First берёт время после него, Control до него;
  возвращаемые координаты включают signed zero, infinity и quiet NaN.

Подменены только allocation (`0x61A5A0`) и world adjustment (`0x5F5D80`).
Настоящие XY calculator, DriveToPoint constructors (`0x63CE00`, `0x63C940`),
inline LeaveAnyCar construction, timer и entity reference registration/cleanup/
resolution исполняются без подмены. Native Clone allocation всегда успешна
по описанной выше причине. Fixture/EXE/таблицы игры не входят в Git.

Обнаружены 5 из 5 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Расхождений |
| --- | ---: |
| Clone сохраняет нестандартные period/radius | 1922 |
| Strict expiry вместо inclusive deadline | 350 |
| Control записывает start после world adjustment | 86 |
| Исчезнувшая entity запрашивает unsafe exit | 256 |
| Clone сохраняет текущий child handle | 1024 |

Итоги Release build/полного CTest/audit публикуются в PR. Unreal не собирался,
игра не запускалась. Не проверены world obstacle adjustment, движение/вождение,
выполнение LeaveAnyCar, host scheduler ownership/wiring и native Clone failure.
