#include <windows.h>
#include <shellapi.h>
#include <hidapi.h>
#include "periphcharge/x6_driver.hpp"
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr UINT WM_TRAY = WM_APP + 1;
constexpr UINT WM_STATUS = WM_APP + 2;
constexpr UINT ID_TRAY = 1;
constexpr wchar_t kClassName[] = L"PeriphChargeWindow";
NOTIFYICONDATAW g_icon{};
std::atomic_bool g_running{true};
std::mutex g_statusMutex;
std::wstring g_status = L"Searching for supported devices";
std::thread g_worker;

void SetStatus(std::wstring status) {
    std::lock_guard lock(g_statusMutex);
    g_status = std::move(status);
}

std::wstring GetStatus() {
    std::lock_guard lock(g_statusMutex);
    return g_status;
}

void UpdateTray() {
    const auto status = GetStatus();
    g_icon.uFlags = NIF_TIP;
    wcsncpy_s(g_icon.szTip, status.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &g_icon);
}

void MonitorX6(HWND hwnd) {
    pc::AttackSharkX6Driver driver;
    while (g_running.load()) {
        bool found = false;
        auto* list = hid_enumerate(0x1D57, 0x0000);
        for (auto* item = list; item && g_running.load(); item = item->next) {
            if (!driver.matches(item->vendor_id, item->product_id,
                                item->interface_number, item->usage_page)) continue;
            found = true;
            SetStatus(L"Attack Shark X6: waiting for battery report");
            PostMessageW(hwnd, WM_STATUS, 0, 0);
            hid_device* dev = hid_open_path(item->path);
            if (!dev) {
                SetStatus(L"Attack Shark X6 detected; HID interface is busy");
                PostMessageW(hwnd, WM_STATUS, 0, 0);
                break;
            }
            unsigned char report[65]{};
            while (g_running.load()) {
                const int n = hid_read_timeout(dev, report, sizeof(report), 1000);
                if (n < 0) break;
                if (n == 0) continue;
                const auto reading = driver.parse(std::span<const std::uint8_t>(report, static_cast<std::size_t>(n)));
                if (reading) {
                    SetStatus(L"Attack Shark X6: " + std::to_wstring(reading->percent) + L"%");
                    PostMessageW(hwnd, WM_STATUS, 0, 0);
                }
            }
            hid_close(dev);
            break;
        }
        hid_free_enumeration(list);
        if (!found) SetStatus(L"No supported device connected");
        PostMessageW(hwnd, WM_STATUS, 0, 0);
        for (int i = 0; i < 10 && g_running.load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_STATUS) { UpdateTray(); return 0; }
    if (msg == WM_TRAY && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)) {
        HMENU menu = CreatePopupMenu();
        const auto status = GetStatus();
        AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, 1001, status.c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, 1002, L"Exit");
        POINT pt{}; GetCursorPos(&pt); SetForegroundWindow(hwnd);
        TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(menu);
        return 0;
    }
    if (msg == WM_COMMAND && LOWORD(wParam) == 1002) { DestroyWindow(hwnd); return 0; }
    if (msg == WM_DESTROY) {
        g_running.store(false);
        Shell_NotifyIconW(NIM_DELETE, &g_icon);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    if (hid_init() != 0) return 1;
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = instance; wc.lpszClassName = kClassName;
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(0, kClassName, L"PeriphCharge", 0, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (!hwnd) { hid_exit(); return 2; }

    g_icon.cbSize = sizeof(g_icon); g_icon.hWnd = hwnd; g_icon.uID = ID_TRAY;
    g_icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; g_icon.uCallbackMessage = WM_TRAY;
    g_icon.hIcon = LoadIconW(nullptr, IDI_INFORMATION);
    wcscpy_s(g_icon.szTip, L"PeriphCharge - starting");
    Shell_NotifyIconW(NIM_ADD, &g_icon);

    g_worker = std::thread(MonitorX6, hwnd);
    MSG msg{}; while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_running.store(false);
    if (g_worker.joinable()) g_worker.join();
    hid_exit();
    return 0;
}
