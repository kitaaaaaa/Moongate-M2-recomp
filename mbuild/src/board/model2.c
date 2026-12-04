/* Sega Model 2B-CRX board for the recompiled arcade Virtual-On (measurement build): memory map, copro (SHARC, high-level), geometrizer
 * FIFO, interrupts, timers, vblank, link board, I/O board, sound UART. From the Power Sled port (J:\powersled),
 * itself adapted from the Motor Raid port's
 * Model 2A board (J:\Motoraid src/board/model2.c, HEAD d51b78e); the 2B differences follow MAME's
 * model2b_crx_mem (model2.cpp). Devices not written yet are RAM-backed stubs that count their accesses. */
#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "../cpu/i960.h"
#include "model2.h"
#include "m2io.h"
#include "billboard.h"
#include "../snd/sndboard.h"

#define CPU_HZ 25000000
#define FRAME_CYCLES (CPU_HZ / 16000000.0 * 656 * 424)   /* 16 MHz pixel clock, 656 x 424 (as Motor Raid) */

M2 m2;

/* ---------------- ROM loading (MAME ROM_START powsled / powsledr) ---------------- */
static uint8_t *load_file(const char *dir, const char *name, size_t want)
{
    char p[512];
    snprintf(p, sizeof p, "%s/%s", dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) { fprintf(stderr, "missing ROM %s\n", p); exit(2); }
    uint8_t *b = malloc(want);
    size_t n = fread(b, 1, want, f);
    fclose(f);
    if (n != want) { fprintf(stderr, "ROM %s: %zu bytes, expected %zu\n", p, n, want); exit(2); }
    return b;
}

/* ROM_LOAD32_WORD pair: 16-bit halves interleaved into 32-bit words */
static void load32_word(uint8_t *dst, const char *dir, const char *even, const char *odd, size_t each)
{
    uint8_t *e = load_file(dir, even, each), *o = load_file(dir, odd, each);
    for (size_t i = 0; i < each; i += 2) {
        memcpy(dst + i * 2, e + i, 2);
        memcpy(dst + i * 2 + 2, o + i, 2);
    }
    free(e); free(o);
}

static void load_roms(const char *dir)   /* MAME ROM_START( vonu ) */
{
    m2.prog = calloc(1, 0x200000);
#ifdef VONR   /* the Relay set (MAME vonr): only the lower program ROMs differ (docs/notes.md "Relay set") */
    load32_word(m2.prog + 0x000000, dir, "epr-18671.15", "epr-18672.16", 0x80000);
#else
    load32_word(m2.prog + 0x000000, dir, "epr-18828b.15", "epr-18829b.16", 0x80000);
#endif
    load32_word(m2.prog + 0x100000, dir, "epr-18666.13", "epr-18667.14", 0x80000);
    m2.data = calloc(1, 0x2000000);
    load32_word(m2.data + 0x000000, dir, "mpr-18648.11", "mpr-18649.12", 0x400000);
    load32_word(m2.data + 0x800000, dir, "mpr-18650.9", "mpr-18651.10", 0x400000);
    m2.copro_data = calloc(1, 0x800000);
    load32_word((uint8_t *)m2.copro_data, dir, "mpr-18662.29", "mpr-18663.30", 0x200000);
    m2.polygon_rom = malloc(0x1000000);
    memset(m2.polygon_rom, 0xff, 0x1000000);
    load32_word((uint8_t *)m2.polygon_rom + 0x000000, dir, "mpr-18654.17", "mpr-18655.21", 0x400000);
    load32_word((uint8_t *)m2.polygon_rom + 0x800000, dir, "mpr-18656.18", "mpr-18657.22", 0x400000);
    m2.texture_rom = malloc(0x1000000);
    memset(m2.texture_rom, 0xff, 0x1000000);
    load32_word((uint8_t *)m2.texture_rom + 0x000000, dir, "mpr-18660.27", "mpr-18658.25", 0x200000);
    load32_word((uint8_t *)m2.texture_rom + 0x800000, dir, "mpr-18661.28", "mpr-18659.26", 0x200000);
}

/* ---------------- memory map ---------------- */
static void map_direct(uint32_t lo, uint32_t size, uint8_t *mem, uint32_t memsize, int writable)
{
    for (uint32_t a = lo; a < lo + size; a += 0x10000) {
        uint8_t *p = mem + ((a - lo) % memsize);
        m2.cpu.rpage[a >> 16] = p;
        m2.cpu.wpage[a >> 16] = writable ? p : NULL;
    }
}

/* RAM-backed stub storage for unimplemented devices, one 64 KB page each, allocated on use */
static uint8_t *stub_page(uint32_t a)
{
    uint32_t pg = a >> 16;
    if (!m2.stub[pg]) m2.stub[pg] = calloc(1, 0x10000);
    return m2.stub[pg];
}

static void stub_count(uint32_t a, int write)
{
    uint32_t pg = a >> 16;
    if (write) m2.stub_writes[pg]++; else m2.stub_reads[pg]++;
}

/* ---------------- copro (SHARC): the recompiled program ----------------
 * MAME model2b: 0x884000 FIFO (program words while 0x980000 bit 31 is set), 0x880000 function port,
 * 0x8C0000 SHARC IOP registers, 0x980000 control, 0x980004 output-FIFO-empty, 0x980014 status.
 * The program itself is recompiled from the ROM (tools/sharcrecomp.py); the upload is only counted. */
