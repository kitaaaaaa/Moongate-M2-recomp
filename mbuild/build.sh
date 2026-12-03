#!/bin/sh
# Arcade Virtual-On measurement build (von/): recompile the i960, copro and 68000 programs and compile.
# Run von/setup_von.py first (it copies the sources from the worktree and applies VO's ROM layout).
set -e
cd "$(dirname "$0")"
rm -f work/von_boot.exe work/von.exe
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
for f in src/cpu/i960_rt.c src/board/model2.c src/board/m2io.c src/video/m2geo.c src/main.c src/script.c src/bot.c src/snd/m68k_rt.c src/snd/scsp.c src/snd/sndboard.c; do
  INCLUDE= "$CC" -c -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -I$SDL/include -Isrc -o "work/obj/$(basename "$f" .c).o" "$f"
done
INCLUDE= "$CC" -g -o work/von_boot.exe $(ls work/obj/*.o | grep -v -e main_win -e m2video -e glload -e input_win) $SDL/lib/x64/SDL3.lib -lwinmm
for f in src/video/m2video.c src/video/glload.c src/platform/input_win.c src/main_win.c; do
  INCLUDE= "$CC" -c -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -Wno-unused-function -I$SDL/include -Isrc -o "work/obj/$(basename "$f" .c).o" "$f"
done
INCLUDE= "$CC" -g -o work/von.exe $(ls work/obj/*.o | grep -v -e '/main[.]o') -lopengl32 -lgdi32 -luser32 -lwinmm $SDL/lib/x64/SDL3.lib -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup

# the sound board alone (song recording, docs/notes.md "Music")
INCLUDE= "$CC" -O1 -g -std=c11 -D_CRT_SECURE_NO_WARNINGS -I$SDL/include -Isrc -o work/songdump.exe src/songdump.c work/obj/sndboard.o work/obj/scsp.o work/obj/m68k_rt.o work/obj/snd_*.o $SDL/lib/x64/SDL3.lib -lwinmm

echo built von/work/von_boot.exe von/work/von.exe von/work/songdump.exe
