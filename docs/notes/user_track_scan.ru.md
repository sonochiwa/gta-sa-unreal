# Сканирование пользовательского радио и жизненный цикл ярлыков

Issue #51: пять функций EXE. Адаптирован
Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
`src/Game/Audio/AEUserRadioTrackManager.cpp` (GPL-3.0).
Прочитаны инструкции EXE 1.0 US. Источники разрешены ADR 0174/0181;
явные OS services и opaque handles следуют существующему ADR 0202.
Новых отклонений или архитектурного решения, требующего ADR, нет.

## Адреса и названия

| Адрес | Имя в backlog | Поведение matching source / этого порта |
| --- | --- | --- |
| 0x4F30F0 | ResolveShortcut | RetrievePathFromShortcutFile / ResolveUserTrackShortcut |
| 0x4F32C0 | IsShortcut | IsShortcutFile / IsUserTrackShortcut |
| 0x4F32F0 | DeleteUserTracksInfo | **CancelScan**: остановка потока и удаление двух cache-файлов |
| 0x4F4690 | WriteUserTracksFile | writeSaUtraxDat / WriteUserTrackPaths, рекурсивный обход |
| 0x4F4A20 | WriteUserTracksThread | writeUtraxThread / WriteUserTracksThread |

Название третьей функции в backlog вводит в заблуждение: EXE не очищает
загруженный массив треков, а вызывает TerminateThread, переходит в user files,
удаляет sa-ufiles.dat и sa-utrax.dat, возвращает root directory и сбрасывает
scanState в 0. Класс AudioUserTrackManager получил явные ScanUserTracks /
CancelUserTrackScan и ScanState; обычный Initialise не запускает запись.

Дополнительно перенесена используемая классификация расширений 0x4F31F0:
ogg, wav, wma/wmv, mp3/aac/m4a/mov. Это классификация, не новые декодеры WMA/QT.
Оракул выполняет оригинальные 0x4F4620 (vector push), его helpers, поиск
расширения и форматную классификацию, а не заменяет их ответами порта.

## Что сохранено из EXE

- Поиск расширения начинается с последней точки; сравнение ASCII C locale
  нечувствительно к регистру. Пробел после .lnk уже не совпадает.
- Обход сохраняет порядок FindFirst/FindNext и не сортирует результаты.
  Пропускаются все имена, начинающиеся с точки, включая скрытый .hidden.ogg.
- При depth >= 15 FindFirst вообще не вызывается. Ярлыки разрешаются только
  при depth == 0; ярлык на каталог начинает обход цели с depth == 1.
- Windows-разделители и даже двойной разделитель после worker User Tracks
  сохраняются в записанном пути. Путь записывается без завершающего NUL.
- Длина пути обрезается до uint16; offset и счётчик складываются по 32 битам.
  Файл описаний содержит три little-endian DWORD на трек, без host padding.
- COM HRESULT проверяется по знаку, S_FALSE (1) не считается ошибкой.
  Сначала Release PersistFile, затем Release ShellLink. Результат преобразования
  CP_ACP и COM initialisation оригинал не проверяет.
- После Load выделяется 260-byte buffer, GetPath использует SLGP_SHORTPATH=1.
  При неудаче GetPath EXE освобождает COM interfaces, но **теряет buffer**.
  Это не исправлено молча: opaque buffer остаётся у backend; при успехе
  caller обязан вызвать FreeShortcutBuffer. Оракул сравнивает outstanding buffers.
- Первый Open(sa-ufiles.dat) == 0 устанавливает scanState=3 и возвращает 0
  без SetRootDirectory и CoUninitialize. Это также сохранено.
- Отказ второго Open не проверяется: worker всё равно вызывает Write/Close
  с handle 0 и доходит до scanState=2. Оракул проверяет именно эти попытки;
  поведение настоящего CRT на нулевом FILE* не исполнялось, успешное
  восстановление после такого отказа не заявляется.
- Если найден ровно один трек, его 12-byte descriptor записывается **дважды**:
  один раз специальной веткой, затем обычным циклом. Сохранена нативная странность.
