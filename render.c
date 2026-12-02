#include "main.h"
#include "bg_image.h"

/* BGRA pixel helpers */
static void FillRectBGRA(BYTE* bits, int w, int h,
                     BYTE r, BYTE g, BYTE b, BYTE a)
{
    for (int i = 0; i < w * h; i++) {
        bits[i*4 + 0] = b;
        bits[i*4 + 1] = g;
        bits[i*4 + 2] = r;
        bits[i*4 + 3] = a;
    }
}

/* After GDI draws text on the DIB, its alpha channel is 0.
 * This pass: for any pixel whose color differs from the pixel
 * below it (i.e. GDI modified it), set alpha to 255.
 * Also: for transparent bg, non-text pixels stay alpha=0. */
static void FixupAlpha(BYTE* bits, int w, int h,
                       BYTE bg_r, BYTE bg_g, BYTE bg_b, BYTE bg_a)
{
    for (int i = 0; i < w * h; i++) {
        BYTE* p = &bits[i*4];
        if (p[0] != bg_b || p[1] != bg_g || p[2] != bg_r || p[3] != bg_a) {
            /* This pixel was modified by GDI text drawing → make it visible */
            /* Blend: keep the color, set alpha based on brightness */
            int bright = (p[0] + p[1] + p[2]) / 3;
            if (bright > 5) {
                p[3] = 255;  /* text pixels fully opaque */
            } else {
                p[3] = (BYTE)(bright * 20); /* dim pixels slightly transparent */
            }
        }
    }
}

static const UINT kWrapFmt = DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX;

static int MeasureWrapped(HDC hdc, const wchar_t* text, int width) {
    RECT rc = {0, 0, width, 0};
    DrawTextW(hdc, text, -1, &rc, kWrapFmt | DT_CALCRECT);
    int th = rc.bottom - rc.top;
    /* Extra pixels so the shadow and the last row of glyphs are not clipped. */
    return (th > 0 ? th : 1) + 4;
}

/* Work area of the monitor this window is on, not the primary screen. */
static void MonitorWorkArea(HWND hwnd, RECT* work) {
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(mon, &mi)) {
        *work = mi.rcWork;
        return;
    }
    work->left = 0;
    work->top = 0;
    work->right = GetSystemMetrics(SM_CXSCREEN);
    work->bottom = GetSystemMetrics(SM_CYSCREEN);
}

/* Left-aligned wrapped text plus a 1px shadow. Returns the text height. */
static int DrawWrappedText(HDC hdc, const wchar_t* text, int x, int y, int width,
                           int height, COLORREF shadow, COLORREF main) {
    RECT draw = {x, y, x + width, y + height};
    static const int dx[4] = {-1, 1, -1, 1};
    static const int dy[4] = {-1, -1, 1, 1};

    SetTextColor(hdc, shadow);
    for (int i = 0; i < 4; i++) {
        RECT s = draw;
        OffsetRect(&s, dx[i], dy[i]);
        DrawTextW(hdc, text, -1, &s, kWrapFmt);
    }

    SetTextColor(hdc, main);
    DrawTextW(hdc, text, -1, &draw, kWrapFmt);
    return height;
}