void copro_von_run(SH *c);
static void copro_run(void) { if (!m2.copro->halted) copro_von_run(m2.copro); }

static uint32_t copro_fifo_read(void)
{
    if (!sh_avail(m2.copro)) {
        if (m2.copro_starve++ < 10)
            fprintf(stderr, "copro: i960 read an empty output FIFO (ip %08x, copro pc %05x%s)\n", m2.cpu.ip, m2.copro->pc,
                    m2.copro->halted ? ", halted" : "");
        return 0;
    }
    m2.copro_out++;
    return sh_pop(m2.copro);
}

static void copro_push_word(uint32_t v)
{
    {   /* DEBUG: M2_COPROLOG=<file>:<words>: write the first words sent to the copro (hex, one per line) */
        static FILE *lf; static long left = -1;
        if (left == -1) { const char *e = getenv("M2_COPROLOG"); left = 0;
            if (e) { char fn[512]; long n = 0; const char *k = strrchr(e, ':');
                if (k && k > e + 1) { snprintf(fn, sizeof fn, "%.*s", (int)(k - e), e); n = atol(k + 1); lf = fopen(fn, "w"); left = n; } } }
        if (lf && left > 0) { fprintf(lf, "%08X\n", v); if (--left == 0) fclose(lf); }
    }
    m2.copro_in++;
    sh_push(m2.copro, v);
    copro_run();
}

static void copro_ctl1_write(uint32_t v)
{
    if ((v ^ m2.coproctl) == 0x80000000u) {
        if (v & 0x80000000u) m2.coprocnt = 0;
        else {
            fprintf(stderr, "copro: boot after %u program words (recompiled copro)\n", m2.coprocnt);
            memset(m2.copro, 0, sizeof *m2.copro);
            m2.copro->ext = m2.copro_data;
            m2.copro->ext_words = 0x800000 / 4;
            m2.copro->buf = (uint32_t *)m2.bufferram;   /* 0x20000 bytes = 0x8000 words */
            m2.copro->pc = 0x20005;
            copro_run();
        }
    }
    m2.coproctl = v;
}

/* ---------------- interrupts / timers ---------------- */
static void irq_update(void)
{
    i960_set_irq_line(&m2.cpu, 0, (m2.intreq & 0x001) != 0);
    i960_set_irq_line(&m2.cpu, 1, (m2.intreq & 0x002) != 0);
    i960_set_irq_line(&m2.cpu, 2, (m2.intreq & 0x3fc) != 0);
    i960_set_irq_line(&m2.cpu, 3, (m2.intreq & 0xc00) != 0);
}

static uint32_t timer_read(int i)
{
    if (m2.timerrun[i]) {
        int64_t el = m2.cpu.cycles - m2.timerstart[i];
        m2.timervals[i] = m2.timerorig[i] - (uint32_t)el;
    }
    return m2.timervals[i];
}

static void timer_write(int i, uint32_t v)
{
    m2.timervals[i] = m2.timerorig[i] = v;
    m2.timerstart[i] = m2.cpu.cycles;
    m2.timerrun[i] = 1;
    m2.cpu.next_event = 0;
}

static void uart_pins(void);
static void comm_tick(void);
static int link_node;

/* PORT CHANGE (the user's choice, 2026-12-03; docs/notes.md "Launch sequence ocean colour"): the launch after the
 * machine confirm issues no colour request for the ocean (rows 29/61/93), so it showed the last attract stage's colours.
 * On the frame the select block's phase (+0x0C, block 0x51C5B0 + [0x51C850]*0x54) turns 1 in mode 4 game state 4, load
 * colour-table row 29 from the power-on data 0x2FB6FD0 exactly as 0xE2C80 does (0xE2D70 / request 0xC): 64 RGB triples,
 * each byte through the u16 table 0x5775B0, stored at entries i and i+128 of the R, G and B rows.
 * User (2026-12-04): after a continue the launch sky horizon was black. Measured (workflow wf_19a834fa-1f2, runs h1 / t1):
 * the horizon strip uses rows 21/53/85 (colour base 0x186) and the splash rows 25/57/89, which the launch never loads
 * either: after a continue they held the continue screen's request 0x12 (0x2FB7F90, black), after attract the attract
 * stage's. Rows 21 and 25 are now loaded from the power-on sources 0x2FB6CD0 / 0x2FB7E10 too, as request 0xC (0xE3470)
 * does; test build: the horizon 709aff in both launches (was 311800 / 000000). */
static void launch_colours(void)
{
    static uint32_t prev_phase;
    uint32_t mode = *(uint32_t *)(m2.workram + 0x39F4) & 15, gs = *(uint32_t *)(m2.workram + 0x3A00);
    uint32_t n = *(uint32_t *)(m2.workram + 0x1C850);
    uint32_t phase = (mode == 4 && gs == 4 && n < 8) ? *(uint32_t *)(m2.workram + 0x1C5B0 + n * 0x54 + 0x0C) : 0;
    if (phase == 1 && prev_phase != 1) {
        static const struct { int row; uint32_t src; } ld[3] = { { 21, 0x2FB6CD0 }, { 25, 0x2FB7E10 }, { 29, 0x2FB6FD0 } };
        for (int k = 0; k < 3; k++) {
            const uint8_t *s = m2.data + (ld[k].src - 0x2000000);
            for (int ch = 0; ch < 3; ch++)
                for (int i = 0; i < 64; i++) {
                    uint16_t v = *(uint16_t *)(m2.workram + 0x775B0 + 2 * s[3 * i + ch]);
                    uint8_t *row = m2.xlat_page + ch * 0x4000 + ld[k].row * 0x200;
                    memcpy(row + 2 * i, &v, 2);
                    memcpy(row + 0x100 + 2 * i, &v, 2);
                }
        }
    }
    prev_phase = phase;
}

