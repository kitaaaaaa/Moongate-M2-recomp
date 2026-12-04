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
#include <sys/stat.h>
#include "board/model2.h"
#include "board/m2io.h"

#define P 0x503AD0u
#define O 0x5040D0u
static float rf(uint32_t a) { float v; memcpy(&v, m2.workram + (a - 0x500000), 4); return v; }
static int16_t rs(uint32_t a) { int16_t v; memcpy(&v, m2.workram + (a - 0x500000), 2); return v; }
static uint8_t rb(uint32_t a) { return m2.workram[a - 0x500000]; }
static uint32_t rw32(uint32_t a) { uint32_t v; memcpy(&v, m2.workram + (a - 0x500000), 4); return v; }

/* Stage floor height, as floor_height 0x70230 computes it (docs/sections/geom.md): cell cx = (int)(x + 512.0) >> 1,
 * cz likewise (outside 0..511: 99999.0); plane index byte (cz << 9) + cx of the copro data-ROM window (cmd 0x41) that
 * floor_map_select 0x70538 chose (entry +0x14 of table 0x6F790, cmd 0x40: window = data ROM word (n << 16)); plane
 * record R = *(0x51BB24) + 20 * index (data ROM at 0x2000000); y = -(R4 x + R12 z + R16) / R8. */
static float floor_h(float x, float z)
{
    int cx = (int)(x + 512.0f) >> 1, cz = (int)(z + 512.0f) >> 1;
    if ((cx & ~511) || (cz & ~511)) return 99999.0f;
    uint32_t tab = rw32(0x51BB24), n = 0xFFFFFFFF;
    for (int e = 0; e < 12; e++) {
        uint32_t v;
        memcpy(&v, m2.prog + 0x6F790 + 24 * e, 4);
        if (v == tab) { memcpy(&n, m2.prog + 0x6F790 + 24 * e + 0x14, 4); break; }
    }
    if (n > 0x7F || tab < 0x2000000 || tab >= 0x4000000) return -99999.0f;   /* map not known: no obstacle */
    uint32_t a = ((uint32_t)cz << 9) + (uint32_t)cx;
    uint32_t word = m2.copro_data[(n << 16) + (a >> 2)];
    uint32_t idx = (word >> (8 * (a & 3))) & 0xFF;
    const uint8_t *R = m2.data + (tab - 0x2000000) + 20 * idx;
    float r4, r8, r12, r16;
    memcpy(&r4, R + 4, 4); memcpy(&r8, R + 8, 4); memcpy(&r12, R + 12, 4); memcpy(&r16, R + 16, 4);
    if (r8 == 0) return 99999.0f;
    return -(r4 * x + r12 * z + r16) / r8;
}
/* Line of sight (user: the lock reticle does not mean the enemy can be hit; walls block the shots): projectiles end
 * when the floor ahead is above them (0x6FA10, weapons.md), so the line from shot height here to shot height at the
 * opponent is sampled every 2 units (one map cell) against floor_h. */
static int los_pts(float x0, float z0, float y0, float x1, float z1, float y1)   /* floor never above the line */
{
    float dx = x1 - x0, dz = z1 - z0, len = sqrtf(dx * dx + dz * dz);
    int n = (int)(len / 2.0f);
    for (int i = 1; i < n; i++) {
        float f = (float)i / n;
        if (floor_h(x0 + dx * f, z0 + dz * f) > y0 + (y1 - y0) * f) return 0;
    }
    return 1;
}
static int los_line(float y0, float y1)   /* from the robot at height y0 to the opponent at height y1 */
{
    return los_pts(rf(P + 0x8), rf(P + 0x10), y0, rf(O + 0x8), rf(O + 0x10), y1);
}
/* Detour (user: the bots tried to close in on each other from both sides of thin walls and never went around): with
 * no line of sight, the points 20, 40 .. 200 to the robot's right and left (right = (uz, -ux) for the direction u to
 * the opponent: yaw 0 faces +z with the right at +x) are tried, nearest first; a point counts when the way there is
 * clear at shot height h (floor along it never above the robot's floor + h) and it has a line of sight from h above
 * its floor to the opponent. Returns +1 right, -1 left, 0 none. */
static int detour_side(float h)
{
    float x0 = rf(P + 0x8), z0 = rf(P + 0x10), y0 = rf(P + 0x154) + h;
    float ux = rf(O + 0x8) - x0, uz = rf(O + 0x10) - z0, un = sqrtf(ux * ux + uz * uz);
    if (un <= 0) return 0;
    ux /= un; uz /= un;
    float oy = rf(O + 0xC) + h;
    for (int k = 20; k <= 200; k += 20)
        for (int sd = 1; sd >= -1; sd -= 2) {
            float x1 = x0 + sd * k * uz, z1 = z0 - sd * k * ux, fy = floor_h(x1, z1);
            if (fy > 9999.0f || fy < -9999.0f) continue;
            if (los_pts(x0, z0, y0, x1, z1, y0) && los_pts(x1, z1, fy + h, rf(O + 0x8), rf(O + 0x10), oy)) return sd;
        }
    return 0;
}
static int line_of_sight(float h) { return los_line(rf(P + 0xC) + h, rf(O + 0xC) + h); }
/* Jump shot (user: jump to fire over cover at an enemy behind it; risky, but it can also avoid shots). A shot pressed
 * while rising (action 23) is fired at the apex (special_shots.md). JSHOTY[machine id] = height above the take-off
 * floor at which the first R jump shot spawned (runs jh0-jh7, M2_BOTJTEST, all taken off at floor height 0; apex
 * heights 53.10 / 69.02 / 41.87 / 41.87 / 37.82 / 64.98 / 41.87 / 59.40). The shots then fly toward the opponent
 * (spcjRa: kind 11 from 62.27 down to it). Take-offs from other floor heights were not measured. */
static const float JSHOTY[8] = { 62.27f, 75.71f, 47.82f, 47.14f, 39.72f, 76.35f, 50.84f, 74.12f };
/* Damage per second of R / L / C used alone (user: Temjin's centre weapon is weaker, most other robots' is strong):
 * runs wt<id><r|l|c>, 8000 frames against the CPU, only that weapon (no guard / dash / jump shots), opponent hp lost
 * per fight frame x 60. Few hits per run (1-41), single runs: rough values. */
static const float WDPS[8][3] = {
    { 19.8f, 8.4f, 16.9f }, { 24.8f, 12.9f, 9.2f }, { 12.0f, 11.5f, 18.0f }, { 13.7f, 13.5f, 6.0f },
    { 14.6f, 10.0f, 10.6f }, { 15.5f, 21.4f, 9.1f }, { 22.2f, 12.5f, 23.4f }, { 18.4f, 12.6f, 19.1f },
};

/* Queued shots (user: queue every weapon; the bot decides its next weapon while firing). The weapons have their own
 * energy but one shot state obj+0x170 (weapons.md). Runs q<xy><id> (M2_BOTQTEST: weapon x, then y pressed 15 frames
 * later, 3-frame presses, standing): QOK[id][x][y] = 1 where y fired earlier than pressing it after x ended would
 * (x, y: 0 R, 1 L, 2 C). R->L / L->R went through queue codes 5 / 6 (obj+0x180) on ids 0, 2, 3, 5, 6, 7; ids 1 and 4
 * fired the second at once with no code; C->R / C->L fired early on ids 1, 3, 4, 5, 7; Belgdor L->L. */
static const unsigned char QOK[8][3][3] = {
    { {0,1,0}, {1,0,0}, {0,0,0} },   /* 0 Temjin */
    { {0,0,0}, {1,0,1}, {1,1,0} },   /* 1 Viper2 */
    { {0,1,0}, {1,1,0}, {0,0,0} },   /* 2 Belgdor */
    { {0,1,0}, {1,0,0}, {1,1,0} },   /* 3 Raiden */
    { {0,0,0}, {1,0,1}, {1,1,0} },   /* 4 Dorkas */
    { {0,1,0}, {1,0,0}, {1,1,0} },   /* 5 Fei-Yen */
    { {0,1,0}, {1,0,0}, {0,0,0} },   /* 6 Apharmd */
    { {0,1,0}, {1,0,0}, {1,1,0} },   /* 7 Bal-Bas-Bow */
};
static float G_get(int i);
/* weight of option o (0-2 R / L / C, 3-5 their guard attacks) for machine id m: the plain options' gene weights
 * scaled by the measured damage per second relative to the machine's best weapon */
static float wweight(int o, int m)
{
    if (o >= 3) return G_get(o);
    float mx = WDPS[m][0];
    if (WDPS[m][1] > mx) mx = WDPS[m][1];
    if (WDPS[m][2] > mx) mx = WDPS[m][2];
    return G_get(o) * WDPS[m][o] / mx;
}
/* Bomb shell (user: Temjin's and Apharmd's L is a bomb whose explosion blocks enemy shots, portable cover). L kinds:
 * Temjin 1-5 (special_shots.md), Apharmd 0x8B (machine_6.md). In its end state (flag bit 15) the slot age counts down
 * from 179; the shell's radius against robots is the data-ROM float table 0x2BE7490[age] (0xBF1D0): 15.7 at 179-171,
 * growing to 43 at 152, 47, 58, then 73 from age 133; flag bit 11 at age 48 ends the tests. Runs bm0 / bm6 (L only,
 * both slot arrays logged): every enemy shot ended by 0xBE9AC lay within the table radius + about 5 of the bomb
 * (77 at radius 73, 40-45 at radius 43), from age 158 down to 58. Returns the slot index of a live shell (age >= 49)
 * of this machine's bomb, or -1. */
static int bomb_slot(int m, float *bx, float *bz, float *rad, int *agep)
{
    for (int k = 0; k < 32; k++) {
        uint32_t b = P + 0x200 + 0x20 * (uint32_t)k;
        int kind = rb(b), fl = (uint16_t)rs(b + 2), age = (uint16_t)rs(b + 4);
        int isbomb = (m == 0 && kind >= 1 && kind <= 5) || (m == 6 && kind == 0x8B);
        if (!isbomb || !(fl & 0x8000) || (fl & 0x0800) || age < 49 || age > 179) continue;
        memcpy(rad, m2.data + 0xBE7490 + 4 * age, 4);
        *agep = age;
        *bx = rf(b + 0x10); *bz = rf(b + 0x18);
        return k;
    }
    return -1;
}
enum { LV_SHOT = 1, LV_TURBO = 2, LV_DOWN = 0x10, LV_UP = 0x20, LV_RIGHT = 0x40, LV_LEFT = 0x80 };
enum { IDLE, JUMP, CANCEL, DASH, DASHCANCEL, JSHOT, LEAD, WATARI };
enum { MV_JUMP, MV_DODGE, MV_FDASH, MV_CCC, MV_CCR, MV_CCL, MV_CCG, MV_N };   /* every jump (turn, shot, dodge) shares MV_JUMP; MV_CC*: close attacks C / R / L / side guard attack */
static float bore[MV_N];
static int bok(int m);

/* Genes: every bot tuning value (none of them comes from the game). Defaults = the hand-set v3 values; M2_BOTP=<file>
 * of "name value" lines overrides them (tools/evolve.py breeds these files, as Quake 3 interbreeds its bots' fuzzy
 * weights). */
