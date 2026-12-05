# WaitForBus и WaitUntilAreaCodesMatch

Задача #265: перенесены все 12 адресов двух задач, включая ProcessPed автобуса,
который backlog раньше отмечал по комментарию host, хотя сам путь не запускался.
Источник — Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Task/TaskBasic.cpp/.h`, GPL-3.0. Эталон — GTA SA 1.0 US, SHA-256
`237dcd1b36cb3b552f8b9968fd3e6478c6b6f724a71bd4f70df409ed2ef0e059`.

## Адреса и поведение

| Адрес | Перенесено |
| --- | --- |
| `0x632A50` | WaitForBus constructor: bus=null |
| `0x632A70` | GetTaskType: 238 |
| `0x632A80` | MakeAbortable: всегда true |
| `0x632A90` | Destructor: собственных ресурсов/references нет |
| `0x632AA0` | ProcessPed: первый подходящий автобус в 16 scanner slots |
| `0x636AD0` | Clone: новая задача, bus не копируется |
| `0x635540` | AreaWait constructor: StandStill(1000,true,false,8.0), target reference |
| `0x6355C0` | GetTaskType: 1307 |
| `0x6355D0` | MakeAbortable: только priority==2 |
| `0x6355E0` | Destructor: cleanup target reference |
| `0x635640` | ProcessPed: target/entry-exit/area/vehicle checks, затем StandStill |
| `0x637190` | Clone: тот же target, свежий StandStill/timer |

WaitForBus пропускает null и не-автобусы, проверяет magnitude squared скорости
строго ниже 0.005f² и passengers < capacity - 1. Обе загрузки пассажиров — uint8,
но capacity - 1 и сравнение — signed int32, поэтому capacity==0 не становится
255 свободными местами. Порядок суммирования x²+y²+z² и x87 PC=24 с широким
экспонентом сохранён через существующий pedphys::Round24. Это не обычный
float dot product: очень малые/большие скорости на x87 stack не обнуляются/
переполняются на промежуточном float store. Unordered сравнение не подходит.

При успехе сохраняется первый подходящий handle и возвращается true. При
неудаче возвращается false, старый bus не очищается. Поле не владеет автобусом
и не регистрирует reference, как в native задаче; host отвечает за его валидность.

AreaWait при null target сразу завершается. При ненулевом entry-exit state
проверка равенства area codes не выполняется: переход должен закончиться.
При state==0 и совпадающих area codes возвращается true. В остальных случаях
пед в машине продолжает ждать без StandStill, пеший вызывает существующий
StandStill. Во время обычного ожидания он looped forever, таймер нужен для
инициализации idle/movement state. Clone сбрасывает этот runtime timer.

## Контракт и потребитель

Применён существующий подход явного состояния, handles и стабильных references
(ADR 0202). BusWaitVehicle — snapshot ровно 16 native scanner slots. Handle uint32,
0=null. Clone(allocationAvailable) принимает исход host pool allocation; false
даёт null, true конструирует новую задачу.

AreaCodesWait — private task adapter, как OnEscalator, с композицией существующего
StandStill (PedReactionInternal.h / PedReactionTasks.cpp). AreaWaitReferences
живёт дольше всех задач, при удалении target очищает slots; callbacks не бросают
исключения и не входят повторно в задачу. Area wait нельзя копировать/перемещать,
так как адрес reference должен оставаться стабильным. Area/entry-exit значения
передаются snapshot параметрами кадра; при null target они игнорируются.

Проверенный on-foot путь StandStill — NPC без ducking. Player-data и duck-task
ветки полного native StandStill не добавлялись этим PR и не доказаны этой
fixture. Они остаются ограничением переиспользованного базового пути.

Прямого production caller новых методов пока нет. В
SaBootstrapPedAttractorUse.cpp есть комментарий о WaitForBus, но он явно говорит,
что bus-stop path не запускается. Будущий потребитель — этот attractor bus-stop
flow; для AreaWait — group/entry-exit task dispatch в SaBootstrapPlayerGroup.cpp
и SaScriptPlayerTasks.cpp. Этот PR не подключает scheduler и не заявляет
завершённую посадку в автобус или прохождение интерьеров в игре.

## Проверка

`tools/prepare_bus_area_wait_tasks_oracle.py`,
`tests/bus_area_wait_tasks_comparison.cpp`: **1088 сценариев, 0 расхождений**:

- 512 bus cases: все scanner indices, первые/множественные кандидаты,
  null/nonbus, speed threshold и соседние float values, очень малые скорости,
  NaN/infinity/максимальные float, границы пассажиров/вместимости, старый bus;
- successful/failed Clone, сброс bus у клона и сохранение bus оригинала;
- 576 AreaWait lifecycle cases: target/null, одинаковые/разные area codes,
  entry-exit 0/1/-1, машина/пеший, текущий таймер, удаление target до/после Clone,
  allocation failure и cleanup reference обеих задач;
- сверяются состояния, результаты, moveState, timer и reference traces/counts.

Oracle исполняет scanner arithmetic, StandStill timer/movement logic и настоящие
reference registration/cleanup/resolution. Подменены только allocation 0x61A5A0
и animation blend output 0x4D4610 (возвращает null, без игровых assets). В C++
используется пустой AnimManager, поэтому playback не сравнивается. Fixture,
EXE и извлечённые таблицы не входят в Git.

Обнаружены 5 из 5 компилируемых намеренных ошибок, после проверки отменены:

| Изменение | Расхождений |
| --- | ---: |
| Скорость на точной границе принимается | 152 |
| Capacity 0 оборачивается до 255 | 257 |
| Неудачный scan очищает старый bus | 366 |
| Равные area завершают задачу во время перехода | 288 |
| Area Clone сохраняет текущий timer | 1728 |

Итоги Release build/полного CTest/audit публикуются в PR. Unreal не собирался,
игра не запускалась. Не проверены bus boarding/seat assignment, idle playback,
host scanner/entry-exit/scheduler wiring и полные player/ducked StandStill ветки.
