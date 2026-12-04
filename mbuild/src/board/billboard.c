/* Sega VERSUS CITY BILLBOARD CONTROL BD 837-11854, as MAME's segabill.cpp (local copy work/scratch/billboard/):
 * Z80 at 32 MHz / 4 running EPR-18022 (0000-7FFF ROM, E000-FFFF 8 KB RAM), IRQ0 (held until acknowledged) at
 * 32 MHz / 65536, a Sega 315-5338A I/O chip at ports 20h-2Fh (MAME 315_5338a.cpp):
 *   port A in  = DIP switches (MAME default 0x3F: tests off, demo off, test mode off)
 *   port B in  = the command byte the main board writes to its I/O port E
 *   port C out = digit 1, D = digit 0, E = digit 3, F = digit 2 (segments active low)
 *   port G out = WINNER LEDs (bit 0 player 1, bit 1 player 2, active low)
 * MAME marks the clock and the interrupt rate "not verified" / "timing?". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "billboard.h"
#include "../cpu/z80.h"
#include "model2.h"

Outputs m2_outputs;
static int want;
static char rom_path[512];
static uint8_t rom[0x10000], ram[0x2000];
static Z80 cpu;
static uint8_t port_val[7], port_cfg = 0xff, ser_out, ser_cmd;
static uint8_t dsw = 0x3f;
static double irq_acc, cyc_acc;

int outputs_arg(const char *a)
{
    if (!strcmp(a, "--outputs")) want = 1;
    else if (!strncmp(a, "--billboard-rom=", 16)) snprintf(rom_path, sizeof rom_path, "%s", a + 16);
    else return 0;
    return 1;
}
int outputs_wanted(void) { return want; }

static void changed(void)
{
    m2_outputs.changes++;
    if (want) {
        const Outputs *o = &m2_outputs;
        fprintf(stderr, "outputs: frame %llu cmd %02x digits %02x %02x %02x %02x winner %d %d lamps %02x\n",
                (unsigned long long)m2.frame, o->cmd, o->digit[0], o->digit[1], o->digit[2], o->digit[3],
                o->winner[0], o->winner[1], o->lamps);
    }
}

static void port_out(int n, uint8_t v)
{
    static const int digit_of[7] = { -1, -1, 1, 0, 3, 2, -1 };
    if (n >= 2 && n <= 5) {
        uint8_t s = (uint8_t)~v;
        if (m2_outputs.digit[digit_of[n]] != s) { m2_outputs.digit[digit_of[n]] = s; changed(); }
    } else if (n == 6) {
        uint8_t w0 = !(v & 1), w1 = !(v & 2);
        if (m2_outputs.winner[0] != w0 || m2_outputs.winner[1] != w1) { m2_outputs.winner[0] = w0; m2_outputs.winner[1] = w1; changed(); }
    }
}

static uint8_t io_read(void *ctx, uint16_t port)
{
    (void)ctx;
    if ((port & 0xf0) != 0x20) return 0xff;
    int o = port & 0x0f;
    switch (o) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
        if (port_cfg >> o & 1) return o == 0 ? dsw : o == 1 ? m2_outputs.cmd : 0xff;
        return port_val[o];
    case 0x08: return port_cfg;
    case 0x0a: return ser_out;
    case 0x0b: return ser_cmd;
    case 0x0d: return 0x08;
    default: return 0xff;
    }
}
static void io_write(void *ctx, uint16_t port, uint8_t v)
{
    (void)ctx;
    if ((port & 0xf0) != 0x20) return;
    int o = port & 0x0f;
    switch (o) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: port_val[o] = v; port_out(o, v); break;   /* MAME: output even when set to input */
    case 0x08: {
        uint8_t ch = (uint8_t)(v ^ port_cfg);
        for (int i = 0; i < 7; i++) if ((ch >> i & 1) && !(v >> i & 1)) port_out(i, port_val[i]);
        port_cfg = v;
        break;
    }
    case 0x09: ser_cmd = v; break;   /* serial commands: nothing is connected on this board */
    case 0x0a: ser_out = v; break;
    }
}
static uint8_t mem_read(void *ctx, uint16_t a) { (void)ctx; return a < 0x8000 ? rom[a] : a >= 0xe000 ? ram[a - 0xe000] : 0xff; }
static void mem_write(void *ctx, uint16_t a, uint8_t v) { (void)ctx; if (a >= 0xe000) ram[a - 0xe000] = v; }

void billboard_init(const char *romdir)
{
    char p[600];
    if (rom_path[0]) snprintf(p, sizeof p, "%s", rom_path);
    else snprintf(p, sizeof p, "%s/epr-18022.ic2", romdir);
    FILE *f = fopen(p, "rb");
    if (!f) {
        if (want) fprintf(stderr, "outputs: no billboard ROM %s (give --billboard-rom=<epr-18022.ic2>); lamps only\n", p);
        return;
    }
    size_t n = fread(rom, 1, sizeof rom, f);
    fclose(f);
    if (n != 0x10000) { fprintf(stderr, "outputs: %s is %zu bytes, expected 65536; billboard off\n", p, n); return; }
    memset(&cpu, 0, sizeof cpu);
    cpu.rd = mem_read; cpu.wr = mem_write; cpu.in = io_read; cpu.out = io_write;
    z80_reset(&cpu);
    m2_outputs.present = 1;
    m2_outputs.cmd = 0xff;   /* MAME device_reset */
    if (want) fprintf(stderr, "outputs: billboard ROM %s\n", p);
}

void billboard_cmd(uint8_t v)
{
    if (m2_outputs.cmd != v) { m2_outputs.cmd = v; changed(); }
}

void outputs_lamps(uint8_t v)
{
    if (m2_outputs.lamps != v) { m2_outputs.lamps = v; changed(); }
}

void billboard_run(double seconds)
{
    if (!m2_outputs.present) return;
    const double hz = 32000000.0 / 4, irq_cycles = 65536.0 / 4;   /* IRQ every 32 MHz / 65536 = 16384 Z80 cycles */
    cyc_acc += seconds * hz;
    while (cyc_acc > 0) {
        int c = z80_step(&cpu);
        cyc_acc -= c;
        irq_acc += c;
        if (irq_acc >= irq_cycles) { irq_acc -= irq_cycles; cpu.irq = 1; }
    }
}