void m2_scheduler(I960 *c)
{
    int64_t now = c->cycles, next = (int64_t)m2.next_vblank;
    uart_pins();
    {   /* the sound board's thread follows the main board's time (src/snd/sndboard.c) */
        extern volatile double snd_main_seconds, snd_seconds; extern int snd_headless, snd_started;
        snd_main_seconds = (double)c->cycles / CPU_HZ;
        /* headless test: keep both boards in lockstep so recordings line up with the game */
        if (snd_started && snd_headless) while (snd_seconds < snd_main_seconds - 0.03) Sleep(0);
    }
    for (int i = 0; i < 4; i++) {
        if (!m2.timerrun[i]) continue;
        int64_t due = m2.timerstart[i] + (int64_t)m2.timerorig[i];
        if (now >= due) {
            m2.timerrun[i] = 0;
            m2.timervals[i] = 0xfffff;
            uint32_t line = 1u << (i + 2);
            if (m2.intena & line) { m2.intreq |= line; irq_update(); }
        } else if (due < next) next = due;
    }
    if (now >= (int64_t)m2.next_vblank) {
        m2.frame++;
        m2.next_vblank += FRAME_CYCLES;
        /* 60 Hz mode or even frame: the geometrizer starts a new frame (MAME screen_vblank -> geo_parse) */
        if ((m2.videocontrol & 1) == 0 || (m2.frame & 1) == 0) {
            M2GeoSources src = { (const uint32_t *)m2.bufferram, m2.geo_read_start, m2.polygon_rom, 0x1000000 / 4 - 1,
                                 m2.texture_rom, 0x1000000 / 2 - 1, m2.xlat_page[0xc000] };
            m2geo_parse(&src, &m2.geo_frame);
            m2.geo_frames++;
        }
        if (m2.intena & 1) { m2.intreq |= 1; irq_update(); }
        if (link_node >= 0) comm_tick();   /* MAME: m_m2comm->check_vint_irq() after the vblank interrupt */
#ifndef VONR   /* vonu RAM addresses; not checked for the Relay program */
        launch_colours();
        { extern void vrcol_frame(void); vrcol_frame(); }   /* VR colours (src/board/vrcol.c) */
#endif
        billboard_run(FRAME_CYCLES / CPU_HZ);
        if (m2.on_frame) m2.on_frame();
        next = (int64_t)m2.next_vblank;
        for (int i = 0; i < 4; i++)
            if (m2.timerrun[i] && m2.timerstart[i] + (int64_t)m2.timerorig[i] < next)
                next = m2.timerstart[i] + (int64_t)m2.timerorig[i];
    }
    c->next_event = next;
}

/* ---------------- link board: network link (src/board/netlink.c) ----------------
 * 0x1a00000-0x1a03fff shared RAM, 0x1a04000 CN (enable), 0x1a04002 FG (flag); mirror 0x10000.
 * The real board (Z80 + uPD72103A ring) is not emulated (user's choice, 2026-12-03). The shared RAM is filled as the
 * board's firmware leaves it (docs/sections/link_board.md); the transport is TCP (netlink.c).
 * Options (m2_link_arg): --master[=port], --slave=host[:port], --relay=host[:port], --link-delay=frames.
 * M2_LINK=<name>:<n> (the measurement tools): n 0 hosts on a port made from the name, others connect to it on this
 * computer; the role is the one in the game's backup settings, and the boot waits up to 10 s for the network. */
#include "netlink.h"
static uint8_t comm_shared[0x4000];
static uint8_t comm_cn, comm_fg, comm_zfg;
static int link_node = -1;       /* -1: no link board fitted (CN reads bit 0 set) */
static int link_force;           /* --master 1, --slave 2, --relay 3: role asked for on the command line */
static int link_host_port = -1;  /* >= 0: host the hub on this port */
static char link_peer[256];      /* host to connect to */
static int link_peer_port = NL_PORT, link_wait, link_delay, link_log;
static int link_up, link_mode, link_mode_written, link_ready_sent, link_waited;
static uint32_t link_gen, link_e;

int m2_link_on(void) { return link_node >= 0; }
const char *m2_title(void)
{
#ifdef VONR
    return "Virtual-On Relay (measurement build)";
#else
    return "Virtual-On (measurement build)";
#endif
}

static void link_hostport(const char *s, char *host, size_t n, int *port)
{
    const char *c = strrchr(s, ':');
    if (c && strchr(s, ':') == c) { snprintf(host, n, "%.*s", (int)(c - s), s); *port = atoi(c + 1); }   /* host:port */
    else if (s[0] == '[' && c && c[-1] == ']') { snprintf(host, n, "%.*s", (int)(c - s - 2), s + 1); *port = atoi(c + 1); }   /* [v6]:port */
    else snprintf(host, n, "%s", s);
}

