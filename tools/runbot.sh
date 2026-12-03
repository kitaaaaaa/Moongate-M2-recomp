#!/bin/sh
# runbot.sh <name> <frames> ["extra script"]: two linked boards (NOLINK), coin/start on board 0, bot plays board 0
cd /j/von-decomp/work/runs
R=J:/gunblade-tps/roms/vonu; B=${EXE:-../../mbuild/work/von_bot.exe}; N=$1; F=$2
S="1600-1606:in0=fe;1700-1706:in0=ef"; [ -n "$3" ] && S="$S;$3"
M2_LINK=lk$N:1 $B $R $((F+200)) > ${N}_b1.txt 2>&1 &
M2_BOT=1 M2_BOTLOG=${N}_bot.txt M2_LINK=lk$N:0 M2_SCRIPT="$S" M2_DUMP=$N $B $R $F > $N.txt 2>&1
wait
