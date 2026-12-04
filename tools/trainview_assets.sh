#!/bin/sh
# trainview_assets.sh: the game assets work/trainview/assets_*.bin for mbuild/work/trainview.exe (char RAM, palette,
# colour tables, data ROM 0x2E00000-0x2FFFFFF), dumped (M2_DUMP, at the end of the run) from a linked bot fight at
# f2500, a fight frame: the fonts, HUD digits and the briefing grid were measured identical there and at f2200 /
# f3000 / f3500 (work/scratch/trainview). Game data: local only, never committed.
cd /j/von-decomp/work
mkdir -p trainview
R=J:/gunblade-tps/roms/vonu; B=../mbuild/work/von_boot.exe
M2_LINK=lktv:1 $B $R 2700 > trainview/b1.txt 2>&1 &
M2_BOT=1 M2_LINK=lktv:0 M2_SCRIPT="1600-1606:in0=fe;1700-1706:in0=ef" M2_DUMP=trainview/assets $B $R 2500 > trainview/b0.txt 2>&1
wait
ls -la trainview/assets_*.bin