int m2_link_arg(const char *a)   /* 1 if a is a link option */
{
    if (!strcmp(a, "--master")) { link_force = 1; link_host_port = NL_PORT; }
    else if (!strncmp(a, "--master=", 9)) { link_force = 1; link_host_port = atoi(a + 9); }
    else if (!strncmp(a, "--slave=", 8)) { link_force = 2; link_hostport(a + 8, link_peer, sizeof link_peer, &link_peer_port); }
    else if (!strncmp(a, "--relay=", 8)) { link_force = 3; link_hostport(a + 8, link_peer, sizeof link_peer, &link_peer_port); }
    else if (!strncmp(a, "--link-delay=", 13)) link_delay = atoi(a + 13);
    else return 0;
    return 1;
}

const char *m2_link_desc(void)
{
    static char d[300];
    if (link_force == 1) snprintf(d, sizeof d, "master (port %d)", link_host_port);
    else if (link_force == 2) snprintf(d, sizeof d, "slave of %s", link_peer);
    else if (link_force == 3) snprintf(d, sizeof d, "relay of %s", link_peer);
    else { const char *e = getenv("M2_LINK"), *c = e ? strrchr(e, ':') : NULL; if (c) snprintf(d, sizeof d, "board %s", c + 1); else d[0] = 0; }
    return d;
}

static void link_init(void)
{
    link_log = getenv("M2_LINKLOG") != NULL;
    const char *e = getenv("M2_LINK");
    if (!link_force && e) {
        const char *colon = strrchr(e, ':');
        if (!colon) { fprintf(stderr, "M2_LINK=<name>:<board>\n"); exit(2); }
        unsigned h = 5381;
        for (const char *p = e; p < colon; p++) h = h * 33 + (uint8_t)*p;
        int port = 20000 + (int)(h % 20000);
        if (atoi(colon + 1) == 0) link_host_port = port;
        snprintf(link_peer, sizeof link_peer, "127.0.0.1");
        link_peer_port = port;
        link_wait = 1;
    }
#ifdef VONR
    if (link_force == 1 || link_force == 2) { fprintf(stderr, "the Relay program is always a relay: use --relay=<master's address>\n"); exit(2); }
#else
    if (link_force == 3) { fprintf(stderr, "--relay is for the Relay program (vonr.exe); this program is a master or a slave\n"); exit(2); }
#endif
    if (!link_force && !e) return;
    link_node = 0;
    if (link_host_port >= 0) {
        if (nl_host(link_host_port)) exit(2);
        snprintf(link_peer, sizeof link_peer, "127.0.0.1");
        link_peer_port = link_host_port;
    }
    nl_client(link_peer, link_peer_port);
}

/* --master / --slave on the normal program: when the game enables the link board (CN = 1, 0xC64FC), its role is set
 * the way link_setup 0x18920 sets it from the backup link setting (link.md): master 0x5770B1 = 1, 0x503A04 = 0;
 * slave 0x5770B1 = 2, 0x503A04 = 1. The role is printed and written to the board after this (0xC6594, 0xC6664).
 * The backup settings are not changed. */
static void link_force_role(void)
{
#ifndef VONR
    if (link_force != 1 && link_force != 2) return;
    *(uint8_t *)(m2.workram + 0x770B1) = link_force == 1 ? 1 : 2;
    *(uint32_t *)(m2.workram + 0x3A04) = link_force == 1 ? 0 : 1;
#endif
}

static void link_apply(const uint8_t *d)   /* received data at 0x2000 + [0x14] */
{
    int off = 0x2000 | (comm_shared[0x15] << 8 | comm_shared[0x14]);
    int n = NL_DATA;
    if (off + n > 0x4000) n = 0x4000 - off;
    if (n > 0) memcpy(comm_shared + off, d, (size_t)n);
    comm_zfg ^= 1;
}

#ifdef VONR
/* PORT CHANGE (user 2026-12-04: "the relay should connect to whatever board is hosting a game, master or slave,
 * single player or not"; when both boards are in separate 1P games, the one that started first). Called by the
 * patched attract scan of the Relay program (tools/i960recomp.py VONR_PATCHES, 0x22A14 in F_00022910) for each slot
 * (scanned from [0x530700]-1 down, only when [0x5032E0] == 2) with the slot's status (0x5024E4 + slot*0x700).
 * Returns -1: run the original test (0x22A14-0x22A30: take the slot on 0x20, 0x22 or 0x23); 1: take the slot
 * (FG = slot at 0x22A3C, then mode 2); 0: skip it.
 * - 0x32 is also taken. A board shows 0x32 at each new stage's robot set-up for about 140 frames (relayjoin rjA slave
 *   _sum.txt), and the relay's own state 12 starts state 7 on 0x32 (0xF48E0, 0xF4BC8). A relay that takes a slot at
 *   0x32 syncs in state 6 on the board's 0x30 and follows the fight (relayjoin rjB, poked entry). 0x30/0x31 are not
 *   taken: entering mid-fight missed the round result and left the relay in state 10 for a whole stage (rjA).
 * - A slot whose game started after the other slot's game (hub M_ORDER, netlink.c hub_start) is skipped; if either
 *   start is not known, the original order stands. */
int vonr_relay_take(int slot, int status)
{
    int orig = status == 0x20 || status == 0x22 || status == 0x23;
    if (!orig && status != 0x32) return -1;
    uint32_t st[2];
    if ((slot == 0 || slot == 1) && nl_relay_order(st)) {
        uint32_t me = st[slot], other = st[slot ^ 1];
        if (me < NL_START_UNKNOWN && other < NL_START_UNKNOWN && (int32_t)(other - me) < 0) return 0;
    }
    return orig ? -1 : 1;
}
#endif

