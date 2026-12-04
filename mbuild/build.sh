#!/bin/sh
# Arcade Virtual-On measurement build (von/): recompile the i960, copro and 68000 programs and compile.
# Run von/setup_von.py first (it copies the sources from the worktree and applies VO's ROM layout).
set -e
cd "$(dirname "$0")"
rm -f work/von_boot.exe work/von.exe work/vonr_boot.exe work/vonr.exe
CC="/j/A Certain Magical Virtual-On Decomp/tools/llvm/bin/clang.exe"
SDL=J:/gunblade-tps/tools/sdl3/SDL3-3.4.20
touch work/i960_known_entries.txt work/m68k_known_entries.txt
python tools/i960recomp.py work/prog.bin work/gen/i960 work/i960_known_entries.txt
python tools/sharcrecomp.py work/prog.bin 16b58c e5f 30000:78 work/gen/copro_von.c --name copro_von_run
python - <<'EOF'
s = bytearray(open('J:/gunblade-tps/roms/vonu/epr-18670.31', 'rb').read())
s[0::2], s[1::2] = s[1::2], s[0::2]
open('work/snd.bin', 'wb').write(bytes(s) + bytes(0x80000 - len(s)))
EOF
python tools/m68krecomp.py work/snd.bin work/gen/m68k work/m68k_known_entries.txt
mkdir -p work/obj
for f in work/gen/i960/*.c; do
  INCLUDE= "$CC" -c -O1 -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-label -Wno-unused-variable -Isrc/cpu -o "work/obj/$(basename "$f" .c).o" "$f" &
done
for f in work/gen/m68k/*.c; do
  INCLUDE= "$CC" -c -O1 -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-label -Wno-unused-variable -Isrc/snd -o "work/obj/snd_$(basename "$f" .c).o" "$f" &
done
if [ ! work/obj/copro_von.o -nt work/gen/copro_von.c ]; then
  INCLUDE= "$CC" -c -O1 -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-label -Isrc/copro -o work/obj/copro_von.o work/gen/copro_von.c &
fi
wait
for f in src/cpu/i960_rt.c src/board/model2.c src/board/netlink.c src/board/vrcol.c src/board/billboard.c src/cpu/z80.c src/board/m2io.c src/video/m2geo.c src/main.c src/script.c src/bot.c src/snd/m68k_rt.c src/snd/scsp.c src/snd/sndboard.c; do
  INCLUDE= "$CC" -c -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -I$SDL/include -Isrc -o "work/obj/$(basename "$f" .c).o" "$f"
done
INCLUDE= "$CC" -g -o work/von_boot.exe $(ls work/obj/*.o | grep -v -e main_win -e m2video -e glload -e input_win -e outputs_win) $SDL/lib/x64/SDL3.lib -lwinmm -lws2_32
for f in src/video/m2video.c src/video/glload.c src/platform/input_win.c src/platform/outputs_win.c src/main_win.c; do
  INCLUDE= "$CC" -c -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -I$SDL/include -Isrc -o "work/obj/$(basename "$f" .c).o" "$f"
done
INCLUDE= "$CC" -g -o work/von.exe $(ls work/obj/*.o | grep -v -e '/main[.]o') -lopengl32 -lgdi32 -luser32 -lwinmm -lws2_32 $SDL/lib/x64/SDL3.lib -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup
# the bot training viewer (docs/notes.md "Training viewer"); assets from tools/trainview_assets.sh
INCLUDE= "$CC" -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -Isrc -o work/trainview.exe src/trainview.c work/obj/m2video.o work/obj/glload.o -lopengl32 -lgdi32 -luser32 -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup

# The Relay set (MAME vonr; docs/notes.md "Relay set"): its own i960 program, the rest of the board as above.
# ROMs from VONR_ROMS (default ../work/vonr/roms); skipped when they are not there.
VONR_ROMS=${VONR_ROMS:-../work/vonr/roms}
if [ -f "$VONR_ROMS/epr-18671.15" ]; then
  mkdir -p work/vonr/obj work/vonr/gen
  touch work/vonr/i960_known_entries.txt
  python - "$VONR_ROMS" <<'EOF2'
import sys
d = sys.argv[1]
def pair(e, o):   # ROM_LOAD32_WORD
    a, b = open(d + '/' + e, 'rb').read(), open(d + '/' + o, 'rb').read()
    out = bytearray(2 * len(a))
    for i in range(0, len(a), 2):
        out[2 * i:2 * i + 2] = a[i:i + 2]; out[2 * i + 2:2 * i + 4] = b[i:i + 2]
    return bytes(out)
open('work/vonr/prog.bin', 'wb').write(pair('epr-18671.15', 'epr-18672.16') + pair('epr-18666.13', 'epr-18667.14'))
EOF2
  python tools/i960recomp.py work/vonr/prog.bin work/vonr/gen/i960 work/vonr/i960_known_entries.txt --vonr   # --vonr: the Relay patches (VONR_PATCHES)
  for f in work/vonr/gen/i960/*.c; do
    INCLUDE= "$CC" -c -O1 -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-label -Wno-unused-variable -Isrc/cpu -o "work/vonr/obj/$(basename "$f" .c).o" "$f" &
  done
  wait
  INCLUDE= "$CC" -c -O1 -g -std=c11 -DVONR -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -I$SDL/include -Isrc -o work/vonr/obj/model2.o src/board/model2.c
  COMMON=$(ls work/obj/*.o | grep -v -e '/i960_[0-9]' -e '/i960_table[.]o' -e '/model2[.]o')
  INCLUDE= "$CC" -g -o work/vonr_boot.exe work/vonr/obj/*.o $(echo "$COMMON" | grep -v -e main_win -e m2video -e glload -e input_win -e outputs_win) $SDL/lib/x64/SDL3.lib -lwinmm -lws2_32
  INCLUDE= "$CC" -g -o work/vonr.exe work/vonr/obj/*.o $(echo "$COMMON" | grep -v -e '/main[.]o') -lopengl32 -lgdi32 -luser32 -lwinmm -lws2_32 $SDL/lib/x64/SDL3.lib -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup
  echo built von/work/vonr_boot.exe von/work/vonr.exe
fi

# the sound board alone (song recording, docs/notes.md "Music")
INCLUDE= "$CC" -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -I$SDL/include -Isrc -o work/songdump.exe src/songdump.c work/obj/sndboard.o work/obj/scsp.o work/obj/m68k_rt.o work/obj/snd_*.o $SDL/lib/x64/SDL3.lib -lwinmm

echo built von/work/von_boot.exe von/work/von.exe von/work/songdump.exe
