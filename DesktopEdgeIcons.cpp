#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define NOMINMAX 1
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <initguid.h>
#include <oleacc.h>
#include <algorithm>

// Windows 10+ API missing from older MinGW headers.
extern "C" WINUSERAPI UINT WINAPI GetDpiForWindow(HWND);

namespace {
constexpr wchar_t windowClass[] = L"DesktopEdgeIcons.Tray.1";
constexpr UINT trayMessage = WM_APP + 1;
constexpr UINT toggleMessage = WM_APP + 2;
constexpr UINT pollInterval = 100;
constexpr int edgeWidth = 12;
constexpr int extraMargin = 40;
constexpr int hideDelay = 850;

HWND listIn(HWND root) {
    HWND view = FindWindowExW(root, nullptr, L"SHELLDLL_DefView", nullptr);
    return view ? FindWindowExW(view, nullptr, L"SysListView32", nullptr) : nullptr;
}

HWND desktopList() {
    HWND shell = GetShellWindow();
    if (!shell) return nullptr;
    if (HWND list = listIn(shell)) return list;
    DWORD shellPid = 0;
    GetWindowThreadProcessId(shell, &shellPid);
    HWND worker = nullptr;
    while ((worker = FindWindowExW(nullptr, worker, L"WorkerW", nullptr))) {
        DWORD pid = 0;
        GetWindowThreadProcessId(worker, &pid);
        if (pid == shellPid) {
            if (HWND list = listIn(worker)) return list;
        }
    }
    return nullptr;
}

bool systemHidesIcons() {
    DWORD hidden = 0;
    DWORD size = sizeof(hidden);
    RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced",
        L"HideIcons", RRF_RT_REG_DWORD, nullptr, &hidden, &size);
    return hidden != 0;
}

// Query only the bounds of the icons. Keep the entire left strip usable,
// including gaps between rows and the space below the last icon.
LONG iconBoundary(HWND list, const RECT& work, int margin) {
    LONG right = work.left;
    IAccessible* accessible = nullptr;
    if (SUCCEEDED(AccessibleObjectFromWindow(list, OBJID_CLIENT, IID_IAccessible,
            reinterpret_cast<void**>(&accessible))) && accessible) {
        long count = 0;
        accessible->get_accChildCount(&count);
        VARIANT item = {};
        item.vt = VT_I4;
        for (long index = 1; index <= count; ++index) {
            item.lVal = index;
            long x, y, width, height;
            if (accessible->accLocation(&x, &y, &width, &height, item) != S_OK) continue;
            POINT center = {x + width/2, y + height/2};
            if (PtInRect(&work, center)) right = std::max(right, x + width);
        }
        accessible->Release();
    }
    if (right == work.left) right += (work.right - work.left) / 3;
    return std::min(work.right, right + margin);
}

bool inUse(HWND list) {
    if ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) |
         GetAsyncKeyState(VK_MBUTTON)) & 0x8000) return true;
    GUITHREADINFO info = {};
    info.cbSize = sizeof(info);
    if (GetGUIThreadInfo(0, &info) &&
        (info.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE | GUI_INMOVESIZE))) return true;
    HWND edit = FindWindowExW(list, nullptr, L"Edit", nullptr);
    return edit && IsWindowVisible(edit);
}

struct Desktop {
    HWND list = nullptr;
    HMONITOR monitor = nullptr;
    LONG boundary = 0;
    bool hiddenByUs = false;
    bool paused = false;
    bool revealed = false;
    bool measuring = true;
    ULONGLONG lastInside = 0;
    ULONGLONG lastCheck = 0;

    void restore() {
        if (hiddenByUs && list && list == desktopList() && !systemHidesIcons())
            ShowWindowAsync(list, SW_SHOWNA);
        hiddenByUs = false;
    }

    void toggle() {
        paused = !paused;
        restore();
        revealed = false;
        lastInside = 0;
    }

