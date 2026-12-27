# PeriphCharge — фиксированная дорожная карта

Этот документ — единый источник истины по порядку работ. Номера и названия этапов фиксированы. Этап закрывается только после выполнения критериев приёмки.

## Правила ведения

- Один активный этап за раз; следующий не начинается, пока критерии текущего не закрыты.
- Статусы подтверждаются конкретными commit и CI jobs.
- Windows CI PASS не означает физическую проверку устройства.
- Отсутствие аппаратуры явно фиксируется как внешний блокер.
- Passive drivers только разбирают входящие HID input reports. Никаких HID Output/Feature writes, переключения режимов или запросов состояния.
- Active-query drivers — отдельная архитектура, opt-in и OFF по умолчанию.

## Этапы (порядок фиксирован)

| ID | Этап | Критерий закрытия |
|---|---|---|
| 0 | Репозиторий и воспроизводимая сборка | Чистый Windows x64 Configure/Build/Test на зафиксированном commit; зависимости и CI воспроизводимы. |
| 1 | Безопасное HID-ядро и Attack Shark X6 passive | Win32 transport открывает X6 с GENERIC_READ only; точный tuple 1D57:FA62/interface 2/usage page 0x000A; парсер отчёта 03 55 40 01 + процент; FA56 только detect-only; timeout/cancel/disconnect/close корректны; parser и transport tests; Windows CI PASS; физическая проверка X6. |
| 2 | Каталог устройств и жизненный цикл | Multi-device discovery; arrival/removal; 60s reconciliation; stale readings; неизвестные PID detection-only; тесты отключения/повторного подключения реального HID path. |
| 3 | Win32 tray и пользовательские настройки | Полноценная панель устройств; HKCU Run; local-only settings; low-battery notifications с hysteresis; корректное завершение потоков и уведомлений. |
| 4 | Дистрибуция | Portable ZIP и Inno Setup installer; install/uninstall/upgrade smoke checks; лицензии и notices в комплекте. |
| 5 | Производительность и Release Candidate | CPU/RAM/handle profiling на idle и подключённом X6; длительный soak test; clean Windows CI; RC checklist и release artifacts. |
| 6 | Дополнительные аппаратные протоколы | Исследование аппаратных ревизий AK820 Pro и G435; подтверждённые протоколы отдельно; неизвестные ревизии detection-only. Любой active-query — отдельный opt-in драйвер, OFF по умолчанию, с явными рисками. |

## Текущий статус

### Этап 0 — DONE
- [x] C++20/CMake scaffold и vcpkg manifest.
- [x] Windows GitHub Actions workflow.
- [x] Windows x64 Configure / Build / Test PASS на нескольких commits; последний подтверждённый run #109 также PASS.
- [x] MSVC compile error в Win32 tray обработчике исправлена.

### Этап 1 — IN PROGRESS
- [x] X6 parser проверяет префикс 03 55 40 01 и процент 0–100; проверены корректные, короткие и некорректные отчёты.
- [x] Совпадение X6 только по VID/PID/interface/usage page: 1D57:FA62 / interface 2 / usage page 0x000A.
- [x] 1D57:FA56 остаётся detect-only.
- [x] Отдельный Win32 ReadOnlyHidInput использует CreateFileW с GENERIC_READ only и overlapped ReadFile; passive path не вызывает hid_open_path/hid_read_timeout/hid_close.
- [x] Timeout/cancel, disconnect classification, invalid UTF-8 path и deterministic close реализованы.
- [x] Named-pipe Win32 integration tests: data delivery, timeout/cancellation с повторным чтением, disconnect, close/reopen.
- [x] Windows CI run #109: Configure, Build и Test PASS на commit c6ec9ec97bae53492f594821bcd84e95ecffa3a7. Job build: 161084849530.
- [ ] Физическая проверка на Attack Shark X6: BLOCKED — нет подтверждённой сессии на Windows-машине с целевым устройством. Named-pipe tests не подменяют HID hardware validation.

### Этап 2 — частично реализован, не закрыт
- [x] HID enumeration для нужных vendor families.
- [x] Arrival/removal notifications.
- [x] 60s fallback enumeration.
- [x] Device state и stale reading model.
- [ ] Интеграционные тесты жизненного цикла реального HID устройства и смены HID path. Не начинать этап 2 до закрытия этапа 1.

### Этап 3 — частично реализован, не закрыт
- [x] Win32 tray icon и компактное меню.
- [x] HKCU Run toggle и локальный registry setting порога.
- [x] Low-battery hysteresis и balloon notification.
- [ ] Полноценная панель устройств и UX ошибок.

### Этап 4 — TODO
- [ ] Portable ZIP.
- [ ] Inno Setup installer/uninstaller.
- [ ] Установка/обновление/удаление smoke tests.

### Этап 5 — TODO
- [ ] CPU/RAM/handle profiling.
- [ ] Soak test.
- [ ] Release Candidate.

### Этап 6 — исследование; реализация отложена
- [x] AK820 Pro PID 0C45:8009/800A/880D/FDFD перечисляются отдельно.
- [x] Logitech G435 PID 046D:0ADF/0ACB перечисляются отдельно.
- [x] BatteryHub GPL-3.0 source не копируется.
- [ ] Подтвердить протоколы по аппаратным ревизиям до любой поддержки.
- [ ] Active-query остаётся выключенным и вне passive API.

## Последний подтверждённый рабочий блок

- Репозиторий: eu6tace/PeriphCharge.
- Ветка: `work/phase-01-readonly-hid`.
- PR: [#3](https://github.com/eu6tace/PeriphCharge/pull/3), Draft.
- Проверенный HEAD: `c6ec9ec97bae53492f594821bcd84e95ecffa3a7`.
- Windows Actions run #109: [PASS](https://github.com/eu6tace/PeriphCharge/actions/runs/52095764386).
- Jobs: Configure PASS, Build PASS, Test PASS.
- Следующая работа: закрыть аппаратную проверку X6, когда появится доступ к целевой Windows-машине и устройству. До этого этап 1 остаётся IN PROGRESS; этап 2 не начинать.
