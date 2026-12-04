/* trainview: a window that shows the bots' live learning (tools/learn.py, one pool per board) drawn with the game's
 * own 2D layer and its gauge polygons (user, 2026-12-04: a futuristic program for the training progress, in-engine,
 * with the game's assets; cool graphs and bars more than raw numbers, but based on the real data; game font and HUD
 * only; its own window exe).
 *
 * Assets: a snapshot of a running game (M2_DUMP of the headless exe at a fight frame, tools/trainview_assets.sh):
 * char RAM, palette page, colour tables and the data ROM 0x2E00000-0x2FFFFFF. Nothing here is drawn from our own
 * pixels: every tile is a game char, every bar a flat polygon with the game's own gauge settings.
 * What each piece is, measured (work/scratch/trainview, workflow wf_2bdaf003-3a7, run gc 2026-12-04):
 * - background: the mission briefing grid, layer 3, 2x2 block B657 B300 / B65A B65B (f2200);
 * - title: font C (table 0x2EA10D0, name | 0xC000, as 0x1CE00 writes the stage name);
 * - text: font D1 (table 0x2EA14D0, entries {ptr, width}, name = cell | 0x8000, as 0x1D270 writes "MISSION");
 * - generation number: the big round-timer digits (3x4 tiles, f3000);
 * - small numbers: the distance readout digits (1x2, sets 0x600 / 0x610, | 0x8000 or | 0xC000);
 * - bars: the health gauge polygons of window 9 (f2500): backing th0 0x80C0 (checker), 1-px outline th0 0x00C0
 *   luma 254, fill th0 0x00C0 luma 255 with th3 0x2240 (player), 0x7040 (enemy) or 0x0040 (weapon gauges).
 * Data: <learn dir>/state.json (gen, member, fights, pts) and log.tsv ("fit" and "fight" lines), polled every second.
 *
 * usage: trainview.exe [--assets <prefix>] [--scale n] <learn dir board 1> <learn dir board 2> */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "video/glload.h"
#include "video/m2video.h"

int m2geo_wide_extra;   /* globals m2video.c reads (normally in m2geo.c) */
int m2geo_cluster_on;
float m2geo_cluster[4];

static uint8_t *chr, *data;
static uint16_t pal[0x2000], xlat[0x6000];
static uint8_t tiles[0x10000];
static uint32_t *tex0, *tex1;
static uint8_t luma_ram[0x8000];
static M2Poly polys[2048];
static M2Frame frame = { polys, 0, 2048, 0, 0, 0, 0 };

static uint8_t *load(const char *prefix, const char *n, size_t want)
{
    char fn[600];
    snprintf(fn, sizeof fn, "%s_%s.bin", prefix, n);
    FILE *f = fopen(fn, "rb");
    if (!f) { MessageBoxA(NULL, fn, "trainview: missing asset file (run tools/trainview_assets.sh)", MB_OK); exit(1); }
    uint8_t *p = calloc(1, want);
    fread(p, 1, want, f);
    fclose(f);
    return p;
}
static uint32_t d32(uint32_t a) { uint32_t v; memcpy(&v, data + (a - 0x2E00000), 4); return v; }
static uint16_t d16(uint32_t a) { uint16_t v; memcpy(&v, data + (a - 0x2E00000), 2); return v; }

