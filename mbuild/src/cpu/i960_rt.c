/* i960 runtime for the recompiled code: frames, interrupts, IAC messages, dispatch.
 * Behaviour follows MAME's i960 core (src/devices/cpu/i960/i960.cpp). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "i960.h"
#include "i960_ops.h"

extern uint32_t vrcol_fn[3];   /* the ramp loaders of this program (src/board/vrcol.c), 0 when off */
static const char *missing_log = "work/i960_extra_entries.txt";

void i960_reset(I960 *c)
{
    memset(c->r, 0, sizeof c->r);
    memset(c->fp, 0, sizeof c->fp);
    c->sat = rd32(c, 0);
    c->prcb = rd32(c, 4);
    c->ip = rd32(c, 12);
    c->pc = 0x001f2002;
    c->ac = 0;
    c->icr = 0xff000000;
    c->r[I960_FP] = rd32(c, c->prcb + 24);
    c->r[I960_SP] = c->r[I960_FP] + 64;
    c->irq_nest = 0;
}

static void save_locals(I960 *c)
{
    uint32_t f = c->r[I960_FP] & ~0x3fu;
    for (int i = 0; i < 16; i++) wr32(c, f + 4u * (uint32_t)i, c->r[i]);
}

static void do_call(I960 *c, uint32_t target, uint32_t ret, int type, uint32_t stack)
{
    c->r[I960_RIP] = ret;
    save_locals(c);
    c->r[I960_PFP] = (c->r[I960_FP] & ~7u) | (uint32_t)type;
    if (type == 7) c->r[I960_SP] = stack;
    c->r[I960_FP] = (c->r[I960_SP] + 63) & ~63u;
    c->r[I960_SP] = c->r[I960_FP] + 64;
    c->ip = target;
}

/* optional call profile (I960_PROFILE=1): calls per target, last-frame window */
#define PROF_N 8192
static uint32_t prof_addr[PROF_N], prof_count[PROF_N];
int i960_profile;
static void prof_hit(uint32_t a)
{
    unsigned h = (a >> 2) * 2654435761u >> 19;
    for (unsigned k = 0; k < PROF_N; k++, h = (h + 1) & (PROF_N - 1)) {
        if (prof_addr[h] == a) { prof_count[h]++; return; }
        if (!prof_addr[h]) { prof_addr[h] = a; prof_count[h] = 1; return; }
    }
}
void i960_profile_dump(int top)
{
    for (int t = 0; t < top; t++) {
        unsigned best = 0, bi = 0;
        for (unsigned i = 0; i < PROF_N; i++) if (prof_count[i] > best) { best = prof_count[i]; bi = i; }
        if (!best) break;
        printf("  %08x  %u calls\n", prof_addr[bi], best);
        prof_count[bi] = 0;
    }
}


void dbg_call(I960 *c, uint32_t target);
void i960_call(I960 *c, uint32_t target, uint32_t ret)
{
    dbg_call(c, target);
    {   /* DEBUG: I960_TEXTFN=<hex>: print the string at g0 for every call of that function (the game's text print) */
        static uint32_t tf = 1; if (tf == 1) { const char *e = getenv("I960_TEXTFN"); tf = e ? (uint32_t)strtoul(e, NULL, 16) : 0; }
        if (tf && target == tf) {
            static char last[96]; char s[96]; int n = 0;
            for (uint32_t a = c->r[16]; n < 95; a++) { uint32_t ch = rd8(c, a); if (!ch) break; s[n++] = (char)ch; }
            s[n] = 0;
            if (strcmp(s, last)) { fprintf(stderr, "text @%08x: \"%s\"\n", c->r[16], s); strcpy(last, s); }
        }
    }
    if (i960_profile) prof_hit(target);
    if (vrcol_fn[0] && (target == vrcol_fn[0] || target == vrcol_fn[1] || target == vrcol_fn[2])) {   /* colour ramp loaders: src/board/vrcol.c */
        extern void vrcol_loaded(uint32_t fn, uint32_t row, uint32_t src);
        uint32_t row = c->r[16], src = c->r[17];
        do_call(c, target, ret, 0, 0);
        i960_run_fn(c);
        vrcol_loaded(target, row, src);
        return;
    }
    do_call(c, target, ret, 0, 0);
    i960_run_fn(c);
}