static void comm_tick(void)   /* at vblank */
{
    if (!comm_cn) return;
    NlEvents ev;
    nl_poll(&ev);
    if (ev.reconnected) link_ready_sent = 0;
    if (ev.down && link_up) {
        link_up = 0; comm_shared[0] = 0xFF;
        fprintf(stderr, "link: network down (frame %llu)\n", (unsigned long long)m2.frame);
    }
    if (ev.up && link_ready_sent) {
        link_up = 1; link_gen = ev.gen; link_e = 0;
        comm_shared[0] = 1; comm_shared[2] = (uint8_t)ev.id; comm_shared[3] = (uint8_t)ev.count; comm_shared[4] = (uint8_t)ev.relup;
        fprintf(stderr, "link: network up, node id %d of %d (frame %llu)\n", ev.id, ev.count, (unsigned long long)m2.frame);
    }
    if (!link_up) {
        comm_zfg ^= 1;   /* the boot handshake (0xC6504 / 0xC6644) waits for FG bit 7 to change */
        if (link_mode_written && !link_ready_sent && nl_connected()) { nl_ready(link_mode); link_ready_sent = 1; }
        if (link_wait && link_ready_sent && !link_waited) { link_waited = 1; nl_wait_up(10000); }
        return;
    }
    static uint8_t d[NL_DATA];
    if (link_mode != 0) {   /* player: lockstep */
        nl_block(link_gen, link_e, comm_shared + 0x2000);
        if (link_e >= (uint32_t)link_delay) {
            int r = nl_take(link_e - (uint32_t)link_delay, d, 30000);
            if (r <= 0) {
                link_up = 0; comm_shared[0] = 0xFF;
                fprintf(stderr, "link: %s (frame %llu)\n", r < 0 ? "network down" : "no data for 30 s, link dropped", (unsigned long long)m2.frame);
                if (!r) { nl_reset(); link_ready_sent = 0; }
                return;
            }
            link_apply(d);
        }
        link_e++;
    } else if (nl_take(NL_ANY, d, 0) > 0) link_apply(d);   /* relay: watches, never holds the players up */
}

static void cn_write(uint8_t v)
{
    comm_cn = v & 1;
    if (link_node < 0) { if (!comm_cn) comm_zfg = comm_cn = comm_fg = 0; return; }
    if (link_up || link_ready_sent) nl_reset();
    link_up = link_ready_sent = link_mode_written = link_waited = 0;
    if (!comm_cn) { comm_zfg = comm_fg = 0; return; }
    if (link_log) fprintf(stderr, "link: frame %llu CN=1\n", (unsigned long long)m2.frame);
    memset(comm_shared, 0, sizeof comm_shared);   /* as MAME's cn_w: frame size 0x0E00 at [0x12] */
    comm_shared[0x01] = 0x02;
    comm_shared[0x12] = 0x00; comm_shared[0x13] = 0x0e;
    comm_shared[0x14] = 0xc0; comm_shared[0x15] = 0x01;
    link_force_role();
    comm_zfg ^= 1;   /* MAME's cn_w runs comm_tick, which flips ZFG: the game spins on FG bit 7 right after CN = 1 (0xC6504) */
}

static void comm_byte_read(uint32_t a, uint8_t *v)
{
    if (link_node < 0) { *v = 0xff; return; }   /* no link board fitted unless a link option or M2_LINK is given */
    uint32_t o = a & 0xffff;
    if (o < 0x4000) *v = comm_shared[o];
    else if (o == 0x4000) *v = (uint8_t)(comm_cn | 0xfe);
    else if (o == 0x4002) *v = (uint8_t)(comm_fg | (uint8_t)(~comm_zfg << 7) | 0x7e);   /* as MAME's fg_r */
    else *v = 0;
    { static unsigned n; if (link_log && o == 0x4002 && comm_cn && ++n < 30) fprintf(stderr, "link: frame %llu FG read %02x\n", (unsigned long long)m2.frame, *v); }
}

static void comm_byte_write(uint32_t a, uint8_t v)
{
    uint32_t o = a & 0xffff;
    { static unsigned n; if (link_log && ++n < 60) fprintf(stderr, "link: frame %llu write %04x = %02x\n", (unsigned long long)m2.frame, o, v); }
    if (o < 0x4000) {
        comm_shared[o] = v;
        if (o == 1 && comm_cn) {   /* the game's mode byte: 0 relay, 1 master, 2 slave */
            if (link_ready_sent && v != link_mode) { nl_reset(); link_ready_sent = link_up = 0; }
            link_mode = v; link_mode_written = 1;
        }
    }
    else if (o == 0x4000) cn_write(v);
    else if (o == 0x4002) comm_fg = v & 1;
}

/* ---------------- geometrizer FIFO (MAME geo_w / geo_prg_w / geo_ctl1_w) ----------------
 * On 2B the geometrizer is a SHARC as well; its program upload (0x804000 while 0x980008 bit 31 is set,
 * IOP at 0x840000) is counted and ignored, as in MAME, and its command list is parsed by src/video/m2geo.c. */
