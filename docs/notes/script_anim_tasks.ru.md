# Именованные и ограниченные по времени анимационные задачи

Задача #180. Перенесены все 12 перечисленных функций: жизненный цикл
`NamedAnimTask` и `TimedAnimTask`, запуск именованной анимации, callback с
извлечением смещения и применение смещения к персонажу. Это не полный
планировщик анимационных задач и не новая проверенная в игре механика.

## Источники и адреса

Адаптирован `Almamu/gtasa-pc-matching`, revision
`56dc8a66628fdc55817d1a0b57ecf75c76db7af8`,
`src/Game/Task/TaskAnims.cpp` и `TaskAnims.h`. Структура и выражения взяты
из декомпиляции; ширины, порядок операций и результат проверены на
`gta_sa.exe` 1.0 US. Правила источников — ADR 0181 и 0174,
границы сервисов — существующий ADR 0202. Нового контракта, требующего ADR, нет.

- `0x61AA90` Named GetTaskType: 401.
- `0x61AAA0` FinishRunAnimMovePedCB: root translation, ignore-root flag,
  завершение задачи либо переход на delete callback.
- `0x61AB00` OffsetPedPosition: обновление HAnim, флаг запрета обновления
  иерархии, перевод локального смещения матрицей, сложение с позицией,
  снятие offsetAvailable.
- `0x61B770` Named Clone: новый экземпляр по рецепту, повторный поиск клипа.
- `0x61BB10` Named StartAnim: таймер, флаги, BlendAnimation и выбор callback.
- `0x61BF10` Named destructor: переход в `0x61A6F0`.
- `0x6674B0` Named default constructor: базовое состояние и пустой таймер.
- `0x48E090` Timed destructor: тот же `0x61A6F0`.
- `0x48E0E0` Timed GetTaskType: беззнаковое 16-битное значение.
- `0x61AB70` Timed constructor: тип 402.
- `0x61ABE0` Timed constructor с пользовательским типом: младшие 16 бит;
  строка task name не используется и не представлена параметром ядра.
- `0x61B810` Timed Clone: тот же рецепт, но тип снова 402.

Поддерживающие оригинальные функции, которые исполняет оракул:
`0x61A990` Named constructor, `0x61A390` базовый конструктор,
`0x61A6C0` SimpleAnim constructor, `0x61A6F0` SimpleAnim destructor,
`0x61A3A0` базовый деструктор, `0x61A8A0` finish callback,
`0x4D3940` поиск блока, `0x4D42F0` поиск клипа,
`0x53CF30` uppercase key, `0x4CEB60` GetNode,
`0x4CFC50` GetCurrentTranslation, `0x4CEBC0` SetDeleteCallback,
`0x4CEBE0` SetFinishCallback и `0x59C790` Multiply3x3.
`0x4D1390` — пустой default callback, представленный пустым callable.

## Существенные детали

Клон не наследует исполняемую анимацию, finished, offsetAvailable,
вычисленное смещение или таймер. Timed Clone также не сохраняет
пользовательский task type. Возврат null при отказе выделения памяти
сохранён через nothrow allocation; конструктор при этом не вызывается.

StartAnim запускает таймер при time >= 0, включая ноль, и не сбрасывает
stopped. При отрицательном time старый таймер сохраняется. До вызова
BlendAnimation добавляется blend-auto-remove, если не задан finish-auto-remove.
OffsetAtEnd имеет приоритет при выборе finish callback. Без него delete
callback выбирается только при отсутствии finish-auto-remove и runInSequence.
Anim ID сохраняется как знаковое 16-битное значение.

Move callback использует имеющийся `AnimBlendNode::GetCurrentTranslation`
с весом 0: у полного клипа это может дать нулевое смещение, тогда как
partial-клип использует свой blendAmount. IgnoreRootTranslation ставится
после чтения root. FinishAutoRemove или уже установленный delete callback
завершают задачу и отсоединяют её указатель на ассоциацию; иначе ставится
обычный delete callback.

Смещение использует матрицу после UpdateRpHAnim. В Multiply3x3 компонент x
складывается как at*z + up*y + right*x, а y/z — at*z + right*x + up*y.
Использован существующий `pedphys::Round24`: 24-битная мантисса x87 с широким
экспонентом, затем сохранение float. Ассоциации и клипы принадлежат хосту.
Деструктор задачи не удаляет ассоциацию, но заменяет callback и вызывает
существующий `ReleaseNamedAnim` для blend-out.

У default Named constructor сравниваются только поля, которые EXE
инициализирует: базовое состояние и таймер. Остальной рецепт оригинал
оставляет неопределённым; безопасные начальные значения C++ не являются
доказательством его нативных значений. Перед запуском рецепт надо заполнить.
Предусловия: допустимые строки в пределах нативных буферов, существующий
root node при move callback, настоящая матрица персонажа при OffsetPedPosition,
ненулевая ассоциация от BlendNamed. Сбои инициализации внутри конструктора
после успешного выделения памяти не моделировались.

## Оракул

`tools/prepare_script_anim_tasks_oracle.py` и
`tests/script_anim_tasks_comparison.cpp`: **657 случаев, 0 расхождений**:
144 named constructor/clone, 128 timed constructor/clone/destructor,
128 start/destructor, 96 root callback, 160 matrix offset и один default ctor.

Оригинальные поиск блока/клипа, конструкторы, узел анимации,
матричное умножение, callback setters, callback и деструкторы выполняются
без подмены. Нет внешних ресурсов: объекты, два ключа клипа и реестр
анимаций синтетические. Ожидаемые значения получены из EXE.

Подменены только границы:
- `0x61A5A0`: выделение задачи, включая отказ;
- `0x4D4410`: BlendAnimation, записываются аргументы и уже обновлённый таймер;
- `0x532B20`: UpdateRpHAnim, записывается прежнее состояние и изменяется
  матрица, чтобы проверить порядок чтения;
- CRT `0x823A0E` toupper и `0x8229B6` stricmp: ASCII C locale вместо
  отсутствующей Windows thread-locale среды.

Пять независимых намеренных ошибок пойманы, все компилировались:
1. Named Clone сохраняет старый таймер: 384 расхождения.
2. Timed Clone сохраняет пользовательский тип: 32.
3. RunInSequence выбирает delete callback вместо finish: 32.
4. y-компонент матрицы складывает up перед right: 34.
5. Деструктор оставляет callback с данными уничтоженной задачи: 272.

Все изменения после этих проб отменены. Фикстура и журналы остаются
в игнорируемом `Build/headless`; байты EXE и игровые таблицы не копируются в Git.

## Потребитель и границы

Новые классы пока вызываются только сравнением. Производственный хост уже
использует общие `ScriptNamedAnim` helpers в `SaScriptPlayerAnim.cpp`,
`SaScriptPeds.cpp`, `SaScriptPlayerTasks.cpp` и `SaBootstrapBrains.cpp`.
Следующий потребитель новых задач — диспетчер TASK_PLAY_ANIM в этих script
adapters: ему нужны реальные animation services, хранение задачи и вызовы
callback в течение воспроизведения. Этот PR не меняет host wiring.

Не перенесены и не проверены полный Named/Timed ProcessPed, полный
MakeAbortable, поведение таймера в планировщике, проигрывание настоящих
клипов и движение в Unreal. StartAnim проверяется на границе BlendAnimation,
а не как доказательство работы рендера или загрузки ресурсов. На quick path
Unreal не собирался и игра не запускалась.

Итог общей Release-сборки, полного CTest и public audit записан в PR.
