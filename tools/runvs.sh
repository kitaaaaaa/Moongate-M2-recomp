#!/bin/sh
# Two linked headless boards, each with its own backup file (so one is MASTER and one SLAVE):
#   runvs.sh <name> <frames> "<script b0>" <backup b0> <backup b1> ["<script b1>"]
# Board 0 always gets coin f1600-1606 + start f1700-1706 in front of its script; board 1 gets only its own script.
# Backups need absolute paths (this cds to work/runs); make them with tools/mkbackup.py (attr 1 master, 0 slave).
# Uses the build with the link-RAM burst fix (lbuild/, see docs/notes.md "Linked versus").
cd /j/von-decomp/work/runs
R=J:/gunblade-tps/roms/vonu; B=../../lbuild/work/von_boot.exe; N=$1; F=$2
S="1600-1606:in0=fe;1700-1706:in0=ef"; [ -n "$3" ] && S="$S;$3"
cp "$4" ${N}_bk0.bin; cp "$5" ${N}_bk1.bin
S1="$6"
M2_LINK=lk$N:1 M2_BACKUP=${N}_bk1.bin M2_SCRIPT="$S1" M2_DUMP=${N}_b1 $B $R $((F+200)) > ${N}_b1.txt 2>&1 &
M2_LINK=lk$N:0 M2_BACKUP=${N}_bk0.bin M2_SCRIPT="$S" M2_DUMP=$N $B $R $F > $N.txt 2>&1
wait
