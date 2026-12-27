# PeriphCharge — фиксированная дорожная карта

Этот документ — единый источник истины по порядку работ. Номера и названия этапов не меняются. Этап закрывается только после выполнения критериев приёмки; незавершённые пункты не переносятся в статус DONE ради продвижения.

## Правила ведения

- Один активный этап за раз; следующий не начинается, пока критерии текущего не закрыты.
- Коммиты объединяют законченную функциональность, а не косметические микрошаги.
- Статусы подтверждаются ссылками на commit и конкретные CI jobs.
- Windows CI PASS не означает физическую проверку устройства.
- Отсутствие аппаратуры явно фиксируется как внешний блокер.
- Passive drivers только разбирают входящие отчёты. Никаких HID Output/Feature writes, переключения режимов или запросов состояния.
- Active-query drivers — отдельная архитектура, отдельный интерфейс, выключены по умолчанию и не входят в базовый MVP.

## Этапы (порядок фиксирован)

| ID | Этап | Критерий закрытия |
|---|---|---|
| 0 | Репозиторий и воспроизводимая сборка | Чистый Windows x64 Configure/Build/Test на зафиксированном commit; зависимости и CI воспроизводимы. |
| 1 | Безопасное HID-ядро и Attack Shark X6 passive | Win32 transport открывает X6 с GENERIC_READ only; точный tuple 1D57:FA62/interface 2/usage page 0x000A; парсер отчёта 03 55 40 01 + процент; FA56 только detect-only; reconnect/close корректны; parser и transport tests; Windows CI PASS. |
| 2 | Каталог устройств и жизненный цикл | Multi-device discovery; arrival/removal; 60s reconciliation; stale readings; неизвестные PID detection-only; тесты отключения/повторного подключения. |
| 3 | Win32 tray и пользовательские настройки | Полноценная панель устройств; HKCU Run; local-only settings; low-battery notifications с hysteresis; корректное завершение потоков и уведомлений. |
| 4 | Дистрибуция | Portable ZIP и Inno Setup installer; install/uninstall/upgrade smoke checks; лицензии и notices в комплекте. |
| 5 | Производительность и Release Candidate | CPU/RAM/handle profiling на idle и подключённом X6; длительный soak test; clean Windows CI; RC checklist и release artifacts. |
| 6 | Дополнительные аппаратные протоколы | Исследование аппаратных ревизий AK820 Pro и G435; подтверждённые протоколы отдельно; неизвестные ревизии detection-only. Любой active-query — отдельный opt-in драйвер, OFF по умолчанию, с явными рисками. |

## Текущий журнал

### Этап 0 — DONE
- [x] CMake C++20 scaffold и vcpkg manifest присутствуют.
- [x] GitHub Actions Windows workflow запускается.
- [x] Исправлена ошибка буквального backslash-n в src/main.cpp (MSVC C2017/C2065/C2143).
- [x] Windows Configure / Build / Test прошли на commit ad376100e35162a731e347b61db4db4ba6b08e74, GitHub Actions #98.
- [x] Повторная проверка актуального roadmap commit прошла в Actions #101 (Configure / Build / Test PASS).

### Этап 1 — IN PROGRESS
- [x] Парсер X6 проверяет префикс 03 55 40 01 и диапазон процента 0–100.
- [x] Совпадение только по VID/PID/interface/usage page X6.
- [x] 1D57:FA56 остаётся detect-only.
- [x] Отдельный Win32 transport подключён к X6 passive path: CreateFileW с GENERIC_READ only; hid_open_path для passive read не используется.
- [x] Windows compilation и Win32ReadOnlyHidTests прошли в Actions #98.
- [ ] Расширенные runtime тесты timeout/cancel/disconnect/reopen добавлены; результат Windows CI ожидается. Физическая проверка X6 BLOCKED: нет доступа к целевому устройству.

### Этап 2 — Частично реализован, не закрыт
- [x] HID enumeration для нужных vendor families.
- [x] arrival/removal notifications.
- [x] 60s fallback enumeration.
- [x] device state и stale reading model.
- [ ] Интеграционные тесты жизненного цикла HID устройства и смены реального HID path (отдельно от named-pipe transport tests).

### Этап 3 — Частично реализован, не закрыт
- [x] Win32 tray icon и компактное меню.
- [x] HKCU Run toggle и локальный registry setting порога.
- [x] low-battery hysteresis и balloon notification.
- [ ] Полноценная панель устройств и UX ошибок.