static struct { const char *n; float v; } G[] = {
    { "hit_r", 30 },        /* closest approach that counts as a hit */
    { "lookahead", 30 },    /* frames ahead to look at enemy shots */
    { "jump_ad", 4096 },    /* |angle error| above which a jump turn is used */
    { "jc_ad", 512 },       /* jump cancel once the error is below this ... */
    { "jc_t", 20 },         /* ... or this many frames after the jump */
    { "strafe_t", 120 },    /* frames between strafe direction changes */
    { "dash_safe", 10 },    /* frames with no threat before a watari cancel */
    { "dash_t", 25 },       /* earliest frame of the dash for a watari cancel */
    { "shotlock", 15 },     /* frames between shots */
    { "dashshot", 1 },      /* > 0.5: shoot from dashes */
    { "dashlock", 30 },     /* frames between dash shots */
    { "block", 1 },         /* > 0.5: block blockable shots with C (Temjin only) */
    { "turn", 1 },          /* > 0.5: stick-turn to regain the lock */
    { "spring_k", 0.04f },  /* aim spring */
    { "spring_d", 0.9f },
    { "dodge", 1 },         /* > 0.5: dash away from predicted hits */
    { "down_dist", 100 },   /* opponent down: back away while closer than this (obj+0x7C) */
    { "far_dist", 150 },    /* farther than this: walk toward the opponent (user: shots are less accurate far away) */
    /* Weapon weights (user: use every weapon to the maximum): when locked and able to shoot, the bot fires the ready
     * option with the highest weight (ready bit 0 of +0x1DE R / +0x1DD L / +0x1DF C); below 0.1 = never. R / L / C
     * weights are scaled per machine by the measured damage per second (WDPS, wweight); defaults 1, so the machine's
     * strongest weapon comes first. Guard defaults in the order of Temjin's damage table (weapons.md): guard L 180,
     * guard R 2 x 60-120. */
    { "guard_dist", 200 },
    /* Forward-dash attack (user: forward dash attacks are powerful; being brave beats running away): both levers up +
     * turbo (in1 = in2 = 0xDD, run dsfwd) and the R shot in the dash (Temjin kind 8 x2, 100-260 each, weapons.md). */
    /* Close quarters (user: within close range hold the guard): levers inward -> action 11 (moves.md); the guard holds
     * while inward and any close bit1 is set (special_shots.md); R / L from it give the close attacks 12 / 13. */
    { "los_h", 11.5f },     /* shot height above the robot for the line-of-sight test (run pbD3300: C y 11.53, R 11.99) */
    { "cq_guard", 1 }, { "cq_hold", 20 },
    { "fdash", 1 }, { "fd_min", 60 }, { "fd_max", 250 }, { "fd_cd", 120 },  /* guard attacks only from a sideways walk and closer than this */
    { "w_r", 1 }, { "w_l", 1 }, { "w_c", 1 }, { "w_gr", 0.9f }, { "w_gl", 1.0f }, { "w_gc", 0.15f },
    /* Jump shot: jshot > 0.5 jumps when the opponent is locked but behind cover and the line from the apex is clear;
     * jdodge = share of dodges done as a jump instead of a side dash; jcd = frames between jump shots. */
    { "jshot", 1 }, { "jdodge", 0.3f }, { "jcd", 120 },
    /* Bomb (Temjin / Apharmd; user: the shell is an explosion, not a shield, but it is fine to throw it right in an
     * enemy's face): bomb > 0.5 throws the L bomb first when no shell of its own is live and the opponent is no
     * farther than the measured flat landing distance + the shell's full radius 73 (own shots never hurt the thrower). */
    { "bomb", 1 },   /* on: with queued shots it scored higher for Temjin (qd0), about even for Apharmd (qd6) */
    { "c_air", 1 },
    { "queue", 1 },
    /* Boredom (user: the bot needs a boring rating so it does not do the same thing too many times in a row; it got
     * caught in jump loops): each start of a move adds 1 to its rating, which halves every bore_hl frames; a move whose
     * rating is at or above bore_max is skipped. Moves: jump shot and jump dodge (one rating; with separate ratings
     * the bot alternated them, runs dtb*), dash dodge, forward dash. The jump turn is outside it (user: jump turning
     * cannot affect boredom, it is a critical strategy). One jump lasts about 200 frames. */
    { "bore_hl", 600 }, { "bore_max", 2 },
    /* Raiden's laser (user: it needs to be steered before firing): its 8 kind-73 projectiles fly along the yaw
     * obj+0x184 at the spawn and do not home (0xA7EFC, kind 73 turn limits 0); the yaw does not move during action 1,
     * stick turn or not (runs rl_t0 = rl_t1). In runs rlc1-3 (63 lasers) 6 of 10 fired within 0x200 of obj+0x84 hit,
     * 5 of 53 outside did. c_steer > 0.5: stick-turn first, press C once |obj+0x84 - yaw| <= c_tol; c_steer_t = frames
     * to give up. */
    { "c_steer", 1 }, { "c_tol", 512 }, { "c_steer_t", 60 },
    /* c_lead > 0.5: aim at obj+0x84 moved on by its rate over the last 4 frames x (20 frames press -> spawn, runs
     * rls1-3, + distance / 13, kind 73 speed) */
    { "c_lead", 0 },
    /* Cover (user: with an obstacle between them and the enemy, try guard + weapon and going around by dashing, and
     * jump only as a last resort): locked, no line of sight, on the ground: a guard attack (levers inward + the ready
     * shot with the highest guard weight) or a side dash toward the detour side; the jump shot only after cov_n of
     * these tries without the line of sight coming back, or when neither is possible. */
    { "cover", 1 }, { "cov_n", 4 },   /* > 0.5: queue the next shot 15 frames after a shot (QOK) */   /* > 0.5: C first while the opponent is in a jump */
    /* Close-in dash (user: the bots need to attack more confidently, close in from far away; run conf0: 45% of fight
     * frames 300+ apart, where the bot only walked in): fd_far > 0.5 forward-dashes when locked, in sight and farther
     * than far_dist, sharing the forward-dash attack's cooldown and boredom rating, and fires from the dash like it. */
    { "fd_far", 1 },
    { "blast", 1 },   /* > 0.5: avoid enemy blasts (blast_eval) */
    /* Watari dash (user, 2026-12-04: use the watari dash to change direction before firing in a dash; at random, when
     * the shot won't land, when a shot is coming): share of planned dash shots that redirect at random (a chosen
     * default, not a game value; not in tools/evolve.py's list, so the learners keep it) */
    { "watari", 0.25f },
    /* Close combat (user, 2026-12-04: not aggressive enough; read the yellow gauges for the close attacks available
     * and use them, not one weapon repeatedly; the strafe that circles the opponent; the side-moving guard attacks).
     * Weights of the close options, from the measured damage per second (workflow wf_0aad7e02-e94, Temjin: C close
     * action 4 350 + knockdown in 65 frames 323/s; side guard attack C close action 14 350 in 78 frames 269/s; R close
     * action 2 250 in 69 frames 217/s; L close: Temjin's L uses R's routine 0x4D240, damage not measured, R's value) */
    { "cc_c", 1.0f }, { "cc_g", 0.83f }, { "cc_r", 0.67f }, { "cc_l", 0.67f },
    /* Dash centre weapon (user: encourage more dash C use): share of dashes that fire C when C is ready (a chosen
     * default, not a game value); C is also used when R is not ready */
    { "dash_c", 0.5f },
};
enum { G_HITR, G_LOOK, G_JUMPAD, G_JCAD, G_JCT, G_STRAFE, G_DSAFE, G_DT, G_SHOTLOCK, G_DASHSHOT, G_DASHLOCK, G_BLOCK,
       G_TURN, G_K, G_D, G_DODGE, G_DOWND, G_FAR, G_GDIST, G_LOSH, G_CQ, G_CQHOLD, G_FDASH, G_FDMIN, G_FDMAX, G_FDCD, G_WR, G_WL, G_WC, G_WGR, G_WGL, G_WGC,
       G_JSHOT, G_JDODGE, G_JCD, G_BOMB, G_CAIR, G_QUEUE, G_BOREHL, G_BOREMAX, G_CSTEER, G_CTOL, G_CSTEERT, G_CLEAD, G_COVER, G_COVN, G_FDFAR, G_BLAST, G_WATARI, G_CCC, G_CCG, G_CCR, G_CCL, G_DASHC, G_N };
#define HIT_R (G[G_HITR].v)
static float G_get(int o) { return G[G_WR + o].v; }
static int bok(int m) { return bore[m] < G[G_BOREMAX].v; }   /* not bored of move m */

/* Learning while playing (user: the bots should learn as they play; a pool of 8 gene sets per board, from the current
 * defaults, each playing 4 fights in turn, the better half breeding the next 8). M2_BOTLEARN=<dir>: tools/learn.py
 * keeps the pool there and writes <dir>/genes.txt ("gen G", "member M", then "name value" lines); the bot reloads it
 * at the start of a fight when it changed and appends one line per fight to <dir>/results.txt: frame, gen, member,
 * damage dealt and taken (health obj+0x1D0 drops of the opponent / own robot over the fight frames, as evolve.py
 * reads them from the log), KO (opponent at 0 first while own > 0), the frames to that KO, the result (0x503AB0 on
 * the first frame out of the fight that holds 3 or 4: runs bx03 (versus) and lc0 (CPU): 0x503AB0 = 3 won / 4 lost
 * one frame after the fight state ends, at state 0x15; 0 = neither by then), own and opponent machine ids, versus. */
static const char *learn_dir;
static int learn_gen = -1, learn_member = -1;
static void learn_reload(void)
{
    static time_t mt;
    char path[512];
    struct stat sb;
    snprintf(path, sizeof path, "%s/genes.txt", learn_dir);
    if (stat(path, &sb) != 0 || sb.st_mtime == mt) return;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char n[32]; float v; int gen = -1, mem = -1;
    while (fscanf(f, "%31s %f", n, &v) == 2) {
        if (!strcmp(n, "gen")) gen = (int)v;
        else if (!strcmp(n, "member")) mem = (int)v;
        else for (int i = 0; i < G_N; i++) if (!strcmp(n, G[i].n)) G[i].v = v;
    }
    fclose(f);
    mt = sb.st_mtime; learn_gen = gen; learn_member = mem;
}
static void learn_tick(uint32_t gs, FILE *log)
{
    static uint32_t prev = ~0u;
    static int infight, pending, ko, kof, start, po, pp, dealt, taken, me, opp, vs;
    if (!learn_dir) return;
    if (gs == 10 && prev != 10) {
        learn_reload();
        if (log) fprintf(log, "%llu learn: gen %d member %d\n", (unsigned long long)m2.frame, learn_gen, learn_member);
        infight = 1; pending = 0; ko = 0; kof = 0; dealt = taken = 0; start = (int)m2.frame;
        po = rs(P + 0x1D0); pp = rs(O + 0x1D0);
        me = rb(P + 0x64); opp = rb(O + 0x64); vs = *(int32_t *)(m2.workram + 0x3A7C) != 0;
    }
    if (gs == 10 && infight) {
        int o = rs(P + 0x1D0), p = rs(O + 0x1D0);
        if (o < po) taken += po - o;
        if (p < pp) dealt += pp - p;
        if (p <= 0 && o > 0 && !ko) { ko = 1; kof = (int)m2.frame - start; }
        po = o; pp = p;
    }
    if (gs != 10 && infight) { infight = 0; pending = 1; }
    if (pending) {
        int r = *(int32_t *)(m2.workram + 0x3AB0);
        if (r == 3 || r == 4 || gs != 11) {
            char path[512];
            snprintf(path, sizeof path, "%s/results.txt", learn_dir);
            FILE *f = fopen(path, "a");
            if (f) {
                fprintf(f, "%llu %d %d %d %d %d %d %d %d %d %d\n", (unsigned long long)m2.frame, learn_gen, learn_member,
                        dealt, taken, ko, kof, r == 3 || r == 4 ? r : 0, me, opp, vs);
                fclose(f);
            }
            pending = 0;
        }
    }
    /* ladder progress (user, 2026-12-04: a tall bar graph of arcade ladder progress in the training view, best stage
     * reached): <dir>/ladder.txt "best cleared": best = the highest 1P stage index 0x503A80 (0..9, stages.md) at a
     * fight entry, kept across restarts; cleared = a 1P match won at stage index 9 (state 31 or 33: stages.md, 1P with wins
     * over the match count and stage index > 8 -> 31 / 33) */
    {
        static int lbest = -2, lclear;
        char path[512];
        snprintf(path, sizeof path, "%s/ladder.txt", learn_dir);
        if (lbest == -2) { FILE *f = fopen(path, "r"); lbest = -1; if (f) { if (fscanf(f, "%d %d", &lbest, &lclear) != 2) { lbest = -1; lclear = 0; } fclose(f); } }
        int upd = 0;
        if (gs == 10 && prev != 10 && !vs) { int st = (int)rw32(0x503A80); if (st >= 0 && st <= 9 && st > lbest) { lbest = st; upd = 1; } }
        if ((gs == 31 || gs == 33) && prev != gs && !lclear) { lclear = 1; upd = 1; }
        if (upd) { FILE *f = fopen(path, "w"); if (f) { fprintf(f, "%d %d\n", lbest, lclear); fclose(f); } }
    }
    prev = gs;
}
#define LOOKAHEAD (G[G_LOOK].v)
static void load_genes(const char *path)
{
    FILE *f = fopen(path, "r");
    char n[32];
    float v;
    if (!f) { fprintf(stderr, "bot: no gene file %s\n", path); return; }
    while (fscanf(f, "%31s %f", n, &v) == 2)
        for (int i = 0; i < G_N; i++) if (!strcmp(n, G[i].n)) G[i].v = v;
    fclose(f);
}

/* Incoming opponent projectiles: velocity from the last frame's position. Returns the earliest closest-approach time
 * (frames) among shots that pass within HIT_R, or -1; *side = +1 to dodge to the robot's right, -1 to the left;
 * *kind = that shot's kind byte. */
static float threat(int *side, int *kind)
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
            *kind = k;
            float dx = -mx, dz = -mz;                   /* move away from the miss point ... */
            if (dx * dx + dz * dz < 1.0f) { dx = -vz; dz = vx; }   /* ... or across the shot's path */
            *side = (dx * rx + dz * rz) >= 0 ? 1 : -1;
        }
    }
    return best;
}

