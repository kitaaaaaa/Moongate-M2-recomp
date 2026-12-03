/* Bot (M2_BOT=1): plays the player robot of this board during the fight (game state 0x503A00 == 10), choosing the
 * lever bytes in1/in2 each frame from the game's own RAM state (as the Gunblade NY autoplay uses that game's hit-test
 * tables). Outside the fight it leaves the inputs alone (coin, start and select come from M2_SCRIPT or the player).
 * M2_BOTLOG=<file>: one line per frame of the fight with the values read and the decision.
 *
 * Everything it reads or relies on is measured (docs/notes.md, docs/sections/):
 *   player obj 0x503AD0, opponent 0x5040D0; x/y/z obj+0x8/+0xC/+0x10; action obj+0x172; shot state obj+0x170
 *   (1 = ready); dash phase obj+0x17E; angle to the opponent obj+0x84 (s16, copro cmd 10); base yaw obj+0x184
 *   (yaw 0 faces +z and the robot's right is +x: runs defwd / deright2); opponent projectile slots obj+0x200 +
 *   32 x 0x20 (kind byte +0, flags +2 bit 15 = end state, x/z +0x10/+0x18).
 *   Levers (active-low): bit0 shot, bit1 turbo, bit4 down, bit5 up, bit6 right, bit7 left.
 *   - Jump: levers outward (in1 = 0x7F, in2 = 0xBF) -> action 22, then 23; while rising the yaw follows obj+0x84 each
 *     frame (runs jc3, jcT1).
 *   - Jump cancel: levers inward (in1 = 0xBF, in2 = 0x7F) while rising (action 23) -> action 29, a fast drop
 *     (0x385F8; runs movesjip, jc6/jc10). An inward press before 23 is ignored (jc3). Cancelling early stops the turn
 *     before it reaches the opponent (jcT1), so the bot waits until the yaw is close to obj+0x84.
 *   - Side dash: both levers left / right + turbo -> action 31, 3.5 per frame (Temjin). Shots during it are dash shots.
 *   - Watari dash: the opposite direction + turbo once the dash phase obj+0x17E > 0 -> action 32 (pre_act31 0x37AA0;
 *     run decancel). Action 32 holds the robot about 23 frames (decancel), so the bot cancels only when no shot is
 *     coming (run bot5: most hits landed during an early cancel).
 *   - Shots need the press held a few frames (1-frame presses did not fire, run bot2 f2398); the bot holds 3.
 * Continue screen (state 14, docs/sections/stages.md): the bot presses start (in0 bit 4) for 3 frames every 60; if the
 * state is still 14 twenty frames later there was no credit, so it inserts a coin (in0 bit 0, which also resets the
 * continue timer to 900) and the next start press continues. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "board/model2.h"
#include "board/m2io.h"

#define P 0x503AD0u
#define O 0x5040D0u
static float rf(uint32_t a) { float v; memcpy(&v, m2.workram + (a - 0x500000), 4); return v; }
static int16_t rs(uint32_t a) { int16_t v; memcpy(&v, m2.workram + (a - 0x500000), 2); return v; }
static uint8_t rb(uint32_t a) { return m2.workram[a - 0x500000]; }

enum { LV_SHOT = 1, LV_TURBO = 2, LV_DOWN = 0x10, LV_UP = 0x20, LV_RIGHT = 0x40, LV_LEFT = 0x80 };
enum { IDLE, JUMP, CANCEL, DASH, DASHCANCEL };

#define HIT_R 30.0f      /* closest approach that counts as a hit (bot tuning value, not from the game) */
#define LOOKAHEAD 30.0f  /* frames ahead to look (bot tuning value) */

/* Incoming opponent projectiles: velocity from the last frame's position. Returns the earliest closest-approach time
 * (frames) among shots that pass within HIT_R, or -1; *side = +1 to dodge to the robot's right, -1 to the left. */
static float threat(int *side)
{
    static float lx[32], lz[32];
    static uint8_t lk[32];
    float px = rf(P + 0x8), pz = rf(P + 0x10), best = -1;
    float yaw = rs(P + 0x184) * (6.2831853f / 65536.0f);
    float rx = cosf(yaw), rz = sinf(yaw);   /* the robot's right in x/z (yaw 0: +x) */
    for (int i = 0; i < 32; i++) {
        uint32_t s = O + 0x200 + 0x20 * i;
        uint8_t k = rb(s);
        float x = rf(s + 0x10), z = rf(s + 0x18);
        int live = k && !(rs(s + 2) & 0x8000), known = live && lk[i] == k;
        float vx = x - lx[i], vz = z - lz[i];
        lx[i] = x; lz[i] = z; lk[i] = live ? k : 0;
        if (!known) continue;
        float v2 = vx * vx + vz * vz;
        if (v2 < 1e-4f) continue;
        float ox = x - px, oz = z - pz;                 /* projectile relative to the robot */
        float tc = -(ox * vx + oz * vz) / v2;           /* time of closest approach */
        if (tc < 0 || tc > LOOKAHEAD) continue;
        float mx = ox + vx * tc, mz = oz + vz * tc;     /* its offset from the robot at that time */
        if (mx * mx + mz * mz > HIT_R * HIT_R) continue;
        if (best < 0 || tc < best) {
            best = tc;
            float dx = -mx, dz = -mz;                   /* move away from the miss point ... */
            if (dx * dx + dz * dz < 1.0f) { dx = -vz; dz = vx; }   /* ... or across the shot's path */
            *side = (dx * rx + dz * rz) >= 0 ? 1 : -1;
        }
    }
    return best;
}