/* ---- tile layer ---- */
static void put(int layer, int row, int col, uint16_t name)
{
    if (row < 0 || row > 63 || col < 0 || col > 63) return;
    memcpy(tiles + 2 * (layer * 0x1000 + row * 64 + col), &name, 2);
}
/* font D variant k (pointer table at prog 0x1D260: 0x2EA11D0, 0x2EA14D0, 0x2EA17D0, 0x2EA1AD0); returns columns used */
static int text_d(int row, int col, int k, const char *s)
{
    static const uint32_t base[4] = { 0x2EA11D0, 0x2EA14D0, 0x2EA17D0, 0x2EA1AD0 };
    int c0 = col;
    for (; *s; s++) {
        int ch = (uint8_t)*s;
        if (ch < 0x20 || ch > 0x7E) ch = 0x20;
        uint32_t e = base[k] + 8 * (uint32_t)(ch - 0x20), p = d32(e), w = d32(e + 4);
        if (w == 0 || w > 4) { col++; continue; }
        for (uint32_t i = 0; i < w; i++) {
            put(0, row, col + (int)i, (uint16_t)(d16(p + 2 * i) | 0x8000));
            put(0, row + 1, col + (int)i, (uint16_t)(d16(p + 2 * (w + i)) | 0x8000));
        }
        col += (int)w;
    }
    return col - c0;
}
static int text_d_width(int k, const char *s)
{
    static const uint32_t base[4] = { 0x2EA11D0, 0x2EA14D0, 0x2EA17D0, 0x2EA1AD0 };
    int w = 0;
    for (; *s; s++) {
        int ch = (uint8_t)*s;
        if (ch < 0x20 || ch > 0x7E) ch = 0x20;
        uint32_t x = d32(base[k] + 8 * (uint32_t)(ch - 0x20) + 4);
        w += (x == 0 || x > 4) ? 1 : (int)x;
    }
    return w;
}
/* font C (yellow 8x16), ascii 0x20-0x5F */
static void text_c(int row, int col, const char *s)
{
    for (; *s; s++, col++) {
        int ch = (uint8_t)*s;
        if (ch < 0x20 || ch > 0x5F) continue;
        uint32_t p = d32(0x2EA10D0 + 4 * (uint32_t)(ch - 0x20));
        uint16_t t = d16(p), b = d16(p + 2);
        if (t) put(0, row, col, (uint16_t)(t | 0xC000));
        if (b) put(0, row + 1, col, (uint16_t)(b | 0xC000));
    }
}
/* big round-timer digits, 3 rows x 4 cols (hud_table.md 3) */
static void big_digit(int row, int col, int d)
{
    static const uint16_t W[10][12] = {
        { 0xC509, 0xC50A, 0xC50B, 0xC50C, 0xC50D, 0xC50E, 0xC50F, 0xC510, 0xC511, 0xC512, 0xC513, 0xC514 },
        { 0xC39B, 0xC515, 0xC516, 0xC517, 0xC39B, 0xC518, 0xC403, 0xC39B, 0xC519, 0xC51A, 0xC51B, 0xC51C },
        { 0xC51D, 0xC51E, 0xC51F, 0xC520, 0xC521, 0xC522, 0xC523, 0xC524, 0xC525, 0xC526, 0xC527, 0xC528 },
        { 0xC529, 0xC52A, 0xC52B, 0xC52C, 0xC39B, 0xC52D, 0xC52E, 0xC52F, 0xC530, 0xC531, 0xC532, 0xC533 },
        { 0xC39B, 0xC534, 0xC535, 0xC536, 0xC537, 0xC538, 0xC539, 0xC53A, 0xC53B, 0xC53C, 0xC53D, 0xC53E },
        { 0xC53F, 0xC540, 0xC3D5, 0xC453, 0xC541, 0xC542, 0xC543, 0xC544, 0xC545, 0xC546, 0xC547, 0xC514 },
        { 0xC548, 0xC549, 0xC54A, 0xC54B, 0xC54C, 0xC54D, 0xC54E, 0xC54F, 0xC550, 0xC551, 0xC552, 0xC553 },
        { 0xC554, 0xC3D5, 0xC555, 0xC556, 0xC406, 0xC557, 0xC558, 0xC39B, 0xC559, 0xC55A, 0xC39B, 0xC39B },
        { 0xC55B, 0xC55C, 0xC55D, 0xC55E, 0xC55F, 0xC560, 0xC561, 0xC562, 0xC563, 0xC564, 0xC565, 0xC566 },
        { 0xC567, 0xC568, 0xC569, 0xC56A, 0xC56B, 0xC56C, 0xC56D, 0xC56E, 0xC56F, 0xC570, 0xC571, 0xC572 },
    };
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++) put(0, row + r, col + c, W[d % 10][r * 4 + c]);
}
/* distance-readout digits, 1x2 (hud_table.md 3): set 0 = chars 0x600.., 1 = 0x610..; hi = | 0xC000 (pal 0x8C) */
static int dist_num(int row, int col, const char *s, int set, int hi)
{
    static const uint16_t A[11][2] = { {0x600,0x601},{0x602,0x603},{0x604,0x605},{0x606,0x607},{0x608,0x609},
        {0x60A,0x60B},{0x60A,0x60C},{0x60D,0x60E},{0x60F,0x60C},{0x60F,0x60B},{0x622,0x624} };
    static const uint16_t B[11][2] = { {0x610,0x611},{0x612,0x613},{0x614,0x615},{0x616,0x617},{0x618,0x619},
        {0x61A,0x61B},{0x61A,0x61C},{0x61D,0x61E},{0x61F,0x61C},{0x61F,0x61B},{0x622,0x623} };
    const uint16_t (*T)[2] = set ? B : A;
    uint16_t orv = hi ? 0xC000 : 0x8000;
    int c0 = col;
    for (; *s; s++, col++) {
        int i = *s == '.' ? 10 : (*s >= '0' && *s <= '9') ? *s - '0' : -1;
        if (i < 0) continue;
        put(0, row, col, (uint16_t)(T[i][0] | orv)); put(0, row + 1, col, (uint16_t)(T[i][1] | orv));
    }
    return col - c0;
}