void i960_ret(I960 *c)
{
    uint32_t type = c->r[I960_PFP] & 7, x = 0, y = 0;
    if (type == 7) {
        x = rd32(c, c->r[I960_FP] - 16);
        y = rd32(c, c->r[I960_FP] - 12);
    } else if (type != 0) {
        i960_fatal(c, c->ip, "unsupported return type");
    }
    c->r[I960_FP] = c->r[I960_PFP] & ~0x3fu;
    for (int i = 0; i < 16; i++) c->r[i] = rd32(c, c->r[I960_FP] + 4u * (uint32_t)i);
    c->ip = c->r[I960_RIP];
    if (type == 7) {
        c->ac = y;
        c->pc = x;
        c->irq_nest--;
        c->next_event = 0;   /* look for further pending interrupts at the next poll */
    }
}

void i960_calls(I960 *c, uint32_t n, uint32_t ret)
{
    uint32_t t = rd32(c, c->sat + 152);
    t = rd32(c, t + 48 + n * 4);
    if (t & 3) i960_fatal(c, c->ip, "supervisor system call");
    i960_call(c, t, ret);
}

/* ---- interrupts (MAME's normal-mode handling of the four external lines) ---- */
static int irq_line_state[4];
static int imm_irq, imm_vector, imm_pri;

static void take_interrupt(I960 *c, int vector, int lvl)
{
    uint32_t int_tab = rd32(c, c->prcb + 20);
    uint32_t int_sp = rd32(c, c->prcb + 24);
    uint32_t irqv = rd32(c, int_tab + 36 + (uint32_t)(vector - 8) * 4);
    uint32_t sp = (c->pc & 0x2000) ? c->r[I960_SP] : int_sp;
    sp = ((sp + 63) & ~63u) + 64;
    uint32_t resume = c->ip;
    do_call(c, irqv, resume, 7, sp);
    wr32(c, c->r[I960_FP] - 16, c->pc);
    wr32(c, c->r[I960_FP] - 12, c->ac);
    wr32(c, c->r[I960_FP] - 8, (uint32_t)(vector - 8));
    c->pc &= ~0x001f0401u;
    c->pc |= (uint32_t)lvl << 16;
    c->pc |= 0x2002;
    int depth = ++c->irq_nest;
    while (c->irq_nest >= depth) i960_run_fn(c);
    if (c->ip != resume) i960_fatal(c, resume, "interrupt returned somewhere else");
}

static void check_pending_irqs(I960 *c)
{
    uint32_t int_tab = rd32(c, c->prcb + 20);
    int cpu_pri = (c->pc >> 16) & 0x1f;
    uint32_t pending = rd32(c, int_tab);
    static const uint32_t lvlmask[4] = { 0xff, 0xff00, 0xff0000, 0xff000000 };
    for (int lvl = 31; lvl >= 0; lvl--) {
        if (!((pending & (1u << lvl)) && (cpu_pri < lvl || lvl == 31))) continue;
        uint32_t word = (uint32_t)((lvl / 4) * 4) + 4;
        int lo = (lvl % 4) * 8, take = -1;
        uint32_t vword = rd32(c, int_tab + word);
        for (int irq = lo + 7; irq >= lo; irq--) {
            if (vword & (1u << irq)) { vword &= ~(1u << irq); wr32(c, int_tab + word, vword); take = irq; break; }
        }
        if (take == -1) { pending &= ~(1u << lvl); wr32(c, int_tab, pending); return; }
        if (!(vword & lvlmask[lvl % 4])) { pending &= ~(1u << lvl); wr32(c, int_tab, pending); }
        take_interrupt(c, take + (lvl / 4) * 32, lvl);
        return;
    }
}

static void check_immediate_irqs(I960 *c)
{
    int cpu_pri = (c->pc >> 16) & 0x1f;
    if (imm_irq && (cpu_pri < imm_pri || imm_pri == 31)) {
        imm_irq = 0;
        take_interrupt(c, imm_vector, imm_pri);
    }
}

void i960_set_irq_line(I960 *c, int line, int state)
{
    if (irq_line_state[line] == state) return;
    irq_line_state[line] = state;
    if (!state) return;
    int vector = (int)((c->icr >> (8 * line)) & 0xff);
    if (!vector) return;
    int pri = vector / 8, cpu_pri = (c->pc >> 16) & 0x1f;
    if ((cpu_pri < pri || pri == 31) && !imm_irq) {
        imm_irq = 1; imm_vector = vector; imm_pri = pri;
    } else {
        uint32_t int_tab = rd32(c, c->prcb + 20);
        wr32(c, int_tab, rd32(c, int_tab) | (1u << pri));
        uint32_t word = (uint32_t)(vector / 32) * 4 + 4;
        wr32(c, int_tab + word, rd32(c, int_tab + word) | (1u << (vector % 32)));
    }
    c->next_event = 0;
}

