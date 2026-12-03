/* Sound board alone: boot Virtual-On's sound program, send command bytes at given times, record the output.
 *   usage: [SD_DUMP=ram.bin SD_STEP=0.5] M2_WAV=out.wav songdump.exe <romdir> <seconds> [<time>:<hex bytes> ...]
 *   e.g.   songdump.exe J:/gunblade-tps/roms/vonu 60 5:ff 6:ae,10,0c
 * Each <time> is in sound-board seconds; the bytes go into the UART queue when the board reaches that time (the
 * board waits for this program, so the result does not depend on host speed). Prints "sent <time> <sample>" for
 * each command and "end <samples>" at the end. The WAV is 44100 Hz stereo s16, exactly as the SCSP model makes it. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snd/sndboard.h"

/* SD_WATCH=<hex address>: the big-endian u32 at that sound-RAM address is checked after every sample, on the sound
 * thread; each change is printed as "w <sample> <value>" (exact sample index, independent of host timing) */
extern void (*snd_sample_hook)(int64_t sample);
extern const uint8_t *snd_ram_ptr(void);
static uint32_t watch_addr, watch_last;
static void watch(int64_t sample)
{
    const uint8_t *r = snd_ram_ptr() + watch_addr;
    uint32_t v = (uint32_t)r[0] << 24 | r[1] << 16 | r[2] << 8 | r[3];
    if (v != watch_last) { watch_last = v; printf("w %lld %08x\n", (long long)sample, v); }
}

extern volatile double snd_main_seconds, snd_seconds;

static void run_to(double t)
{
    snd_main_seconds = t;
    while (snd_seconds < t) Sleep(0);
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: songdump <romdir> <seconds> [time:hex,hex ...]\n"); return 1; }
    double total = atof(argv[2]);
    snd_main_seconds = 0;
    { const char *w = getenv("SD_WATCH"); if (w) { watch_addr = (uint32_t)strtoul(w, NULL, 16) & 0x7fffc; snd_sample_hook = watch; } }
    if (!snd_start(argv[1], 0)) return 2;
    for (int i = 3; i < argc; i++) {
        char *p = argv[i];
        double t = strtod(p, &p);
        if (*p++ != ':') { fprintf(stderr, "bad command %s\n", argv[i]); return 1; }
        run_to(t);
        printf("sent %.3f %lld", t, (long long)(snd_seconds * 44100.0 + 0.5));
        while (*p) {
            unsigned v = (unsigned)strtoul(p, &p, 16);
            while (snd_queue_to_snd_space() <= 0) { snd_main_seconds += 0.01; Sleep(0); }
            snd_send_byte((uint8_t)v);
            printf(" %02x", v);
            if (*p == ',') p++;
        }
        printf("\n");
    }
    {   /* SD_DUMP=<file> SD_STEP=<seconds>: sound RAM (0x80000 bytes) appended every step until the end */
        const char *df = getenv("SD_DUMP"), *ds = getenv("SD_STEP");
        FILE *f = df ? fopen(df, "wb") : NULL;
        double step = ds ? atof(ds) : 0.5, t = snd_seconds;
        while (f && t + step <= total) { t += step; run_to(t); fwrite(snd_ram_ptr(), 1, 0x80000, f); }
        if (f) fclose(f);
    }
    run_to(total);
    Sleep(200);   /* let the sound thread reach its wait (it writes a chunk only after the wait) */
    printf("end %lld\n", (long long)(snd_seconds * 44100.0 + 0.5));
    snd_close_wav();
    fflush(stdout);
    ExitProcess(0);
}