- В нормальном конце lastTrackIndex=0, scanState=2, затем CoUninitialize.
  Загруженный playback list и count не обновляются: его перечитает Initialise.

## Границы API

UserTrackScanServices описывает COM, allocation shortcut buffer, directory
iteration, атрибуты, cache-file IO и thread cancellation. В ядре нет Windows
headers, реальных COM calls или потоков. Buffer/file/find/thread handles —
стабильные opaque IDs, не нативные 32-битные pointers.
Backend и allocation обязаны выполнить документированные операции; allocation
shortcut buffer предполагается успешным. Out-of-memory и non-ASCII ACP conversion
не доказаны. Shortcut input должен помещаться в native MAX_PATH buffer;
полная Win32/COM реализация backend в этот PR не входит.

Worker синхронный: запуск потока 0x4F4BA0 не переносится этим issue.
Cancel получает opaque handle потока явно. Эти entry points не добавляют
автоматической записи в user files при загрузке радио.

## Оракул

`tools/prepare_user_track_scan_oracle.py`, `tests/user_track_scan_comparison.cpp`:
**139 случаев, 0 расхождений**: 8 extension, 6 COM resolution, 52 directory scan,
72 worker и одна cancellation. Последняя проверяет сброс после не-idle scan state.

Содержимое двух cache-файлов и метаданные сравниваются **побайтно**, включая
NUL exclusion, формат записей, единственный дубликат и overflow offset.
Отдельно проверены длины 65534..65537: синтетический filesystem принимает
такой directory input только для проверки uint16 truncation, это не обещание
поддержки таких путей настоящим Win32. Обычные сценарии покрывают все восемь
расширений, nested files, hidden names, file/directory/invalid link targets,
ошибки каждого COM этапа, положительный HRESULT и отказ каждого Open.

Оригинальные рекурсивный обход, vector bookkeeping, worker и классификация
исполняются без подмен. Подменены только allocation/free (0x821195/0x82119A/
0x8213AE/0x8214BD), CRT _stricmp C locale (0x8229B6), CFileMgr filesystem
операции (0x538860/0x5387D0/0x538900/0x538970/0x5389D0), импортированные
Win32/COM calls и методы синтетических COM interfaces. Реальные файлы не
читаются и не удаляются, поток не останавливается; все действия идут в memory backend.

Порядок OS/COM действий сравнивается по трассе. Имена в трассе представлены
длиной и FNV digest; это не заменяет побайтную проверку записанного содержимого.
Состояние уже загруженных девяти synthetic playback records сохраняется
при scan/cancel, что проверяется через существующий AudioUserTrackManager.

Пять компилируемых поломок пойманы:
1. Допуск depth == 15: 189 расхождений.
2. Отказ по положительному HRESULT: 141.
3. Потеря uint16 truncation длины пути: 34.
4. Условие дублирования descriptor изменено с count==1 на count==2: 518 расхождений.
5. ShellLink освобождается до PersistFile: 24.

Первая формулировка четвёртой пробы не скомпилировалась и не засчитана;
она заменена компилируемой ошибкой условия. Код после проб восстановлен.
Fixture, журналы и mutation specs остаются в игнорируемом Build/headless.
Игровые ресурсы, оригинальные bytes/tables и музыка не записываются в Git.

## Потребитель и что не проверено

AudioUserTrackManager уже используется AudioEngine/AudioRadio; host достигает
его через AudioEngine::InitialiseUserTracks. Новые explicit scan entry points
пока использует только сравнение. Будущий caller — UI scan command у
AudioEngine/host audio menu с Windows filesystem/COM backend; после успеха
он перечитывает cache существующим InitialiseUserTracks.

Этот PR не добавляет UI, native backend или автоматическое сканирование
пользовательской папки. Воспроизведение музыки, shell links настоящей Windows,
потоки и их отмена, ACP conversion для non-ASCII путей, Unreal build/runtime
и производительность не проверены. Итог общей Release-сборки, полного CTest
и public audit приведён в PR.