void m2_scheduler(I960 *c);   /* board: advances devices to c->cycles, sets c->next_event */

void i960_event(I960 *c)
{
    m2_scheduler(c);
    check_immediate_irqs(c);
    check_pending_irqs(c);
}

/* ---- IAC / special registers ---- */
void i960_synmov(I960 *c, uint32_t dst, uint32_t src)
{
    if (dst == 0xff000004) c->icr = rd32(c, src);
    else wr32(c, dst, rd32(c, src));
    c->ac = (c->ac & ~7u) | 2;
}

int i960_synmovq(I960 *c, uint32_t dst, uint32_t src)
{
    c->ac = (c->ac & ~7u) | 2;
    if (dst != 0xff000010) {
        for (uint32_t i = 0; i < 16; i += 4) wr32(c, dst + i, rd32(c, src + i));
        return 0;
    }
    uint32_t iac0 = rd32(c, src), iac1 = rd32(c, src + 4), iac2 = rd32(c, src + 8), iac3 = rd32(c, src + 12);
    switch (iac0 >> 24) {
    case 0x41: check_pending_irqs(c); return 0;
    case 0x80: wr32(c, iac1, c->sat); wr32(c, iac1 + 4, c->prcb); return 0;
    case 0x93: c->sat = iac1; c->prcb = iac2; c->ip = iac3; return 1;
    case 0x40: case 0x89: case 0x8f: case 0x91: case 0x92: return 0;
    default: i960_fatal(c, src, "unknown IAC"); return 0;
    }
}

uint32_t i960_modpc(I960 *c, uint32_t mask, uint32_t val)
{
    uint32_t old = c->pc;
    c->pc = (c->pc & ~mask) | (val & mask);
    if (((old >> 16) & 0x1f) > ((c->pc >> 16) & 0x1f)) c->next_event = 0;
    return old;
}

/* movre: extended-real moves, as MAME (fp registers are doubles) */
static void dbl_to_ext(double v, uint32_t *w)
{
    uint64_t bits; memcpy(&bits, &v, 8);
    uint32_t sign = (uint32_t)(bits >> 63) << 15, e;
    uint64_t frac;
    if (v != v || isinf(v)) { frac = (1ull << 63) | ((bits & 0x000fffffffffffffull) << 11); e = 0x7fff; }
    else if (v == 0.0) { frac = 0; e = 0; }
    else { int ex; double m = frexp(fabs(v), &ex); frac = (uint64_t)ldexp(m, 64); e = (uint32_t)(ex - 1 + 16383); }
    w[0] = (uint32_t)frac; w[1] = (uint32_t)(frac >> 32); w[2] = sign | e;
}
static double ext_to_dbl(const uint32_t *w)
{
    uint64_t frac = w[0] | ((uint64_t)w[1] << 32);
    uint32_t e = w[2] & 0x7fff;
    double v;
    if (e == 0x7fff) {
        if (!(frac << 1)) v = INFINITY;
        else { uint64_t b = 0x7ff8000000000000ull | ((frac & 0x7fffffffffffffffull) >> 11); memcpy(&v, &b, 8); }
    } else v = ldexp((double)frac, (int)(e ? e : 1) - 16383 - 63);
    return (w[2] & 0x8000) ? -v : v;
}
void i960_movre(I960 *c, uint32_t op)
{
    uint32_t v[3];
    if (!(op & 0x800)) { int s = op & 0x1c; v[0] = c->r[s]; v[1] = c->r[s + 1]; v[2] = c->r[s + 2] & 0xffff; }
    else { int i = op & 0x1f; dbl_to_ext(i < 4 ? c->fp[i] : (i == 0x16 ? 1.0 : 0.0), v); }
    if (!(op & 0x2000)) { int d = (op >> 19) & 0x1c; c->r[d] = v[0]; c->r[d + 1] = v[1]; c->r[d + 2] = v[2]; }
    else if (!(op & 0x00e00000)) c->fp[(op >> 19) & 3] = ext_to_dbl(v);
    else i960_fatal(c, c->ip, "movre to literal");
}

