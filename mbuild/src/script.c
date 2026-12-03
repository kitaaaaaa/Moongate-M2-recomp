/* Test runs: M2_SCRIPT="first-last:name=hex,name=hex;first-last:..." holds inputs over frame ranges.
 * names: in0, in1, in2 (active-low bytes, the whole byte is set) and a0..a7 (analog channels).
 * Call once per frame after the normal inputs are set; outside every range the inputs are left alone. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board/model2.h"
#include "board/m2io.h"

void script_pokes(void);
void script_inputs(void)
{
    script_pokes();
    static const char *s;
    static int checked;
    if (!checked) { checked = 1; s = getenv("M2_SCRIPT"); }
    if (!s) return;
    const char *p = s;
    while (*p) {
        unsigned long long a = 0, b = 0;
        int n = 0;
        if (sscanf(p, "%llu-%llu:%n", &a, &b, &n) < 2 || !n) return;
        p += n;
        while (*p && *p != ';') {
            char name[8] = { 0 };
            unsigned v = 0;
            int k = 0;
            if (sscanf(p, "%7[a-z0-9]=%x%n", name, &v, &k) < 2 || !k) return;
            p += k;
            if (*p == ',') p++;
            if (m2.frame < a || m2.frame > b) continue;
            if (!strcmp(name, "in0")) m2_inputs.in0 = (uint8_t)v;
            else if (!strcmp(name, "in1")) m2_inputs.in1 = (uint8_t)v;
            else if (!strcmp(name, "in2")) m2_inputs.in2 = (uint8_t)v;
            else if (name[0] == 'a' && name[1] >= '0' && name[1] <= '7' && !name[2]) m2_inputs.analog[name[1] - '0'] = (uint8_t)v;
        }
        if (*p == ';') p++;
    }
}

/* Test runs: M2_POKE="frame:addr=hex,addr=hex;frame:..." writes 32-bit words into work RAM (0x500000-0x5FFFFF) once,
 * when that frame's inputs are set. Used to reach game states a script cannot play to (e.g. the penalty stage); a
 * run with a poke is not a plain measurement of the game and is marked as such in the notes. */
void script_pokes(void)
{
    static const char *s;
    static int checked;
    if (!checked) { checked = 1; s = getenv("M2_POKE"); }
    if (!s) return;
    const char *p = s;
    while (*p) {
        unsigned long long f = 0;
        int n = 0;
        if (sscanf(p, "%llu:%n", &f, &n) < 1 || !n) return;
        p += n;
        while (*p && *p != ';') {
            unsigned a = 0, v = 0;
            int k = 0;
            if (sscanf(p, "%x=%x%n", &a, &v, &k) < 2 || !k) return;
            p += k;
            if (*p == ',') p++;
            if (m2.frame == f && a >= 0x500000 && a + 4 <= 0x600000) {
                memcpy(m2.workram + (a - 0x500000), &v, 4);
                fprintf(stderr, "poke f%llu %06x=%08x\n", f, a, v);
            }
        }
        if (*p == ';') p++;
    }
}