uint32_t geo_chain[0x8000][4];   /* capture: return addresses of the routines that wrote each list word */
static void push_geo(uint32_t v)
{
    uint32_t *ch = geo_chain[(m2.geo_write_start / 4) & 0x7fff], fp = m2.cpu.r[0] & ~0x3fu;
    for (int i = 0; i < 4; i++) { ch[i] = fp ? rd32(&m2.cpu, fp + 8) : 0; fp = fp ? rd32(&m2.cpu, fp) & ~0x3fu : 0; }
    ((uint32_t *)m2.bufferram)[(m2.geo_write_start / 4) & 0x7fff] = v;
    m2.geo_write_start += 4;
}

static void geo_reg_write(uint32_t address, uint32_t data)
{
    if (address < 0x1000) {
        if (data & 0x80000000u) {
            push_geo((data & 0x800fffffu) | (((address >> 4) & 0x3f) << 23));
        } else if ((address & 0xf) == 0) {
            uint32_t r = (data & 0x000fffffu) | (((address >> 4) & 0x3f) << 23);
            if (((address >> 4) & 0xc0) && ((address >> 4) & 0x3f) == 1)
                r |= ((address >> 10) & 3) << 29;   /* eye mode */
            push_geo(r);
        }
    } else if (address == 0x1008) m2.geo_write_start = data & 0xfffff;
    else if (address == 0x3008) m2.geo_read_start = data & 0xfffff;
    else if (m2.geo_badreg++ < 10) fprintf(stderr, "geo: write %08x = %08x\n", 0x800000 + address, data);
}

/* ---------------- sound UART (i8251) at 0x9C0000 (2B: data at +0, status/command at +4, byte lane 0) --------
 * The other side is the sound board (src/snd/sndboard.c); the transmitter is timed on the main board's clock. */
static struct { int next_mode; uint8_t mode, cmd, rx_data; int rx_full, txrdy_pin, rxrdy_pin;
                int hold_full; uint8_t hold; int64_t shift_until; } U = { 1 };
#define UART_CHAR_CYCLES (CPU_HZ * 10 / 31250)
uint32_t uart_busy_reads, uart_bytes_sent;

static void uart_tx_step(void)
{
    int64_t now = m2.cpu.cycles;
    if (U.hold_full && now >= U.shift_until) {
        snd_send_byte(U.hold);
        U.hold_full = 0;
        U.shift_until = (U.shift_until > now ? U.shift_until : now) + UART_CHAR_CYCLES;
    }
}
static void uart_fetch(void)
{
    if (!U.rx_full) { int b = snd_recv_byte(); if (b >= 0) { U.rx_data = (uint8_t)b; U.rx_full = 1; } }
}
static int uart_txrdy(void) { uart_tx_step(); return !U.hold_full; }
static uint8_t uart_status(void)
{
    uart_fetch();
    int txr = uart_txrdy();
    return (uint8_t)((txr ? 1 : 0) | (U.rx_full ? 2 : 0) | ((txr && m2.cpu.cycles >= U.shift_until) ? 4 : 0));
}
static void uart_pins(void)   /* MAME sound_ready_w: on a change of TxRDY / RxRDY, raise irq bit 10 if one is set */
{
    uart_fetch();
    int tx = (U.cmd & 1) && uart_txrdy(), rx = (U.cmd & 4) && U.rx_full;
    if (tx != U.txrdy_pin || rx != U.rxrdy_pin) {
        U.txrdy_pin = tx; U.rxrdy_pin = rx;
        if ((tx || rx) && (m2.intena & 0x400)) { m2.intreq |= 0x400; irq_update(); }
    }
}
static uint8_t uart_read(int reg)
{
    if (reg) { uint8_t st = uart_status(); if (!(st & 1)) uart_busy_reads++; return st; }
    uart_fetch();
    uint8_t v = U.rx_data;
    U.rx_full = 0;
    uart_pins();
    return v;
}
static void uart_write(int reg, uint8_t v)
{
    if (!reg) { uart_tx_step(); U.hold = v; U.hold_full = 1; uart_bytes_sent++; uart_tx_step(); uart_pins(); return; }
    if (U.next_mode) { U.mode = v; U.next_mode = 0; return; }
    if (v & 0x40) { U.next_mode = 1; v = 0x40; }
    U.cmd = v;
    uart_pins();
}

/* ---------------- MMIO ---------------- */
int m2_mmio_burst(I960 *c, uint32_t a)
{
    (void)c;
    /* MAME's BURST flag: device ranges that step; registers and FIFOs see one address.
     * Link board shared RAM 0x1a00000-0x1a03fff and its 0x10000 mirror are BURST in MAME (model2.cpp map line 1069);
     * VO moves its 0x700-byte link block with ldq/stq (0x14C4-0x1520), so without this the block never arrives. */
    if ((a & ~0x10000u) >= 0x1a00000 && (a & ~0x10000u) < 0x1a04000) return 1;
    return a >= 0x11400000 && a < 0x11410000;
}