/* ---- dispatch ---- */
static i960_fn lookup(uint32_t a)
{
    static uint32_t cache_a[4096];
    static i960_fn cache_f[4096];
    unsigned h = (a >> 2) & 4095;
    if (cache_f[h] && cache_a[h] == a) return cache_f[h];
    int lo = 0, hi = i960_entry_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (i960_entries[mid].addr == a) { cache_a[h] = a; cache_f[h] = i960_entries[mid].fn; return cache_f[h]; }
        if (i960_entries[mid].addr < a) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

void i960_run_fn(I960 *c)
{
    i960_fn f = lookup(c->ip);
    if (!f) {
        FILE *fl = fopen(missing_log, "a");
        if (fl) { fprintf(fl, "%x\n", c->ip); fclose(fl); }
        fprintf(stderr, "i960: no compiled code at %08x (added to %s; re-run the recompiler)\n", c->ip, missing_log);
        exit(3);
    }
    f(c);
}

void i960_run(I960 *c)
{
    for (;;) i960_run_fn(c);
}

void i960_fatal(I960 *c, uint32_t addr, const char *what)
{
    fprintf(stderr, "i960 fatal at %08x: %s (ip %08x, fp %08x, cycles %lld)\n", addr, what, c->ip, c->r[I960_FP], (long long)c->cycles);
    exit(4);
}

void i960_bad_entry(I960 *c, uint32_t fn)
{
    FILE *fl = fopen(missing_log, "a");
    if (fl) { fprintf(fl, "%x\n", c->ip); fclose(fl); }
    fprintf(stderr, "i960: %08x is not a resume point of function %08x (added to %s)\n", c->ip, fn, missing_log);
    exit(3);
}

/* ---- DEBUG (von-decomp measurement build) ----
   M2_WW="lo-hi,..." / M2_RW="lo-hi,...": log writes / reads of [lo,hi) with the PC of the instruction;
   M2_DBGF="f0-f1": only in frames f0..f1; M2_CALLS=1: log every call (pc -> target, g0..g3) in that window.
   Output: stderr, one line per access: "W frame pc addr size value" / "R ..." / "C frame pc target g0 g1 g2 g3". */
uint32_t i960_dbg_pc;
int dbg_wn, dbg_rn, dbg_calls;
uint64_t dbg_frame;
static uint32_t dbg_w[16][2], dbg_r[16][2];
static uint64_t dbg_f0, dbg_f1 = ~0ull;
static int dbg_parse(const char *e, uint32_t (*r)[2])
{
    int n = 0;
    while (e && *e && n < 16) {
        char *q;
        r[n][0] = (uint32_t)strtoul(e, &q, 16);
        r[n][1] = (*q == '-') ? (uint32_t)strtoul(q + 1, &q, 16) : r[n][0] + 4;
        n++;
        e = *q ? q + 1 : q;
    }
    return n;
}
void dbg_init(void)
{
    const char *e;
    dbg_wn = dbg_parse(getenv("M2_WW"), dbg_w);
    dbg_rn = dbg_parse(getenv("M2_RW"), dbg_r);
    dbg_calls = getenv("M2_CALLS") != NULL;
    if ((e = getenv("M2_DBGF"))) { char *q; dbg_f0 = strtoull(e, &q, 10); dbg_f1 = *q == '-' ? strtoull(q + 1, NULL, 10) : dbg_f0; }
}
void dbg_hit(int w, uint32_t a, uint32_t v, int size)
{
    if (dbg_frame < dbg_f0 || dbg_frame > dbg_f1) return;
    int n = w ? dbg_wn : dbg_rn;
    uint32_t (*r)[2] = w ? dbg_w : dbg_r;
    for (int i = 0; i < n; i++)
        if (a >= r[i][0] && a < r[i][1]) { fprintf(stderr, "%c %llu %06x %08x %d %08x\n", w ? 'W' : 'R', (unsigned long long)dbg_frame, i960_dbg_pc, a, size, v); return; }
}
void dbg_call(I960 *c, uint32_t target)
{
    if (!dbg_calls || dbg_frame < dbg_f0 || dbg_frame > dbg_f1) return;
    fprintf(stderr, "C %llu %06x %06x %08x %08x %08x %08x\n", (unsigned long long)dbg_frame, i960_dbg_pc, target, c->r[16], c->r[17], c->r[18], c->r[19]);
}
