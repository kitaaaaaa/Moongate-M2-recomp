#!/bin/sh
# runvsbot.sh <name> <frames> <machine b0> <machine b1> [genes b0] [genes b1]: a linked versus game, a bot on each board.
# Board 0 (MASTER backup) gets a coin at f1600, board 1 (SLAVE) a coin at f1900 and start at f2000 (the repeatable
# versus start, docs/notes.md "Linked versus"); each bot picks its machine id on the select screen (M2_BOTMACH) and
# plays with its gene file (M2_BOTP). Logs: <name>_bot0.txt / <name>_bot1.txt, M2_WW write logs <name>.txt / <name>_b1.txt.
cd /j/von-decomp/work/runs
R=J:/gunblade-tps/roms/vonu; B=${EXE:-../../mbuild/work/von_bot.exe}; N=$1; F=$2
K=/j/von-decomp/work/scratch/link
cp $K/bk_master${BKS}.bin ${N}_bk0.bin; cp $K/bk_slave${BKS}.bin ${N}_bk1.bin   # BKS=_vh: VERY HARD copies
W=${M2_WW:-503a00-503a04,503ab0-503ab4}
env M2_WW=$W M2_BOT=1 M2_BOTMACH=$4 ${6:+M2_BOTP=$6} M2_BOTLOG=${N}_bot1.txt M2_LINK=lk$N:1 M2_BACKUP=${N}_bk1.bin \
  M2_SCRIPT="1900-1906:in0=fe;2000-2006:in0=ef" $B $R $((F+200)) > ${N}_b1.txt 2>&1 &
env M2_WW=$W M2_BOT=1 M2_BOTMACH=$3 ${5:+M2_BOTP=$5} M2_BOTLOG=${N}_bot0.txt M2_LINK=lk$N:0 M2_BACKUP=${N}_bk0.bin \
  M2_SCRIPT="1600-1606:in0=fe" $B $R $F > $N.txt 2>&1
wait
