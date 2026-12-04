/* Gunblade NY in a window: the recompiled game on the Model 2B board, drawn by the OpenGL renderer from the
 * Motor Raid port (src/video/m2video.c, itself from the Operation Moongate port's native Model 2 renderer).
 *
 * usage: gunblade.exe [romdir] [--scale N] [--no-gamma] [--shot FRAME file.bmp] [--res N] [--dither N] [--smooth] [--filter N]
 *   --res    internal render scale (N x 496x384; default: follow the window)
 *   --dither translucency: 0 blend 50%, 1 every other native pixel (default, as MAME), 2 every other output pixel
 *   --filter texture filtering: 1 bilinear (default, as MAME), 0 off (nearest texel)
 *   --smooth per-vertex shading (the Motor Raid port's SMOOTH SHADING option, src/video/m2geo.c; not hardware)
 *   --shot   save the window at that frame as a 24-bit BMP, then exit
 * Keys: see src/platform/input_win.c. Alt+Enter: fullscreen. Messages go to work/gunblade_log.txt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board/model2.h"
#include "board/m2io.h"
#include "board/billboard.h"
#include "video/glload.h"
#include "video/m2video.h"
#include "platform/input_win.h"
#include "snd/sndboard.h"

static HWND hwnd;
static HDC dc;
static LARGE_INTEGER freq, next_tick;
static double frame_ticks;
static uint64_t shot_frame;
static const char *shot_path;

static void save_shot(int w, int h)
{
    int stride = (w * 3 + 3) & ~3;
    uint8_t *px = malloc((size_t)stride * h);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, 0x80E0 /* GL_BGR */, GL_UNSIGNED_BYTE, px);
    FILE *f = fopen(shot_path, "wb");
    if (f) {
        uint32_t size = 54 + (uint32_t)(stride * h);
        uint8_t hd[54] = { 'B', 'M' };
        memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40;
        memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); hd[26] = 1; hd[28] = 24;
        fwrite(hd, 1, 54, f); fwrite(px, 1, (size_t)stride * h, f); fclose(f);
        printf("saved %s at frame %llu (%d polygons, %d windows)\n", shot_path, (unsigned long long)m2.frame,
               m2.geo_frame.count, m2.geo_frame.windows);
        fflush(stdout);
    }
    free(px);
    ExitProcess(0);
}

