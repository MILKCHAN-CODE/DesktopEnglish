#include "main.h"

/* Keep our overlay window at the bottom of the Z-order.
 * Unlike SetParent(WorkerW), this approach works reliably on Win10/11. */
void KeepWindowAtBottom(HWND hwnd) {
    SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

void ClampOverlayPos(int* x, int* y, int w, int h) {
    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (*x + w < vx + 48) *x = vx + 48 - w;
    if (*y + h < vy + 48) *y = vy + 48 - h;
    if (*x > vx + vw - 48) *x = vx + vw - 48;
    if (*y > vy + vh - 48) *y = vy + vh - 48;
}

/* Place the column. A dragged position is kept; otherwise it starts at the top-right. */
void PositionOverlayWindow(HWND hwnd) {
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (screenH < 100) screenH = GetSystemMetrics(SM_CYSCREEN);
    int rightGap = 28;
    /* One column is about 300px; extra columns grow to the left. */
    int cols = g_column_count;
    if (cols < 1) cols = 1;
    if (cols > 4) cols = 4;
    int wndW = 14 + cols * 300 + (cols - 1) * 20 + 14;
    if (wndW > screenW - rightGap - 40) wndW = screenW - rightGap - 40;
    if (wndW < 220) wndW = 220;

    int wndX = screenW - rightGap - wndW;
    int wndY = 0;
    if (wndX < 0) wndX = 0;
    if (g_overlay_custom) {
        RECT cur;
        GetWindowRect(hwnd, &cur);
        int curW = cur.right - cur.left;
        if (curW < 50) curW = wndW;
        /* Keep the right edge where the user left it when the column gets wider. */
        wndX = cur.right - wndW;
        wndY = g_overlay_y;
    }

    /* Room for a wrapped phonetic/translation under each word.
       RenderWordWindow tightens this to the real text height. */
    int rows = (g_display_count + cols - 1) / cols;
    int per_word = (g_font_large + 10) + (g_font_small + 6) * 3 + 18;
    int wndH = 20 + rows * per_word;
    if (wndH < 100)  wndH = 100;
    if (wndH > screenH - 8) wndH = screenH - 8;

    ClampOverlayPos(&wndX, &wndY, wndW, wndH);
    if (g_overlay_custom) {
        g_overlay_x = wndX;
        g_overlay_y = wndY;
    }

    SetWindowPos(hwnd, NULL, wndX, wndY, wndW, wndH,
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
}

/* Use EnumWindows to properly check all top-level windows */
typedef struct {
    BOOL found_visible;
} EnumData;

static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    EnumData* data = (EnumData*)lParam;
    if (!IsWindowVisible(hwnd)) return TRUE;
    if (IsIconic(hwnd)) return TRUE;

    wchar_t cls[64];
    GetClassNameW(hwnd, cls, 64);

    /* Skip desktop-related and our own windows */
    if (_wcsicmp(cls, L"Progman") == 0) return TRUE;
    if (_wcsicmp(cls, L"WorkerW") == 0) return TRUE;
    if (_wcsicmp(cls, L"Shell_TrayWnd") == 0) return TRUE;
    if (_wcsicmp(cls, L"DesktopWordOverlay") == 0) return TRUE;
    if (_wcsicmp(cls, L"DesktopWordMain") == 0) return TRUE;
    if (_wcsicmp(cls, L"Windows.UI.Core.CoreWindow") == 0) return TRUE;

    data->found_visible = TRUE;
    return FALSE; /* stop enumeration */
}

/* Check if the desktop is currently visible.
 * Returns TRUE if user is on the desktop. */
BOOL IsDesktopVisible(void) {
    HWND fg = GetForegroundWindow();
    if (!fg) return TRUE;

    wchar_t cls[64];
    GetClassNameW(fg, cls, 64);

    /* Common desktop classes */
    if (_wcsicmp(cls, L"Progman") == 0) return TRUE;
    if (_wcsicmp(cls, L"WorkerW") == 0) return TRUE;
    if (_wcsicmp(cls, L"Shell_TrayWnd") == 0) return TRUE;
    if (_wcsicmp(cls, L"Windows.UI.Core.CoreWindow") == 0) return TRUE;

    /* Check if desktop window itself has focus */
    HWND shell = GetShellWindow();
    if (fg == shell) return TRUE;

    /* Use EnumWindows to check if any visible non-desktop window exists */
    EnumData data = { FALSE };
    EnumWindows(EnumWindowsProc, (LPARAM)&data);

    return !data.found_visible;
}