/* ---- gauge polygons (window 9 of the fight HUD, run gc f2500) ---- */
enum { FILL_PLAYER = 0x2240, FILL_ENEMY = 0x7040, FILL_WEAPON = 0x0040 };
static void quad(float x0, float y0, float x1, float y1, uint16_t th0, uint16_t th3, int luma)
{
    if (frame.count >= frame.cap || x1 <= x0 || y1 <= y0) return;
    M2Poly *p = &polys[frame.count++];
    memset(p, 0, sizeof *p);
    float X[4] = { x0, x1, x1, x0 }, Y[4] = { y0, y0, y1, y1 };
    for (int k = 0; k < 4; k++) { p->x[k] = X[k]; p->y[k] = 384.0f - Y[k]; p->z[k] = 1.0f; p->lum[k] = -1.0f; }
    p->n = 4; p->th[0] = th0; p->th[3] = th3; p->luma = (uint8_t)luma;
    p->viewport[0] = 0; p->viewport[1] = 0; p->viewport[2] = 495; p->viewport[3] = 384;
}
/* the game's gauge: backing (checker), fill, 1-px outline; frac 0..1 */
static void gauge(float x0, float y0, float x1, float y1, float frac, uint16_t fill)
{
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    quad(x0, y0, x1, y1, 0x80C0, 0, 255);
    quad(x0, y0, x0 + (x1 - x0) * frac, y1, 0x00C0, fill, 255);
    quad(x0 - 1, y0 - 1, x1 + 1, y0, 0x00C0, 0, 254);
    quad(x0 - 1, y1, x1 + 1, y1 + 1, 0x00C0, 0, 254);
    quad(x0 - 1, y0, x0, y1, 0x00C0, 0, 254);
    quad(x1, y0, x1 + 1, y1, 0x00C0, 0, 254);
}

/* a line from (xa, ya) to (xb, yb), t pixels thick: the same flat polygon as the gauge fill, turned along the line */
static void seg(float xa, float ya, float xb, float yb, float t, uint16_t fill)
{
    float dx = xb - xa, dy = yb - ya, l = sqrtf(dx * dx + dy * dy);
    if (frame.count >= frame.cap || l < 0.01f) return;
    float nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
    M2Poly *p = &polys[frame.count++];
    memset(p, 0, sizeof *p);
    float X[4] = { xa - nx, xb - nx, xb + nx, xa + nx }, Y[4] = { ya - ny, yb - ny, yb + ny, ya + ny };
    for (int k = 0; k < 4; k++) { p->x[k] = X[k]; p->y[k] = 384.0f - Y[k]; p->z[k] = 1.0f; p->lum[k] = -1.0f; }
    p->n = 4; p->th[0] = 0x00C0; p->th[3] = fill; p->luma = 255;
    p->viewport[0] = 0; p->viewport[1] = 0; p->viewport[2] = 495; p->viewport[3] = 384;
}

