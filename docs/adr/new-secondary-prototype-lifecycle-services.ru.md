# ADR NNNN: владение прототипом вторичной задачи и lifecycle services

- **Статус:** предложено
- **Дата:** 2026-12-06
- **Группа:** архитектура

## Контекст

Issue #26 включает AffectSecondaryBehaviour, heading IK и завершение ArrestPed.
Первый владеет task-прототипом, но устанавливает в slot его клон. Arrest destructor
снимает animation callback перед удалением CEntity reference и затем читает цель.
Heading использует существующий контракт LookAt (ADR 0202), но отдельный ped context.

## Решение

SecondaryTaskToken — uint32 identity (null=0), не pointer. Host хранит реальные tasks,
клонирует prototype, синхронно устанавливает копию и уничтожает прежнего владельца
slot. AffectSecondaryBehaviour владеет только исходным prototype; wrapper Clone
получает отдельный clone prototype. Host живёт дольше всех wrappers, DestroyTask
не бросает исключений. Wrapper не копируется и не перемещается. Add/Process требует
ненулевой prototype; null допустим для remove и Clone. OOM не входит в проверку.

Heading использует IkLookAtInfo и per-ped snapshot условий плюс sink запросов IK.
private AchieveHeading хранит doingIk и даёт свежий Clone. Эти новые методы пока
не вызываются существующим ProcessPed: включение pose sink в host — отдельная работа.

Arrest lifecycle helpers принимают borrowed association и view живой цели.
CleanUpTargetReference только снимает reference: association и target view живут
до конца helper. Вызывающий код выполняет ReleaseArrestPed при уничтожении task;
это явный helper для текущей host-owned анимации, не автоматический destructor view.

## Отвергнутые варианты

- uint32 для x64 pointers — непереносимо.
- Передавать prototype в slot — wrapper уничтожит ещё используемый объект.
- Обнулить doingIk в QuitIK или сохранять его в Clone — отличается от оригинала.
- Удалить цель внутри reference cleanup — оригинал читает её после unregister.

## Измеренный результат

694 native EXE/C++ случая: 0 несовпадений, включая float bits look-at point,
ordered ownership/cleanup trace и изменения association/target. Мутации — в заметке/PR.
Live world/IK rendering в Unreal не измерены.

## Как вернуть поведение exe / выключить

Переключателя изменения поведения нет. Новые helpers ещё не подключены к игре;
можно отключить feature module и новые вызовы. Для будущей интеграции реализовать
providers и связать views с реальными actor/task owners.

## Где код

`Source/SaGameCore/Public/HeadingSecondaryArrest.h`, `Private/HeadingSecondaryArrest.cpp`,
`Private/PedReactionInternal.h`, [заметка](../notes/heading_secondary_arrest.ru.md).
Номер и merge commit назначит maintainer.