/* Enemy blasts (user: the bot ignored bomb weapons, Raiden's L and the Temjin / Apharmd bomb shells; ignore your own
 * blasts, avoid the opponent's). The game's end-state hit test (weapons.md, 0xBF17C-0xBF1FC): a slot with flag bit 15
 * hits a robot within radius R of it, R = 0x2BE7490[age] (data ROM) if flag bit 14, else kind +0x28 (motion table
 * 0x562CB0 + kind x 0x30); plus the target volume +0xC (0x565E30 + machine id x 16), and only when target y + volume +4
 * (x 0.5 in action 14) >= the projectile's y. Bit 12 uses a shape not decoded: skipped. Skipped like the game: free
 * slots, flags & 0xF00, age bit 15. Measured (runs bl0 / bl3 / bl6, L only): Temjin kind 1 and Apharmd 0x8B spawn with
 * flags 0x4008 and turn 0xC010 at the floor; Raiden kind 61 spawns 0x8 and turns 0x8010 (R = 30) at the floor, 34
 * frames after the press, for 63 frames. In flight, a slot that will burst like that (bit 14, or kind +0x28 > 0) is
 * followed forward from its last two frames (constant vx / vz, vy changing as it did) to its floor height +0x1C;
 * bursting there within reach (bit 14: the table's largest value over the ages to come) counts too. Returns the
 * earliest such time in frames (0 = inside now), or -1; *side = +1 to move to the robot's right, -1 to its left. */
static float blast_r(int fl, int kind, int age)
{
    float r = 0;
    if (fl & 0x4000) { if (age >= 0 && age <= 179) memcpy(&r, m2.data + 0xBE7490 + 4 * age, 4); }
    else if (kind > 0 && kind < 205) memcpy(&r, m2.workram + 0x62CB0 + 0x30 * kind + 0x28, 4);
    return r;
}
/* per-slot state of the opponent's projectiles, updated once a frame (blast_update), tested by blast_eval */
static float bsx[32], bsy[32], bsz[32], bvx[32], bvy[32], bvz[32], bdvy[32];
static uint8_t bsk[32], bknown[32], bhad[32];
static void blast_update(void)
{
    for (int i = 0; i < 32; i++) {
        uint32_t s = O + 0x200 + 0x20 * i;
        uint8_t k = rb(s);
        float x = rf(s + 0x10), y = rf(s + 0x14), z = rf(s + 0x18);
        int known = k && bsk[i] == k;
        float vy = y - bsy[i];
        bhad[i] = known && bvy[i] != 0.0f;
        bdvy[i] = bhad[i] ? vy - bvy[i] : 0.0f;
        bvx[i] = known ? x - bsx[i] : 0.0f; bvz[i] = known ? z - bsz[i] : 0.0f; bvy[i] = known ? vy : 0.0f;
        bsx[i] = x; bsy[i] = y; bsz[i] = z; bsk[i] = k; bknown[i] = (uint8_t)known;
    }
}
/* earliest frame (0 = now) within horizon at which an enemy burst reaches the robot, or -1 */
static float blast_eval(int *side, int horizon)
{
    /* the game tests the target point obj+0x14 / +0x18 / +0x1C (0xBEF78, 0xBF130), the body centre (run bl3 RAM: x / z
     * within 2 of obj+0x8 / +0x10, y 12.3 above obj+0xC), not the feet */
    float px = rf(P + 0x14), py = rf(P + 0x18), pz = rf(P + 0x1C), best = -1;
    int id = rb(P + 0x64);
    float vol[4] = { 0, 0, 0, 0 };
    if (id >= 0 && id < 10) memcpy(vol, m2.workram + 0x65E30 + 16 * id, 16);
    float top = py + vol[1] * (rs(P + 0x172) == 14 ? 0.5f : 1.0f);
    float yaw = rs(P + 0x184) * (6.2831853f / 65536.0f), rx = cosf(yaw), rz = sinf(yaw);
    for (int i = 0; i < 32; i++) {
        uint32_t s = O + 0x200 + 0x20 * i;
        uint8_t k = rb(s);
        int fl = (uint16_t)rs(s + 2), age = (uint16_t)rs(s + 4);
        if (!k || (fl & 0x0F00) || (age & 0x8000) || (fl & 0x1000)) continue;
        float x = bsx[i], y = bsy[i], z = bsz[i], vx = bvx[i], vy = bvy[i], vz = bvz[i];
        float cx = x, cy = y, cz = z, hit = -1, n0 = 0;
        if (!(fl & 0x8000)) {   /* in flight: where and when does it reach its floor height and burst? */
            if (!(fl & 0x4000) && blast_r(fl, k, age) <= 0) continue;
            if (!bknown[i]) continue;
            float fy = rf(s + 0x1C), cvy = vy, dvy = bdvy[i];
            for (int n = 1; n <= horizon && n0 == 0; n++) {
                cx += vx; cz += vz; cvy += dvy; cy += cvy;
                if (cy <= fy) { n0 = (float)n; cy = fy; }
            }
            if (n0 == 0) continue;
            vx = vy = vz = 0;   /* bursts of the landed kinds measured stay put (runs bl0 / bl6, kinds 1 / 0x8B) */
            age = (fl & 0x4000) ? 179 : age;
        }
        /* bursting (or from the landing on): follow it, radius by age (bit 14 counts down to the removal at 48).
         * Runs bh03 / bh63: bursts that hit had flags 0xA000 (bit 13 homing, radius kind +0x28; Raiden kinds 67-71 r 15,
         * Apharmd 145-147 r 10) and moved into the robot, so a still test never saw them. */
        for (int n = (int)n0; n <= horizon && hit < 0; n++) {
            int a = (fl & 0x4000) || !(fl & 0x8000) ? age - (n - (int)n0) : age;
            if ((fl & 0x4000) && a < 48) break;
            float ra = blast_r(fl, k, a);
            float ex = px - cx, ey = py - cy, ez = pz - cz;
            if (top >= cy && sqrtf(ex * ex + ey * ey + ez * ez) <= ra + vol[3]) {
                hit = (float)n;
                if (best < 0 || hit < best) {
                    best = hit;
                    if (ex * ex + ez * ez < 1.0f) { ex = rx; ez = rz; }   /* at the centre: either way out */
                    *side = (ex * rx + ez * rz) >= 0 ? 1 : -1;
                }
            }
            cx += vx; cy += vy; cz += vz;
        }
    }
    return best;
}


/* Stick turn model (docs/sections/aim_block.md "Turning by stick", Temjin): hold counters obj+0x114 (left) / +0x124
 * (right), s16 x 8 per lever by direction code; v = (Y_R - Y_L) / 6144, rate = trunc(sign(v) v^2 P), yaw += rate. */
static int TA[8] = { 100, 96, 80, 52, 100, 52, 80, 96 }, TB[8] = { 48, 48, 38, 48, 48, 48, 38, 48 },
           TC[8] = { 42, 60, 44, 38, 40, 38, 44, 60 }, TFLOOR = 64;
static float PM_OUT = 1280, PM_WIN = 400, PM_LOCK = 496;
static int32_t pr32(uint32_t a) { int32_t v; memcpy(&v, m2.prog + a, 4); return v; }
/* Other machines: the same offsets in their parameter block 0x19270[id] (notes.md). Measured for Temjin only; that
 * the turn code reads these offsets for every machine is not checked. */
static void load_turn_params(int id)
{
    uint32_t b = (uint32_t)pr32(0x19270 + 4 * id);
    for (int d = 0; d < 8; d++) { TA[d] = pr32(b + 0x4A8 + 4 * d); TB[d] = pr32(b + 0x4C8 + 4 * d); TC[d] = pr32(b + 0x4E8 + 4 * d); }
    TFLOOR = pr32(b + 0x508);
    PM_OUT = (float)pr32(b + 0x50C); PM_WIN = (float)pr32(b + 0x510); PM_LOCK = (float)pr32(b + 0x514);
}
static void lever_step(int *c, int held)   /* held: direction code 0..7 or -1 */
{
    for (int d = 0; d < 8; d++) {
        if (d == held) c[d] = c[d] > 0x5FF ? 0x600 : c[d] > 0x400 ? c[d] + 1 : c[d] + TA[d];
        else if (held >= 0) { c[d] -= TB[d]; if (c[d] < 0) c[d] = 0; c[d] -= TC[d]; if (c[d] < TFLOOR) c[d] = 0; }
        else { c[d] -= TB[d]; if (c[d] < TFLOOR) c[d] = 0; }
    }
}
static int turn_rate(const int *cl, const int *cr, float pm)
{
    float yl = 2.0f * (cl[0] - cl[4]) + 1.41421356f * (cl[1] - cl[3] - cl[5] + cl[7]);
    float yr = 2.0f * (cr[0] - cr[4]) + 1.41421356f * (cr[1] - cr[3] - cr[5] + cr[7]);
    float v = (yr - yl) / 6144.0f;
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    if (v <= 0.05f && v >= -0.05f) return 0;
    return (int)(v < 0 ? -v * v * pm : v * v * pm);
}
/* Yaw change predicted for: option this frame (+1 raise the yaw: left lever down / right up; -1 lower: left up /
 * right down; 0 release), then release until the counters run out, with P fixed (an approximation: P can change as
 * the lock or the window flips). */
static int predict(int opt, float pm)
{
    int cl[8], cr[8], sum = 0;
    for (int d = 0; d < 8; d++) { cl[d] = rs(P + 0x114 + 2 * d); cr[d] = rs(P + 0x124 + 2 * d); }
    lever_step(cl, opt > 0 ? 4 : opt < 0 ? 0 : -1);
    lever_step(cr, opt > 0 ? 0 : opt < 0 ? 4 : -1);
    sum += turn_rate(cl, cr, pm);
    for (int i = 0; i < 64; i++) {
        lever_step(cl, -1); lever_step(cr, -1);
        int r = turn_rate(cl, cr, pm);
        sum += r;
        if (!r && i > 2) break;
    }
    return sum;
}
/* Picks raise / release / lower for this frame: the option whose predicted end yaw is closest to err (s16 units). */
static int turn_choice(int err, float pm)
{
    /* user (2026-12-04): "stop predicting overshoot ... correct it after it happens, thats why there's a spring, for a
     * more random human feel". No end-yaw prediction: turn toward the target; an overshoot is turned back afterwards */
    int best = err > 0 ? 1 : err < 0 ? -1 : 0;
    /* user (2026-12-04): the bots vibrated back and forth without moving, as if trying to turn slowly; you cannot
     * feather the turn. The pick above could brake with the opposite levers the next frame (run ccf03 f3545 -1 ->
     * f3546 +1, f3569 +1 -> f3570 -1), flipping which lever is up every frame or two. Now no reversal while the
     * hold counters (obj+0x114 / +0x124) still turn the robot the other way: release instead and let it run out. */
    {
        int cl[8], cr[8];
        for (int d = 0; d < 8; d++) { cl[d] = rs(P + 0x114 + 2 * d); cr[d] = rs(P + 0x124 + 2 * d); }
        int cur = turn_rate(cl, cr, pm);
        if (best != 0 && cur != 0 && (cur > 0) != (best > 0)) best = 0;
    }
    return best;
}

/* Dash lead (user, 2026-12-04: lead your aim before entering a dash, even if it then dashes somewhere you did not
 * expect; planned dashes only, dodges go at once). The yaw does not turn during the dash (action 31 is not a stick-turn
 * action, aim_block.md) and the lock drops past 0x17FF, which happened in 68 of 153 locked dash starts (runs jt1 / jna /
 * jnb). The dash's displacement is measured from the bot's own dashes (start to the first frame out of actions 31 / 32
 * / 34), in the robot's frame at the start: forward (-sin h, cos h), right (cos h, sin h) (yaw 0 faces +z, the right is
 * +x: runs defwd / deright2). Side 0 forward, 1 right, 2 left. No sample yet: no lead. */
static float dsum[3][2]; static int dn[3];
static int16_t bearing(float x, float z, float ox, float oz)   /* the yaw whose forward vector points from (x,z) to (ox,oz) */
{
    return (int16_t)(int)lrintf(atan2f(-(ox - x), oz - z) * 32768.0f / 3.14159265f);
}
/* the bearing to the opponent from the dash's midpoint, the dash taken along the led yaw (a few rounds, as the led yaw
 * moves the midpoint); at most 0x1600 from obj+0x84, so the lock (kept to 0x17FF) holds while turning */