/* ---- learn data ---- */
#define MAXG 64
typedef struct {
    const char *dir;
    int gen, member, fights;
    int n[8]; double mean[8];           /* fights and mean score of each pool member this generation */
    int gens; double best[MAXG], avg[MAXG];   /* finished generations ("fit" lines) */
    struct { int me, opp, res, ko, dealt, taken; } last[3]; int nlast;
    float shown[8], shown_best[MAXG], shown_avg[MAXG];   /* animated */
    int flash;                          /* frames left of the new-fight flash */
    long logsize;
#define NF 28
    double fp[NF]; int fres[NF], fko[NF], nf;   /* the last NF fights (all generations), oldest first: points, result, KO */
    long total, wins, total_seen;               /* all fights in log.tsv; wins (result 3) */
    float reveal, glo, ghi, form[10];           /* animated: line graph drawn up to point reveal, its scale, form strip */
    int lbest, lclear;                          /* ladder.txt (bot.c): best 1P stage index reached (-1 none), ladder cleared */
} Board;
static Board B[2];

static char *slurp(const char *path, long *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *s = malloc((size_t)n + 1);
    n = (long)fread(s, 1, (size_t)n, f); s[n] = 0;
    fclose(f);
    if (len) *len = n;
    return s;
}
static int jint(const char *s, const char *key, int def)
{
    const char *p = strstr(s, key);
    return p ? atoi(p + strlen(key)) : def;
}
static void read_board(Board *b)
{
    char path[600];
    snprintf(path, sizeof path, "%s/state.json", b->dir);
    char *s = slurp(path, NULL);
    if (s) {
        b->gen = jint(s, "\"gen\":", 0); b->member = jint(s, "\"member\":", 0); b->fights = jint(s, "\"fights\":", 0);
        const char *p = strstr(s, "\"pts\":");
        for (int m = 0; m < 8; m++) { b->n[m] = 0; b->mean[m] = 0; }
        if (p && (p = strchr(p, '['))) {   /* [[a, b], [c], ...] */
            p++;
            for (int m = 0; m < 8 && p; m++) {
                p = strchr(p, '[');
                if (!p) break;
                p++;
                double sum = 0; int n = 0;
                while (*p && *p != ']') {
                    char *e;
                    double v = strtod(p, &e);
                    if (e == p) { p++; continue; }
                    sum += v; n++; p = e;
                }
                b->n[m] = n; b->mean[m] = n ? sum / n : 0;
                if (*p) p++;
            }
        }
        free(s);
    }
    snprintf(path, sizeof path, "%s/ladder.txt", b->dir);
    b->lbest = -1; b->lclear = 0;
    { FILE *f = fopen(path, "r"); if (f) { if (fscanf(f, "%d %d", &b->lbest, &b->lclear) != 2) { b->lbest = -1; b->lclear = 0; } fclose(f); } }
    long len = 0;
    snprintf(path, sizeof path, "%s/log.tsv", b->dir);
    char *l = slurp(path, &len);
    if (!l) return;
    if (len != b->logsize && b->logsize) b->flash = 48;
    b->logsize = len;
    double sum[MAXG] = { 0 }; int cnt[MAXG] = { 0 }; double best[MAXG];
    int gens = 0;
    b->nlast = 0; b->nf = 0; b->total = b->wins = 0;
    for (char *line = strtok(l, "\n"); line; line = strtok(NULL, "\n")) {
        int g = atoi(line);
        char *t = strchr(line, '\t');
        if (!t) continue;
        if (!strncmp(t + 1, "fit\t", 4) && g >= 0 && g < MAXG) {
            char *f = strchr(t + 5, '\t');
            if (!f) continue;
            double v = strtod(f + 1, NULL);
            if (!cnt[g] || v > best[g]) best[g] = v;
            sum[g] += v; cnt[g]++;
            if (g + 1 > gens) gens = g + 1;
        } else if (!strncmp(t + 1, "fight\t", 6)) {
            /* gen fight member pts frame gen member dealt taken ko kof res me opp vs */
            char *w[16]; int n = 0;
            for (char *q = line; n < 16; ) { w[n++] = q; q = strchr(q, '\t'); if (!q) break; q++; }
            if (n < 15) continue;
            memmove(&b->last[1], &b->last[0], 2 * sizeof b->last[0]);
            b->last[0].dealt = atoi(w[7]); b->last[0].taken = atoi(w[8]); b->last[0].ko = atoi(w[9]);
            b->last[0].res = atoi(w[11]); b->last[0].me = atoi(w[12]); b->last[0].opp = atoi(w[13]);
            if (b->nlast < 3) b->nlast++;
            if (b->nf == NF) { memmove(b->fp, b->fp + 1, (NF - 1) * sizeof b->fp[0]); memmove(b->fres, b->fres + 1, (NF - 1) * sizeof b->fres[0]);
                               memmove(b->fko, b->fko + 1, (NF - 1) * sizeof b->fko[0]); b->nf--; }
            b->fp[b->nf] = strtod(w[3], NULL); b->fres[b->nf] = atoi(w[11]); b->fko[b->nf] = atoi(w[9]); b->nf++;
            b->total++; if (atoi(w[11]) == 3) b->wins++;
        }
    }
    free(l);
    if (b->total > b->total_seen) {   /* new fights: the line graph draws them in, the form strip shifts and fills them in */
        long k = b->total - b->total_seen;
        if (b->total_seen) {
            b->reveal -= (float)k;
            for (int i = 0; i < 10; i++) b->form[i] = i + k < 10 ? b->form[i + k] : 0.0f;
        }
        b->total_seen = b->total;
    }
    if (b->reveal < 0) b->reveal = 0;
    b->gens = gens;
    for (int g = 0; g < gens; g++) { b->best[g] = cnt[g] ? best[g] : 0; b->avg[g] = cnt[g] ? sum[g] / cnt[g] : 0; }
}

