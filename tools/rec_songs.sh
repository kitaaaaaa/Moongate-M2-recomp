#!/bin/sh
# Records every song of the sound board alone (no main board) into work/songs/raw, 600 s each, with the song
# pointer (sound RAM 0x3004) watched per sample; then: cd work/songs && python ../../tools/export_songs.py
# Needs lbuild/work/songdump.exe (src/songdump.c linked with the sound board objects, see docs/notes.md "Music").
mkdir -p /j/von-decomp/work/songs/raw && cd /j/von-decomp/work/songs/raw
for n in $(seq 0 34); do printf "%02x\n" $n; done | xargs -P 12 -I{} sh -c \
  'SD_WATCH=3004 M2_WAV=r_10_{}.wav ../../../lbuild/work/songdump.exe J:/gunblade-tps/roms/vonu 600 5:ff 6:ae,10,{} > r_10_{}.txt'
