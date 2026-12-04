/* PORT CHANGE (user, 2026-12-04): the home versions' custom VR colours at the machine select. Up / down on either
 * lever while choosing a machine steps through that machine's colours (the PS2 set, then the PC set, duplicates
 * removed: tools/vrcolours.py writes them from the user's own copies; M2_VRCOL=<file> turns this on).
 *
 * How the arcade colours a machine (docs/notes.md "VR colours", measured): every machine colour reaches the colour
 * table through the loaders 0xE2C80 (entries 0-63 and 128-191 of a row), 0xE2B60 (0-63) and 0xE2BF0 (128-191), g0 =
 * row, g1 = the ramp (64 RGB triples, each byte through the u16 table at 0x5775B0). Machine m's own ramps are the ids
 * m*4+s of the pointer table 0x142E94: s 0/1 colour side 0 (rows 1/3), 2/3 side 1 (rows 5/7). So after any loader
 * call whose ramp is one of those, the row is written again from the chosen colour's ramp for that slot (as the
 * PS2's FUN_0014ac50 substitutes the ramp). This covers the fight, the select screen, the continue screen and the
 * other reloads alike.
 * Sides: the master's (or a standalone cabinet's) player is side 0, the slave's player side 1 (state 8, 0x19C30); the
 * other side is the CPU (arcade colours) or, in a versus, the other player, whose choices come over the link
 * (netlink M_COLOUR, sent every second). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model2.h"
#include "m2io.h"
#include "netlink.h"

#define VR_MAXC 32
static uint8_t (*ramps)[VR_MAXC][4][192];   /* [machine][choice][slot] */
static int cnt[8], on;
static uint8_t own[8];
static int relay;
uint32_t vrcol_fn[3];   /* this program's ramp loaders (0xE2C80 / 0xE2B60 / 0xE2BF0 entries 0-63+128-191 / 0-63 / 128-191) */
static uint32_t xtab;   /* the u16 table the loaders put each byte through */

static uint32_t w32(uint32_t a) { uint32_t v; memcpy(&v, m2.workram + (a - 0x500000), 4); return v; }
static uint32_t p32(uint32_t a) { uint32_t v; memcpy(&v, m2.prog + a, 4); return v; }

/* relay: the Relay program (vonr.exe). Its loaders are the same code at 0xB52D0 / 0xB51B0 / 0xB5240, byte for byte
 * except the table 0x530920 (compared with vonu's, 2026-12-04); the pointer table 0x142E94 is the same */
void vrcol_init(int is_relay)
{
    const char *p = getenv("M2_VRCOL");
    FILE *f = p ? fopen(p, "r") : NULL;
    if (!f) { if (p) fprintf(stderr, "vrcol: cannot open %s\n", p); return; }
    ramps = calloc(8, sizeof *ramps);
    char line[512];
    while (fgets(line, sizeof line, f)) {
        int m, c, s, k = 0; char hex[400];
        if (sscanf(line, "%d %d %d %399s", &m, &c, &s, hex) != 4 || m < 0 || m > 7 || c < 0 || c >= VR_MAXC || s < 0 || s > 3 || strlen(hex) != 384) continue;
        for (int i = 0; i < 192; i++) { unsigned b; sscanf(hex + 2 * i, "%2x", &b); ramps[m][c][s][i] = (uint8_t)b; k++; }
        if (c + 1 > cnt[m]) cnt[m] = c + 1;
    }
    fclose(f);
    on = 1;
    relay = is_relay;
    xtab = relay ? 0x530920 : 0x5775B0;
    vrcol_fn[0] = relay ? 0xB52D0 : 0xE2C80; vrcol_fn[1] = relay ? 0xB51B0 : 0xE2B60; vrcol_fn[2] = relay ? 0xB5240 : 0xE2BF0;
    fprintf(stderr, "vrcol: %d %d %d %d %d %d %d %d colours\n", cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5], cnt[6], cnt[7]);
}

int vrcol_count(int m) { return on && m >= 0 && m < 8 ? cnt[m] : 0; }
int vrcol_choice(int m) { return m >= 0 && m < 8 ? own[m] : 0; }

/* own side: 0 for the master / a standalone cabinet (0x503A04 == 0), 1 for a slave; -1 for the Relay (no player) */
static int own_side(void) { if (relay) return -1; uint32_t r = w32(0x503A04); return r == 0 ? 0 : r == 2 ? -1 : 1; }

static int side_choice(int side, int m)
{
    int os = own_side();
    /* PORT CHANGE (user report 2026-12-04, "the blue temjin in stage 1 appears brown"): the Relay watching a 1P game
     * (0x501DD0 == 4, 0x50335C == 0) shows the followed player (robot 0x5033B0, machine 0x503378) and that player's CPU
     * (robot 0x5039B0, machine 0x50337C). Its code at 0xF33A0 puts the player on colour side
     * ((FG 0x1A14002 & 1) != (s8)[0x530700] - (s8)[0x530701]) and the CPU on the other side (measured, work/scratch/
     * relaycol rcA/rcB/rcC: FG 1 = following the master, player side 0; FG 0 = the slave, player side 1). Before, the
     * CPU side got the other board's choice for its machine (rcA relay f18036: CPU Temjin got the slave's colour 5,
     * the master board showed it with c0). Now only the player side takes that board's choice; the CPU keeps the arcade
     * colours, as on the board. Versus (0x50335C == 1: side 0 the master's player, side 1 the slave's) and the other
     * modes are as before. */
    if (os < 0 && w32(0x501DD0) == 4 && w32(0x50335C) == 0) {
        int fg = (int)(m2_mmio_read(NULL, 0x1A14002, 1) & 1);
        int d = (int8_t)m2.workram[0x530700 - 0x500000] - (int8_t)m2.workram[0x530701 - 0x500000];
        int pside = fg != d;
        uint8_t peer[8];
        return side == pside && nl_colour_get(side, peer) ? peer[m] : 0;
    }
    if (os >= 0 && side == os) return own[m];
    uint8_t peer[8];
    if ((os < 0 || w32(0x503A7C)) && nl_colour_get(side, peer)) return peer[m];   /* versus (or the Relay): the other player */
    return 0;
}