/* ---- screen ---- */
static const char *NAMES[10] = { "TEMJIN", "VIPER2", "BELGDOR", "RAIDEN", "DORKAS", "FEI-YEN", "APHARMD", "BAL-BAS-BOW",
                                 "JAGUARANDI", "Z-GRADT" };   /* select.md id order; 8 / 9 machine_8_9.md (0x192A0) */
static unsigned tick;

static void draw_board(Board *b, int idx)
{
    int c0 = idx ? 32 : 1;           /* panel columns */
    float x0 = c0 * 8.0f;
    char s[64];
    snprintf(s, sizeof s, "BOARD %d", idx + 1);
    text_d(4, c0, 1, s);
    text_d(6, c0, 3, "GENERATION");
    big_digit(4, c0 + 20, (b->gen / 10) % 10);
    big_digit(4, c0 + 24, b->gen % 10);

    /* pool: 8 gauges, length = mean score relative to the pool's range */
    double lo = 0, hi = 1;
    int any = 0;
    for (int m = 0; m < 8; m++)
        if (b->n[m]) { if (!any || b->mean[m] < lo) lo = b->mean[m]; if (!any || b->mean[m] > hi) hi = b->mean[m]; any = 1; }
    if (lo > 0) lo = 0;
    if (hi <= lo) hi = lo + 1;
    for (int m = 0; m < 8; m++) {
        int row = 9 + 2 * m;
        float target = b->n[m] ? (float)((b->mean[m] - lo) / (hi - lo)) : 0.0f;
        b->shown[m] += (target - b->shown[m]) * 0.06f;
        int cur = m == b->member;
        snprintf(s, sizeof s, "%d", m + 1);
        if (!cur || (tick & 3) < 2 || b->flash == 0) text_d(row, c0, cur ? 2 : 1, s);   /* HIT!! cadence: 2 on, 2 off */
        gauge(x0 + 20, row * 8.0f + 3, x0 + 136, row * 8.0f + 13, b->shown[m], cur ? FILL_ENEMY : FILL_PLAYER);
        for (int f = 0; f < 4; f++)   /* fights played this generation */
            gauge(x0 + 142 + f * 10, row * 8.0f + 5, x0 + 149 + f * 10, row * 8.0f + 11, f < b->n[m] ? 1.0f : 0.0f, FILL_WEAPON);
        if (b->n[m]) { snprintf(s, sizeof s, "%d", (int)fabs(b->mean[m])); dist_num(row, c0 + 29 - (int)strlen(s), s, b->mean[m] < 0, b->mean[m] < 0); }
    }

    /* form: the last 10 fights, oldest left (KO enemy colour, win player colour, draw weapon colour, lost empty);
       each new one fills in; then the win share of all fights */
    text_c(26, c0, "FORM");
    int nform = b->nf < 10 ? b->nf : 10;
    for (int i = 0; i < 10; i++) {
        int j = b->nf - nform + i - (10 - nform), lit = 0; uint16_t col = FILL_PLAYER;
        if (i >= 10 - nform) {
            int r = b->fres[j];
            lit = r == 3 || r == 0;
            col = r == 3 ? (b->fko[j] ? FILL_ENEMY : FILL_PLAYER) : FILL_WEAPON;
        }
        b->form[i] += ((lit ? 1.0f : 0.0f) - b->form[i]) * 0.08f;
        float fx = x0 + 38 + i * 12.0f;
        if (i == 9 && b->flash && (tick & 3) >= 2) continue;   /* the newest blinks with the pool's new-fight flash */
        gauge(fx, 26 * 8.0f + 4, fx + 9, 26 * 8.0f + 12, b->form[i], col);
    }
    text_c(26, c0 + 20, "WIN");
    if (b->total) { snprintf(s, sizeof s, "%d", (int)(b->wins * 100 / b->total)); dist_num(26, c0 + 29 - (int)strlen(s), s, 0, 0); }

    /* fight score: each fight's points (learn.py fight_points) as a line, the last NF fights, newest right; the mean of
       the last 8 as a second line; the zero line dashed; the newest point marked */
    float ly0 = 28 * 8.0f + 4, ly1 = 36 * 8.0f;
    quad(x0, ly0, x0 + 232, ly1, 0x80C0, 0, 255);
    text_c(28, c0, "FIGHT SCORE");
    if (b->nf) {
        double flo = 0, fhi = 1;
        for (int i = 0; i < b->nf; i++) { if (b->fp[i] < flo) flo = b->fp[i]; if (b->fp[i] > fhi) fhi = b->fp[i]; }
        if (b->ghi <= b->glo) { b->glo = (float)flo; b->ghi = (float)fhi; }
        b->glo += ((float)flo - b->glo) * 0.05f; b->ghi += ((float)fhi - b->ghi) * 0.05f;
        float span = b->ghi - b->glo > 1 ? b->ghi - b->glo : 1, gh = ly1 - ly0 - 8;
#define LY(v) (ly1 - 4 - (float)(((v) - b->glo) / span) * gh)
#define LX(i) (x0 + 4 + (float)((i) + NF - b->nf) * (224.0f / (NF - 1)))
        for (float zx = x0 + 2; zx < x0 + 230; zx += 8) quad(zx, LY(0) - 0.5f, zx + 4, LY(0) + 0.5f, 0x00C0, FILL_WEAPON, 255);
        float tgt = (float)(b->nf - 1);
        b->reveal += (tgt - b->reveal) * 0.04f > 0.03f ? (tgt - b->reveal) * 0.04f : 0.03f;
        if (b->reveal > tgt) b->reveal = tgt;
        double avg[NF];
        for (int i = 0; i < b->nf; i++) { double sm = 0; int k = 0; for (int j = i; j >= 0 && j > i - 8; j--) { sm += b->fp[j]; k++; } avg[i] = sm / k; }
        for (int i = 0; i + 1 < b->nf && i < b->reveal; i++) {
            float f = b->reveal - i < 1 ? b->reveal - i : 1;
            float xa = LX(i), xb = LX(i + 1);
            seg(xa, LY(avg[i]), xa + (xb - xa) * f, LY(avg[i] + (avg[i + 1] - avg[i]) * f), 1.5f, FILL_WEAPON);
            seg(xa, LY(b->fp[i]), xa + (xb - xa) * f, LY(b->fp[i] + (b->fp[i + 1] - b->fp[i]) * f), 2.0f, FILL_PLAYER);
        }
        for (int i = 0; i < b->nf && i <= b->reveal; i++) quad(LX(i) - 1.5f, LY(b->fp[i]) - 1.5f, LX(i) + 1.5f, LY(b->fp[i]) + 1.5f, 0x00C0, FILL_PLAYER, 255);
        int hd = (int)b->reveal;   /* the head of the line: a marker and a drop line to the floor */
        float hx = LX(hd), hy = LY(b->fp[hd]);
        quad(hx - 0.5f, hy, hx + 0.5f, ly1, 0x00C0, FILL_ENEMY, 255);
        if ((tick & 15) < 10) gauge(hx - 3, hy - 3, hx + 3, hy + 3, 1.0f, FILL_ENEMY);
#undef LY
#undef LX
    }

    /* score per generation: best (player colour) and mean (weapon colour), last 10, a line through the bests */
    float gy0 = 37 * 8.0f, gy1 = 41 * 8.0f + 6;
    quad(x0, gy0, x0 + 232, gy1, 0x80C0, 0, 255);
    text_c(37, c0, "GEN");
    double pb = 0, ps = 0; int pn = 0;   /* the generation in progress: best and average of the pool's means so far */
    for (int m = 0; m < 8; m++) if (b->n[m]) { if (!pn || b->mean[m] > pb) pb = b->mean[m]; ps += b->mean[m]; pn++; }
    int slots = pn ? 9 : 10;
    int g0 = b->gens > slots ? b->gens - slots : 0;
    double top = pn && pb > 1 ? pb : 1;
    for (int g = g0; g < b->gens; g++) if (b->best[g] > top) top = b->best[g];
    float h = gy1 - gy0 - 4, px = -1, py = 0;
    for (int g = g0; g < b->gens; g++) {
        int i = g - g0;
        float tb = (float)(b->best[g] > 0 ? b->best[g] / top : 0), ta = (float)(b->avg[g] > 0 ? b->avg[g] / top : 0);
        b->shown_best[g] += (tb - b->shown_best[g]) * 0.05f;
        b->shown_avg[g] += (ta - b->shown_avg[g]) * 0.05f;
        float bx = x0 + 28 + i * 20.0f, ty = gy1 - 2 - h * b->shown_best[g];
        quad(bx, ty, bx + 8, gy1 - 2, 0x00C0, FILL_PLAYER, 255);
        quad(bx + 9, gy1 - 2 - h * b->shown_avg[g], bx + 17, gy1 - 2, 0x00C0, FILL_WEAPON, 255);
        if (px >= 0) seg(px, py, bx + 4, ty, 1.5f, FILL_ENEMY);
        px = bx + 4; py = ty;
    }
    if (pn) {   /* drawn in the enemy colour, blinking; the line runs on to it */
        static float sb[2], sa[2];
        float bx = x0 + 28 + (b->gens - g0) * 20.0f, pa = (float)(ps / pn);
        sb[idx] += ((float)(pb > 0 ? pb / top : 0) - sb[idx]) * 0.05f;
        sa[idx] += ((pa > 0 ? pa / (float)top : 0) - sa[idx]) * 0.05f;
        float ty = gy1 - 2 - h * sb[idx];
        if (px >= 0) seg(px, py, bx + 4, ty, 1.5f, FILL_ENEMY);
        if ((tick & 31) < 24) {
            quad(bx, ty, bx + 8, gy1 - 2, 0x00C0, FILL_ENEMY, 255);
            quad(bx + 9, gy1 - 2 - h * sa[idx], bx + 17, gy1 - 2, 0x00C0, FILL_WEAPON, 255);
        }
    }

    /* last fights, newest first, in font C (one column a letter, so every machine name fits): a result marker in its
       colour, the result, the opponent, the damage dealt */
    for (int i = 0; i < b->nlast; i++) {
        int row = 42 + 2 * i, r = b->last[i].res, op = b->last[i].opp;
        gauge(x0 + 1, row * 8.0f + 4, x0 + 6, row * 8.0f + 12, r == 4 ? 0.0f : 1.0f,
              r == 3 ? (b->last[i].ko ? FILL_ENEMY : FILL_PLAYER) : FILL_WEAPON);
        text_c(row, c0 + 1, r == 3 ? (b->last[i].ko ? "KO" : "WIN") : r == 4 ? "LOST" : "DRAW");
        snprintf(s, sizeof s, "VS %s", op >= 0 && op < 10 ? NAMES[op] : "?");
        text_c(row, c0 + 6, s);
        char num[16];
        snprintf(num, sizeof num, "%d", b->last[i].dealt);
        dist_num(row, c0 + 29 - (int)strlen(num), num, 0, 0);
    }
    if (b->flash) b->flash--;
}