    void update(POINT point, ULONGLONG now) {
        if (paused) return;
        if (!IsWindow(list) || now - lastCheck >= 1500) {
            lastCheck = now;
            HWND current = desktopList();
            if (current != list) {
                list = current;
                hiddenByUs = false;
                revealed = false;
                measuring = true;
                lastInside = 0;
            }
        }
        if (!list) return;
        bool visible = (GetWindowLongPtrW(list, GWL_STYLE) & WS_VISIBLE) != 0;
        if (visible && revealed) hiddenByUs = false;

        HMONITOR screen = MonitorFromPoint(point, MONITOR_DEFAULTTONULL);
        MONITORINFO info = {};
        info.cbSize = sizeof(info);
        if (!screen || !GetMonitorInfoW(screen, &info)) return;
        UINT dpi = GetDpiForWindow(list);
        const RECT& work = info.rcWork;
        bool atEdge = PtInRect(&work, point) &&
                      point.x < work.left + MulDiv(edgeWidth, dpi, 96);
        if (!visible && !atEdge) return;

        HWND root = GetAncestor(list, GA_ROOT);
        HWND under = GetAncestor(WindowFromPoint(point), GA_ROOT);
        bool onDesktop = under && (under == root || under == GetShellWindow());
        if (atEdge && onDesktop) {
            lastInside = now;
            if (!visible) {
                if (systemHidesIcons()) return;
                if (!ShowWindowAsync(list, SW_SHOWNA)) return;
                revealed = true;
                measuring = true;
                return;
            }
            revealed = true;
        }
        if (!visible) return;
        if (inUse(list)) {
            lastInside = now;
            measuring = true;
            return;
        }
        if (revealed && (measuring || monitor != screen)) {
            monitor = screen;
            boundary = iconBoundary(list, work, MulDiv(extraMargin, dpi, 96));
            measuring = false;
        }
        if (revealed && onDesktop && PtInRect(&work, point) && point.x < boundary)
            lastInside = now;
        if (now - lastInside < hideDelay) return;
        if (list == desktopList() && !systemHidesIcons() && ShowWindowAsync(list, SW_HIDE)) {
            hiddenByUs = true;
            revealed = false;
        }
    }
};

Desktop desktop;
NOTIFYICONDATAW tray = {};
UINT taskbarCreated = 0;
bool menuOpen = false;
bool trayReady = false;

void showTray() {
    lstrcpynW(tray.szTip, desktop.paused ? L"桌面图标常显 · 单击启用自动隐藏" :
        L"桌面图标自动隐藏 · 靠左显示 · 单击常显", ARRAYSIZE(tray.szTip));
    trayReady = (trayReady && Shell_NotifyIconW(NIM_MODIFY, &tray)) ||
                Shell_NotifyIconW(NIM_ADD, &tray);
    if (!trayReady) desktop.restore();
}

enum MenuCommand : UINT { toggleIcons = 1, exitApp, toggleTaskbar };

APPBARDATA taskbarData() {
    APPBARDATA data = {};
    data.cbSize = sizeof(data);
    data.hWnd = FindWindowW(L"Shell_TrayWnd", nullptr);
    return data;
}

bool setTaskbarAutoHide(bool enabled) {
    APPBARDATA data = taskbarData();
    if (!data.hWnd) return false;

    // Windows owns this setting. Preserve the other appbar flags.
    const auto state = SHAppBarMessage(ABM_GETSTATE, &data);
    data.lParam = enabled ? state | ABS_AUTOHIDE : state & ~ABS_AUTOHIDE;
    SHAppBarMessage(ABM_SETSTATE, &data);
    // ABM_SETSTATE always returns TRUE, so verify the resulting state.
    return ((SHAppBarMessage(ABM_GETSTATE, &data) & ABS_AUTOHIDE) != 0) == enabled;
}

HMENU createTrayMenu() {
    HMENU menu = CreatePopupMenu();
    if (!menu) return nullptr;
    AppendMenuW(menu, MF_STRING, toggleIcons, desktop.paused ? L"启用左侧显示" : L"始终显示桌面图标");
    APPBARDATA data = taskbarData();
    UINT flags = MF_STRING;
    if (!data.hWnd) flags |= MF_GRAYED;
    else if (SHAppBarMessage(ABM_GETSTATE, &data) & ABS_AUTOHIDE) flags |= MF_CHECKED;
    AppendMenuW(menu, flags, toggleTaskbar, L"自动隐藏任务栏（Windows 设置）");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, exitApp, L"退出并恢复图标");
    return menu;
}