uint32_t m2_mmio_read(I960 *c, uint32_t a, int size)
{
    (void)c;
    if (a >= 0x884000 && a < 0x888000) return copro_fifo_read();
    if (a >= 0x804000 && a < 0x808000) return 0xffffffffu;   /* MAME geo_prg_r */
    if (a >= 0x10000000 && a < 0x10200000)   /* MAME render_mode_r */
        return (((m2.render_mode >> 14) & 1) << 14) | (((m2.render_mode >> 2) & 1) << 2) | (m2.render_mode & 1);
    if (a >= 0x800000 && a < 0x804000) {
        uint32_t ad = a - 0x800000;
        return ad == 0x2008 ? m2.geo_write_start : ad == 0x3008 ? m2.geo_read_start : 0;
    }
    if (a >= 0x11400000 && a < 0x11410000) {   /* luma RAM, umask16 0x00ff: one byte per 16-bit unit */
        uint32_t v = 0;
        for (int i = 0; i < size; i++) { uint32_t b = a + (uint32_t)i; if (!(b & 1)) v |= (uint32_t)m2.lumaram[((b - 0x11400000) >> 1) & 0x7fff] << (8 * i); }
        return v;
    }
    switch (a) {
    case 0x980000: return m2.coproctl;
    case 0x980004: return sh_avail(m2.copro) ? 0 : 1;               /* MAME fifo_control_r */
    case 0x980014: return m2.coprocnt == 0 ? 0xffffffffu : 0;       /* MAME copro_status_r */
    case 0x98000c: {   /* MAME videoctl_r */
        uint32_t fn = (m2.render_mode & 4) ? (((uint32_t)m2.frame & 1) << 2) : (((uint32_t)m2.frame & 2) << 1);
        return fn | (m2.videocontrol & 3);
    }
    case 0xe80000: return m2.intreq;
    case 0xe80004: return m2.intena;
    case 0xf00000: case 0xf00004: case 0xf00008: case 0xf0000c: return timer_read((a >> 2) & 3);
    }
    if (a >= 0x9c0000 && a < 0x9c0008) return (a & 3) ? 0 : uart_read((int)((a >> 2) & 1));
    /* MAME model2b_crx_mem maps only 0x1C00000-0x1C0001F (I/O board) and 0x1C00040 (write-only) here: the rest is
       unmapped and reads 0. Virtual-On writes 0x4D to 0x1C00202 and reads it back to tell which I/O board is fitted
       (0x2730): an echo would make it skip the 315-5649 inputs (docs/tps-mod-notes.md). */
    if (a >= 0x1c00020 && a < 0x1c10000) return 0;
    if (a >= 0x1c00000 && a < 0x1c00020) {   /* 315-5649: register n at byte (n/2)*4 + (n&1)*2 */
        uint32_t v = 0;
        for (int i = 0; i < size; i++) {
            uint32_t b = a + (uint32_t)i, lane = b & 3;
            if (lane == 0 || lane == 2) v |= (uint32_t)m2io_read((int)(((b - 0x1c00000) >> 2) * 2 + (lane >> 1))) << (8 * i);
        }
        return v;
    }
    if ((a & ~0x1ffffu) == 0x1a00000) {
        uint32_t v = 0;
        for (int i = 0; i < size; i++) { uint8_t b; comm_byte_read(a + (uint32_t)i, &b); v |= (uint32_t)b << (8 * i); }
        m2.comm_reads++;
        return v;
    }
    stub_count(a, 0);
    uint8_t *p = stub_page(a);
    uint32_t v = 0;
    memcpy(&v, p + (a & 0xffff), (size_t)size);
    return v;
}

void m2_mmio_write(I960 *c, uint32_t a, uint32_t v, int size)
{
    (void)c;
    if (a >= 0x884000 && a < 0x888000) {
        if (m2.coproctl & 0x80000000u) m2.coprocnt++;   /* SHARC program upload: the HLE needs no program */
        else copro_push_word(v);
        return;
    }
    if (a >= 0x880000 && a < 0x884000) {   /* copro function port */
        copro_push_word((v & 0x800fffffu) | ((((a - 0x880000) >> 4) & 0xff) << 23));
        return;
    }
    if (a >= 0x8c0000 && a < 0x8c1000) { m2.copro_iop_writes++; return; }   /* copro SHARC IOP (DMA set-up for the upload) */
    if (a >= 0x840000 && a < 0x841000) { m2.geo_iop_writes++; return; }     /* geometrizer SHARC IOP: unmapped in MAME */
    if (a >= 0x10000000 && a < 0x10200000) { m2.render_mode = v & 0x4005; return; }
    if (a >= 0x800000 && a < 0x804000) { geo_reg_write(a - 0x800000, v); return; }
    if (a >= 0x804000 && a < 0x808000) { if (m2.geoctl & 0x80000000u) m2.geocnt++; else push_geo(v); return; }
    if (a >= 0x11400000 && a < 0x11410000) {
        for (int i = 0; i < size; i++) { uint32_t b = a + (uint32_t)i; if (!(b & 1)) m2.lumaram[((b - 0x11400000) >> 1) & 0x7fff] = (uint8_t)(v >> (8 * i)); }
        return;
    }
    switch (a) {
    case 0x980000: copro_ctl1_write(v); return;
    case 0x980020: return;   /* MAME: bank control, set to 0 during the SHARC upload */
    case 0x98000c: m2.videocontrol = v; return;
    case 0x980008: if ((v ^ m2.geoctl) == 0x80000000u && (v & 0x80000000u)) m2.geocnt = 0; m2.geoctl = v; return;
    case 0xe80000: m2.intreq &= v; irq_update(); return;
    case 0xe80004: m2.intena = v; if ((v & 0x400) && (U.txrdy_pin || U.rxrdy_pin)) { m2.intreq |= 0x400; irq_update(); } return;
    case 0xf00000: case 0xf00004: case 0xf00008: case 0xf0000c: timer_write((a >> 2) & 3, v); return;
    }
    if (a < 0x200000) return;   /* ROM */
    if (a >= 0x9c0000 && a < 0x9c0008) { if (!(a & 3)) uart_write((int)((a >> 2) & 1), (uint8_t)v); return; }
    if (a >= 0x1c00020 && a < 0x1c10000) return;   /* unmapped (see m2_mmio_read) */
    if (a >= 0x1c00000 && a < 0x1c00020) {
        for (int i = 0; i < size; i++) {
            uint32_t b = a + (uint32_t)i, lane = b & 3;
            if (lane == 0 || lane == 2) m2io_write((int)(((b - 0x1c00000) >> 2) * 2 + (lane >> 1)), (uint8_t)(v >> (8 * i)));
        }
        return;
    }
    if ((a & ~0x1ffffu) == 0x1a00000) {
        for (int i = 0; i < size; i++) comm_byte_write(a + (uint32_t)i, (uint8_t)(v >> (8 * i)));
        m2.comm_writes++;
        return;
    }
    stub_count(a, 1);
    memcpy(stub_page(a) + (a & 0xffff), &v, (size_t)size);
}