static void build_screen(void)
{
    memset(tiles, 0, sizeof tiles);
    frame.count = 0;
    for (int r = 0; r < 64; r++)   /* briefing grid on layer 3, without the priority bit (B657 B300 / B65A B65B in the
                                     * game drew over our bars; the palette, name bits 7-14, is the same) */
        for (int c = 0; c < 64; c++)
            put(3, r, c, (r & 1) ? ((c & 1) ? 0x365B : 0x365A) : ((c & 1) ? 0x3300 : 0x3657));
    for (int y = 0; y < 384; y++)   /* window mask of layers 2/3: set = layer 3 shown (inverted for odd layers) */
        for (int k = 0; k < 4; k++) { uint16_t v = 0xFFFF; memcpy(tiles + 2 * (0x6800 + y * 4 + k), &v, 2); }
    text_c(1, 23, "- BOT TRAINING -");
    for (int i = 0; i < 2; i++) draw_board(&B[i], i);
    /* ladder progress (user, 2026-12-04): one tall bar per board in the 16-pixel gap between the panels (x 240-256),
     * board 1 left, 10 segments bottom-up for the stages 1-10 (index 0-9), lit up to the best stage reached (player
     * colour); all in the enemy colour once that board's bot has cleared the ladder */
    for (int i = 0; i < 2; i++)
        for (int k = 0; k < 10; k++) {
            float x = 242.0f + i * 8.0f, y1 = 368.0f - k * 33.0f, y0 = y1 - 31.0f;
            gauge(x, y0, x + 4.0f, y1, (B[i].lclear || k <= B[i].lbest) ? 1.0f : 0.0f, B[i].lclear ? FILL_ENEMY : FILL_PLAYER);
        }
}

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_CLOSE) ExitProcess(0);
    return DefWindowProcA(h, m, w, l);
}