static int dash_lead(int side, int16_t *out)
{
    int k = side > 0 ? 1 : side < 0 ? 2 : 0;
    if (!dn[k]) return 0;
    float x = rf(P + 0x8), z = rf(P + 0x10), ox = rf(O + 0x8), oz = rf(O + 0x10), fw = dsum[k][0] / dn[k], rt = dsum[k][1] / dn[k];
    int16_t base = rs(P + 0x84), L = base;
    for (int i = 0; i < 4; i++) {
        float h = L * 3.14159265f / 32768.0f;
        float mx = x + 0.5f * (fw * -sinf(h) + rt * cosf(h)), mz = z + 0.5f * (fw * cosf(h) + rt * sinf(h));
        int16_t off = (int16_t)(bearing(mx, mz, ox, oz) - base);
        if (off > 0x1600) off = 0x1600;
        if (off < -0x1600) off = -0x1600;
        L = (int16_t)(base + off);
    }
    *out = L;
    return 1;
}

/* Watari dash (measured, workflow wf_60dcbae8-7f5, every report re-checked; Temjin, docs/notes.md "Watari dash"):
 * - opposite lever + turbo during a dash (phase +0x17E > 0, no dash shot yet: +0x174 == 0, 0x37AB4) gives action 32
 *   for 23 frames (0x37B00). No shot and no turn in 32 (no shot code, +0x170 stays 0; turn gate word 0x33194 + act*16
 *   is 0); the levers move the robot: speed (side-dash class 3.5, forward 3.2, back 2.0, param +0x56C / +0x570 /
 *   +0x574) x the stick command, which ramps 0.0625 per frame for left / right and 0.078 for forward / back, up to
 *   about 0.81-0.86, along the fixed yaw (robot_move 0x366B0-0x36804; runs wqav*). Turbo does not matter there.
 * - on the first frame of action 0 after it, a stick + turbo press (the stick leaving neutral that frame, turbo pressed
 *   at most 17 frames before) starts a dash in any direction the next frame (pre_act0 0x37090, latch 0x27554; wqcv*).
 *   A stick held into action 0 walks instead; one frame early is lost. Dash shots fire normally in that dash.
 * The bot steers during 32 toward the new dash for SLIDE_N frames, then leaves the levers neutral so the stick leaves
 * neutral on the action-0 frame. */
#define SLIDE_N 19
/* displacement (robot frame: forward, right) of SLIDE_N steered frames of 32 toward side s (1 right, -1 left, 0
 * forward) after a dash of class speed spd, then the measured decay after release (wqav: 0.66 -> 0.55, 0.45, 0.34,
 * 0.24, i.e. x 0.83 0.68 0.52 0.36), at opponent distance d (commands x0.7 below 70, x(0.7 + (d-70)/100) to 100; speed
 * x (d+130)/200 below 70, 0x366BC). The cancel press's own push (about 2.9, wqav) is left out. */
static void slide_disp(int s, float spd, float d, float *fw, float *rt)
{
    float ramp = s ? 0.0625f : 0.078f, cap = s ? 0.81f : 0.86f, k = d < 70 ? 0.7f : d < 100 ? 0.7f + (d - 70) / 100 : 1;
    if (d < 70) spd *= (d + 130) / 200;
    float sum = 0, c = 0;
    for (int i = 1; i <= SLIDE_N; i++) { c = ramp * i; if (c > cap) c = cap; sum += spd * c * k; }
    sum += spd * c * k * (0.83f + 0.68f + 0.52f + 0.36f);
    *fw = s ? 0 : sum; *rt = (float)s * sum;
}
/* the new dash for a watari from side cur (dash class speed spd): the side among right / left / forward other than cur
 * (only side `only` when it is not 99) whose slide end and dash midpoint (the dash from the bot's own samples, the yaw
 * fixed) have the opponent within the lock angle of the yaw (kept to 0x17FF while locked, set only within 0x1FF:
 * aim_block.md; run wt1: 7 of 12 redirected dashes had no lock and did not fire with 0x17FF alone) and in sight from
 * the midpoint; the closest in angle, or a random one of those when rnd >= 0. -2: none. */
static int watari_pick(int cur, float spd, float rnd, int only)
{
    static const int cand[3] = { 1, -1, 0 };
    int ok[3], n = 0, best = -2, be = 0x8000;
    float x = rf(P + 0x8), z = rf(P + 0x10), ox = rf(O + 0x8), oz = rf(O + 0x10), d = rf(P + 0x7C);
    int16_t yaw = rs(P + 0x184);
    float h = yaw * 3.14159265f / 32768.0f, fx = -sinf(h), fz = cosf(h), rx = cosf(h), rz = sinf(h);
    for (int i = 0; i < 3; i++) {
        int s = cand[i], k = s > 0 ? 1 : s < 0 ? 2 : 0;
        if (s == cur || !dn[k] || (only != 99 && s != only)) continue;
        float sf, sr; slide_disp(s, spd, d, &sf, &sr);
        float f = sf + 0.5f * dsum[k][0] / dn[k], rr = sr + 0.5f * dsum[k][1] / dn[k];
        float mx = x + f * fx + rr * rx, mz = z + f * fz + rr * rz, sx = x + sf * fx + sr * rx, sz = z + sf * fz + sr * rz;
        int e = (int16_t)(bearing(mx, mz, ox, oz) - yaw); if (e < 0) e = -e;
        int es = (int16_t)(bearing(sx, sz, ox, oz) - yaw); if (es < 0) es = -es;
        int lim = rb(P + 0xA0) ? 0x17FF : 0x1FF;
        if (e > lim || (rb(P + 0xA0) && es > 0x17FF) || !los_pts(mx, mz, rf(P + 0xC) + G[G_LOSH].v, ox, oz, rf(O + 0xC) + G[G_LOSH].v)) continue;
        ok[n++] = s;
        if (e < be) { be = e; best = s; }
    }
    if (rnd >= 0 && n) return ok[(int)(rnd * n) % n];
    return best;
}

