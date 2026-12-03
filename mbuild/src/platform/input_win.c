/* Keyboard and Xbox pad -> arcade Virtual-On's inputs, laid out as MAME's von ports (model2.cpp INPUT_PORTS_START( von ),
 * which modifies model2crx; IN0 from INPUT_PORTS_START( model2 )). All bits active low.
 *   IN0: bit0 coin 1, bit1 coin 2, bit2 test, bit3 service, bit4 start 1, bit5 start 2
 *   IN1: left lever  - bit0 left shot,  bit1 left dash (turbo),  bit4 down, bit5 up, bit6 right, bit7 left
 *   IN2: right lever - bit0 right shot, bit1 right dash (turbo), bit4 down, bit5 up, bit6 right, bit7 left
 * Keyboard:
 *   5 / 6   coin 1 / 2          1 / 2   start 1 / 2          F2 test   F1 service
 *   W A S D  left lever  (up, left, down, right)     Q  left shot    E  left turbo
 *   I J K L  right lever (up, left, down, right)     U  right shot   O  right turbo
 * Xbox pad (first one connected):
 *   left stick / d-pad  left lever       LT left shot (weapon)     LB left turbo
 *   right stick         right lever      RT right shot (weapon)    RB right turbo
 *   Start = start 1, Back = coin 1
 * A stick counts as pushed in a direction past the standard XInput dead zone on that axis. */
#include <windows.h>
#include <stdint.h>
#include "input_win.h"
#include "../board/m2io.h"

typedef struct { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } XPad;
typedef struct { DWORD packet; XPad pad; } XState;
typedef DWORD (WINAPI *XInputGetStateFn)(DWORD, XState *);
static XInputGetStateFn xget;
enum { XB_UP = 0x0001, XB_DOWN = 0x0002, XB_LEFT = 0x0004, XB_RIGHT = 0x0008, XB_START = 0x0010, XB_BACK = 0x0020,
       XB_LB = 0x0100, XB_RB = 0x0200 };
enum { LV_SHOT = 0x01, LV_DASH = 0x02, LV_DOWN = 0x10, LV_UP = 0x20, LV_RIGHT = 0x40, LV_LEFT = 0x80 };

void input_init(void)
{
    static const char *dlls[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    for (int i = 0; i < 3 && !xget; i++) {
        HMODULE m = LoadLibraryA(dlls[i]);
        if (m) xget = (XInputGetStateFn)GetProcAddress(m, "XInputGetState");
    }
}

static int down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

/* one lever's direction bits (active high here) from a stick, XInput's left-stick dead zone */
static uint8_t stick_bits(SHORT x, SHORT y)
{
    const int dz = 7849;
    uint8_t b = 0;
    if (y > dz) b |= LV_UP;
    if (y < -dz) b |= LV_DOWN;
    if (x > dz) b |= LV_RIGHT;
    if (x < -dz) b |= LV_LEFT;
    return b;
}

void input_update(HWND window)
{
    uint8_t in0 = 0, l = 0, r = 0;   /* pressed bits, active high; inverted at the end */
    if (GetForegroundWindow() == window) {
        if (down('5')) in0 |= 0x01;
        if (down('6')) in0 |= 0x02;
        if (down(VK_F2)) in0 |= 0x04;
        if (down(VK_F1)) in0 |= 0x08;
        if (down('1')) in0 |= 0x10;
        if (down('2')) in0 |= 0x20;
        if (down('W')) l |= LV_UP;
        if (down('S')) l |= LV_DOWN;
        if (down('A')) l |= LV_LEFT;
        if (down('D')) l |= LV_RIGHT;
        if (down('Q')) l |= LV_SHOT;
        if (down('E')) l |= LV_DASH;
        if (down('I')) r |= LV_UP;
        if (down('K')) r |= LV_DOWN;
        if (down('J')) r |= LV_LEFT;
        if (down('L')) r |= LV_RIGHT;
        if (down('U')) r |= LV_SHOT;
        if (down('O')) r |= LV_DASH;
        XState st;
        if (xget) for (DWORD i = 0; i < 4; i++) {
            if (xget(i, &st) != 0) continue;   /* the first pad connected */
            l |= stick_bits(st.pad.lx, st.pad.ly);
            r |= stick_bits(st.pad.rx, st.pad.ry);
            if (st.pad.buttons & XB_UP) l |= LV_UP;
            if (st.pad.buttons & XB_DOWN) l |= LV_DOWN;
            if (st.pad.buttons & XB_LEFT) l |= LV_LEFT;
            if (st.pad.buttons & XB_RIGHT) l |= LV_RIGHT;
            if (st.pad.lt > 64) l |= LV_SHOT;
            if (st.pad.buttons & XB_LB) l |= LV_DASH;
            if (st.pad.rt > 64) r |= LV_SHOT;
            if (st.pad.buttons & XB_RB) r |= LV_DASH;
            if (st.pad.buttons & XB_START) in0 |= 0x10;
            if (st.pad.buttons & XB_BACK) in0 |= 0x01;
            break;
        }
    }
    m2_inputs.in0 = (uint8_t)~in0;
    m2_inputs.in1 = (uint8_t)~l;
    m2_inputs.in2 = (uint8_t)~r;
}
