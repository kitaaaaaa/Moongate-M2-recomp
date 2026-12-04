/* Cabinet outputs: the Sega VERSUS CITY BILLBOARD (837-11854, Z80 + EPR-18022 + 315-5338A) fed from the I/O board's
 * port E, and the lamps / coin counters on port F (MAME model2.cpp model2b config, segabill.cpp). */
#ifndef BILLBOARD_H
#define BILLBOARD_H
#include <stdint.h>

typedef struct {
    int present;           /* EPR-18022 loaded and running */
    uint8_t digit[4];      /* segments lit (bit 0 a .. bit 6 g, bit 7 dp): 0,1 player 1; 2,3 player 2 (MAME digit0..3) */
    uint8_t winner[2];     /* WINNER LEDs */
    uint8_t cmd;           /* last byte from the main board (port E) */
    uint8_t lamps;         /* port F: bit 0/1 coin counters, bits 2-7 lamps */
    uint32_t changes;      /* counts every change of the above */
} Outputs;

extern Outputs m2_outputs;
int  outputs_arg(const char *a);          /* --outputs, --billboard-rom=<file>: 1 if a is one of them */
int  outputs_wanted(void);                /* --outputs given */
void billboard_init(const char *romdir);
void billboard_cmd(uint8_t v);            /* I/O port E */
void outputs_lamps(uint8_t v);            /* I/O port F */
void billboard_run(double seconds);       /* run the board's Z80 for this much time (called each vblank) */

#endif
