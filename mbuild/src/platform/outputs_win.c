/* --outputs: a small window showing the cabinet outputs (src/board/billboard.c): the billboard's two 2-digit
 * 7-segment scores and WINNER LEDs (layout after MAME's segabill.lay: player 1 digits 0,1, player 2 digits 2,3),
 * nothing else (user: hide the debug info, just show the scoreboard; the command byte and port F lamps are still
 * logged by headless builds). Redrawn when an output changes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../board/billboard.h"

static HWND ow;
static uint32_t shown = 0xffffffffu;

static void seg_digit(HDC dc, int x, int y, int w, int h, uint8_t s)
{
    int t = w / 6;   /* segment thickness */
    RECT seg[8] = {
        { x + t, y, x + w - t, y + t },                        /* a */
        { x + w - t, y + t, x + w, y + h / 2 },                /* b */
        { x + w - t, y + h / 2, x + w, y + h - t },            /* c */
        { x + t, y + h - t, x + w - t, y + h },                /* d */
        { x, y + h / 2, x + t, y + h - t },                    /* e */
        { x, y + t, x + t, y + h / 2 },                        /* f */
        { x + t, y + h / 2 - t / 2, x + w - t, y + h / 2 + t - t / 2 },   /* g */
        { x + w + t / 2, y + h - t, x + w + t + t / 2, y + h }, /* dp */
    };
    HBRUSH on = CreateSolidBrush(RGB(255, 30, 30)), off = CreateSolidBrush(RGB(50, 12, 12));
    for (int i = 0; i < 8; i++) FillRect(dc, &seg[i], (s >> i & 1) ? on : off);
    DeleteObject(on); DeleteObject(off);
}

static void led(HDC dc, int x, int y, int r, int lit, COLORREF c_on, COLORREF c_off)
{
    HBRUSH b = CreateSolidBrush(lit ? c_on : c_off);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, x - r, y - r, x + r, y + r);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b);
}

static void text(HDC dc, int x, int y, const char *s) { TextOutA(dc, x, y, s, (int)strlen(s)); }

static void paint(HDC dc, RECT *rc)
{
    const Outputs *o = &m2_outputs;
    HBRUSH bg = CreateSolidBrush(RGB(16, 16, 20));
    FillRect(dc, rc, bg);
    DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(230, 230, 230));
    for (int p = 0; p < 2; p++) {
        int x0 = 16 + p * 250;
        text(dc, x0, 10, p ? "PLAYER 2" : "PLAYER 1");
        text(dc, x0, 40, "WINNER");
        led(dc, x0 + 70, 48, 7, o->winner[p], RGB(255, 40, 40), RGB(60, 15, 15));
        seg_digit(dc, x0 + 100, 12, 36, 64, o->digit[p * 2]);
        seg_digit(dc, x0 + 150, 12, 36, 64, o->digit[p * 2 + 1]);
    }
    if (!o->present) { SetTextColor(dc, RGB(255, 200, 80)); text(dc, 16, 84, "billboard ROM not loaded (--billboard-rom=<epr-18022.ic2>)"); }
}

static LRESULT CALLBACK owproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HDC mdc = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mdc, bm);
        paint(mdc, &rc);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, old); DeleteObject(bm); DeleteDC(mdc);
        EndPaint(h, &ps);
        return 0;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_CLOSE) { ShowWindow(h, SW_HIDE); return 0; }
    return DefWindowProcA(h, msg, wp, lp);
}

void outputs_window_update(const char *title)
{
    if (!outputs_wanted()) return;
    if (!ow) {
        WNDCLASSA wc = { 0, owproc, 0, 0, GetModuleHandleA(NULL), NULL, LoadCursor(NULL, IDC_ARROW), NULL, NULL, "von_outputs" };
        RegisterClassA(&wc);
        RECT r = { 0, 0, 500, 110 };
        AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
        char t[300];
        snprintf(t, sizeof t, "Outputs - %s", title);
        ow = CreateWindowA("von_outputs", t, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    }
    if (m2_outputs.changes != shown) { shown = m2_outputs.changes; InvalidateRect(ow, NULL, FALSE); }
}