void bot_inputs(void)
{
    static int on = -1;
    static FILE *log;
    static int st = IDLE, t, side = 1, shotlock, strafe, fire, safe;
    if (on < 0) {
        const char *e = getenv("M2_BOT");
        on = e && *e == '1';
        const char *l = getenv("M2_BOTLOG");
        if (on && l) log = fopen(l, "w");
    }
    if (!on) return;
    uint32_t gs = *(uint32_t *)(m2.workram + 0x3A00);   /* 0x503A00 game state */
    if (gs == 14) {   /* continue screen (stages.md): start continues if there is a credit (0x3B10, newly pressed) */
        static int ct;
        int c = ct++ % 60;
        if (c < 3) m2_inputs.in0 &= (uint8_t)~0x10;                    /* start (in0 bit 4) */
        else if (c >= 20 && c < 23) m2_inputs.in0 &= (uint8_t)~0x01;   /* still here: no credit, coin (bit 0) */
        if (log) fprintf(log, "%llu continue c %d in0 %02x\n", (unsigned long long)m2.frame, c, m2_inputs.in0);
        st = IDLE; t = 0; return;
    }
    if (gs != 10) { st = IDLE; t = 0; return; }   /* fight only */

    int act = rs(P + 0x172), shot = rs(P + 0x170), phase = rs(P + 0x17E);
    int16_t diff = (int16_t)(rs(P + 0x84) - rs(P + 0x184));
    int ad = diff < 0 ? -diff : diff;
    int dside = 0;
    float tc = threat(&dside);
    uint8_t l = 0, r = 0;   /* pressed bits, inverted at the end */
    t++;
    if (shotlock) shotlock--;
    safe = tc < 0 ? safe + 1 : 0;
    if (fire) { fire--; r |= LV_SHOT; }
    int ground = act == 0 || act == 15 || act == 16 || act == 17;

    switch (st) {
    case IDLE:
        if (tc >= 0 && ground) {   /* incoming shot: dodge first */
            st = DASH; t = 0; side = dside;
        } else if (ad > 0x1000 && (act == 0 || act == 16)) {   /* off target: jump to turn onto it */
            st = JUMP; t = 0;
        } else {
            if (ad <= 0x800 && shot == 1 && !shotlock && (act == 0 || act == 16)) { fire = 3; shotlock = 15; }
            if (++strafe > 120) { strafe = 0; side = -side; }   /* strafe sideways, switching every 2 s */
            if (side > 0) { l |= LV_RIGHT; r |= LV_RIGHT; } else { l |= LV_LEFT; r |= LV_LEFT; }
        }
        break;
    case JUMP:   /* outward for 3 frames, then wait for 23 and the turn */
        if (t <= 3) { l |= LV_LEFT; r |= LV_RIGHT; }
        else if (act == 23 && (ad <= 0x200 || t > 20)) { st = CANCEL; t = 0; }
        else if (t > 40) st = IDLE;
        break;
    case CANCEL:   /* inward 3 frames -> action 29; fire on the way down when aimed */
        if (t <= 3) { l |= LV_RIGHT; r |= LV_LEFT; }
        if (t == 1 && ad <= 0x800 && !shotlock) { fire = 3; shotlock = 15; }
        if (t > 3 && act != 29 && act != 22 && act != 23) st = IDLE;
        if (t > 40) st = IDLE;
        break;
    case DASH:   /* side dash, 3-frame press; shoot from the dash when aimed; cancel once no shot is coming */
        if (t <= 3) { uint8_t d = (side > 0 ? LV_RIGHT : LV_LEFT) | LV_TURBO; l |= d; r |= d; }
        else if (act == 31 && phase > 0 && ad <= 0x800 && !shotlock && phase <= 3) { fire = 3; shotlock = 30; }
        if (t > 3 && act == 31 && phase > 0 && safe > 10 && t > 25) { st = DASHCANCEL; t = 0; }
        else if (t > 3 && act != 31 && act != 34) st = IDLE;
        break;
    case DASHCANCEL:   /* opposite direction + turbo -> action 32 */
        if (t <= 3) { uint8_t d = (side > 0 ? LV_LEFT : LV_RIGHT) | LV_TURBO; l |= d; r |= d; }
        else if (act != 31 && act != 32) st = IDLE;
        if (t > 40) st = IDLE;
        break;
    }
    m2_inputs.in1 = (uint8_t)~l;
    m2_inputs.in2 = (uint8_t)~r;
    if (log) fprintf(log, "%llu st %d t %d act %d shot %d ph %d diff %d tc %.1f side %d hp %d/%d in %02x %02x\n",
                     (unsigned long long)m2.frame, st, t, act, shot, phase, diff, tc, dside, rs(P + 0x1D0), rs(O + 0x1D0),
                     m2_inputs.in1, m2_inputs.in2);
}
