# ADR NNNN: синхронный secondary-slot host для ThrowControl

- **Статус:** предложено
- **Дата:** 2026-12-06
- **Группа:** архитектура

## Контекст

Issue #23 переносит ThrowControl рядом с уже используемым ThrowProjectileTask.
Оригинал держит цель через CEntity-reference, устанавливает вторичную задачу
через TaskManager и в том же ProcessPed снова получает указатель на неё.
Переносимая модель ThrowProjectile уже использует int32 handle с null=-1.
Tired обращается к virtual SetMoveAnim и заимствует association без cleanup в destructor.

## Решение

Продолжить модель handles и явных сервисов (ADR 0202), добавив ThrowControlHost.
AddThrow принимает unique_ptr и синхронно устанавливает его в secondary slot;
GetThrow после установки обязан вернуть этот объект. Выделение/установка успешны
в проверенной области. Чужой secondary task не заменяется: ему передаётся urgent
abort, после чего текущий шаг возвращает false. Abort event — непрозрачный borrowed
pointer, который provider передаёт своей задаче без удержания после вызова.

Конструкторы/Clone не строят native intrusive graph CEntity. Как для существующего
ThrowProjectileTask, host обязан инвалидировать public target поля при удалении
цели, включая новые контроллеры и клоны; ненулевой handle должен разрешаться.
Это требование будущей интеграции, не доказанная автоматическая регистрация C++.

TiredHost исполняет SetMoveAnimation и предоставляет borrowed association. Вызов
идёт после установки moveState=still, до записи таймера и BlendAnimation. Pointer
остаётся валиден при Process/abort; destructor намеренно ничего с ним не делает.

## Отвергнутые варианты

- Копировать 32-битные pointers и offsets EXE — не подходит x64.
- Хранить task slot глобально — теряет per-ped состояние и явное владение.
- Отложенная установка через AddThrow — следующий GetThrow оригинала требует
  уже установленный объект в том же шаге.
- Снимать callback/fade в destructor Tired — оригинал этого не делает.

## Измеренный результат

1160 сценариев EXE и C++ совпали по состоянию, порядку сервисов, таймеру,
heading/position bits и изменениям association. Мутации и общая проверка — в PR
и заметке. Live entity deletion и работа в Unreal не измерены.

## Как вернуть поведение exe / выключить

Переключателя изменения поведения нет. Новые задачи ещё не подключены к игре;
можно отключить cmake feature и новые вызовы. При смене host реализуются эти
интерфейсы; существующий ProcessPlayerThrow продолжает работать независимо.

## Где код

`Source/SaGameCore/Public/ThrowControlTired.h`, `Private/ThrowControlTired.cpp`,
[заметка](../notes/throw_control_tired.ru.md). Номер и merge commit назначит maintainer.
