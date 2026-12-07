# Lab 10 — Variant 12: Video Surveillance (State, Strategy, Observer + Facade)

Розширення проєкту лабораторної №8 (C++20, SQLite, sqlite_orm, CMake, vcpkg manifest mode).

| Патерн | Файли | Призначення |
|---|---|---|
| State | `event_state.hpp/.cpp` | життєвий цикл події: Registered → Verified → Processed, окремий стан Rejected |
| Strategy | `priority_strategy.hpp/.cpp` | пріоритет події: 3 алгоритми, заміна під час виконання |
| Observer | `event_observer.hpp/.cpp`, `observers.hpp/.cpp` | події EventRegistered, CriticalEventConfirmed; підписники: журнал камери, система попереджень |
| Facade (додатковий) | `surveillance_facade.hpp/.cpp` | єдина точка входу до Repository, State, Strategy, Observer і транзакцій |

Нові таблиці: `event_status_history`, `camera_journal`; у `registered_events` додано `status`, `duration_sec`.

## Збірка (з папки проєкту)
```powershell
cmake --preset vs2026-x64
cmake --build --preset debug
```
Шлях до vcpkg задано в `CMakePresets.json` (змініть, якщо відрізняється).

## Запуск
```powershell
.\out\build\vs2026-x64\Debug\Lab10Variant12.exe     # демонстрація патернів
.\out\build\vs2026-x64\Debug\Lab10Tests.exe         # модульні тести (GoogleTest, БД у пам'яті)
```
Застосунок створює `surveillance.db` і щоразу перезаповнює її початковими даними (5 камер, 15 подій).
