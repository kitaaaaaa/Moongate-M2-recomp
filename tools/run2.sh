#!/bin/sh
# usage: tools/run2.sh <name> <frames> "<M2_SCRIPT for board 0 after the coin/start>" [M2_WATCH]
# Runs two linked headless boards (both NOLINK, fresh backup) from work/build copies; board 0 gets coin 1600 / start
# 1700 plus the given script, dumps RAM at the last frame to work/runs/<name>_*.bin, log in work/runs/<name>.txt.
cd "$(dirname "$0")/../work/runs"
R=J:/gunblade-tps/roms/vonu; B=../../mbuild/work/von_boot.exe; N=$1; F=$2
S="1600-1606:in0=fe;1700-1706:in0=ef"; [ -n "$3" ] && S="$S;$3"
M2_LINK=lk$N:1 $B $R $((F+200)) > ${N}_b1.txt 2>&1 &
M2_LINK=lk$N:0 M2_SCRIPT="$S" M2_WATCH="$4" M2_DUMP=$N $B $R $F > $N.txt 2>&1
wait
