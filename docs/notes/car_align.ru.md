# CarAlign: жизненный цикл и FixHeading

Issue #220. Все восемь функций сначала прочитаны в gtasa-pc-matching
`b9840f3f9d4783aeb12f178732f70dabe4159495`,
`src/Game/Task/TaskCarAccessories.h/.cpp` (GPL-3.0), затем проверены инструкции
собственного GTA SA 1.0 US и gta-reversed
`7beed6d04dc4a113dcce06e096c1d432882896de`, `TaskSimpleCarAlign.cpp`.
Атрибуция сохранена в новом исходнике.

## Перенос

- `0x645B40` constructor сохраняет vehicle/utility handles, position и дверь;
  сбрасывает finished/association и только затем регистрирует vehicle reference.
- `0x645BD0` GetTaskType возвращает 801.
- `0x645BE0` destructor сначала удаляет reference, потом восстанавливает
  default finish callback ассоциации.
- `0x645C50` MakeAbortable принимает только priority=2; при наличии ассоциации
  ставит blendDelta=-1000, не очищая указатель и не выставляя finished.
- `0x645CB0` FixHeading исправляет оба угла ped только при существующем
  автомобиле (base vehicle type=0) и строгом условии 0 < dot < float(0.1).
- `0x645E40` finish callback очищает указатель и выставляет finished, не трогая
  переданную или сохранённую ассоциацию.
- `0x649930` Clone сохраняет конфигурацию, создаёт свежий runtime и независимую
  vehicle reference, допускает отказ выделения task.
- `0x64D6D0` ProcessPed завершён при finished либо исчезнувшем target; иначе
  только при отсутствии association выполняет FixHeading, затем StartAnim.

StartAnim `0x64AC00` также перенесён как необходимый callee: существующая
GetPositionToOpenCarDoor `0x64E740`, разница door.z-ped.z, clamp только
отрицательной высоты, строгий порог float(4.4), четыре align anim 351..354,
VehicleAnimGroupForAnim `0x6E3B00`, BlendAnimation с delta=4 и finish callback.
Для запуска анимации предусмотрены валидные door nodes 8..11. Lifecycle и
FixHeading сохраняют любые int32 значения двери без нормализации.

CarAlignTask — стабильное состояние с optional uint32 handles и заимствованной
ассоциацией, не новый scheduler/registry. Native parent link/layout здесь не
представлены; проверка владения родителем не заявляется. Host должен хранить
task и callback context по стабильным адресам, обеспечивать жизнь clump/utility,
вызывать Initialize/Destroy по одному разу, не перемещать живое зарегистрированное
состояние. Allocator возвращает отдельное стабильное состояние или null;
render blend возвращает ненулевую ассоциацию, как требует original StartAnim.
Это существующий подход явных сервисов/handles ADR 0202.

## Точность FixHeading

Берётся полный 3D right-вектор автомобиля, со сменой знака для дверей 10/11.
Dot выполняется в порядке z-product + y-product, затем x-product, с PC24 после
каждой инструкции, но с сохранением расширенного диапазона экспоненты x87.
Перед сравнением dot не сохраняется во float. Для AP.x/AP.y есть отдельные
FSTP float. Затем original вычитает AP **дважды**, с двумя FSUB до FSTP:
forward.x-AP.x-AP.x и forward.y-AP.y-AP.y. Одиночное вычитание gta-reversed
этому exe не соответствует. Использован существующий pedphys::Round24 для
регистровых промежуточных значений и существующие угловые helpers
`0x53CBE0`/`0x53CB50`. В конце один результат записывается в desired/current.

Native GetForward `0x41CCB0` реально выполняется (включая повторные чтения);
portable core получает стабильный снимок forward, без выдуманного getter service.
Равенство 0 и 0.1, unordered NaN и значения вне интервала сохраняют прежние
биты обоих углов. Никакой нормализации входного вектора не добавлено.

## Потребитель и границы

Новые функции пока вызываются тестом. Именованный будущий потребитель —
SaBootstrapVehicle.cpp::UpdatePedCarTask (Begin/Align); текущая стадия Align
сама играет клип и выполняет line-up, но не вызывает новый lifecycle или
FixHeading. Широкая ссылка host на систему не является доказательством этих
вызовов. Host не менялся, неподтверждённое новое поведение в него не включалось.

Oracle создан через tools/new_oracle.py, использует ExeOracle/OracleFixture,
проверку SHA-256 exe и x87 CW=0x7F. Native конструктор, destructor, callback setter
`0x4CEBE0`, Register/Cleanup/ResolveReferences `0x571B70`/`0x571A00`/`0x571A40`,
GetForward, угловые helpers, StartAnim, GetPositionToOpenCarDoor и GetGroup
исполняются без подмены. Process-геометрия ограничена синтетическими base
types 0/5, modelInfoType=0, identity matrix, простыми seat dummies и заранее
заданными ненулевыми door offsets; это не сравнение всех boats/bikes.
Только task allocation `0x61A5A0` и rendering
BlendAnimation `0x4D4610` заменены сервисами. Синтетические model/handling/matrix
и ненулевые offsets избегают чтения animation assets; door geometry выполняется
настоящими функциями exe и существующим core callee.

5632 случая: 1536 lifecycle/ProcessPed (по 256 на шесть операций, плюс native
GetTaskType), 4096 FixHeading. Проверены signed door/group, float-биты copied
position/delta, свежесть Clone, неизменность источника, порядок/аргументы событий,
исчезновение target source/Clone и сохранность четырёх reference nodes.
Math-входы: полные 3D векторы, строгие границы nextafter(0.1), signed zero,
subnormal products, cancellation, NaN dot и произвольные конечные малые векторы.
ProcessPed сравнивает ранние выходы, однократный запуск, исправление heading
до rendering call и порог высоты 4.4 с соседними float.

Не проверены Unreal, host integration, runtime/performance, SetPedPosition и
line-up utility; streaming, отсутствие anim asset, все разновидности транспорта
и полная физика автомобиля. Native GetForward без ped matrix и его вычисления
из placement angle этим набором не покрыты. Полный произвольный IEEE-домен
геометрии не заявляется. Преднамеренных отклонений от измеренного поведения нет.

## Результаты

Core, DLL-интерфейс с новым public header и все headless targets собраны.
Собственное сравнение: 5632 случая, 0 расхождений. Общий ctest: 397 passed,
0 failed, 4 skipped из 401, 61.62 с. Без контента пропущены timecycle, plane,
stencil_shadows и occlusion executable comparisons.

Native coverage-assert наблюдает инструкцию записи heading: ниже/ровно/выше
0.1, оба zero, положительный/отрицательный subnormal и NaN имеют ожидаемые
ветви. Fixture, использованный мутациями и общим прогоном, идентичен по SHA-256.

Манифест tools/car_align_mutations.json через tools/mutation_check.py поймал
4 из 4 компилируемых поломок: удаление второго вычитания AP.x (360 расхождений),
промежуточный dot во float (200), наследование finished в Clone (64), включение
верхней границы 0.1 (24). Исходник восстановлен и пересобран перед общим прогоном.
Unreal, runtime и производительность не проверялись.