void bot_inputs(void)
{
    static int on = -1;
    static FILE *log;
    static int16_t lead_ang; static int dk = -1, dmeas; static float dx0, dz0, dh0;
    static int st = IDLE, t, side = 1, shotlock, strafe, fire, firel, firec, guard, safe, v2, aimok, strafing, fdcd, cqt;
    static int covtry;
    static int wchain, wrand, wnew, wn32, dashc;   /* watari: done in this dash chain, random draw, new side, frames in 32 */
    static int csteer, jcd, jfired, jy0ok, jtest, jtt, detour, qc, qlast = -1, qt;
    static const char *qtest;
    static float jy0;
    static uint32_t rng = 12345;
    static float aim, aimv;
    static int mach = -1, pid = -1;
    if (on < 0) {
        v2 = getenv("M2_BOTV2") != NULL;
        jtest = getenv("M2_BOTJTEST") != NULL;
        qtest = getenv("M2_BOTQTEST");   /* measuring aid "lr" / "rc" / .. (+ "w": strafing): first shot, the second 15 frames later, every 200 */   /* measuring aid: only jump + R shot every 120 grounded frames */   /* M2_BOTV2=1: the v2 rules (no lock / block / stick turn) for comparison */
        const char *e = getenv("M2_BOT");
        on = e && *e == '1';
        const char *l = getenv("M2_BOTLOG");
        if (on && l) log = fopen(l, "w");
        const char *gp = getenv("M2_BOTP");
        if (on && gp) load_genes(gp);
        const char *mm = getenv("M2_BOTMACH");
        mach = mm ? atoi(mm) : -1;
    }
    if (!on) return;
    {   /* test aid: M2_BOTFROM=<frame>: no bot input before that frame (a scripted run reaches a screen, the bot takes over) */
        static long long from = -2;
        if (from == -2) { const char *e = getenv("M2_BOTFROM"); from = e ? atoll(e) : -1; }
        if (from >= 0 && (long long)m2.frame < from) return;
    }
    uint32_t gs = *(uint32_t *)(m2.workram + 0x3A00);   /* 0x503A00 game state */
    if ((*(uint32_t *)(m2.workram + 0x39F4) & 15) != 4) gs = ~0u;   /* only in mode 4, the game (0x5039F4; attract reuses 0x503A00) */
    {
        static int lchk;
        if (!lchk) { lchk = 1; learn_dir = getenv("M2_BOTLEARN"); }
        learn_tick(gs, log);
    }
    /* M2_BOTRETIRE=1 (user: every 10 or so rounds one losing bot does not continue and the winner goes on with the
     * story; the loser rejoins after a while): versus rounds = entries to the fight (state 10) with the versus flag
     * 0x503A7C set. On the continue screen after a lost versus, once the count reaches a random 5-15, the bot presses
     * nothing (its game ends) and stays out until the other board's game reaches its continue screen or ends (user:
     * not enough rest; wait for game overs and continues to challenge), then inserts a coin, which challenges the
     * other board. The count is the bot's choice. Partner status (received 0x5024F4, link.md), run rz1 (board 1 out,
     * in attract, kept receiving it): a lost CPU fight showed 0x41, 0x14, 0x62, 0x63 (state 0xC), then 0x14 through
     * states 0xD and 0xE (continue screen); a won one 0x40, 0x60, 0x61, 0x32. A game that ends without a continue
     * showed 0x14 then 0x13 (state 0x1A), then 0x10 (attract, mode 1). */
    /* Name entry (user, 2026-12-04: the bot enters initials at the score screen; the first 3 letters of the machine it
     * played). State 23, 0xE5720 (stages_late.md, measured stgF3): lever right / left move the character cursor
     * 0x5783C0 through the table 0xE4DD0 "A-Z0-9|~{" (39 characters; read from the program ROM), a new shot press
     * enters the character at letter position 0x5783C4; after the third the end character (index 38) ends the entry.
     * One-frame presses: a move every 4 frames, a shot every 8, so each is a new press. */
    static int lastm;
    if (gs == 10) lastm = rb(P + 0x64) & 7;
    if (gs == 23) {
        static const char nm[8][4] = { "TEM", "VIP", "BEL", "RAI", "DOR", "FEI", "APH", "BAL" };
        static int nt;
        int pos = (int)rw32(0x5783C4), cur = (int)rw32(0x5783C0), tgt = -1;
        if (pos >= 0 && pos <= 2) { const char *tb = (const char *)m2.prog + 0xE4DD0; const char *q = memchr(tb, nm[lastm][pos], 39); tgt = q ? (int)(q - tb) : -1; }
        else if (pos == 3) tgt = 38;
        nt++;
        if (tgt >= 0) {
            if (cur < tgt) { if (nt % 4 == 0) m2_inputs.in2 &= (uint8_t)~LV_RIGHT; }
            else if (cur > tgt) { if (nt % 4 == 0) m2_inputs.in2 &= (uint8_t)~LV_LEFT; }
            else if (nt % 8 == 4) m2_inputs.in2 &= (uint8_t)~LV_SHOT;
        }
        if (log) fprintf(log, "%llu name entry pos %d cur %d want %d\n", (unsigned long long)m2.frame, pos, cur, tgt);
        st = IDLE; t = 0; return;
    }
    /* M2_BOTLADDER=1 (user, 2026-12-04): both bots play the 1P arcade ladder and never continue. A bot that lost a
     * CPU fight lets the continue screen run out, then coins in and challenges the other board (versus on the
     * challenge screen); the loser of that versus lets its continue run out and coins in to play the ladder alone
     * (right lever on the challenge screen: 0x503A7C = 0, status 0x23, link.md 0x18CB0). With the other board out of
     * a game, or after a game that ended without a loss (the ladder finished), it plays the ladder alone (user's
     * answers). Continue screen = state 14 (stages.md); game over 15, 25, 26, 16, then attract (mode 1). The coin
     * alone enters the game (run cn1: state 3 before any start press; rt1); state 0 (0x18B10) then goes by the
     * partner status: state 1 (challenge screen) when available, state 3 (alone) when not, waits on 0xFF.
     * A bot that lost to the CPU holds its coin until the partner is dead too (below; replaced the earlier rule
     * of holding only through the partner's "not available" in-game statuses, review wf_e972145a-c56, lad1 f43135).
     * Robot (user: a random robot each new game): every machine select after the first draws a machine id 0-7 from
     * a generator seeded per board (the link id), M2_BOTMACH sets the first. */
    static int ladder = -1, lwant, lvs, lprev = -1, lc, plost, pdead;
    static uint32_t lrng;
    if (ladder < 0) {
        ladder = getenv("M2_BOTLADDER") != NULL;
        const char *lk = getenv("M2_LINK"), *c = lk ? strrchr(lk, ':') : NULL;
        lrng = 4242u + (c ? (uint32_t)atoi(c + 1) * 7919u : 0u);
    }
    if (ladder) {
        if (gs == 10 && lprev != 10) {
            lvs = *(int32_t *)(m2.workram + 0x3A7C) != 0;
            if (lvs) { lwant = 0; pdead = 0; }   /* the challenge is made: a win plays on, the ladder end then goes alone
                                                  * (review wf_158bf9fd-863: only state 14 cleared them, a versus win
                                                  * with no later state 14 kept both latched) */
        }
        if (gs == 14 && lprev != 14) {
            lwant = !lvs;   /* lost to the CPU: challenge; lost a versus: alone */
            pdead = 0;
            if (log) fprintf(log, "%llu ladder: lost %s, no continue, next %s\n", (unsigned long long)m2.frame, lvs ? "versus" : "cpu", lwant ? "challenge" : "alone");
        }
        lprev = (int)gs;
        /* user (2026-12-04): wait for the other player to also die before challenging them. Partner status
         * (received 0x5024F4, still updated out of the game; run rz1): a lost CPU match 0x41, 0x14, 0x62, 0x63 (state
         * 12), then 0x14 on its continue screen (states 13-14); a game end 0x14, 0x13 (state 26), then 0x10 (attract);
         * a fight entry 0x30 / 0x31 (link.md, rz2). "Dead" = its continue screen (0x14 after 0x63), 0x13, 0x10, or no
         * link (0xFE). Both dead: the first to coin plays alone (state 0 sees the partner unavailable), the second
         * sees it in its game and challenges it (state 1, versus). */
        /* plost: the partner's 0x63 (a lost match) seen; pdead: the partner seen dead since this bot's own loss
         * (latched: the partner may coin in first and be in a game again by the time this bot coins) */
        {
            int ps = *(uint16_t *)(m2.workram + 0x24F4);
            if (ps == 0x63) plost = 1;
            else if (ps == 0x30 || ps == 0x31) plost = 0;
            if (ps == 0x13 || ps == 0x10 || ps == 0xFE || (plost && ps == 0x14)) pdead = 1;   /* every frame: the partner can die and
                                                * coin in again while this bot is still on its own game-over screens */
        }
        if (gs == 14 || gs == 15 || gs == 25 || gs == 26 || gs == 16) { st = IDLE; t = 0; return; }   /* let the game end */
        if (gs == ~0u) {   /* out of the game: coin (in0 bit 0), 3 frames every 200 */
            /* lost to the CPU: wait until the partner has died too, and also while it shows one of the in-game
             * "not available" statuses (0x18B10 list; notes "Arcade ladder cycle", lad1 f43135): after dying it can
             * coin in again, and a coin during its round end would send this bot on alone (review wf_158bf9fd-863) */
            int ps = *(uint16_t *)(m2.workram + 0x24F4);
            int na = ps == 0x14 || ps == 0x62 || ps == 0x63 || ps == 0x70 || ps == 0x71 || ps == 0x90 || ps == 0x91 || ps == 0xA0 || ps == 0xA1;
            int hold = lwant && (!pdead || na);
            if (!hold && lc++ % 200 < 3) m2_inputs.in0 &= (uint8_t)~0x01;
            st = IDLE; t = 0; return;
        }
        if (gs == 0) { st = IDLE; t = 0; return; }   /* state 0 decides by the partner status alone */
        if (gs == 1) {   /* challenge screen: versus (left, bit 7) to challenge, alone (right, bit 6) otherwise; then a
                          * new shot press confirms once the timer 0x503A10 <= 0x27F */
            static int cc;
            int tm = *(int32_t *)(m2.workram + 0x3A10), vs = *(int32_t *)(m2.workram + 0x3A7C);
            cc++;
            if (lwant && !vs) m2_inputs.in2 &= (uint8_t)~LV_LEFT;
            else if (!lwant && vs) m2_inputs.in2 &= (uint8_t)~LV_RIGHT;
            else if (tm <= 0x27F && cc % 10 < 3) m2_inputs.in2 &= (uint8_t)~LV_SHOT;
            if (log) fprintf(log, "%llu ladder: challenge screen want %d vs %d timer %d\n", (unsigned long long)m2.frame, lwant, vs, tm);
            st = IDLE; t = 0; return;
        }
        if (gs == 3) lwant = 0;   /* in a game alone: the next one is alone unless it loses to the CPU */
    }
    static int retire = -1, vrounds, vthr, out, partlost, partend, joined, lastvs, prevgs;
    static uint32_t rr;
    if (retire < 0) {
        retire = getenv("M2_BOTRETIRE") != NULL;
        const char *lk = getenv("M2_LINK"), *c = lk ? strrchr(lk, ':') : NULL;
        rr = 777u + (c ? (uint32_t)atoi(c + 1) * 7919u : 0u);   /* fixed seed per board */
        rr = rr * 1103515245u + 12345u; vthr = 5 + (int)((rr >> 8) % 11);
    }
    if (retire) {
        int mode4 = gs != ~0u;
        if (gs == 10 && prevgs != 10) {
            lastvs = *(int32_t *)(m2.workram + 0x3A7C) != 0;
            if (lastvs) vrounds++;
        }
        prevgs = (int)gs;
        if (gs == 14 && !out && lastvs && vrounds >= vthr) {   /* retire: let the continue timer run out */
            out = 1; joined = 0; vrounds = 0;
            rr = rr * 1103515245u + 12345u; vthr = 5 + (int)((rr >> 8) % 11);
            partlost = partend = 0;
            if (log) fprintf(log, "%llu retire: next threshold %d\n", (unsigned long long)m2.frame, vthr);
        }
        if (out) {
            if (mode4 && joined) out = 0;   /* back in the game */
            else {
                if (!mode4) {
                    int ps = *(uint16_t *)(m2.workram + 0x24F4);   /* partner status */
                    if (ps == 0x63) partlost = 1;
                    if (!partend && ((partlost && ps == 0x14) || ps == 0x13 || ps == 0x10)) {
                        partend = 1;
                        if (log) fprintf(log, "%llu rejoin: partner status %02x\n", (unsigned long long)m2.frame, ps);
                    }
                    if (partend) {   /* coin (in0 bit 0) every 200 frames; the coin alone enters the game (mode 4, challenge
                              * state 1, run rt1 f24756), where the normal challenge handling takes over. Waiting for a
                              * start press there left the first game unplayed (rt1 f24756-29418). */
                        static int jc;
                        if (jc++ % 200 < 3) { m2_inputs.in0 &= (uint8_t)~0x01; joined = 1; }
                    }
                }
                st = IDLE; t = 0; return;
            }
        }
    }
    if (gs == 14) {   /* continue screen (stages.md): start continues if there is a credit (0x3B10, newly pressed) */
        static int ct;
        int c = ct++ % 60;
        if (c < 3) m2_inputs.in0 &= (uint8_t)~0x10;                    /* start (in0 bit 4) */
        else if (c >= 20 && c < 23) m2_inputs.in0 &= (uint8_t)~0x01;   /* still here: no credit, coin (bit 0) */
        if (log) fprintf(log, "%llu continue c %d in0 %02x\n", (unsigned long long)m2.frame, c, m2_inputs.in0);
        st = IDLE; t = 0; return;
    }
    if (gs == 1) {   /* challenge screen (link.md, state 1 0x18CB0): lever left (bit 7) = versus, then a new shot press
                        confirms once the timer 0x503A10 <= 0x27F */
        static int cc;
        int tm = *(int32_t *)(m2.workram + 0x3A10), vs = *(int32_t *)(m2.workram + 0x3A7C);
        cc++;
        if (!vs) m2_inputs.in2 &= (uint8_t)~LV_LEFT;
        else if (tm <= 0x27F && cc % 10 < 3) m2_inputs.in2 &= (uint8_t)~LV_SHOT;
        if (log) fprintf(log, "%llu challenge timer %d vs %d in2 %02x\n", (unsigned long long)m2.frame, tm, vs, m2_inputs.in2);
        st = IDLE; t = 0; return;
    }
    {   /* user: on a continue, pick a new robot. Each entry to state 4 after the first (a continue) moves to the
         * machine id after the one last confirmed (0x503A98), cycling through 0..7; M2_BOTKEEP=1 keeps it. */
        static uint32_t lastgs = ~0u;
        static int selects;
        if (gs == 4 && lastgs != 4) {
            selects++;
            if (selects > 1 && ladder) { lrng = lrng * 1103515245u + 12345u; mach = (int)((lrng >> 8) & 7); }   /* ladder: random (above) */
            else if (selects > 1 && !getenv("M2_BOTKEEP")) mach = (int)((rw32(0x503A98) + 1) & 7);
        }
        lastgs = gs;
    }
    if (gs == 4 && mach >= 0) {   /* machine select (docs/sections/select.md): move the cursor to M2_BOTMACH, confirm */
        static const int cur_of_id[8] = { 0, 4, 3, 7, 1, 2, 6, 5 };   /* inverse of table 0xC9EB0 */
        uint32_t blk = 0x51C5B0 + 0x54 * (uint32_t)(*(int32_t *)(m2.workram + 0x1C850));
        int cur = *(int32_t *)(m2.workram + (blk + 0x48 - 0x500000)), cool = *(int32_t *)(m2.workram + (blk + 0x4C - 0x500000));
        int ph = *(int32_t *)(m2.workram + (blk + 0x0C - 0x500000)), cnt = *(int32_t *)(m2.workram + (blk + 0x04 - 0x500000));
        int want = cur_of_id[mach & 7];
        static int press;
        /* user (2026-12-04): the bots pick a random VR colour during the machine select (src/board/vrcol.c, M2_VRCOL):
         * on the wanted machine, up presses (left lever, 3 frames on, 5 off) until its colour is the one drawn */
        extern int vrcol_count(int m), vrcol_choice(int m);
        static int colwant = -1, colt;
        int ncol = vrcol_count(mach & 7);
        if (ph != 0) colwant = -1;
        else if (colwant < 0 && ncol > 1) { rng = rng * 1103515245u + 12345u; colwant = (int)((rng >> 8) % (uint32_t)ncol); colt = 0;
            if (getenv("M2_BOTCOL")) colwant = atoi(getenv("M2_BOTCOL")) % ncol; }   /* test: a fixed colour */
        int colok = ncol <= 1 || colwant < 0 || vrcol_choice(mach & 7) == colwant;
        if (ph == 0 && cool == 0) {
            if (cur < want) m2_inputs.in2 &= (uint8_t)~LV_RIGHT;
            else if (cur > want) m2_inputs.in2 &= (uint8_t)~LV_LEFT;
            else if (!colok) { if (colt++ % 8 < 3) m2_inputs.in1 &= (uint8_t)~0x20; }
            else if (cnt > 31) press = 3;
        }
        if (press) { press--; m2_inputs.in2 &= (uint8_t)~LV_SHOT; }
        if (log) fprintf(log, "%llu select cur %d want %d cool %d ph %d\n", (unsigned long long)m2.frame, cur, want, cool, ph);
        st = IDLE; t = 0; return;
    }
    if (gs != 10) { st = IDLE; t = 0; aimok = 0; return; }   /* fight only */
    {   /* measuring aid M2_BOTRTEST=<n>: no other input; in each fight, 60 frames in, hold the right shot n frames;
         * logs heat obj+0x1EC, ready obj+0x1DE and the own shot slots (kind byte P+0x200+32i, 32 slots) that turned
         * non-zero this frame */
        static int rt = -2, rf0; static uint8_t pk[32]; static uint32_t pgs;
        if (rt == -2) { const char *e = getenv("M2_BOTRTEST"); rt = e ? atoi(e) : -1; }
        if (rt >= 0) {
            static int ft;
            if (pgs != 10) ft = 0;
            pgs = gs; ft++;
            int hold = ft > 60 && ft <= 60 + rt;
            static int dsh = -1; if (dsh < 0) dsh = getenv("M2_BOTRTDASH") != NULL;
            if (dsh && ft >= 50 && ft < 53) { m2_inputs.in1 &= (uint8_t)~(LV_RIGHT | 0x02); m2_inputs.in2 &= (uint8_t)~(LV_RIGHT | 0x02); }   /* M2_BOTRTDASH: a side dash (levers right + turbo) first */
            static int mash = -2; if (mash == -2) { const char *e = getenv("M2_BOTRTMASH"); mash = e ? atoi(e) : 0; }
            if (hold && (mash <= 0 || (ft - 61) % mash < 3)) m2_inputs.in2 &= (uint8_t)~LV_SHOT;   /* M2_BOTRTMASH=<p>: a 3-frame press every p frames instead of a hold */
            int nw = 0;
            for (int i = 0; i < 32; i++) { uint8_t k = rb(P + 0x200 + 32 * i); if (k && !pk[i]) nw++; pk[i] = k; }
            if (log && ft > 50 && ft < 140 + rt) fprintf(log, "%llu rtest ft %d hold %d heat %d rdy %d new %d act %d\n", (unsigned long long)m2.frame, ft, hold, (int)*(int16_t *)(m2.workram + (P + 0x1EC - 0x500000)), rb(P + 0x1DE), nw, rs(P + 0x172));
            (void)rf0;
            return;
        }
    }
    int myid = rb(P + 0x64);   /* machine id */
    if (myid != pid) { pid = myid; if (myid >= 0 && myid < 8) load_turn_params(myid); }

    int act = rs(P + 0x172), shot = rs(P + 0x170), phase = rs(P + 0x17E);
    int16_t diff = (int16_t)(rs(P + 0x84) - rs(P + 0x184));
    static int16_t ahist[4]; static int ahn;   /* obj+0x84 of the last 4 frames (laser lead) */
    int16_t arate4 = (int16_t)(rs(P + 0x84) - ahist[ahn & 3]);
    ahist[ahn & 3] = rs(P + 0x84); ahn++;
    int16_t cdiff = diff;   /* Raiden's laser aim error */
    if (G[G_CLEAD].v > 0.5f && ahn > 4) cdiff = (int16_t)(diff + (int)(arate4 / 4.0f * (20.0f + rf(P + 0x7C) / 13.0f)));
    int cad = cdiff < 0 ? -cdiff : cdiff;
    int ad = diff < 0 ? -diff : diff;
    int dside = 0, tk = 0;
    float tc = threat(&dside, &tk);
    int bside = 0;
    int blast_on = !v2 && G[G_BLAST].v > 0.5f;
    if (blast_on) blast_update();
    float btc = !blast_on ? -1 : blast_eval(&bside, (int)LOOKAHEAD);   /* enemy blasts (own blasts never hurt: ignored) */
    /* no long move into a blast to come: horizon = the move's measured length (guard attack 60-78 frames, moves.md;
     * a jump 143, run jst; a forward dash about 70, runs cf1 / js1) */
    int bx_guard = 0, bx_jump = 0, bx_dash = 0;
    if (blast_on) { int sd; bx_guard = blast_eval(&sd, 78) >= 0; bx_jump = blast_eval(&sd, 143) >= 0; bx_dash = blast_eval(&sd, 70) >= 0; }
    if (btc >= 0 && (tc < 0 || btc < tc)) { tc = btc; dside = bside; tk = 0; }
    int lock = rb(P + 0xA0), cready = rb(P + 0x1DF) & 1;    /* lock-on flag; C ready bit 0 (aim_block.md, weapons.md) */
    int16_t want = st == LEAD ? lead_ang : rs(P + 0x84);   /* the spring chases the dash lead while leading */
    /* Gunblade's attract-demo spring (k 0.04, d 0.9 with a target) on the aim yaw: v = d (v + k (T - aim)) */
    if (!aimok) { aim = rs(P + 0x184); aimv = 0; aimok = 1; }
    aimv = G[G_D].v * (aimv + G[G_K].v * (int16_t)(want - (int16_t)(int)aim));
    aim += aimv;
    if (aim > 32767) aim -= 65536;
    if (aim < -32768) aim += 65536;
    int blockable = myid == 0 && G[G_BLOCK].v > 0.5f && tk && (m2.workram[0x66BA0 + (tk << 8 | 13)] & 1);   /* M[enemy<<8|C 13] bit 0: my C destroys it */
    /* Opponent down (user: it cannot be hit then, and it can get up and hit you): actions 19 big hit, 20 lying (shot
     * presses during it give the wake-up attacks 38/39/40, weapons.md), 21 getting up, 26 air-hit fall (damage_detail.md).
     * No shooting at it, and keep away from it. */
    int oact = rs(O + 0x172), odown = !v2 && (oact == 19 || oact == 20 || oact == 21 || oact == 26);
    float dist = rf(P + 0x7C);
    int los = v2 ? 1 : line_of_sight(G[G_LOSH].v);
    if (los) { if (detour && st == IDLE) { side = detour; strafe = 0; } detour = 0; covtry = 0; }   /* out of cover: keep walking out (user: move out while firing) */
    int aimed = (v2 ? ad <= 0x800 : lock) && !odown && los;
    int turn = 0, br = 0;   /* br: decision branch taken in IDLE (log) */
    uint8_t l = 0, r = 0;   /* pressed bits, inverted at the end */
    t++;
    if (shotlock) shotlock--;
    safe = tc < 0 ? safe + 1 : 0;
    if (qlast >= 0 && ++qt >= 15) {   /* 15 frames after a shot: the next weapon, by weight, among the measured queues */
        int rdy[3] = { rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, cready }, pick = -1;
        float best = 0.1f;
        if (aimed && (act == 0 || act == 16) && st == IDLE && (shot == 2 || shot == 3))   /* the first still running */
            for (int o = 0; o < 3; o++)
                if (rdy[o] && QOK[myid & 7][qlast][o] && wweight(o, myid & 7) > best &&
                    !(o == 2 && (myid & 7) == 3 && G[G_CSTEER].v > 0.5f && cad > G[G_CTOL].v)) { best = wweight(o, myid & 7); pick = o; }
        if (pick == 0) fire = 3; else if (pick == 1) firel = 3; else if (pick == 2) firec = 3;
        qlast = -1;   /* one queued shot: a further press while the first runs wiped the queue (run qy0 f2121-2156) */
        qt = 0;
        if (pick >= 0) shotlock = (int)G[G_SHOTLOCK].v;
    }
    {   /* rapid fire (user, 2026-12-04: hold the button for rapid fire weapons). Only the R latch re-arms while held
         * (weapons.md, 0x27024-0x27054). Runs rtf0-7 (R held 240 frames, standing, against the CPU): Viper II,
         * Fei-Yen and Bal-Bas-Bow fire on while held, every 9 / 9 / 10 frames, until R's ready bit 0 clears (heat
         * 183 / 143 / 363); a refilled gauge does not restart a held button. The others fire once per press. So for
         * those three an R shot from the ground is held while R stays ready, the opponent aimed at and the robot on
         * the ground, and released for an L or C press.
         * The others (user: weapons without rapid fire can be fired rapidly by pressing repeatedly): a press must be
         * held about 3 frames (a 1-frame press every 2 frames gave no shot: releasing clears the latch, 0x27108);
         * 3 frames on, 1 off, R held ready (runs rtm*_4, standing): Temjin a shot every 45 frames, Belgdor 16 (36-40
         * once its gauge runs low), Raiden 34, Dorkas 30, Apharmd 53, each as soon as the last shot's animation ends.
         * So for them the same rule repeats the press, 3 frames on, 1 off. */
        static int rhold, rk;
        int rapid = (myid & 7) == 1 || (myid & 7) == 5 || (myid & 7) == 7;
        int gnd = act == 0 || act == 15 || act == 16 || act == 17;
        if (fire == 3 && gnd) { rhold = 1; rk = 0; }
        if (rhold && (!(rb(P + 0x1DE) & 1) || !aimed || !gnd || firec || firel)) rhold = 0;
        if (!fire && rhold && (rapid || ++rk % 4 != 0)) r |= LV_SHOT;
    }
    if (fire) { fire--; r |= LV_SHOT; }
    if (firec) { firec--; r |= LV_SHOT; l |= LV_SHOT; }   /* both shots = C */
    if (firel) { firel--; l |= LV_SHOT; }
    if (fdcd) fdcd--;
    if (jcd) jcd--;
    {   /* boredom fades: halves every bore_hl frames */
        float k = G[G_BOREHL].v > 1 ? powf(0.5f, 1.0f / G[G_BOREHL].v) : 0.0f;
        for (int m = 0; m < MV_N; m++) bore[m] *= k;
    }
    rng = rng * 1103515245u + 12345u;
    float rnd = (float)((rng >> 8) & 0xFFFF) / 65536.0f;   /* fixed-seed generator: runs stay repeatable */
    int mid = myid & 7;
    float apex = JSHOTY[mid];
    /* line of sight from the jump shot's spawn height above the robot's floor to the opponent's shot height */
    int los_air = !v2 && los_line(rf(P + 0x154) + apex, rf(O + 0xC) + G[G_LOSH].v);
    int ground = act == 0 || act == 15 || act == 16 || act == 17;
    int gpick = -1, cover_try = 0;   /* cover: the ready guard attack with the highest weight, and whether to try it / a dash */
    if (!v2 && G[G_COVER].v > 0.5f && lock && !odown && !los && (act == 0 || act == 16) && covtry < G[G_COVN].v) {
        int grdy[3] = { rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, cready };
        float gb = 0.1f;
        for (int o = 3; o < 6; o++) if (!bx_guard && grdy[o - 3] && wweight(o, mid) > gb) { gb = wweight(o, mid); gpick = o; }
        if (!detour) detour = detour_side(G[G_LOSH].v);
        cover_try = gpick >= 0 || (detour && bok(MV_DODGE));
    }
    /* bomb: a live shell of my own, and whether the opponent is no farther than the flat landing distance + the shell's
     * full radius 73 (0x2BE7490): Temjin kind 1 lands at age 30 moving 3.0 per frame (weapons.md, weaponsW2) = 90, Apharmd
     * 0x8B at age 35 moving 4.5 = 157.5 (machine_6.md, sl1) */
    float bx = 0, bz = 0, brad = 0;
    int bage = 0;
    int usebomb = !v2 && G[G_BOMB].v > 0.5f && (mid == 0 || mid == 6);
    int bs = usebomb ? bomb_slot(mid, &bx, &bz, &brad, &bage) : -1;
    float bland = mid == 0 ? 90.0f : 157.5f;
    int inblast = usebomb && dist <= bland + 73.0f;   /* user: your own shots cannot hurt you, so point blank is fine */

    /* close-range bit1 = the yellow gauge (HUD 0x9DD00 draws the full pulsing yellow bar when bit1 of the ready byte is
     * set; set by the gauge routine when distance <= range, angle <= the machine's limit, |height diff| < 9 and the
     * close routine exists: workflow wf_0aad7e02-e94). C's bit1 only on Temjin (100) and Apharmd (140). */
    int rb1 = rb(P + 0x1DE) & 2, lb1 = rb(P + 0x1DD) & 2, cb1 = rb(P + 0x1DF) & 2;
    int close = rb1 || lb1 || cb1;
    /* dash C usable: C bit0, and for Temjin its C slot 6 free (a busy slot spends the heat with no shot: runs dv_N3 /
     * dv_N4); other machines' C slots are not measured, so bit0 only */
    int cuse = cready && (mid != 0 || rb(P + 0x200 + 6 * 0x20) == 0);
    cqt = act == 11 ? cqt + 1 : 0;
    switch (st) {
    case IDLE:
        if (qtest) {
            qc = (qc + 1) % 200;
            if (qtest[2] == 'w') { l |= LV_RIGHT; r |= LV_RIGHT; }   /* third char w: strafe right meanwhile */
            for (int i = 0; i < 2; i++)   /* r = R (in2), l = L (in1), c = both (C) */
                if (qtest[i] != 'n' && qc >= 1 + 15 * i && qc <= 3 + 15 * i) {   /* n = none */
                    if (qtest[i] != 'l') r |= LV_SHOT;
                    if (qtest[i] != 'r') l |= LV_SHOT;
                }
        } else if (jtest) {
            if ((act == 0 || act == 16) && ++jtt > 120) { st = JSHOT; t = 0; jtt = 0; jfired = 0; }
        } else if (!v2 && G[G_CQ].v > 0.5f && close && los && !odown && tc < 0 && (ground || act == 11)) {
            br = 1;
            /* user (2026-12-04): guard is ineffective against projectiles. Code: a hit in action 11 is cancelled only
             * when it is the close-range hit, +0x4C == 16 (damage.md, 0x34130); a shot's hit goes through. So with a
             * shot coming (tc >= 0, threat(): enemy shot slots and blasts) this branch is not taken: the C block and
             * the dodge branches below handle it. */
            /* close combat: attack with a yellow option at once (measured, workflow wf_0aad7e02-e94: from a stand or
             * a walk, shot state +0x170 == 1; R bit1 -> action 2, L bit1 -> action 3, both shots with C bit1 ->
             * action 4 (0x37E10 press code); a fresh inward + shot while walking sideways -> action 14, which keeps
             * sliding, the melee C variant with C bit1). The pick: the highest weight among the options not bored
             * of (each use adds 1 to its rating, so the attacks rotate instead of one repeated). With no attack:
             * circle: a sideways walk plus the stick turn toward the
             * opponent (both levers sideways, one up / one down; runs sv_T1-T3: a locked circle at distance 57-70,
             * about 0.6-0.76 degrees per frame around the opponent). */
            /* review (workflow wf_99d91415-0e9): C close from a sideways walk lunged and missed (av_swC), from a stand
             * / a forward walk it hit (av_cC): no C close while walking sideways, the circle stops for it (below); the
             * side guard attack (action 14) needs that weapon's bit0 (0x3830C / 0x38368 / 0x383C4) and is the R / L /
             * C one with the highest guard weight (the existing w_gr / w_gl / w_gc; av_sL: L's slide shot hit 180,
             * av_sC: the C melee from a sideways walk slid out and missed) */
            int pick = -1, gch = -1;
            {
                int grdy[3] = { rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, cready };
                float gb = 0.1f;
                for (int o = 3; o < 6; o++) if (grdy[o - 3] && wweight(o, mid) > gb) { gb = wweight(o, mid); gch = o - 3; }
            }
            int cwant = cb1 && bok(MV_CCC) && G[G_CCC].v > 0.1f;
            if (lock && shot == 1 && !shotlock && !fire && !firel && !firec && (ground || act == 11)) {
                float best = 0.1f;
                const int mv[4] = { MV_CCC, MV_CCR, MV_CCL, MV_CCG };
                float w[4] = { G[G_CCC].v, G[G_CCR].v, G[G_CCL].v, G[G_CCG].v };
                int ok[4] = { cb1 && act != 11 && act != 16, rb1, lb1, gch >= 0 && act == 16 && !bx_guard };
                for (int o = 0; o < 4; o++) if (ok[o] && bok(mv[o]) && w[o] > best) { best = w[o]; pick = o; }
                if (pick < 0)   /* all bored: the best available anyway */
                    for (int o = 0; o < 4; o++) if (ok[o] && w[o] > 0.1f && (pick < 0 || w[o] > w[pick])) pick = o;
                if (pick == 0) firec = 3;
                else if (pick == 1) fire = 3;
                else if (pick == 2) firel = 3;
                else if (pick == 3) { if (gch == 0) fire = 3; else if (gch == 1) firel = 3; else firec = 3; guard = 4; }
                if (pick >= 0) {
                    bore[mv[pick]] += 1; shotlock = (int)G[G_SHOTLOCK].v;
                    if (log) fprintf(log, "%llu close attack %d (r %d l %d c %d) dist %.0f\n", (unsigned long long)m2.frame, pick, rb1 != 0, lb1 != 0, cb1 != 0, dist);
                }
            }
            /* in the guard: keep it only while a shot is coming or the counter (R / L with inward held, av_g11R) is
             * being pressed (a coming shot no longer enters this branch: see above); held otherwise the bot stood in the guard with no shot coming (user: bots stuck guarding;
             * run lad1 f48623-48718: act 11, shot state 0, tc -1, levers inward for 98 frames) */
            if (act == 11 && (fire || firel || pick == 1 || pick == 2)) { l |= LV_RIGHT; r |= LV_LEFT; }
            else if (pick < 0 && !fire && !firel && !firec) {   /* not while an attack press runs: inward + shot would be the guard attack */
                if (ground && (!lock || (cwant && shot == 1 && !shotlock))) {   /* unlocked: stand and turn to set the lock (the attacks need it); C close next: stand for it */
                    turn = turn_choice((int16_t)((int16_t)(int)aim - rs(P + 0x184)), lock ? PM_LOCK : ad <= 0x17FF ? PM_WIN : PM_OUT);
                    if (turn > 0) { l |= LV_DOWN; r |= LV_UP; } else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
                } else if (ground) {
                    if (++strafe > G[G_STRAFE].v) { strafe = 0; side = -side; }
                    uint8_t d = side > 0 ? LV_RIGHT : LV_LEFT; l |= d; r |= d;
                    turn = turn_choice((int16_t)((int16_t)(int)aim - rs(P + 0x184)), lock ? PM_LOCK : ad <= 0x17FF ? PM_WIN : PM_OUT);
                    if (turn > 0) { l |= LV_DOWN; r |= LV_UP; } else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
                }
            }
        } else if (!v2 && tc >= 0 && blockable && cready && lock && shot == 1 && !shotlock && (act == 0 || act == 16)) {
            br = 2;
            firec = 3; shotlock = (int)G[G_SHOTLOCK].v;   /* incoming shot my C destroys: fire C (homes on the opponent, whence it came) */
        } else if (G[G_DODGE].v > 0.5f && tc >= 0 && ground && (bok(MV_DODGE) || bok(MV_JUMP)) && !(firec || (!v2 && shotlock > 5 && blockable))) {   /* dodge */
            br = 3;
            /* user: jump less when standing still, speed is your friend. Runs jst / jwk / jds (Temjin): a jump from a
             * stand moved 0 in its 143 frames, from a sideways walk about 15 then hung, from a dash 34-42 then hung; a
             * side dash alone covered 314 (dso). So no jump dodge from a stand: a side dash, or when dashes are bored a
             * walk off the shot's path. */
            int jd = !v2 && act == 16 && !bx_jump && bok(MV_JUMP) && (rnd < G[G_JDODGE].v || !bok(MV_DODGE));
            if (jd) { st = JSHOT; t = 0; jfired = 0; bore[MV_JUMP] += 1; }
            else if (bok(MV_DODGE)) { st = DASH; t = 0; side = dside; bore[MV_DODGE] += 1; }
            else if (dside > 0) { l |= LV_RIGHT; r |= LV_RIGHT; }
            else if (dside < 0) { l |= LV_LEFT; r |= LV_LEFT; }
        } else if (!v2 && G[G_FDASH].v > 0.5f && !fdcd && !bx_dash && bok(MV_FDASH) && lock && los && !odown && ((rb(P + 0x1DE) & 1) || cuse) && shot == 1 &&
                   dist >= G[G_FDMIN].v && dist <= G[G_FDMAX].v && (act == 0 || act == 16)) {   /* R or C ready (above) */
            br = 4;
            st = DASH; t = 0; side = 0; shotlock = 0; fdcd = (int)G[G_FDCD].v;   /* forward-dash attack */
            if (G[G_TURN].v > 0.5f && dash_lead(side, &lead_ang)) st = LEAD;
            bore[MV_FDASH] += 1;
        } else if (!v2 && G[G_FDFAR].v > 0.5f && !fdcd && !bx_dash && bok(MV_FDASH) && lock && los && !odown && dist > G[G_FAR].v &&
                   (act == 0 || act == 16)) {
            br = 11;   /* close-in dash: forward (along the yaw, so only when locked) from beyond far_dist */
            st = DASH; t = 0; side = 0; fdcd = (int)G[G_FDCD].v;
            if (G[G_TURN].v > 0.5f && dash_lead(side, &lead_ang)) st = LEAD;
            bore[MV_FDASH] += 1;
        } else if (cover_try) {   /* behind cover: guard attack, else dash around (see "cover" gene) */
            br = 5;
            /* user (2026-12-04): shots blocked by an obstacle: move out of cover while firing. Before, about half of the
             * locked frames with no line of sight were guard attacks from a stand behind the cover (runs dl*: 7037 of
             * 14274 frames in action 14). Now with a detour side: walk it, and fire the guard attack only from that
             * walk, which keeps sliding out (runs gsR / gsL); no detour found: as before, guard attack, then dash. */
            if (detour && act == 16 && gpick >= 0 && !shotlock && shot == 1) {
                if (gpick == 3) fire = 3; else if (gpick == 4) firel = 3; else firec = 3;
                guard = 4; shotlock = (int)G[G_SHOTLOCK].v; covtry++;
            } else if (detour > 0) { l |= LV_RIGHT; r |= LV_RIGHT; }   /* walk out along the detour */
            else if (detour < 0) { l |= LV_LEFT; r |= LV_LEFT; }
            else if (gpick >= 0 && !shotlock && shot == 1) {
                if (gpick == 3) fire = 3; else if (gpick == 4) firel = 3; else firec = 3;
                guard = 4; shotlock = (int)G[G_SHOTLOCK].v; covtry++;
            }
        } else if (!v2 && G[G_JSHOT].v > 0.5f && !jcd && !bx_jump && bok(MV_JUMP) && lock && !odown && !los && los_air && act == 16 &&   /* not from a stand (above) */
                   ((rb(P + 0x1DE) & 1) || (rb(P + 0x1DD) & 1) || cready)) {
            br = 6;
            st = JSHOT; t = 0; jfired = 0; jcd = (int)G[G_JCD].v;   /* behind cover: jump and fire from the apex */
            bore[MV_JUMP] += 1;
        } else if (ad > G[G_JUMPAD].v && ground && !lock) {   /* locked: the stick turn below (user, 2026-12-04) */   /* off target: jump to turn onto it (user: allowed while walking;
            * outward levers start the jump in action 0 and 15-17, 0x381E4, moves.md). Outside the boredom rating (user:
            * jump turning cannot affect boredom, it is a critical strategy) */
            br = 7;
            st = JUMP; t = 0;
        } else if (!v2 && G[G_TURN].v > 0.5f && !lock && ad > 0x1FF && ad <= G[G_JUMPAD].v && (act == 0 || act == 15 || act == 16 || act == 17)) {
            br = 8;
            /* unlocked: stick-turn toward the spring aim until |d| <= 0x1FF sets the lock (standing P, no turbo). Small
             * turns only (user: jump cancel for big turns, stick turn for small); above jump_ad the jump turn above
             * (run jt1: stick turns of 6162-10815 took 30-110 frames, jump turns 10-12) */
            float pm = ad <= 0x17FF ? PM_WIN : PM_OUT;
            turn = turn_choice((int16_t)((int16_t)(int)aim - rs(P + 0x184)), pm);
            if (turn > 0) { l |= LV_DOWN; r |= LV_UP; } else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
        } else if (odown && dist < G[G_DOWND].v && (act == 0 || act == 15 || act == 16 || act == 17)) {
            br = 9;
            l |= LV_DOWN; r |= LV_DOWN;   /* both levers back: walk away from the downed opponent */
        } else {
            br = 10;
            if (inblast && bs < 0 && aimed && shot == 1 && !shotlock && (act == 0 || act == 16) && !fire && !firel &&
                !firec && (rb(P + 0x1DD) & 1)) {
                firel = 3; shotlock = (int)G[G_SHOTLOCK].v;   /* opponent in blast reach: throw the bomb first */
            }
            if (aimed && shot == 1 && !shotlock && (act == 0 || act == 16) && !fire && !firel && !firec) {
                /* the ready option with the highest weight; guard attacks = levers inward + the shot (action 14,
                 * special_shots.md). From a sideways walk the R / L guard attack keeps sliding (runs gsR / gsL). */
                int rdy[3] = { rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, cready }, pick = -1;
                float best = 0.1f;
                int gok = act == 16 && strafing && dist <= G[G_GDIST].v && !bx_guard;   /* guard: sideways walk, close enough */
                for (int o = 0; o < 6; o++)
                    if (rdy[o % 3] && (o < 3 || gok)) {
                        float v = wweight(o, mid), fv = 0;   /* plus the best shot that can be queued behind it (QOK) */
                        if (o < 3 && G[G_QUEUE].v > 0.5f)
                            for (int y = 0; y < 3; y++)
                                if (y != o && rdy[y] && QOK[mid][o][y] && wweight(y, mid) > 0.1f && wweight(y, mid) > fv) fv = wweight(y, mid);
                        if (v > 0.1f && v + fv > best) { best = v + fv; pick = o; }
                    }
                /* user: a centre weapon from the ground is a good counter to a jumping opponent (actions 22 jump, 23
                 * rising, 24 falling, 29 jump cancel; moves.md) */
                if (G[G_CAIR].v > 0.5f && cready && (oact == 22 || oact == 23 || oact == 24 || oact == 29)) pick = 2;
                if (csteer) pick = -1;   /* already steering */
                else if (pick == 2 && mid == 3 && G[G_CSTEER].v > 0.5f && cad > G[G_CTOL].v) {
                    csteer = (int)G[G_CSTEERT].v; pick = -1;   /* Raiden's laser: steer first (below) */
                }
                if (pick >= 0) {
                    if (pick % 3 == 0) fire = 3; else if (pick % 3 == 1) firel = 3; else firec = 3;
                    if (pick < 3 && G[G_QUEUE].v > 0.5f) { qlast = pick; qt = 0; }   /* decide the next one while firing */
                    if (pick >= 3) guard = 4;
                    shotlock = (int)G[G_SHOTLOCK].v;
                }
            }
            if (++strafe > G[G_STRAFE].v) { strafe = 0; side = -side; }   /* strafe sideways, switching every 2 s */
            strafing = !(!v2 && !odown && (dist > G[G_FAR].v || !los));   /* no line of sight: walk in */
            if (csteer) {   /* Raiden's laser: stand and stick-turn onto obj+0x84, then press C */
                if (--csteer == 0) shotlock = (int)G[G_SHOTLOCK].v;   /* gave up: other weapons get a turn */
                if (!aimed || odown || !cready || ad > G[G_JUMPAD].v) csteer = 0;   /* big turn: left to the jump turn */
                else if (cad <= G[G_CTOL].v) {
                    if (shot == 1 && !shotlock && (act == 0 || act == 16) && !fire && !firel && !firec) {
                        firec = 3; csteer = 0; shotlock = (int)G[G_SHOTLOCK].v;
                    }
                } else {
                    turn = turn_choice(cdiff, lock ? PM_LOCK : ad <= 0x17FF ? PM_WIN : PM_OUT);
                    if (turn > 0) { l |= LV_DOWN; r |= LV_UP; } else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
                }
            } else if (!v2 && !los && !odown) {   /* no line of sight: go around, keeping the chosen side until it returns */
                if (!detour) detour = detour_side(G[G_LOSH].v);
                if (detour > 0) { l |= LV_RIGHT; r |= LV_RIGHT; }
                else if (detour < 0) { l |= LV_LEFT; r |= LV_LEFT; }
                else { l |= LV_UP; r |= LV_UP; }
            } else if (!strafing) { l |= LV_UP; r |= LV_UP; }   /* close in: both levers up */
            else if (side > 0) { l |= LV_RIGHT; r |= LV_RIGHT; } else { l |= LV_LEFT; r |= LV_LEFT; }
            /* user (2026-12-04): small turns and aiming with the stick turn, which can shoot at the same time; jump
             * cancels only for big corrections. Locked, the error may drift to 0x17FF before the lock drops (aim_block.md);
             * before, the jump turn took it over jump_ad while still locked (run jt0: 19 of Raiden's 29 jump turns, 7 of
             * Temjin's 14). Now, locked, the bot stick-turns once the error is past the lock's set window 0x1FF, adding
             * the turn to the walk: raise the yaw = left lever down / right up (aim_block.md), so while walking forward
             * one lever lets go instead. */
            if (!csteer && !v2 && G[G_TURN].v > 0.5f && lock && ad > 0x1FF && ground) {
                turn = turn_choice((int16_t)((int16_t)(int)aim - rs(P + 0x184)), PM_LOCK);   /* user: the spring for all turns */
                if (turn && (l & LV_UP) && (r & LV_UP)) { if (turn > 0) l &= (uint8_t)~LV_UP; else r &= (uint8_t)~LV_UP; }
                else if (turn > 0) { l |= LV_DOWN; r |= LV_UP; }
                else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
            }
        }
        break;
    case JUMP:   /* outward for 3 frames, then wait for 23 and the turn */
        if (t <= 3) { l |= LV_LEFT; r |= LV_RIGHT; }
        else if (act == 23 && (ad <= G[G_JCAD].v || t > G[G_JCT].v)) { st = CANCEL; t = 0; }
        else if (t > 40) st = IDLE;
        break;
    case CANCEL:   /* inward 3 frames -> action 29; fire on the way down when aimed */
        if (t <= 3) { l |= LV_RIGHT; r |= LV_LEFT; }
        if (t == 1 && aimed && !shotlock) { fire = 3; shotlock = (int)G[G_SHOTLOCK].v; }
        if (t > 3 && act != 29 && act != 22 && act != 23) st = IDLE;
        if (t > 40) st = IDLE;
        break;
    case DASH:   /* side dash, 3-frame press; shoot from the dash when aimed; cancel once no shot is coming */
        if (t == 1) { wchain = 0; wrand = rnd < G[G_WATARI].v; dashc = (float)((rng >> 4) & 0xFFF) / 4096.0f < G[G_DASHC].v; }   /* a new dash (the watari's own dash enters at t 2) */
        if (t <= 3) { uint8_t d = (side > 0 ? LV_RIGHT : side < 0 ? LV_LEFT : LV_UP) | LV_TURBO; l |= d; r |= d; }
        else if (!v2 && !wchain && G[G_DASHSHOT].v > 0.5f && act == 31 && phase >= 1 && phase <= 3 && rs(P + 0x174) == 0 &&
                 !shotlock && ((rb(P + 0x1DE) & 1) || cuse) && !odown) {
            /* watari before the dash shot (user: at random, when the shot won't land, when a shot is coming) */
            int ns = -2, why = 0;
            if (tc >= 0 && dside != side) { ns = watari_pick(side, rf(P + 0x1C4), -1, dside); why = 1; }   /* a shot is coming: dodge side, if its shot lands */
            else if (!aimed) { ns = watari_pick(side, rf(P + 0x1C4), -1, 99); why = 2; }              /* won't land */
            else if (wrand) { ns = watari_pick(side, rf(P + 0x1C4), rnd, 99); why = 3; }              /* at random */
            if (ns != -2) {
                if (log) fprintf(log, "%llu watari: why %d side %d -> %d\n", (unsigned long long)m2.frame, why, side, ns);
                wchain = 1; wnew = ns; wn32 = 0; st = WATARI; t = 0;
                dk = -1;   /* this dash ends in the cancel: no displacement sample */
                uint8_t d = (side > 0 ? LV_LEFT : side < 0 ? LV_RIGHT : LV_DOWN) | LV_TURBO; l |= d; r |= d;   /* the cancel, first frame */
                break;
            }
        }
        if (t > 3 && (side == 0 || G[G_DASHSHOT].v > 0.5f) && act == 31 && phase > 0 && aimed && !shotlock && phase <= 3) {
            /* dash C (user: more dash centre weapon use): both shots with C bit0 ready, by the drawn share or when R is
             * not ready (the dash request takes C first: 0x31518-0x31590, measured dv_*: phases 0-3) */
            if (cuse && (dashc || !(rb(P + 0x1DE) & 1))) firec = 3; else fire = 3;
            shotlock = (int)G[G_DASHLOCK].v;
        }
        if (side && t > 3 && act == 31 && phase > 0 && safe > G[G_DSAFE].v && t > G[G_DT].v) { st = DASHCANCEL; t = 0; }
        else if (t > 3 && act != 31 && act != 34) st = IDLE;
        break;
    case JSHOT:   /* outward 3 frames (jump), then while rising (23) a shot press, fired at the apex; no cancel */
        if (t <= 3) { l |= LV_LEFT; r |= LV_RIGHT; }
        if (t == 1) { jy0 = rf(P + 0xC); jy0ok = 1; }
        if (act == 23 && t >= 20 && !jfired) {   /* press 20 frames after the jump, as in spcjRa (f2450 -> f2470) */
            int rdy[3] = { rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, cready }, pick = -1;
            float best = 0.1f;
            if (jtest) pick = 0;
            else if (lock && !odown && los_air)
                for (int o = 0; o < 3; o++) if (rdy[o] && wweight(o, mid) > best) { best = wweight(o, mid); pick = o; }
            if (pick == 0) fire = 3; else if (pick == 1) firel = 3; else if (pick == 2) firec = 3;
            if (pick >= 0) { jfired = 1; shotlock = (int)G[G_SHOTLOCK].v; }
        }
        if (t > 30 && (act == 0 || act == 15 || act == 16 || act == 17)) st = IDLE;
        if (t > 300) st = IDLE;
        break;
    case LEAD:   /* planned dash: stick-turn (standing, the spring on the lead) until within 0x1FF of the lead, then dash.
                    Given up on a shot coming, the lock lost, the opponent down, or after 62 frames (twice the model's 31
                    for the largest lead 0x1600 at P locked, the turn model of aim_block.md) */
        if (tc >= 0 || !lock || odown || !ground || t > 62) { st = IDLE; t = 0; break; }
        dash_lead(side, &lead_ang);
        {
            int16_t e = (int16_t)(lead_ang - rs(P + 0x184));
            if ((e < 0 ? -e : e) <= 0x1FF) { st = DASH; t = 0; }
            else {
                turn = turn_choice((int16_t)((int16_t)(int)aim - rs(P + 0x184)), PM_LOCK);
                if (turn > 0) { l |= LV_DOWN; r |= LV_UP; } else if (turn < 0) { l |= LV_UP; r |= LV_DOWN; }
            }
        }
        break;
    case WATARI:   /* cancel (opposite + turbo) -> 32; steer toward the new dash SLIDE_N frames, then neutral; on the first
                      action-0 frame stick + turbo for the new dash (DASH continues the press and fires from it) */
        if (t <= 2) { uint8_t d = (side > 0 ? LV_LEFT : side < 0 ? LV_RIGHT : LV_DOWN) | LV_TURBO; l |= d; r |= d; }
        else if (act == 32) {
            if (++wn32 <= SLIDE_N) { uint8_t d = wnew > 0 ? LV_RIGHT : wnew < 0 ? LV_LEFT : LV_UP; l |= d; r |= d; }
        } else if (act == 0 && wn32 > 0) {
            side = wnew; st = DASH; t = 1;
            uint8_t d = (side > 0 ? LV_RIGHT : side < 0 ? LV_LEFT : LV_UP) | LV_TURBO; l |= d; r |= d;
        } else if (act != 31) { st = IDLE; t = 0; }   /* hit, or the cancel did not take */
        if (st == WATARI && t > 40) { st = IDLE; t = 0; }
        break;
    case DASHCANCEL:   /* opposite direction + turbo -> action 32 */
        if (t <= 3) { uint8_t d = (side > 0 ? LV_LEFT : LV_RIGHT) | LV_TURBO; l |= d; r |= d; }
        else if (act != 31 && act != 32) st = IDLE;
        if (t > 40) st = IDLE;
        break;
    }
    {   /* dash displacement samples (dash lead above): from the first frame in action 31 of a dash the bot started to the
           first frame in none of 31 / 32 / 34, in the robot's frame at the start; not when knocked out of it */
        if (st == DASH && act == 31 && dk < 0) { dk = side > 0 ? 1 : side < 0 ? 2 : 0; dx0 = rf(P + 0x8); dz0 = rf(P + 0x10); dh0 = rs(P + 0x184) * 3.14159265f / 32768.0f; dmeas = 1; }
        else if (dk >= 0 && act != 31 && act != 32 && act != 34) {
            float ex = rf(P + 0x8) - dx0, ez = rf(P + 0x10) - dz0, fw = ex * -sinf(dh0) + ez * cosf(dh0), rt = ex * cosf(dh0) + ez * sinf(dh0);
            if (dmeas && act != 19 && act != 20 && act != 26) {   /* actions 19 / 20 / 26: hit (damage_detail.md) */
                dsum[dk][0] += fw; dsum[dk][1] += rt; dn[dk]++;
                if (log) fprintf(log, "%llu dash sample side %d fwd %.1f right %.1f n %d\n", (unsigned long long)m2.frame, dk, fw, rt, dn[dk]);
            }
            dk = -1;
        }
    }
    if (guard) { guard--; l = (uint8_t)((l & 0x0F) | LV_RIGHT); r = (uint8_t)((r & 0x0F) | LV_LEFT); }   /* inward */
    m2_inputs.in1 = (uint8_t)~l;
    m2_inputs.in2 = (uint8_t)~r;
    int lz = 0, lzh = 0;   /* own slots 12-19 holding kinds 73-78 (Raiden's C) and those with hit bit 10 (damage.md) */
    for (int k = 12; k < 20; k++) {
        uint8_t kd = rb(P + 0x200 + k * 0x20);
        if (kd >= 73 && kd <= 78) { lz++; if (rs(P + 0x200 + k * 0x20 + 2) & 0x400) lzh++; }
    }
    if (log) fprintf(log, "%llu st %d t %d act %d shot %d ph %d diff %d tc %.1f side %d hp %d/%d in %02x %02x"
                     " lock %d c %d tk %d blk %d aim %d turn %d oact %d dist %.0f fl %.2f gfl %.2f y %.2f los %d air %d jy0 %.2f bomb %d land %.0f brad %.1f blast %d yaw %d lz %d lzh %d br %d bj %.2f rr %d rl %d sl %d bt %.1f hr %04x hf %04x brg %d lead %d\n",
                     (unsigned long long)m2.frame, st, t, act, shot, phase, diff, tc, dside, rs(P + 0x1D0), rs(O + 0x1D0),
                     m2_inputs.in1, m2_inputs.in2, lock, cready, tk, blockable, (int)aim, turn, oact, dist,
                     floor_h(rf(P + 0x8), rf(P + 0x10)), rf(P + 0x154), rf(P + 0xC), los, los_air, jy0ok ? jy0 : 0.0f, bs, bland, brad, inblast, rs(P + 0x184), lz, lzh, br, bore[MV_JUMP], rb(P + 0x1DE) & 1, rb(P + 0x1DD) & 1, shotlock, btc,
                     /* hit record obj+0x48 (slot << 8 | kind, damage.md) and that enemy slot's flags (bit 15 = burst) */
                     (uint16_t)rs(P + 0x48), (uint16_t)rs(O + 0x200 + 0x20 * ((rs(P + 0x48) >> 8) & 31) + 2), bearing(rf(P + 0x8), rf(P + 0x10), rf(O + 0x8), rf(O + 0x10)), st == LEAD ? lead_ang : 0);
}
