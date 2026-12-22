#include <windows.h>
#include <shellapi.h>
#include <dbt.h>
#include <hidsdi.h>
#include <hidapi.h>
#include "periphcharge/x6_driver.hpp"
#include "periphcharge/device_catalog.hpp"
#include "periphcharge/device_state.hpp"
#include <atomic>
#include <chrono>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>

namespace {
constexpr UINT WM_TRAY = WM_APP + 1;
constexpr UINT WM_REFRESH = WM_APP + 2;
constexpr UINT WM_LOW_BATTERY = WM_APP + 3;
constexpr UINT ID_TRAY = 1;
constexpr UINT ID_AUTOSTART = 1001;
constexpr UINT ID_EXIT = 1002;
constexpr UINT ID_THRESHOLD_10 = 1010;
constexpr UINT ID_THRESHOLD_20 = 1020;
constexpr UINT ID_THRESHOLD_30 = 1030;
constexpr wchar_t kClassName[] = L"PeriphChargeWindow";
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValue[] = L"PeriphCharge";
constexpr wchar_t kAppKey[] = L"Software\\PeriphCharge";
constexpr wchar_t kLowValue[] = L"LowBatteryThreshold";
constexpr wchar_t kHysteresisValue[] = L"NotificationHysteresis";
constexpr unsigned kStaleSeconds = 120;
constexpr auto kRescanInterval = std::chrono::seconds(60);
HDEVNOTIFY g_hidNotification = nullptr;
NOTIFYICONDATAW g_icon{};
std::atomic_bool g_running{true};
std::atomic_bool g_rescan{false};
std::mutex g_mutex;
std::wstring g_status = L"Searching for devices";
bool g_autostart = false;
std::uint8_t g_threshold = 20;
std::uint8_t g_hysteresis = 5;
std::chrono::steady_clock::time_point g_lastReading{};
bool g_hasReading = false;
pc::BatteryState g_battery{20, 5};
std::thread g_worker;

std::wstring widen(std::string_view value) { return std::wstring(value.begin(), value.end()); }
std::wstring GetStatus() { std::lock_guard lock(g_mutex); return g_status; }
void SetStatus(std::wstring value) { std::lock_guard lock(g_mutex); g_status = std::move(value); }

void ReadSetting(const wchar_t* name, DWORD fallback, DWORD& value) {
    value = fallback; HKEY key{};
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kAppKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return;
    DWORD type = 0, size = sizeof(value);
    if (RegQueryValueExW(key, name, nullptr, &type, reinterpret_cast<BYTE*>(&value), &size) != ERROR_SUCCESS || type != REG_DWORD || size != sizeof(value)) value = fallback;
    RegCloseKey(key);
}
void SaveSettings() {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kAppKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS) {
        DWORD t = g_threshold, h = g_hysteresis;
        RegSetValueExW(key, kLowValue, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&t), sizeof(t));
        RegSetValueExW(key, kHysteresisValue, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&h), sizeof(h));
        RegCloseKey(key);
    }
}
void LoadSettings() {
    DWORD t = 20, h = 5; ReadSetting(kLowValue, 20, t); ReadSetting(kHysteresisValue, 5, h);
    g_threshold = static_cast<std::uint8_t>(t <= 100 ? t : 20);
    g_hysteresis = static_cast<std::uint8_t>(h <= 100 ? h : 5);
    g_battery = pc::BatteryState(g_threshold, g_hysteresis);
    HKEY key{};
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        wchar_t value[2048]{}; DWORD type = 0, bytes = sizeof(value);
        g_autostart = RegQueryValueExW(key, kRunValue, nullptr, &type, reinterpret_cast<BYTE*>(value), &bytes) == ERROR_SUCCESS && type == REG_SZ;
        RegCloseKey(key);
    }
}
bool SetAutostart(bool enabled) {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS) return false;
    bool ok = false;
    if (enabled) {
        wchar_t path[32768]{}; const DWORD n = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
        if (n > 0 && n < std::size(path)) {
            const std::wstring command = L"\"" + std::wstring(path) + L"\"";
            ok = RegSetValueExW(key, kRunValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(command.c_str()), static_cast<DWORD>((command.size()+1)*sizeof(wchar_t))) == ERROR_SUCCESS;
        }
    } else {
        const auto rc = RegDeleteValueW(key, kRunValue);
        ok = rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
    }
    RegCloseKey(key); if (ok) g_autostart = enabled; return ok;
}
void NotifyLowBattery(std::uint8_t percent) {
    g_icon.uFlags = NIF_INFO;
    wcscpy_s(g_icon.szInfoTitle, L"PeriphCharge - low battery");
    const auto message = L"Attack Shark X6 battery is " + std::to_wstring(percent) + L"%.";
    wcsncpy_s(g_icon.szInfo, message.c_str(), _TRUNCATE);
    g_icon.dwInfoFlags = NIIF_WARNING;
    Shell_NotifyIconW(NIM_MODIFY, &g_icon);
}
void UpdateTray() {
    const auto status = GetStatus();
    g_icon.uFlags = NIF_TIP;
    wcsncpy_s(g_icon.szTip, status.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &g_icon);
}
void Monitor(HWND hwnd) {
    pc::AttackSharkX6Driver driver;
    auto lastScan = std::chrono::steady_clock::time_point{};
    while (g_running.load()) {
        lastScan = std::chrono::steady_clock::now();
        bool x6Found = false;
        std::wstring detections;
        auto* list = hid_enumerate(0, 0);
        for (auto* item = list; item && g_running.load(); item = item->next) {
            const auto* revision = pc::find_device_revision(item->vendor_id, item->product_id);
            std::wstring entry;
            if (revision) entry = widen(revision->family) + L" " + widen(revision->revision);
            else {
                wchar_t id[32]{};
                swprintf_s(id, L"Unknown HID %04X:%04X", item->vendor_id, item->product_id);
                entry = id;
            }
            if (detections.find(entry) == std::wstring::npos) {
                if (!detections.empty()) detections += L"; ";
                detections += entry;
            }
            if (!driver.matches(item->vendor_id, item->product_id, item->interface_number, item->usage_page)) continue;
            x6Found = true;
            hid_device* dev = hid_open_path(item->path);
            if (!dev) { SetStatus(L"Attack Shark X6 detected; interface busy"); break; }
            SetStatus(L"Attack Shark X6 connected; waiting for passive report");
            PostMessageW(hwnd, WM_REFRESH, 0, 0);
            unsigned char report[65]{};
            while (g_running.load()) {
                const int n = hid_read_timeout(dev, report, sizeof(report), 1000);
                if (n < 0 || g_rescan.exchange(false) || std::chrono::steady_clock::now() - lastScan >= kRescanInterval) break;
                if (n == 0) {
                    bool stale = false;
                    {
                        std::lock_guard lock(g_mutex);
                        stale = g_hasReading && std::chrono::steady_clock::now() - g_lastReading > std::chrono::seconds(kStaleSeconds);
                        if (stale) g_status = L"Attack Shark X6: last battery reading is stale";
                    }
                    if (stale) PostMessageW(hwnd, WM_REFRESH, 0, 0);
                    continue;
                }
                const auto reading = driver.parse(std::span<const std::uint8_t>(report, static_cast<std::size_t>(n)));
                if (reading) {
                    bool notify = false;
                    {
                        std::lock_guard lock(g_mutex);
                        g_hasReading = true; g_lastReading = std::chrono::steady_clock::now();
                        g_status = L"Attack Shark X6: " + std::to_wstring(reading->percent) + L"%";
                        notify = g_battery.update(reading->percent);
                    }
                    if (notify) PostMessageW(hwnd, WM_LOW_BATTERY, reading->percent, 0);
                    PostMessageW(hwnd, WM_REFRESH, 0, 0);
                }
            }
            hid_close(dev);
            break;
        }
        hid_free_enumeration(list);
        if (!x6Found) {
            std::lock_guard lock(g_mutex);
            g_hasReading = false;
            g_status = detections.empty() ? L"No HID devices detected" : L"Detected; battery protocol unavailable: " + detections;
        }
        PostMessageW(hwnd, WM_REFRESH, 0, 0);
        for (int i = 0; i < 10 && g_running.load(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_REFRESH) { UpdateTray(); return 0; }
    if (msg == WM_LOW_BATTERY) { NotifyLowBattery(static_cast<std::uint8_t>(wParam)); return 0; }
    if (msg == WM_DEVICECHANGE) { g_rescan.store(true); PostMessageW(hwnd, WM_REFRESH, 0, 0); return 0; }
    if (msg == WM_TRAY && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)) {
        HMENU menu = CreatePopupMenu(); if (!menu) return 0;
        const auto status = GetStatus();
        AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, 2001, status.c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING | ((g_threshold == 10) ? MF_CHECKED : 0), ID_THRESHOLD_10, L"Low battery alert: 10%");
        AppendMenuW(menu, MF_STRING | ((g_threshold == 20) ? MF_CHECKED : 0), ID_THRESHOLD_20, L"Low battery alert: 20%");
        AppendMenuW(menu, MF_STRING | ((g_threshold == 30) ? MF_CHECKED : 0), ID_THRESHOLD_30, L"Low battery alert: 30%");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING | (g_autostart ? MF_CHECKED : 0), ID_AUTOSTART, L"Launch at Windows sign-in");
        AppendMenuW(menu, MF_STRING, ID_EXIT, L"Exit PeriphCharge");
        POINT pt{}; GetCursorPos(&pt); SetForegroundWindow(hwnd);
        const UINT cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(menu);
        if (cmd == ID_AUTOSTART) SetAutostart(!g_autostart);
        if (cmd == ID_THRESHOLD_10 || cmd == ID_THRESHOLD_20 || cmd == ID_THRESHOLD_30) {
            g_threshold = cmd == ID_THRESHOLD_10 ? 10 : (cmd == ID_THRESHOLD_20 ? 20 : 30);
            {
                std::lock_guard lock(g_mutex);
                g_battery = pc::BatteryState(g_threshold, g_hysteresis);
            }
            SaveSettings();
        }
        if (cmd == ID_EXIT) DestroyWindow(hwnd);
        return 0;
    }
    if (msg == WM_DESTROY) {
        g_running.store(false); Shell_NotifyIconW(NIM_DELETE, &g_icon); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    LoadSettings();
    if (hid_init() != 0) return 1;
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = instance; wc.lpszClassName = kClassName;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) { hid_exit(); return 2; }
    HWND hwnd = CreateWindowExW(0, kClassName, L"PeriphCharge", 0, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (!hwnd) { hid_exit(); return 3; }
    g_icon.cbSize = sizeof(g_icon); g_icon.hWnd = hwnd; g_icon.uID = ID_TRAY;
    g_icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; g_icon.uCallbackMessage = WM_TRAY;
    g_icon.hIcon = LoadIconW(nullptr, IDI_INFORMATION);
    wcscpy_s(g_icon.szTip, L"PeriphCharge - starting");
    if (!Shell_NotifyIconW(NIM_ADD, &g_icon)) { DestroyWindow(hwnd); hid_exit(); return 4; }
    Shell_NotifyIconW(NIM_SETVERSION, &g_icon);
    GUID hidGuid{};
    HidD_GetHidGuid(&hidGuid);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    filter.dbcc_classguid = hidGuid;
    g_hidNotification = RegisterDeviceNotificationW(hwnd, &filter, DEVICE_NOTIFY_WINDOW_HANDLE);
    g_worker = std::thread(Monitor, hwnd);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) { TranslateMessage(&message); DispatchMessageW(&message); }
    g_running.store(false);
    if (g_hidNotification) UnregisterDeviceNotification(g_hidNotification);
    if (g_worker.joinable()) g_worker.join();
    hid_exit(); SaveSettings(); return 0;
}