### Этап 4 — Не начат
- [ ] Portable ZIP.
- [ ] Inno Setup installer/uninstaller.
- [ ] Установка/обновление/удаление smoke tests.

### Этап 5 — Не начат
- [ ] CPU/RAM/handle profiling.
- [ ] Soak test.
- [ ] Release Candidate.

### Этап 6 — Исследование; реализация отложена
- [x] AK820 Pro PID 0C45:8009/800A/880D/FDFD перечисляются отдельно.
- [x] Logitech G435 PID 046D:0ADF/0ACB перечисляются отдельно.
- [x] BatteryHub GPL-3.0 не копируется.
- [ ] Подтвердить протоколы по ревизиям до любой поддержки.
- [ ] Active-query остаётся выключенным и вне passive API.

## Текущая сессия

- Базовый репозиторий: eu6tace/PeriphCharge.
- Основной PR: #2, Draft.
- Последний зафиксированный исходный commit до этой сессии: cfecf732e6d895323c7a1009262731a864ee0103.
- Активная рабочая ветка для этого блока: work/phase-01-readonly-hid.
- Цель блока: заменить hid_open_path на Win32 read-only transport и устранить известную ошибку компиляции.
- Физическая проверка Attack Shark X6 не выполнялась.


## Обновление 2026-12-27 — выполнен блок безопасного HID transport

- [x] Удалены passive-path вызовы hid_open_path, hid_read_timeout и hid_close.
- [x] X6 passive input теперь использует отдельный Win32 ReadOnlyHidInput.
- [x] CreateFileW запрашивает GENERIC_READ, share mode READ|WRITE; API не предоставляет методов записи/Feature Reports.
- [x] Overlapped ReadFile имеет timeout, CancelIoEx, ожидание завершения отмены и RAII cleanup.
- [x] Добавлен тест закрытого transport и отказа на некорректном UTF-8 пути.
- [x] Assert-based проверки принудительно включены в Release для всех unit-test targets.
- [x] Исправлен оставшийся буквальный backslash-n в конце WM_COMMAND, обнаруженный после неполного исправления предыдущего commit.
- [x] Создана consolidated continuation ветка и PR #3 от точного head PR #2.
- [ ] Windows CI #98: vcpkg PASS; Configure ещё выполняется; Build/Test не запускались.
- [ ] Проверка реального открытия HID только с GENERIC_READ на Windows и физическом X6 остаётся незакрытой.

Текущая рабочая ветка: work/phase-01-readonly-hid.
Текущий PR: #3.
Текущий commit перед обновлением журнала: ad376100e35162a731e347b61db4db4ba6b08e74.
CI: https://github.com/eu6tace/PeriphCharge/actions/runs/52094868404


Последнее подтверждение CI: Actions #98 PASS (Configure, Build, Test) на source commit ad376100e35162a731e347b61db4db4ba6b08e74. Ledger-only commit 7bf3e6408145a9997fbcd1204078c989558964b0 имеет отдельный запуск #99; он выполняется. Это не подменяет физическую проверку X6.


## Обновление 2026-12-27 — аудит и тестирование transport (рабочий блок)

### Этап 0 — DONE
- [x] CI #98: Configure / Build / Test PASS.
- [x] CI #101: Configure / Build / Test PASS на актуальном commit с документационным обновлением.
- Подтверждение: https://github.com/eu6tace/PeriphCharge/actions/runs/52095041170

### Этап 1 — IN PROGRESS
- [x] Проверен текущий код: X6 открывается через ReadOnlyHidInput; пассивный путь не вызывает hid_open_path/hid_read_timeout/hid_close.
- [x] Найдена недостающая классификация Windows pipe disconnect errors; ERROR_BROKEN_PIPE, ERROR_NO_DATA и ERROR_PIPE_NOT_CONNECTED теперь считаются отключением.
- [x] Добавлены интеграционные Windows tests на получение данных, timeout/cancel, disconnect и повторное открытие transport.
- [ ] Новый Windows CI для этих интеграционных тестов — ожидается.
- [ ] Реальное HID disconnect/reconnect и проверка физического Attack Shark X6 — BLOCKED отсутствием доступа к Windows-машине с устройством.

Текущая рабочая ветка: work/phase-01-readonly-hid.
Текущий PR: #3.
Последний implementation commit до фиксации этого журнала: c49ee17af6573c504be66b8e45004b81159f0270.
Следующий шаг после успешного CI: закрыть оставшиеся runtime/device lifecycle проверки этапа 1, не переходя к этапу 2 раньше критериев приёмки.