static void toggle_fullscreen(HWND h)   /* Alt+Enter: borderless fullscreen on the window's monitor, and back */
{
    static WINDOWPLACEMENT saved = { sizeof saved };
    LONG style = GetWindowLongA(h, GWL_STYLE);
    if (style & WS_OVERLAPPEDWINDOW) {
        MONITORINFO mi = { sizeof mi };
        if (!GetWindowPlacement(h, &saved) || !GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) return;
        SetWindowLongA(h, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongA(h, GWL_STYLE, (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(h, &saved);
        SetWindowPos(h, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLOSE || msg == WM_DESTROY) ExitProcess(0);
    if (msg == WM_SYSKEYDOWN && wp == VK_RETURN && (lp & (1 << 29))) {
        if (!(lp & (1 << 30))) toggle_fullscreen(h);
        return 0;
    }
    if (msg == WM_SYSCHAR && wp == '\r') return 0;
    return DefWindowProcA(h, msg, wp, lp);
}

static void on_frame(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    { extern uint64_t dbg_frame; dbg_frame = m2.frame; }   /* M2_WW / M2_RW / M2_CALLS logs (src/cpu/i960_rt.c) */
    input_update(hwnd);
    { extern void script_inputs(void); script_inputs(); }   /* test runs: M2_SCRIPT (src/script.c) */
    { extern void bot_inputs(void); bot_inputs(); }   /* M2_BOT=1 (src/bot.c) */
    { extern void outputs_window_update(const char *); outputs_window_update(m2_link_desc()[0] ? m2_link_desc() : m2_title()); }   /* --outputs */
    RECT r;
    GetClientRect(hwnd, &r);
    /* 3D screen offsets from the tile chip's sync registers (MAME horizontal_sync_w / vertical_sync_w),
       with the Motor Raid port's base values: crtc_x = 84 + H, crtc_y = 130 + V */
    int16_t hs = m2.stub[0x104] ? *(int16_t *)m2.stub[0x104] : 0, vs = m2.stub[0x106] ? *(int16_t *)m2.stub[0x106] : 0;
    /* Render-mode bit 0 (0x10000000; MAME render_mode_w "Test Mode", the host owns the framebuffer): VO sets it for the
       penalty WARNING!! screen (state 27) and sends no polygons. The user chose to show the last 3D frame frozen there
       (2026-12-03; the real board's picture is not established): while the bit is clear the frame is kept, while it is
       set the kept frame is drawn instead. */
    static M2Frame held;
    const M2Frame *frame3d = &m2.geo_frame;
    if (m2.render_mode & 1) frame3d = &held;
    else {
        if (held.cap < m2.geo_frame.count) { held.cap = m2.geo_frame.count; held.polys = realloc(held.polys, sizeof(M2Poly) * (size_t)held.cap); }
        if (m2.geo_frame.count) memcpy(held.polys, m2.geo_frame.polys, sizeof(M2Poly) * (size_t)m2.geo_frame.count);
        held.count = m2.geo_frame.count; held.windows = m2.geo_frame.windows;
    }
    M2Video in = { m2.tile_ram, m2.char_ram, (const uint16_t *)m2.pal_page, (const uint16_t *)m2.xlat_page,
                   frame3d, (const uint32_t *)m2.texram0, (const uint32_t *)m2.texram1, m2.lumaram, 84 + hs, 130 + vs,
                   NULL, NULL, NULL, NULL, NULL, NULL };
    m2video_frame(&in, r.right - r.left, r.bottom - r.top);
    if (shot_path && m2.frame >= shot_frame) save_shot(r.right - r.left, r.bottom - r.top);
    SwapBuffers(dc);
    LARGE_INTEGER now;   /* pace to the board's frame rate */
    QueryPerformanceCounter(&now);
    next_tick.QuadPart += (LONGLONG)frame_ticks;
    if (now.QuadPart > next_tick.QuadPart + (LONGLONG)(frame_ticks * 4)) next_tick = now;
    while (!shot_path && now.QuadPart < next_tick.QuadPart) {
        LONGLONG left = (next_tick.QuadPart - now.QuadPart) * 1000 / freq.QuadPart;
        if (left > 2) Sleep((DWORD)(left - 1));
        QueryPerformanceCounter(&now);
    }
    if ((m2.frame % 300) == 0)
        fprintf(stderr, "frame %llu, %d polygons, %d windows\n", (unsigned long long)m2.frame, m2.geo_frame.count, m2.geo_frame.windows);
}

int main(int argc, char **argv)
{
    const char *roms = "../roms/vonu";
    int gamma = 1, scale = 2, mute = 0, res = 0, dither = 1, smooth = 0, filter = 1;
    for (int i = 1; i < argc; i++) {
        if (m2_link_arg(argv[i]) || outputs_arg(argv[i])) continue;
        if (!strcmp(argv[i], "--mute")) mute = 1;   /* sound board runs, nothing is played (second linked window) */
        else if (!strcmp(argv[i], "--no-gamma")) gamma = 0;
        else if (!strcmp(argv[i], "--res") && i + 1 < argc) res = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dither") && i + 1 < argc) dither = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--smooth")) smooth = 1;
        else if (!strcmp(argv[i], "--filter") && i + 1 < argc) filter = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 2 < argc) { shot_frame = strtoull(argv[++i], NULL, 10); shot_path = argv[++i]; }
        else roms = argv[i];
    }
    if (scale < 1) scale = 1;
    CreateDirectoryA("work", NULL);
    if (!shot_path) { freopen("work/von_log.txt", "w", stderr); setvbuf(stderr, NULL, _IONBF, 0); }
    WNDCLASSA wc = { CS_OWNDC, wndproc, 0, 0, GetModuleHandleA(NULL), NULL, LoadCursor(NULL, IDC_CROSS), NULL, NULL, "gunblade" };
    RegisterClassA(&wc);
    RECT r = { 0, 0, 496 * scale, 384 * scale };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    char title[400];   /* linked windows: the role (link options) or the board number (M2_LINK name:board) */
    snprintf(title, sizeof title, m2_link_desc()[0] ? "%s - %s" : "%s", m2_title(), m2_link_desc());
    hwnd = CreateWindowA("gunblade", title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                         r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    HGLRC rc;
    if (!gl_create_context(hwnd, &dc, &rc)) return 1;
    gl_swap_interval(0);
    if (!m2video_init(gamma)) return 1;
    m2video_options(dither, filter);   /* user (2026-12-04): 3x rendering, dithering off, smooth shading; texture filtering off (boards.ps1) */
    if (res > 0) m2video_config(496, 0.0f, res);
    { extern int m2geo_smooth_shading; m2geo_smooth_shading = smooth; }
    input_init();
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&next_tick);
    frame_ticks = (double)freq.QuadPart * 656.0 * 424.0 / 16000000.0;
    CreateDirectoryA("nvram", NULL);
    { extern void dbg_init(void); dbg_init(); }   /* same debug logs as von_boot.exe, to work/von_log.txt */
    m2_init(roms, "nvram/von_eeprom.bin");
    if (!snd_start(roms, !shot_path && !mute)) fprintf(stderr, "sound board failed to start; running without sound\n");
    m2.on_frame = on_frame;
    i960_run(&m2.cpu);
    return 0;
}