int main(int argc, char **argv)
{
    const char *assets = "work/trainview/assets";
    int scale = 2, nb = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--assets") && i + 1 < argc) assets = argv[++i];
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (nb < 2) B[nb++].dir = argv[i];
    }
    if (nb < 2) { MessageBoxA(NULL, "usage: trainview [--assets prefix] [--scale n] <learn dir 1> <learn dir 2>", "trainview", MB_OK); return 1; }
    chr = load(assets, "char", 0x80000);
    data = load(assets, "data", 0x200000);
    uint8_t *p = load(assets, "pal", 0x10000); memcpy(pal, p, sizeof pal); free(p);
    p = load(assets, "xlat", 0xC000); memcpy(xlat, p, sizeof xlat); free(p);
    tex0 = calloc(1, 0x200000); tex1 = calloc(1, 0x200000);

    WNDCLASSA wc = { CS_OWNDC, wndproc, 0, 0, GetModuleHandleA(NULL), NULL, LoadCursor(NULL, IDC_ARROW), NULL, NULL, "trainview" };
    RegisterClassA(&wc);
    RECT r = { 0, 0, 496 * scale, 384 * scale };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowA("trainview", "Bot training", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                              r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    HDC dc; HGLRC rc;
    if (!gl_create_context(hwnd, &dc, &rc)) return 1;
    gl_swap_interval(1);
    if (!m2video_init(1)) return 1;
    DWORD last_read = 0;
    for (;;) {
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        DWORD now = GetTickCount();
        if (now - last_read > 1000 || !last_read) { read_board(&B[0]); read_board(&B[1]); last_read = now; }
        tick++;
        build_screen();
        M2Video in = { tiles, chr, pal, xlat, &frame, tex0, tex1, luma_ram, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL };
        GetClientRect(hwnd, &r);
        m2video_frame(&in, r.right - r.left, r.bottom - r.top);
        SwapBuffers(dc);
        Sleep(1);
    }
}