/* ---------------- setup ---------------- */
void save_backup(void)
{
    const char *p = getenv("M2_BACKUP");
    FILE *f = p ? fopen(p, "wb") : NULL;
    if (f) { fwrite(m2.backup, 1, 0x10000, f); fclose(f); }
}

void m2_init(const char *romdir, const char *eeprom_path)
{
    m2io_init(eeprom_path);
    load_roms(romdir);
    { extern void vrcol_init(int relay);
#ifdef VONR
      vrcol_init(1);
#else
      vrcol_init(0);
#endif
    }   /* M2_VRCOL: VR colours (src/board/vrcol.c) */
    m2.copro = calloc(1, sizeof *m2.copro);
    m2.ram200 = calloc(1, 0x40000);
    m2.workram = calloc(1, 0x100000);
    m2.bufferram = calloc(1, 0x20000);
    for (int i = 0; i < 0x20000 / 4; i++) ((uint32_t *)m2.bufferram)[i] = 0x07800f0f;
    /* each sheet is 1 MB (the texel fetch reaches word 0x3FFFF at most, MAME model2rd.ipp get_texel); 2 MB is
       allocated because the renderer uploads 0x200000 bytes per sheet, as for the Model 2A texture RAM */
    m2.texram0 = calloc(1, 0x200000);
    m2.texram1 = calloc(1, 0x200000);
    m2.lumaram = calloc(1, 0x8000);
    m2.backup = calloc(1, 0x10000);
    memset(m2.backup, 0xff, 0x10000);
    {   /* M2_BACKUP=<file>: backup SRAM (0x1D00000) loaded from the file if it exists and saved to it at exit */
        static const char *bpath;
        bpath = getenv("M2_BACKUP");
        if (bpath) {
            FILE *f = fopen(bpath, "rb");
            if (f) { size_t n = fread(m2.backup, 1, 0x10000, f); fclose(f); fprintf(stderr, "backup RAM: %zu bytes from %s\n", n, bpath); }
            void save_backup(void);
            atexit(save_backup);
        }
    }
    link_init();
    billboard_init(romdir);
    I960 *c = &m2.cpu;
    map_direct(0x000000, 0x200000, m2.prog, 0x200000, 0);
    map_direct(0x200000, 0x40000, m2.ram200, 0x40000, 1);
    map_direct(0x500000, 0x100000, m2.workram, 0x100000, 1);
    map_direct(0x900000, 0x80000, m2.bufferram, 0x20000, 1);
    map_direct(0x1d00000, 0x10000, m2.backup, 0x10000, 1);
    /* tilemap: tile RAM 0x1000000 mirror 0x110000, char RAM 0x1080000 mirror 0x100000 */
    m2.tile_ram = calloc(1, 0x10000);
    m2.char_ram = calloc(1, 0x80000);
    map_direct(0x1000000, 0x10000, m2.tile_ram, 0x10000, 1);
    map_direct(0x1010000, 0x10000, m2.tile_ram, 0x10000, 1);
    map_direct(0x1100000, 0x10000, m2.tile_ram, 0x10000, 1);
    map_direct(0x1110000, 0x10000, m2.tile_ram, 0x10000, 1);
    map_direct(0x1080000, 0x80000, m2.char_ram, 0x80000, 1);
    map_direct(0x1180000, 0x80000, m2.char_ram, 0x80000, 1);
    /* palette 0x1800000-0x1803fff, colorxlat 0x1810000-0x181bfff */
    m2.pal_page = calloc(1, 0x10000);
    m2.xlat_page = calloc(1, 0x10000);
    map_direct(0x1800000, 0x10000, m2.pal_page, 0x10000, 1);
    map_direct(0x1810000, 0x10000, m2.xlat_page, 0x10000, 1);
    map_direct(0x2000000, 0x2000000, m2.data, 0x2000000, 0);
    map_direct(0x6000000, 0x1000000, m2.data + 0x1000000, 0x1000000, 0);
    /* 2B texture RAM (MAME model2b_crx_mem): 0 at 0x11000000 and 0x11100000, 1 at 0x11200000 and 0x11300000 */
    map_direct(0x11000000, 0x200000, m2.texram0, 0x100000, 1);
    map_direct(0x11200000, 0x200000, m2.texram1, 0x100000, 1);
    m2.next_vblank = FRAME_CYCLES;
    c->host = &m2;
    i960_reset(c);
    c->next_event = 0;
}