void RenderWordWindow(HWND hwnd, WordEntry** entries, int count)
{
    if (count <= 0) return;

    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right  - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    BYTE bg_r, bg_g, bg_b, bg_a;

    if (g_bg_type == BG_IMAGE && BgIsLoaded()) {
        /* Image background */
        bg_r = bg_g = bg_b = 0; bg_a = 255;
    } else {
        /* Transparent background */
        bg_r = bg_g = bg_b = 0; bg_a = 0;
    }

    int padX = 14;
    int padY = 12;
    int colGap = 20;
    int textW = 300;
    int cols = g_column_count;
    if (cols < 1) cols = 1;
    if (cols > 4) cols = 4;

    HDC hdcScreen = GetDC(NULL);

    /* Shadow / main text colors */
    COLORREF clrShadow = RGB(10, 10, 10);
    COLORREF clrMain   = RGB(255, 255, 255);

    int wordH[MAX_DISPLAY_COUNT];
    int subH[MAX_DISPLAY_COUNT];
    wchar_t subBuf[MAX_DISPLAY_COUNT][256];
    int n = count;
    if (n > MAX_DISPLAY_COUNT) n = MAX_DISPLAY_COUNT;

    /* Measure wrapped lines before choosing the window height. */
    for (int i = 0; i < n; i++) {
        WordDef* d = &entries[i]->def;
        int wf_size = (i == g_hovered_index) ? g_font_large + 8 : g_font_large;

        if (d->phonetic[0] && d->translation[0])
            _snwprintf(subBuf[i], 256, L"%s\n%s", d->phonetic, d->translation);
        else if (d->phonetic[0])
            _snwprintf(subBuf[i], 256, L"%s", d->phonetic);
        else
            _snwprintf(subBuf[i], 256, L"%s", d->translation);

        HFONT hFontWord = CreateFontW(
            wf_size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        HFONT hOld = (HFONT)SelectObject(hdcScreen, hFontWord);
        wordH[i] = MeasureWrapped(hdcScreen, d->word, textW);
        SelectObject(hdcScreen, hOld);
        DeleteObject(hFontWord);

        HFONT hFontSub = CreateFontW(
            g_font_small, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        hOld = (HFONT)SelectObject(hdcScreen, hFontSub);
        subH[i] = MeasureWrapped(hdcScreen, subBuf[i], textW);
        SelectObject(hdcScreen, hOld);
        DeleteObject(hFontSub);
    }

    if (cols > n) cols = n;
    int rows = (n + cols - 1) / cols;
    int itemX[MAX_DISPLAY_COUNT];
    int itemY[MAX_DISPLAY_COUNT];
    int colBottom[4] = {padY, padY, padY, padY};

    /* Fill the first column top to bottom, then the next column. */
    for (int i = 0; i < n; i++) {
        int col = i / rows;
        if (col >= cols) col = cols - 1;
        itemX[i] = padX + col * (textW + colGap);
        itemY[i] = colBottom[col];
        colBottom[col] += wordH[i] + 4 + subH[i] + 8;
    }

    int needW = padX + cols * textW + (cols - 1) * colGap + padX;
    int needH = padY;
    for (int c = 0; c < cols; c++) {
        if (colBottom[c] > needH) needH = colBottom[c];
    }
    needH += 8;

    RECT work;
    MonitorWorkArea(hwnd, &work);
    int maxW = work.right - work.left - 8;
    int maxH = work.bottom - work.top - 8;
    if (maxW < textW + padX * 2) maxW = textW + padX * 2;
    if (maxH < 80) maxH = 80;
    if (needW > maxW) needW = maxW;
    if (needH > maxH) needH = maxH;
    if (needH < 80) needH = 80;

    RECT wr;
    GetWindowRect(hwnd, &wr);
    /* Keep the right edge in place so extra columns grow to the left. */
    int nx = wr.right - needW;
    int ny = wr.top;
    if (ny + needH > work.bottom - 4) ny = work.bottom - 4 - needH;
    if (ny < work.top + 4) ny = work.top + 4;
    if (nx + needW > work.right - 4) nx = work.right - 4 - needW;
    if (nx < work.left + 4) nx = work.left + 4;

    if (nx != wr.left || ny != wr.top ||
        (wr.right - wr.left) != needW || (wr.bottom - wr.top) != needH) {
        SetWindowPos(hwnd, NULL, nx, ny, needW, needH,
                     SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
        w = needW;
        h = needH;
        if (g_overlay_custom) {
            g_overlay_x = nx;
            g_overlay_y = ny;
        }
    } else {
        w = needW;
        h = needH;
    }

    /* Create 32-bit DIB at the final size */
    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = w;
    bmi.bmiHeader.biHeight      = -h;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    BYTE* pBits = NULL;
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hbm = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS,
                                    (void**)&pBits, NULL, 0);
    HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbm);

    if (g_bg_type == BG_IMAGE && BgIsLoaded()) {
        BgRenderToBits(pBits, w, h);
        bg_r = pBits[0];
        bg_g = pBits[1];
        bg_b = pBits[2];
        bg_a = pBits[3];
    } else {
        FillRectBGRA(pBits, w, h, bg_r, bg_g, bg_b, bg_a);
    }

    SetBkMode(hdcMem, TRANSPARENT);

    for (int i = 0; i < n; i++) {
        WordDef* d = &entries[i]->def;
        int wf_size = (i == g_hovered_index) ? g_font_large + 8 : g_font_large;
        int x_pos = itemX[i];
        int y_pos = itemY[i];

        /* Store position for click/hover hit-testing — word body only */
        g_word_pos_x[i] = x_pos;
        g_word_pos_y[i] = y_pos;
        g_word_pos_w[i] = textW;
        g_word_pos_h[i] = wordH[i];

        HFONT hFontWord = CreateFontW(
            wf_size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        HFONT hOldFont = (HFONT)SelectObject(hdcMem, hFontWord);
        DrawWrappedText(hdcMem, d->word, x_pos, y_pos, textW, wordH[i],
                        clrShadow, clrMain);
        SelectObject(hdcMem, hOldFont);
        DeleteObject(hFontWord);

        y_pos += wordH[i] + 4;

        HFONT hFontSub = CreateFontW(
            g_font_small, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        hOldFont = (HFONT)SelectObject(hdcMem, hFontSub);
        DrawWrappedText(hdcMem, subBuf[i], x_pos, y_pos, textW, subH[i],
                        clrShadow, clrMain);
        SelectObject(hdcMem, hOldFont);
        DeleteObject(hFontSub);
    }

    /* Fix alpha channel after GDI drawing */
    FixupAlpha(pBits, w, h, bg_r, bg_g, bg_b, bg_a);

    /* Update layered window */
    POINT ptSrc = {0, 0};
    SIZE  sizeWnd = {w, h};
    BLENDFUNCTION blend;
    blend.BlendOp             = AC_SRC_OVER;
    blend.BlendFlags          = 0;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat         = AC_SRC_ALPHA;

    POINT ptDst = {rc.left, rc.top};
    ClientToScreen(hwnd, &ptDst);

    UpdateLayeredWindow(hwnd, hdcScreen, &ptDst, &sizeWnd,
                        hdcMem, &ptSrc, 0, &blend, ULW_ALPHA);

    /* Cleanup */
    SelectObject(hdcMem, hbmOld);
    DeleteObject(hbm);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);
}

void FadeInWindow(HWND hwnd) {
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void FadeOutWindow(HWND hwnd) {
    ShowWindow(hwnd, SW_HIDE);
}