void popup(HWND window) {
    POINT cursor;
    if (!GetCursorPos(&cursor)) return;
    HMENU menu = createTrayMenu();
    if (!menu) return;
    const bool wasChecked = (GetMenuState(menu, toggleTaskbar, MF_BYCOMMAND) & MF_CHECKED) != 0;
    menuOpen = true;
    SetForegroundWindow(window);
    int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                 cursor.x, cursor.y, 0, window, nullptr);
    PostMessageW(window, WM_NULL, 0, 0);
    DestroyMenu(menu);
    menuOpen = false;
    switch (command) {
        case toggleIcons:
            SendMessageW(window, toggleMessage, 0, 0);
            break;
        case toggleTaskbar:
            if (!setTaskbarAutoHide(!wasChecked)) {
                MessageBoxW(window, L"无法更改任务栏状态，请在 Windows 的任务栏设置中检查自动隐藏选项。",
                            L"DesktopEdgeIcons", MB_OK | MB_ICONWARNING);
            }
            desktop.measuring = true;
            break;
        case exitApp:
            PostMessageW(window, WM_CLOSE, 0, 0);
            break;
    }
}

LRESULT CALLBACK handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == taskbarCreated && taskbarCreated != 0) {
        trayReady = false;
        showTray();
        desktop.measuring = true;
        return 0;
    }
    switch (message) {
        case WM_TIMER: {
            if (!trayReady) {
                static ULONGLONG retryAt = 0;
                if (GetTickCount64() >= retryAt) {
                    retryAt = GetTickCount64() + 2000;
                    showTray();
                }
                return 0;
            }
            POINT point;
            if (!menuOpen && !desktop.paused && GetCursorPos(&point))
                desktop.update(point, GetTickCount64());
            return 0;
        }
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            desktop.measuring = true;
            return 0;
        case trayMessage:
            if (lParam == WM_RBUTTONUP) popup(window);
            if (lParam == WM_LBUTTONUP) SendMessageW(window, toggleMessage, 0, 0);
            return 0;
        case toggleMessage:
            desktop.toggle();
            showTray();
            return 0;
        case WM_ENDSESSION:
            if (wParam) desktop.restore();
            return 0;
        case WM_DESTROY:
            KillTimer(window, 1);
            desktop.restore();
            Shell_NotifyIconW(NIM_DELETE, &tray);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    HANDLE lock = CreateMutexW(nullptr, FALSE, L"Local\\DesktopEdgeIcons.Tray.1");
    if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND existing = FindWindowW(windowClass, nullptr))
            PostMessageW(existing, toggleMessage, 0, 0);
        if (lock) CloseHandle(lock);
        return 0;
    }
    SetProcessDPIAware();
    if (FAILED(OleInitialize(nullptr))) return 1;
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW wc = {};
    wc.hInstance = instance;
    wc.lpfnWndProc = handleMessage;
    wc.lpszClassName = windowClass;
    if (!RegisterClassW(&wc)) return 1;
    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW, windowClass, L"桌面图标自动隐藏",
        WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    SHSTOCKICONINFO stock = {};
    stock.cbSize = sizeof(stock);
    SHGetStockIconInfo(SIID_DESKTOPPC, SHGSI_ICON | SHGSI_SMALLICON, &stock);
    tray.cbSize = sizeof(tray);
    tray.hWnd = window;
    tray.uID = 1;
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    tray.uCallbackMessage = trayMessage;
    tray.hIcon = stock.hIcon ? stock.hIcon : LoadIconW(nullptr, IDI_APPLICATION);
    showTray();
    if (!SetTimer(window, 1, pollInterval, nullptr)) DestroyWindow(window);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    desktop.restore();
    if (stock.hIcon) DestroyIcon(stock.hIcon);
    OleUninitialize();
    CloseHandle(lock);
    return 0;
}
