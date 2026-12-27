#include <windows.h>
#include <dbt.h>
#include <shellapi.h>
#include <hidapi.h>

#include "periphcharge/device_registry.hpp"
#include "periphcharge/device_state.hpp"
#include "periphcharge/low_battery.hpp"
#include "periphcharge/win32_readonly_hid.hpp"
#include "periphcharge/x6_driver.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <span>
#include <thread>
#include <vector>

namespace {
constexpr UINT WM_TRAY = WM_APP + 1;
constexpr UINT WM_STATUS = WM_APP + 2;
constexpr UINT WM_LOW_BATTERY = WM_APP + 3;
constexpr UINT ID_TRAY = 1;
constexpr UINT ID_EXIT = 1002;
constexpr UINT ID_THRESHOLD_10 = 1003;
constexpr UINT ID_THRESHOLD_20 = 1004;
constexpr UINT ID_THRESHOLD_30 = 1005;
constexpr UINT ID_AUTOSTART = 1006;
constexpr auto kFullEnumerationInterval = std::chrono::seconds(60);
constexpr wchar_t kClassName[] = L"PeriphChargeWindow";
constexpr auto kStaleAfterMs = std::uint64_t{120000};

NOTIFYICONDATAW g_icon{};
std::atomic_bool g_running{true};
std::atomic_uint8_t g_lowBatteryThreshold{20};
constexpr wchar_t kSettingsKey[] = L"Software\\PeriphCharge";
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValue[] = L"PeriphCharge";
std::mutex g_viewMutex;
std::vector<std::wstring> g_deviceLines{L"Searching for HID devices..."};
std::thread g_worker;
std::atomic_bool g_rescanRequested{true};
HDEVNOTIFY g_hidNotification = nullptr;

void PublishView(const std::vector<std::wstring>& lines, HWND hwnd) {
    {
        std::lock_guard lock(g_viewMutex);
        g_deviceLines = lines;
    }
    PostMessageW(hwnd, WM_STATUS, 0, 0);
}

std::vector<std::wstring> GetView() {
    std::lock_guard lock(g_viewMutex);
    return g_deviceLines;
}

std::wstring BuildTooltip(const std::vector<std::wstring>& lines) {
    if (lines.empty()) return L"PeriphCharge - no supported devices";
    std::wstring result = L"PeriphCharge: ";
    result += lines.front();
    if (lines.size() > 1) result += L" (+" + std::to_wstring(lines.size() - 1) + L")";
    return result;
}

void UpdateTray() {
    const auto lines = GetView();
    const auto tip = BuildTooltip(lines);
    g_icon.uFlags = NIF_TIP;
    wcsncpy_s(g_icon.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &g_icon);
}

std::wstring DeviceLabel(const pc::DiscoveredDevice& device) {
    if (const auto* known = pc::findKnownDevice(device.vid, device.pid)) {
        return std::wstring(known->name.begin(), known->name.end());
    }
    return L"Unknown HID " + std::to_wstring(device.vid) + L":" + std::to_wstring(device.pid);
}

std::wstring FormatDevice(const pc::DeviceView& view) {
    std::wstring line = DeviceLabel(view.device) + L" - ";
    if (!view.connected) return line + L"Disconnected";
    if (view.battery) {
        line += std::to_wstring(view.battery->percent) + L"%";
        if (view.reading_state == pc::ReadingState::Stale) line += L" (stale)";
        return line;
    }
    if (view.device.vid == 0x1D57 && view.device.pid == 0xFA62)
        return line + L"Waiting for passive battery report";
    return line + L"Detected; battery protocol not enabled";
}

DWORD ReadSettingDword(const wchar_t* name, DWORD fallback) {
    HKEY key{};
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kSettingsKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return fallback;
    DWORD value = fallback, type = 0, bytes = sizeof(value);
    const auto status = RegQueryValueExW(key, name, nullptr, &type,
        reinterpret_cast<BYTE*>(&value), &bytes);
    RegCloseKey(key);
    return status == ERROR_SUCCESS && type == REG_DWORD && bytes == sizeof(value) ? value : fallback;
}

bool WriteSettingDword(const wchar_t* name, DWORD value) {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kSettingsKey, 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;
    const auto status = RegSetValueExW(key, name, 0, REG_DWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(value));
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

bool IsAutostartEnabled() {
    HKEY key{};
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;
    DWORD bytes = 0;
    const auto status = RegQueryValueExW(key, kRunValue, nullptr, nullptr, nullptr, &bytes);
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

bool SetAutostart(bool enabled) {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;
    LONG status = ERROR_SUCCESS;
    if (enabled) {
        std::vector<wchar_t> path(32768);
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size()) status = ERROR_INSUFFICIENT_BUFFER;
        else {
            std::wstring command = L"\"" + std::wstring(path.data(), length) + L"\"";
            status = RegSetValueExW(key, kRunValue, 0, REG_SZ,
                reinterpret_cast<const BYTE*>(command.c_str()),
                static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
        }
    } else {
        status = RegDeleteValueW(key, kRunValue);
        if (status == ERROR_FILE_NOT_FOUND) status = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

std::uint64_t MonotonicMs() {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}

void MonitorDevices(HWND hwnd) {
    pc::AttackSharkX6Driver x6Driver;
    pc::DeviceStateStore states;
    pc::LowBatteryPolicy lowBattery;
    pc::ReadOnlyHidInput x6Handle;
    std::string openPath;
    auto nextEnumeration = std::chrono::steady_clock::time_point{};

    while (g_running.load()) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= nextEnumeration || g_rescanRequested.exchange(false)) {
            std::vector<pc::DiscoveredDevice> discovered;
            auto* list = hid_enumerate(0, 0);
            for (auto* item = list; item && g_running.load(); item = item->next) {
                // Only list the requested device families. Unknown PIDs from these
                // vendors are shown as detection-only and are never opened.
                if (item->vendor_id != 0x1D57 && item->vendor_id != 0x0C45 &&
                    item->vendor_id != 0x046D) continue;

                pc::DiscoveredDevice device;
                device.path = item->path ? item->path : "";
                device.name = "HID device";
                device.vid = item->vendor_id;
                device.pid = item->product_id;
                device.interface_number = item->interface_number;
                device.usage_page = item->usage_page;
                discovered.push_back(std::move(device));
            }

            std::string desiredX6Path;
            for (const auto& device : discovered) {
                if (x6Driver.matches(device.vid, device.pid,
                                     device.interface_number, device.usage_page)) {
                    desiredX6Path = device.path;
                    break;
                }
            }

            states.reconcile(discovered);
            if (desiredX6Path != openPath) {
                x6Handle.close();
                openPath.clear();
                if (!desiredX6Path.empty()) {
                    if (x6Handle.openUtf8Path(desiredX6Path)) openPath = desiredX6Path;
                }
            }
            hid_free_enumeration(list);
            nextEnumeration = now + kFullEnumerationInterval;
        }

        if (x6Handle) {
            std::array<std::uint8_t, 65> report{};
            std::size_t count = 0;
            const auto result = x6Handle.read(report, 1000, count);
            if (result == pc::HidReadResult::Disconnected || result == pc::HidReadResult::Error) {
                x6Handle.close();
                openPath.clear();
                nextEnumeration = std::chrono::steady_clock::now();
            } else if (result == pc::HidReadResult::Data && count > 0) {
                const auto reading = x6Driver.parse(
                    std::span<const std::uint8_t>(report.data(), count));
                if (reading) {
                    (void)states.update_reading(openPath, *reading, MonotonicMs());
                    if (lowBattery.observe(openPath, reading->percent, g_lowBatteryThreshold.load()))
                        PostMessageW(hwnd, WM_LOW_BATTERY, reading->percent, 0);
                }
            }
        } else {
            for (int i = 0; i < 10 && g_running.load(); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        std::vector<std::wstring> lines;
        for (const auto& view : states.snapshot(MonotonicMs(), kStaleAfterMs))
            lines.push_back(FormatDevice(view));
        if (lines.empty()) lines.push_back(L"No matching HID devices");
        PublishView(lines, hwnd);
    }

    x6Handle.close();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DEVICECHANGE &&
        (wParam == DBT_DEVICEARRIVAL || wParam == DBT_DEVICEREMOVECOMPLETE)) {
        g_rescanRequested.store(true);
        return 0;
    }
    if (msg == WM_STATUS) { UpdateTray(); return 0; }
    if (msg == WM_LOW_BATTERY) {
        NOTIFYICONDATAW notification{};
        notification.cbSize = sizeof(notification);
        notification.hWnd = hwnd;
        notification.uID = ID_TRAY;
        notification.uFlags = NIF_INFO;
        notification.dwInfoFlags = NIIF_WARNING;
        wcscpy_s(notification.szInfoTitle, L"PeriphCharge - low battery");
        swprintf_s(notification.szInfo, L"Attack Shark X6 battery is at %u%%", static_cast<unsigned>(wParam));
        Shell_NotifyIconW(NIM_MODIFY, &notification);
        return 0;
    }
    if (msg == WM_TRAY && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)) {
        HMENU menu = CreatePopupMenu();
        const auto lines = GetView();
        UINT command = 2000;
        for (const auto& line : lines) {
            AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, command++, line.c_str());
        }
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        const auto threshold = g_lowBatteryThreshold.load();
        AppendMenuW(menu, MF_STRING | (threshold == 10 ? MF_CHECKED : 0), ID_THRESHOLD_10, L"Low battery alert: 10%");
        AppendMenuW(menu, MF_STRING | (threshold == 20 ? MF_CHECKED : 0), ID_THRESHOLD_20, L"Low battery alert: 20%");
        AppendMenuW(menu, MF_STRING | (threshold == 30 ? MF_CHECKED : 0), ID_THRESHOLD_30, L"Low battery alert: 30%");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING | (IsAutostartEnabled() ? MF_CHECKED : 0), ID_AUTOSTART, L"Start with Windows");
        AppendMenuW(menu, MF_STRING, ID_EXIT, L"Exit");
        POINT pt{}; GetCursorPos(&pt); SetForegroundWindow(hwnd);
        TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(menu);
        return 0;
    }
    if (msg == WM_COMMAND) {
        const UINT command = LOWORD(wParam);
        if (command == ID_EXIT) { DestroyWindow(hwnd); return 0; }
        if (command == ID_AUTOSTART) { (void)SetAutostart(!IsAutostartEnabled()); return 0; }
        DWORD threshold = 0;
        if (command == ID_THRESHOLD_10) threshold = 10;
        else if (command == ID_THRESHOLD_20) threshold = 20;
        else if (command == ID_THRESHOLD_30) threshold = 30;
        if (threshold != 0 && WriteSettingDword(L"LowBatteryThreshold", threshold)) {
            g_lowBatteryThreshold.store(static_cast<std::uint8_t>(threshold));
        }
        return 0;
    }
    if (msg == WM_DESTROY) {
        g_running.store(false);
        if (g_hidNotification) {
            UnregisterDeviceNotification(g_hidNotification);
            g_hidNotification = nullptr;
        }
        Shell_NotifyIconW(NIM_DELETE, &g_icon);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    const DWORD savedThreshold = ReadSettingDword(L"LowBatteryThreshold", 20);
    g_lowBatteryThreshold.store(savedThreshold == 10 || savedThreshold == 20 || savedThreshold == 30
        ? static_cast<std::uint8_t>(savedThreshold) : 20);
    if (hid_init() != 0) return 1;
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.lpszClassName = kClassName;
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(0, kClassName, L"PeriphCharge", 0,
        0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (!hwnd) { hid_exit(); return 2; }

    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    filter.dbcc_classguid = GUID{0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};
    g_hidNotification = RegisterDeviceNotificationW(hwnd, &filter, DEVICE_NOTIFY_WINDOW_HANDLE);

    g_icon.cbSize = sizeof(g_icon);
    g_icon.hWnd = hwnd;
    g_icon.uID = ID_TRAY;
    g_icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_icon.uCallbackMessage = WM_TRAY;
    g_icon.hIcon = LoadIconW(nullptr, IDI_INFORMATION);
    wcscpy_s(g_icon.szTip, L"PeriphCharge - starting");
    Shell_NotifyIconW(NIM_ADD, &g_icon);

    g_worker = std::thread(MonitorDevices, hwnd);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    g_running.store(false);
    if (g_worker.joinable()) g_worker.join();
    hid_exit();
    return 0;
}