/* which machine ramp each colour row holds now: m*4+s, or -1 (another ramp), with the halves its loader wrote
 * (bit 0 entries 0-63, bit 1 entries 128-191) */
static int rowid[32] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                         -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, rowhalf[32];

/* row from choice c of machine m slot s: R, G, B rows, each byte through the loaders' u16 table */
static void write_row(uint32_t row, int m, int c, int s, int halves)
{
    const uint8_t *rp = ramps[m][c][s];
    for (int ch = 0; ch < 3; ch++)
        for (int i = 0; i < 64; i++) {
            uint16_t v; memcpy(&v, m2.workram + (xtab - 0x500000) + 2 * rp[3 * i + ch], 2);
            uint8_t *r = m2.xlat_page + ch * 0x4000 + row * 0x200;
            if (halves & 1) memcpy(r + 2 * i, &v, 2);
            if (halves & 2) memcpy(r + 0x100 + 2 * i, &v, 2);
        }
}

/* i960_call hook (src/cpu/i960_rt.c): after a ramp loader ran with g0 = row, g1 = src */
void vrcol_loaded(uint32_t fn, uint32_t row, uint32_t src)
{
    if (!on || row > 31) return;
    {   /* DEBUG: M2_VRCOLLOG=1: each loader call (frame, loader, row, ramp, machine slot) */
        static int lg = -1; if (lg < 0) lg = getenv("M2_VRCOLLOG") != NULL;
        if (lg) { int mm = -1, ss = -1; for (int m = 0; m < 8; m++) for (int s = 0; s < 4; s++) if (p32(0x142E94 + 4 * (uint32_t)(m * 4 + s)) == src) { mm = m; ss = s; }
            fprintf(stderr, "vrcol load f%llu fn %x row %u src %x m %d s %d gs %u\n", (unsigned long long)m2.frame, fn, row, src, mm, ss, w32(0x503A00)); }
    }
    int halves = (fn != vrcol_fn[2] ? 1 : 0) | (fn != vrcol_fn[1] ? 2 : 0);
    for (int m = 0; m < 8; m++)
        for (int s = 0; s < 4; s++) {
            if (p32(0x142E94 + 4 * (uint32_t)(m * 4 + s)) != src) continue;
            rowid[row] = m * 4 + s; rowhalf[row] = halves;
            int c = side_choice(s >> 1, m);
            if (c > 0 && c < cnt[m]) write_row(row, m, c, s, halves);
            return;
        }
    rowid[row] = -1;
}

/* each vblank: up / down at the machine select (mode 4, game state 4, select block phase 0) steps the colour of the
 * machine under the cursor and writes the rows that hold that machine's ramps for this cabinet's side again (the
 * select moves machines between rows 1/3, 5/7 and 9/11 as the cursor moves, calling the loaders itself; requests
 * 0x28-0x2F each load one fixed machine into one fixed pair, jump table 0xE2FF4, so they are not used: run vn, a
 * continue select with the cursor on machine 1 in rows 5/7, request 0x2C loaded machine 2 into rows 1/3); the
 * choices go to the other cabinets every 60 frames */
void vrcol_frame(void)
{
    if (!on) return;
    static const int id_of_cur[8] = { 0, 4, 5, 2, 1, 7, 6, 3 };   /* table 0xC9EB0 (select.md) */
    static int prev;
    uint32_t mode = w32(0x5039F4) & 15, gs = w32(0x503A00), n = w32(0x51C850);
    int now = 0;
    if (mode == 4 && gs == 4 && n < 8) {
        uint32_t blk = 0x51C5B0 + n * 0x54, cur = w32(blk + 0x48);
        int up = !(m2_inputs.in1 & 0x20) || !(m2_inputs.in2 & 0x20), dn = !(m2_inputs.in1 & 0x10) || !(m2_inputs.in2 & 0x10);
        now = up ? 1 : dn ? -1 : 0;
        if (w32(blk + 0x0C) == 0 && cur < 8 && now && now != prev) {
            int m = id_of_cur[cur], k = cnt[m];
            if (k > 1) {
                own[m] = (uint8_t)((own[m] + (now > 0 ? 1 : k - 1)) % k);
                int os = own_side();
                for (uint32_t row = 0; row < 32 && os >= 0; row++)
                    if (rowid[row] >= 0 && rowid[row] >> 2 == m && (rowid[row] & 3) >> 1 == os)
                        write_row(row, m, own[m], rowid[row] & 3, rowhalf[row]);
                fprintf(stderr, "vrcol: machine %d colour %d\n", m, own[m]);
            }
        }
    }
    prev = now;
    static unsigned t;
    int os = own_side();
    if (os >= 0 && ++t % 60 == 0) nl_colour_send(os, own);
}
