Verified by an independent check: 64 claims re-checked (slot table vs params.py and every call site; request codes
1-15 in 0x37E10; routines 0x4E6B0/0x4E910/0x4EB20/0x4D240/0x4B3B0/0x2F910/0x2FBC0/0x2FC40/0x44FC0/0x432A0/0x33110;
action table 0x33190; all measured rows re-run twice as spcv* runs, disagreements re-run a third/fourth time); changed:
39 → 40 slot words, fwd C step sequence, run disagreements for fwd R / jump R hits and the spccS close entry, the `I`
script distance claim, Viper2 close-routine action stores, action 11 hold condition, act41 conditions, "round-end"
heading and the state12 name (unsupported).

# Special shots and the per-machine routine slots (param block +0x3A8..+0x444)

Section of the VO decompilation notes (key `spc`). Same rules as docs/notes.md: every fact has a code address or a
measured run; **unknown** where not established. Machine values are Temjin (id 0) unless stated.

Sources:
- code: tools/pseudoc.py listings in work/scratch/spc/p*.c; a scan of every `ld` with a displacement in
  0x3A8..0x447 (work/scratch/spc/ldscan.py → ld.txt, 131 hits);
- runs (tools/run2.sh through work/scratch/spc/r.sh, which logs writes to obj+0x170..+0x183, fire flags +0x1AB..+0x1AD,
  ready flags +0x1DD..+0x1DF, heat +0x1EA..+0x1EF, distance obj+0x7C, obj+0x0C, slots 0-6 (0x503CD0..0x503DAF), aux
  0-6 (0x565320..0x565453), opponent +0x48..+0x4F and +0x1D0, frames 2440-end; analyser work/scratch/spc/an.py,
  results work/scratch/spc/<run>.out). Scripts: work/scratch/spc/batch1.sh, batch2.sh, batch3.sh.
- "speed" below is the length of the measured per-frame position step of the slot (x, y, z) on the first frame after
  spawn; it is compared with aux +0x14 written at spawn and the kind table (weapons.md).

Reproducibility: every value below was the same in the two runs named (a/b) unless marked. Disagreements: spccRb
differed from spccRa/spccRc (the CPU was at distance 80 instead of 37 at f2537, so a normal right shot came out);
spcjCb differed from spcjCa/spcjCc after f2515 (CPU position; the kind-17 shot missed instead of hitting); spcc2Ra/b
diverged from the other runs before their first scripted input and from each other (not used).

## 1. The code-pointer slots

The parameter block (0x19270[id], read through 0x51AB14) holds code pointers only at **+0x3A8..+0x444** (40 words).
A search of the whole block 0..+0x6BF of all ten machines for values equal to a function start in work/funcs_raw.tsv
found nothing else outside that range except small numbers (0x640, 0x800, 0xA00, 0x1220, 0x2710, ...) that are
parameter values, not pointers (+0x3A0/+0x3A4 are 0x2xxxxxx animation pointers). Every call is `callx` with g0 = the
robot object. Where the caller tests the slot for 0 first, a 0 slot means "nothing happens" (noted in the table).

Abbreviations: R/L/C = right shot / left shot / both shots; "timer" = the shot hold timers obj+0x138 (R), +0x139 (L),
+0x13A (C) of moves.md (0xFF on the frame the press is accepted); bit0 / bit1 = ready flags +0x1DE (R), +0x1DD (L),
+0x1DF (C): bit0 = heat allows a shot, bit1 = close range (weapons.md, 0x4B050).

### Slot table

| slot | called from | condition | Temjin target |
|---|---|---|---|
| +0x3A8 | act00_stand 0x301FC/0x30204 | action 0, obj+0x170 == 2, slot ≠ 0 | 0x4B3B0 (R shot, stand) |
| +0x3AC | act16_walk 0x30768/0x30770 | action 16, obj+0x170 == 2, slot ≠ 0 | 0x4B5C0 (R shot, walk) |
| +0x3B0 | 0x30220/0x30228 | action 0, obj+0x170 == 3, slot ≠ 0 | 0x4B7F0 (L shot, stand) |
| +0x3B4 | 0x3079C/0x307A4 | action 16, obj+0x170 == 3, slot ≠ 0 | 0x4B980 (L shot, walk) |
| +0x3B8 | 0x30268/0x30270 | action 0, obj+0x170 == 5, slot ≠ 0 | 0x4BC20 |
| +0x3BC | 0x3083C/0x30844 | action 16, obj+0x170 == 5, slot ≠ 0 | 0x4BCC0 |
| +0x3C0 | 0x30244/0x3024C | action 0, obj+0x170 == 4, slot ≠ 0 | 0x4BAA0 |
| +0x3C4 | 0x307D0/0x307D8 | action 16, obj+0x170 == 4, slot ≠ 0 | 0x4BB50 |
| +0x3C8 | act01_centre_weapon 0x30570 | every frame of action 1 (no zero test). Action 1 = C timer 0xFF with C bit0 and obj+0x170 == 1 when the close-range action 4 is not taken (0x38B40) | 0x4C230 |
| +0x3CC | act31_dash 0x312B4/0x312BC | action 31, obj+0x17E > 0 (dash phase ≥ 1), obj+0x174 == 1, slot ≠ 0 | 0x4E6B0 (dash R) |
| +0x3D0 | 0x31334/0x3133C | same, obj+0x174 == 2 | 0x4E910 (dash L) |
| +0x3D4 | 0x313B4/0x313BC | same, obj+0x174 == 3 | 0x4EB20 (dash C) |
| +0x3D8 | act24_fall 0x30D08/0x30D10 | action 24, obj+0x17E == 1, slot ≠ 0 (else the normal fall code runs) | 0x4E170 (air R) |
| +0x3DC | 0x30D2C/0x30D34 | action 24, obj+0x17E == 2, slot ≠ 0 | 0x4E350 (air L) |
| +0x3E0 | 0x30D50/0x30D58 | action 24, obj+0x17E == 3, slot ≠ 0 | 0x4E4B0 (air C) |
| +0x3E4 | action 2 handler 0x2F080 at 0x2F190 (every frame, no zero test) | action 2 = R timer 0xFF, R bit1 (close), obj+0x170 == 1, slot ≠ 0 (0x387EC-0x38804); also action 9 → 2 (below). The slot ≠ 0 is also a condition of R bit1 (0x4B26C) | 0x4D240 |
| +0x3E8 | action 3 handler 0x2F1C0 at 0x2F2EC | action 3 = L timer 0xFF, L bit1, obj+0x170 == 1, slot ≠ 0 (0x3897C-0x38994); also 9 → 3. Also a condition of L bit1 (0x4B2AC) | 0x4D240 (same routine as +0x3E4) |
| +0x3EC | action 4 handler 0x2F320 at 0x2F45C | action 4 = C timer 0xFF, action ≠ 4, obj+0x170 == 1, C bit1, slot ≠ 0 (0x38AE8-0x38B14). Also a condition of C bit1 (0x4B2EC) | 0x4BD80 |
| +0x3F0 | action 5 handler 0x2F490 at 0x2F590 | action 5; entered by the per-machine close routine when obj+0x180 == 1. Code 1 = L timer 0xFF, L bit1, action 2, slot ≠ 0 (0x38934-0x38950) | 0x4D520 |
| +0x3F4 | action 6 handler 0x2F5C0 at 0x2F6A4 | action 6; code 2 = R timer 0xFF, R bit1, action 3, slot ≠ 0 (0x387C8-0x387E4) | 0x4D520 |
| +0x3F8 | action 7 handler 0x2F6D0 at 0x2F7B4 | action 7; code 3 = R timer 0xFF, R bit1, action 2, slot ≠ 0 (0x387A4-0x387C0) | 0x4D520 |
| +0x3FC | action 8 handler 0x2F7E0 at 0x2F8E0 | action 8; code 4 = L timer 0xFF, L bit1, action 3, slot ≠ 0 (0x38958-0x38974) | 0x4D520 |
| +0x400 | action 12 handler 0x2FF90 at 0x30064 | action 12; action 11 → 12 at the end of 11's second phase when obj+0x180 == 7 (0x2FD88-0x2FDA8). Code 7 = in action 11, R timer 0xFF, R bit1, slot ≠ 0 (0x38100-0x38130) | 0x4D670 |
| +0x404 | action 13 handler 0x2FE90 at 0x2FF64 | action 13; 11 → 13 when obj+0x180 == 8; code 8 = in action 11, L timer 0xFF, L bit1, slot ≠ 0 (0x38138-0x38160) | 0x4D670 |
| +0x408 | action 10 handler 0x2FBC0 at 0x2FBF0 | action 10 with obj+0x174 == 0 (no zero test). Code 14 / obj+0x182 = 0: L timer 0xFF, L bit0 but not bit1, action 3, slot ≠ 0 (0x38A14-0x38A34) | 0 (Temjin has none; the code-14 test then fails) |
| +0x40C | 0x2FC18 | action 10, obj+0x174 == 1. Code 14 / +0x182 = 1: R timer 0xFF, R bit0 not bit1, action 3, slot ≠ 0 (0x38860-0x389C8) | 0 |
| +0x410 | 0x2FC04 | action 10, obj+0x174 == 2. Code 14 / +0x182 = 2: L timer 0xFF, L bit0 not bit1, action 2, slot ≠ 0 (0x389F4-0x38830) | 0x4D850 |
| +0x414 | 0x2FC2C | action 10, obj+0x174 == 3. Code 14 / +0x182 = 3: R timer 0xFF, R bit0 not bit1, action 2, slot ≠ 0 (0x38840-0x389E4) | 0x4D7A0 |
| +0x418 | action 39 handler 0x32300 at 0x323E8 | action 39; code 10 = R timer 0xFF in action 20, slot ≠ 0 (0x38778-0x38794); 20 → 39 also needs R bit1 (moves.md, 0x32B5C) | 0x4D930 |
| +0x41C | action 38 handler 0x321D0 at 0x322D4 | action 38; code 11 = L timer 0xFF in action 20, slot ≠ 0 (0x38908-0x38924); 20 → 38 needs L bit1 (0x32B18) | 0x4D930 |
| +0x420 | action 40 handler 0x32420 at 0x32508 | action 40; code 12 = C timer 0xFF in action 20, slot ≠ 0 (0x38AC4-0x38AE0); 20 → 40 needs C bit1 (0x32BA0) | 0x4DC80 |
| +0x424 | action 14 handler 0x30090 at 0x300F0 | action 14 with obj+0x170 == 2: levers inward (+0x13B > 0xF9) + R timer > 0xFB + R bit0 + slot ≠ 0 (0x38318-0x3833C) | 0x4C740 |
| +0x428 | 0x3012C | action 14, obj+0x170 == 3: inward + L timer > 0xFB + L bit0 + slot ≠ 0 (0x38374-0x38398) | 0x4C570 |
| +0x42C | 0x30168 | action 14, obj+0x170 == 6: inward + C timer > 0xFB + C bit0 + slot ≠ 0 (0x383D0-0x383F4; slot 0 → action 1 instead, 0x3841C) | 0x4C910 |
| +0x430 | action 27 handler 0x31010 at 0x31018; action 30 handler 0x31050 at 0x31058 | 27: apex of 23/35/37 with obj+0x180 == 15; code 15 = machine 0 or 1, both sticks up, +0x134 ≤ 6, all three bit0, action 23/35/37 with +0x17A > 24, C timer > 0xF9, slot ≠ 0 (0x384BC-0x384C8). 30: machine 4 only (0x38584-0x38590, moves.md) | 0x4CC80 |
| +0x434 | robot_physics 0x33440 at 0x34860/0x34870 | every frame, slot ≠ 0 (measured: called each frame for both robots, spccall/spccall2 f2500-2501) | 0x693A0 |
| +0x438 | 0x33440 at 0x34EDC/0x34EF8 | every frame, slot ≠ 0; the call is wrapped by FIFO words 5 before and 6 after (0x34EE8, 0x34EFC) (measured as above) | 0x69670 |
| +0x43C | act42 0x33170 at 0x3317C | action 42 (no zero test). Action 42 is written only by 0x44FC0 (0x450F0, 0x45190), which 0x25C50 calls when game state 0x503A00 == 12 for control kinds 0/1 (0x25C8C-0x25CA8): player (obj+0x30 == 0) when 0x51C9D0 == 0, other kinds when 0x51C9D0 == 1 | 0x430B0 |
| +0x440 | act41 0x33110 at 0x3311C | action 41 (no zero test). Written at 0x34578 (health ≤ 0, moves.md) and by 0x44FC0 (0x450C4: 0x51C9D0 == 5; 0x45118: player and 0x51C9D0 == 1; 0x45168: other kinds and 0x51C9D0 == 0). The meaning of 0x51C9D0 is **unknown** here | 0x432A0 |
| +0x444 | 0x33440 at 0x35968/0x35970; 0x3B140 at 0x3E124/0x3E12C (machine-9 code, machine_8_9.md) | every frame unless obj+0x30 == 3 (0x35920) | 0x4B050 (temjin_weapon_gauges) |

How the obj+0x170 values 4 and 5 arise (Temjin, code): obj+0x180 = 5 is set by an L press (L bit0, not close)
while obj+0x170 == 2 (0x38A3C-0x38A48); the R stand routine 0x4B3B0, when its shot phase ends, sets obj+0x170 = 4 if
obj+0x180 == 5 (0x4B510-0x4B51C). obj+0x180 = 6 is set by an R press (R bit0, not close) while obj+0x170 == 3
(0x38880-0x3888C); the L stand routine sets obj+0x170 = 5 at its counter 28 if obj+0x180 == 6 (weapons.md,
0x4B934-0x4B970). 0x4BAA0/0x4BB50 (+0x3C0/+0x3C4, state 4) set the L fire flag obj+0x1AC (0x4BAD8, 0x4BBA8); 0x4BC20
(+0x3B8, state 5) plays an animation and then sets obj+0x170 = 2 and obj+0x17C = 1 (0x4BC88-0x4BC98), i.e. it hands
over to the R stand routine's shot phase. So state 4 = an L shot following an R shot and state 5 = an R shot following
an L shot (code; not measured).

### The obj+0x180 request codes (all written in robot_input 0x37E10)

| code | input and state | consumed by | result |
|---|---|---|---|
| 1 | L, L bit1, action 2, +0x3F0 ≠ 0 | per-machine close routine (+0x3E4/+0x3E8) at its decision frame | action 5 (other machines); Temjin 0x4D240 → action 7 for codes 1 and 3 (0x4D3D4-0x4D3E8) |
| 2 | R, R bit1, action 3, +0x3F4 ≠ 0 | same | action 6 (other machines); Temjin 0x4D240 does not test 2 or 4 |
| 3 | R, R bit1, action 2, +0x3F8 ≠ 0 | same | action 7 |
| 4 | L, L bit1, action 3, +0x3FC ≠ 0 | same | action 8 (other machines) |
| 5 | L, L bit0 (not bit1), obj+0x170 == 2 | R stand routine | obj+0x170 = 4 |
| 6 | R, R bit0 (not bit1), obj+0x170 == 3 | L stand routine | obj+0x170 = 5 |
| 7 / 8 | R / L with bit1 during action 11 | action 11 handler 0x2FC40 | action 12 / 13 |
| 9 | outward levers in action 19 or 20 | action 20 | action 37 (moves.md) |
| 10 / 11 / 12 | R / L / C during action 20 | action 20 | 39 / 38 / 40 (moves.md) |
| 13 (+0x182) | R or L with bit1 while obj+0x170 == 2 or 3 (R: +0x182 = 0 for state 2, 2 for state 3; L: 1 for state 2, 3 for state 3) | the stand/walk shot routine at the end of its shot phase (Temjin 0x4B4B8, 0x4B6EC, 0x4B95C, 0x4BA74) | action 9, obj+0x174 = +0x182, obj+0x176 = −1 |
| 14 (+0x182) | R or L with bit0 but not bit1 during action 2 or 3 (table above for +0x182) | the close routine at its decision frame (Temjin 0x4D3FC-0x4D418) | action 10, obj+0x174 = +0x182 |
| 15 | jump + both sticks up + C (table above) | rising pre-handlers at the apex (0x37788) | action 27 |

Values per machine of the codes that need a non-zero slot are in the slot table; the decision frame of Temjin's close
routine is its counter obj+0x17A == 42 (0x4D3C8).

### Actions 9, 10, 11 (generic handlers)

- **Action 9 (0x2F910):** speed +0x59C (0x2FA04-0x2FA24); copro cmd 31 distance to the opponent, and obj+0x17E += 1
  when that distance is < 9.0 (double 0x40220000:0) or obj+0x17A > 48 (0x2F978-0x2FA00); animation from param+0x1D8/+0x1DC + obj+0x174·40 when obj+0x176 is
  negative or > 3 (0x2FAA0), else from +0x1E0/+0x1E4 table. At the end of the animation: action 3 if obj+0x174 is 1 or
  3, else action 2, with **obj+0x17A = 21** (0x2FB3C-0x2FB58), i.e. the close routine starts at frame 21. So code 13
  turns a running shot into the close attack of the button pressed second (R → 2, L → 3). Not measured.
- **Action 10 (0x2FBC0):** only dispatches +0x408/+0x40C/+0x410/+0x414 by obj+0x174 = 0..3 (no animation code of its
  own).
- **Action 11 (0x2FC40):** animation +0x350/+0x354, then +0x358/+0x35C; at the end of the second: action 12 if
  obj+0x180 == 7, 13 if 8; otherwise it stays on the last frame of the second animation while the inward timer +0x13B is non-zero and any
  bit1 is set (0x2FDB8-0x2FDD4), else plays
  +0x360/+0x364 and returns to action 0 with obj+0x170 = 1 (0x2FD70-0x2FE5C).
- Actions 2-8, 12, 13 (0x2F080 ...): after the slot call, if obj+0x17E == 0 and obj+0x1B4 ≠ 0, obj+0x17E += 1 and
  speed obj+0x1C4 = 0 (e.g. 0x2F198-0x2F1B4). Their approach speed is +0x59C (2, 3, 5, 6 depending on +0x176) or
  +0x5A0 / +0x5A4 (0x2F150, 0x2F564-0x2F56C, 0x30044).

### Other machines' targets (from `python tools/params.py work/prog.bin 3a0 450`)

| slot | Viper2 (1) | Belgdor (2) | Raiden (3) | Dorkas (4) | Fei-Yen (5) | Apharmd (6) | Bal-Bas-Bow (7) | id 8 | id 9 |
|---|---|---|---|---|---|---|---|---|---|
| +0x3A8 | 0x52D10 | 0x568C0 | 0x4F010 | 0x5E360 | 0x5A5D0 | 0x62220 | 0x65500 | 0x568C0 | 0 |
| +0x3AC | 0x52F90 | 0x56AD0 | 0x4F220 | 0x5E5A0 | 0x5A870 | 0x62460 | 0x65730 | 0x56AD0 | 0 |
| +0x3B0 | 0x53280 | 0x56D00 | 0x4F450 | 0x5E8C0 | 0x5AB70 | 0x626E0 | 0x65970 | 0x56D00 | 0 |
| +0x3B4 | 0x534B0 | 0x56E20 | 0x4F550 | 0x5EA80 | 0x5ADD0 | 0x62870 | 0x65B90 | 0x56E20 | 0 |
| +0x3B8 | 0x538D0 | 0x57110 | 0x4F7F0 | 0x5EE30 | 0x5B210 | 0x62B10 | 0x65F90 | 0 | 0 |
| +0x3BC | 0x53960 | 0x571B0 | 0x4F890 | 0x5EED0 | 0x5B2B0 | 0x62BB0 | 0x66030 | 0 | 0 |
| +0x3C0 | 0x53730 | 0x56F50 | 0x4F670 | 0x5EC70 | 0x5B070 | 0x62990 | 0x65DD0 | 0 | 0 |
| +0x3C4 | 0x537D0 | 0x57020 | 0x4F720 | 0x5ED40 | 0x5B110 | 0x62A40 | 0x65EA0 | 0 | 0 |
| +0x3C8 | 0x53A60 | 0x57270 | 0x4F950 | 0x5EF90 | 0x5B3B0 | 0x62E90 | 0x660F0 | 0x57270 | 0 |
| +0x3CC | 0x55CF0 | 0x59AE0 | 0x52070 | 0x61660 | 0x5D2F0 | 0x64B60 | 0x68230 | 0x59AE0 | 0 |
| +0x3D0 | 0x56180 | 0x59CF0 | 0x52420 | 0x61890 | 0x5CFA0 | 0x64DD0 | 0x68660 | 0 | 0 |
| +0x3D4 | 0x55F30 | 0x59FA0 | 0x526B0 | 0x61B90 | 0x5D620 | 0x64F40 | 0x68430 | 0 | 0 |
| +0x3D8 | 0x55B80 | 0x59560 | 0x51B80 | 0x60FA0 | 0x5DC20 | 0x646C0 | 0x688C0 | 0x59560 | 0 |
| +0x3DC | 0x55A30 | 0x59720 | 0x51D40 | 0x611B0 | 0x5DDF0 | 0x64830 | 0x68C70 | 0 | 0 |
| +0x3E0 | 0x54D90 | 0x59870 | 0x51E70 | 0x61430 | 0x5D9C0 | 0x64990 | 0x68A70 | 0 | 0 |
| +0x3E4 | 0x54930 | 0x57EA0 | 0x50510 | 0x5FBD0 | 0x5BE10 | 0x63960 | 0x66B30 | 0 | 0 |
| +0x3E8 | 0x54650 | 0x57B70 | 0x501E0 | 0x5F8F0 | 0x5BB40 | 0x63960 | 0x66800 | 0 | 0 |
| +0x3EC | 0 | 0 | 0 | 0 | 0 | 0x62C70 | 0 | 0 | 0 |
| +0x3F0 | **1** | 0x584A0 | 0x50B50 | 0x601C0 | 0x5C240 | 0x63C00 | 0x67230 | 0 | 0 |
| +0x3F4 | **1** | 0x58300 | 0x50970 | 0x5FE80 | 0x5C0E0 | 0x63C00 | 0x66E50 | 0 | 0 |
| +0x3F8 | 0 | 0x58160 | 0x507D0 | 0x60020 | 0 | 0x63C00 | 0x67050 | 0 | 0 |
| +0x3FC | 0 | 0x58700 | 0x50DF0 | 0x60390 | 0 | 0x63C00 | 0x67470 | 0 | 0 |
| +0x400 | 0x54C10 | 0x589A0 | 0x51090 | 0x60560 | 0x5C3A0 | 0x63D50 | 0x676B0 | 0 | 0 |
| +0x404 | 0x54CD0 | 0x58A60 | 0x51150 | 0x60620 | 0x5C460 | 0x63D50 | 0x67780 | 0 | 0 |
| +0x408 | 0x55220 | 0x58E60 | 0x51520 | 0x60920 | 0x5C790 | 0 | 0x67AB0 | 0 | 0 |
| +0x40C | 0x55020 | 0x58CA0 | 0x51390 | 0x607B0 | 0x5C5D0 | 0 | 0x678F0 | 0 | 0 |
| +0x410 | 0x550D0 | 0x58D50 | 0x51440 | 0x60860 | 0x5C680 | 0x63EC0 | 0x679A0 | 0 | 0 |
| +0x414 | 0x54F70 | 0x58BF0 | 0x512E0 | 0x60700 | 0x5C520 | 0x63E10 | 0x67840 | 0 | 0 |
| +0x418 | 0x55390 | 0x58F70 | 0x51600 | 0x609E0 | 0x5C8A0 | 0x63FA0 | 0x67BC0 | 0 | 0 |
| +0x41C | 0x55690 | 0x592C0 | 0x518E0 | 0x60C80 | 0x5CC20 | 0x63FA0 | 0x67EF0 | 0 | 0 |
| +0x420 | 0 | 0 | 0 | 0 | 0 | 0x642F0 | 0 | 0 | 0 |
| +0x424 | 0x53EB0 | 0x57760 | 0x4FE20 | 0x5F360 | 0x5B8F0 | 0x63380 | 0x665B0 | 0 | 0 |
| +0x428 | 0x53C80 | 0x57560 | 0x4FC50 | 0x5F160 | 0x5B6F0 | 0x631B0 | 0x663B0 | 0 | 0 |
| +0x42C | 0x54100 | 0x57940 | 0x50010 | 0x5F540 | 0 | 0x63550 | 0x66260 | 0 | 0 |
| +0x430 | 0x542B0 | 0 | 0 | 0x5F720 | 0 | 0 | 0 | 0 | 0 |
| +0x434 | 0x6A890 | 0x6B2D0 | 0x69C80 | 0x6D3A0 | 0x6BAB0 | 0x6DD60 | 0x6E9E0 | 0x6F260 | 0 |
| +0x438 | 0x6AB60 | 0x6B690 | 0x6A190 | 0x6D850 | 0x6C000 | 0x6DFC0 | 0x6ECE0 | 0 | 0 |
| +0x43C | 0x43620 | 0x43DF0 | 0x433B0 | 0x44610 | 0x443D0 | 0x44160 | 0x447E0 | 0x44980 | 0 |
| +0x440 | 0x43D00 | 0x44050 | 0x43510 | 0x44730 | 0x44510 | 0x442B0 | 0x448E0 | 0x44A30 | 0 |
| +0x444 | 0x529B0 | 0x56560 | 0x4ECB0 | 0x5E000 | 0x5A270 | 0x61E00 | 0x651D0 | 0x68E60 | 0x69180 |

Notes on the table:
- Viper2's +0x3F0/+0x3F4 = 1 are not code addresses. 0x37E10 only tests them for non-zero, so codes 1 and 2 are
  allowed for Viper2; actions 5/6 would then `callx` address 1. Whether Viper2's close routines (0x54930, 0x54650)
  ever enter 5 or 6: their literal stores to obj+0x172 write only 0, 2 / 3 and 10 (act_writers scan, work/scratch/moves/act_writers.txt:
  0x54650 → 0, 2, 10; 0x54930 → 0, 3, 10),
  so **no** path into 5/6 was found for Viper2.
- Action entries written by the other close routines (stores of a literal to obj+0x172, same scan): Belgdor
  0x57EA0 → 5, 7, 10 and 0x57B70 → 8, 6, 10; Raiden 0x50510 → 5, 7, 10 and 0x501E0 → 8, 6, 10; Dorkas 0x5FBD0 → 5, 7,
  10 and 0x5F8F0 → 8, 6, 10; Fei-Yen 0x5BE10 → 5, 10 and 0x5BB40 → 6, 10; Apharmd 0x63960 → 7, 10; Bal-Bas-Bow
  0x66B30 → 7, 5, 10 and 0x66800 → 6, 8, 10. Conditions not read.
- What the other machines' routines do was not read here (see machine_1..7.md for the ones they measured).

### Per-frame slots +0x434 / +0x438 (Temjin)

- 0x693A0 (+0x434) writes only object words: obj+0xBA, obj+0xBC, obj+0xB6 + 2·obj+0x19E, and its counters
  obj+0x1A0, +0x1A4, +0x1A8, +0x1AE (switch on obj+0x1AE at 0x693C0, 5 cases), using 0x5024E8 & 3. What obj+0xB6..+0xBC
  select is **unknown**.
- 0x69670 (+0x438) sends copro commands (0x14/0x15/0x16, 0x12, 5, 6, 0x11 ...) with angles read from the table at
  0x562430.. / 0x562480.. (the table filled by 0x8E970/0x8EBF0, weapons.md) and writes obj+0x1A2. Purpose **unknown**.
- For id 8, +0x434 = 0x6F260 grows obj+0xAC (machine_8_9.md).

### Actions 41 / 42 (Temjin +0x440 / +0x43C)

0x432A0 (+0x440) plays the animation pair at 0x430A0 (obj+0x17A counter, clamped at the last frame) and, only in game
state 12, writes obj+0xC2 (17 after frame 44, else clamp(62 − frame, 2, 61)) and obj+0xC8 = 2 (0x43314-0x43378).
0x430B0 (+0x43C) is similar (writes obj+0x17E, +0x1AE, +0xC2, +0xC8 and the animation words). Their meaning is
**unknown**; act41 also sets obj+0x19A = (rng_next & 0xFF) mod (obj+0x70 → +0x34) when obj+0x30 ≠ 3, that value > 0 and
(0x5024E8 & 7) == 0 (0x33128-0x33164). 0x44FC0 changes the action only when it is 0, 41 or 42 (0x45080-0x4509C); what
game state 12 is, is **unknown** here.

## 2. Temjin special shots (measured)

Inputs (active-low, IN1 = left lever, IN2 = right lever): forward dash `2450-2455: in1=dd,in2=dd` then levers held up;
right dash `bd/bd` then `bf/bf`; shots during the dash at 2470-2475 (R = right lever & 0xFE, L = left lever & 0xFE).
Jump: levers outward `2450-2452: in1=7f,in2=bf`, shot at 2470-2472. Action 14: inward `in1=bf,in2=7f` from 2450, shot
2451-2453. Close range: the CPU comes in by itself; R at 2535-2540, C at 2533-2538, or after the action-14-C script
(`I` below) L at 2612-2616 / R at 2600-2604.

Slot numbers: R channel slots 2-5 (highest free first), L slots 0-1, C slot 6 (weapons.md; confirmed in every run
below). Heat: every spawn added exactly the per-shot cost of its channel to the channel heat (pc 0x4B114 R +10,
0x4B12C L +300, 0x4B144 C +180 = params +0x5D0/+0x5D4/+0x5D8) on the spawn frame; no special shot used a different
cost. Gauge % (obj+0x1E2..+0x1E6) was not logged.

### Dash shots (action 31 → routine +0x3CC/+0x3D0/+0x3D4)

Sequence (all six cases): dash latch at f2450 → action 31, obj+0x170 = 0, obj+0x176 = direction (0 forward, 3 right),
obj+0x17E = 0; f2459 obj+0x17E = 1 and the dash counter obj+0x17A restarts (0x316FC); the shot press is latched in
obj+0x174 (R at 0x31590 → 1 at f2472, L at 0x31568 → 2 at f2472 and obj+0x17A reset to 0, C at 0x31590 → 3 at f2470;
C is accepted on the press frame, R and L two frames later, as the timers in moves.md). The routine then runs every
frame and ends the dash itself (action 0, obj+0x170 = 1, written by the routine).

| case | runs | kind / slot | spawn frames (routine counter) | speed: aux+0x14 / measured step | flags (spawn routine; end of spawn frame) | action 0 at (writer) |
|---|---|---|---|---|---|---|
| fwd R | spcdfRa/b | 8 / slot 5, then 5 again (freed after its hit) | f2475, f2483 (obj+0x17A 16, 24; fire flag at 0x4E8A8) | 9 / 9.0 | 0x0008; 0x2008 after 0x9EDC4 | f2555 (0x4E868) |
| side R | spcdsRa/b | 9 / slot 5 ×4 | f2475, 2483, 2491, 2499 (16, 24, 32, 40; 0x4E908) | 3.5 / 3.5, then +0.23 per frame | 0x0008; first shot stayed 0x0008, the other three 0x2008 after 0x9EDC4 | f2555 |
| fwd L | spcdfLa/b | 2 / slot 1 | f2502 (counter 30 after the L reset at f2472; 0x4EB10) | horizontal 6.8, vy 0, −0.1 per frame | 0x4008 | f2552 (0x4EAC4) |
| side L | spcdsLa/b | 3 / slot 1 | f2502 (0x4EB10) | horizontal 5.5, vy +0.05, −0.04 per frame | 0x4008 | f2552 |
| fwd C | spcdfCa/b | 14 / slot 6 | f2487 (counter 28; 0x4EC0C) | 8 / 8.0, 8.0, then +0.2 per frame (8.2, 8.4, 8.6; spcdfCa/b, spcvdfCa/b) | 0x2008 | f2531 (0x4EC7C) |
| side C | spcdsCa/b | 15 / slot 6 | f2487 (0x4EC0C) | 9 / 9.0 | 0x2008 | f2531 |

Code (0x4E6B0, dash R): fire flag obj+0x1AB at counter 16 and 24 when obj+0x176 == 0, 16 and 20 when == 1 (backward,
not measured), every 8 frames for counters 16..40 otherwise (0x4E88C-0x4E908); action 0 after counter 95, with sound
param+0x49C (+0x4A4 for colour side 1) (0x4E830-0x4E888). Dash L (0x4E910): fire at counter 30, or 31 when
obj+0x176 == 1 (0x4EAE8-0x4EB10). Dash C (0x4EB20): fire at counter 28 with sound 0x111A / 0x113E (0x4EC04-0x4EC34).
All three write sub-state obj+0x1B2 = 9 at entry and 10 at the end (moves.md). The kinds come from fire_weapon_* with
action 31 and obj+0x188 (weapons.md): forward → 8 / 2 / 14, right (obj+0x188 = 3, "other") → 9 / 3 / 15.

Hits seen (same in both runs of each pair): fwd R both kind-8 shots hit the CPU (hit record +0x4A = 233 at f2478,
218 at f2485; opponent +0x1D0 1000 → 767 at f2478 only; also spcvdfRa/c/d; **runs disagreed**: spcvdfRb had 234 / 220
and 766). Fwd L kind 2 hit in its end state (+0x4A = 150; f2541 in
spcdfLa, f2528 in spcdfLb — **runs disagreed** on the frame, the damage agreed). Side L kind 3: +0x4A = 75 at f2569.
Fwd C kind 14: +0x4A = 20 at f2493. Side R and side C shots ended on the floor (flags 0x0103) without a hit.

### Jump shots (shot while rising → routine +0x3D8/+0x3DC/+0x3E0 in action 24)

Sequence: outward levers f2450 → action 22, f2453 action 23. The shot press is latched by act23_rise in obj+0x17E
(R 1 at 0x30C8C with obj+0x17C = 0; L 2; C 3), seen at f2472 (R, L) and f2470 (C). For R the rising pre-handler also
sets obj+0x170 = 2 (0x37754, f2472) and at the apex obj+0x17C = 1 (0x377C4). Apex: action 24 at f2515 (written at
0x377B0). From then on act24_fall calls the slot instead of its own fall code.

| case | runs | kind / slots | spawn frames | speed (aux+0x14 / step) | height obj+0x0C | action 25 at | action 0 at |
|---|---|---|---|---|---|---|---|
| R | spcjRa/b | 11 / slots 5, 4, 3 | f2524, 2528, 2532 (fire flag 0x4E330) | 3.2 / 3.2, then rising (+0.1 per frame) | not written f2515-2570 (stays 53.07), then written by 0x4E310 f2571-2629 | f2630 | f2657 |
| L | spcjLa/b | 5 / slot 1 | f2529 (0x4E3F4) | horizontal 3.0, vy −1.0, −0.05 per frame | written by 0x4E494 f2515-2573 | f2574 | f2601 |
| C | spcjCa/b/c | 17 / slot 6 | f2531 (0x4E5A4) | 6.5 / 6.5 | written by 0x4E69C f2515-2593 | f2594 | f2621 |

So the R jump shot holds the robot at the apex height for 56 frames and the C one lengthens the fall to 79 frames
(the L one falls in 59 frames, the same as the no-shot fall in moves.md). Hits: all three kind-11 shots hit
(+0x4A = 140 each, f2547/2551/2555; +0x1D0 1000 → 860 → 720; also spcvjRa/c/d; **runs disagreed**: in spcvjRb the CPU
was farther away and the hits were 136/135/135 at f2554/2558/2563, +0x1D0 864 → 729). Kind 5 hit (+0x4A = 100, f2558). Kind 17 hit
(+0x4A = 20, f2554) in spcjCa and spcjCc; in spcjCb it hit the floor at f2555 (**runs disagreed**, the CPU was at a
different distance from f2515).

### Close range (actions 2, 3, 4)

| case | runs | entry | sequence | projectile | heat |
|---|---|---|---|---|---|
| R close (action 2) | spccRa/c (spccRb disagreed: no close range, normal R shot kind 7) | R press f2535, R bit1 (distance 37.0 at f2537) | action 2 at f2537 (0x38998), obj+0x170 = 0, obj+0x17E = 1 (0x2F0A8); action 0 at f2601 (0x4D344), 64 frames | none (no slot written) | none |
| R close (action 2) | spccSa/b, spcvmela-d (I + R at 2600-2604) — **runs disagreed**: in spcvcSa/b (same script) the CPU was at 110 / 147 at f2602 and a normal R stand shot (kind 7, 0x4B470) came out at f2611 | distance 42.3 at f2602 | action 2 at f2602, obj+0x17E 0 → 1 at f2608; action 0 at f2666 (64 frames) | none | none |
| L close (action 3) | spccLa/b (I + L at 2612-2616) | L bit1 from f2611 (distance 13.5; Temjin +0x5B4 = 15) | action 3 at f2614 (0x38998); action 0 at f2678 (0x4D344), 64 frames | none | none |
| C close (action 4) | spccCa/b | C press f2533, C bit1 (distance 45.2) | action 4 at f2533 (0x38B14), obj+0x176 = 1 (0x4BDB4); fire flag at f2562 (0x4C0D0); action 0 at f2593 (0x4BFE4), 60 frames | kind 13, slot 6, speed 5 / 5.0 (then rising), flags 0x2008; ended on the floor f2639 | C +180 |

`I` = the action-14-C script `2450: in1=bf,in2=7f; 2451-2453: in1=be,in2=7e; 2454-2460: in1=bf,in2=7f`, after which the
CPU came to distance 13.5 at f2611 in spciC*, spccL*, spccS*, spcc2F*, spcc2L*, spcviCb, spcvcLa/b, spcvc2Fa/b,
spcvc2La/b, spcvmela-d, but **not** in spcviCa, spcvcSa, spcvcSb (the CPU took another path; **runs disagreed**).

The R/L close routine 0x4D240 (same routine for both) spawns nothing. Code: its counter obj+0x17A advances only while
obj+0x1DB and +0x1DC are ≤ 0xF9 (0x4D288-0x4D3C4); animations 0x477B0 (frames ≤ 20), 0x477B8 (21-41), 0x477C0
(42-63); after 63 → action 0, obj+0x170 = 1 (0x4D344-0x4D378). For counters 24..30 with obj+0x1DB == 0 it writes
**obj+0x1B4 = 0x49710 + counter·20**, obj+0x1B8 = 0.9, obj+0x1BC = 16, obj+0x1BE = sound 0x1202 (0x122A for colour
side 1) and obj+0x1C0 = yaw + obj+0x34 (0x4D48C-0x4D514); sounds 0x1202/0x1204 when obj+0x1DB is 0xFE / 0xF9.
Measured (spcmela/b, action 2 from f2602): those writes on frames 2625-2631 with obj+0x1B4 = 0x498F0, 0x49904, ...,
0x49968, +0x1B8 = 0x3F666666, +0x1BC = 16, +0x1BE = 0x1202, +0x1C0 = 0. No hit record was written to the opponent
(+0x48..+0x4F) and its +0x1D0 did not change in these runs. Which code reads obj+0x1B4.. (a melee hit test) is **not
traced** here (moves.md: 0xDFCB0 writes 16 to another object's +0x4C and 0xFF to +0x1DB).

Follow-ups during action 2 (code 14, measured): an R press at f2620-2624 during action 2 (R bit0, R bit1 clear) set
obj+0x180 = 14, +0x182 = 3 at f2622 (0x389DC/0x389E4); at f2643 0x4D408 wrote action 10 with obj+0x174 = 3, so action 10
called +0x414 = 0x4D7A0: two kind-7 shots in slots 5 and 4 at f2664 and f2672 (fire flag 0x4D7F4, +10 heat each,
speed 4), then action 0 with obj+0x170 = 2 and obj+0x17C = 3 at f2687 (0x4D818-0x4D844) and the stand R routine ended
at f2696 (spcc2Fa/b). An L press at the same time set code 14 / +0x182 = 2 (0x38828/0x38830), action 10 with
obj+0x174 = 2 at f2643 → +0x410 = 0x4D850: one kind-1 shot in slot 1 at f2663 (0x4D8AC, +300 heat, speed 3), action 0
at f2688 (0x4D900) (spcc2La/b). The kinds are the default ones because action 10 is not 31/24/14 (weapons.md).

### Action 14 (inward levers + shot → +0x424/+0x428/+0x42C)

| case | runs | entry | kind / slots | spawn frames | speed | action 0 at |
|---|---|---|---|---|---|---|
| R | spciRa/b | action 14 at f2453 (0x3833C), obj+0x170 = 2 | 12 / slots 5, 4 | f2462, f2470 (fire flag 0x4C840) | 10 / 9.9-10.0 | f2513 (0x30194), 60 frames |
| L | spciLa/b | action 14 at f2453 (0x38398), obj+0x170 = 3 | 6 / slot 1 | f2473 (0x4C668) | horizontal 1.8, vy +2.06, −0.08 per frame | f2513, 60 frames |
| C | spciCa/b | action 14 at f2451 (0x383F4), obj+0x170 = 6, obj+0x17E = 1 (0x4C974) | 18 / slot 6 | f2479 (0x4CBB8) | 10 / 10.0 | f2529, 78 frames |

Flags: kind 12 written 0x0008 by the spawn routine and 0x2008 by 0x9F1CC on the spawn frame (homing bit cleared at f2483/f2491 by 0x9FC84, 21 frames after spawn; then floor
f2518/f2519); kind 6 0x4028 (0xA1570), end state f2523 (0x9FF3C); kind 18 0x2008. Bits 0-4 are cleared every frame by 0xBE3C4 (weapons.md), so the next frame shows 0x2000 / 0x4000 / 0x4020. Hits: kind 6 +0x4A = 180
(f2530), kind 18 +0x4A = 20 (f2491); kind 12 no hit. Heat R +10 per shot, L +300, C +180. Durations agree with
moves.md (60/60/78).

### Summary: Temjin special-shot kinds (measured)

| situation | R | L | C |
|---|---|---|---|
| stand/walk (weapons.md) | 7 | 1 | 13 (action 1) |
| dash forward | 8 ×2 (counters 16, 24) | 2 | 14 |
| dash sideways (right) | 9 ×4 (every 8 frames) | 3 | 15 |
| jump (pressed while rising, fired falling) | 11 ×3 (every 4 frames), hovers 56 frames | 5 | 17, fall 79 frames |
| close range | action 2: no projectile | action 3: no projectile | action 4: kind 13 |
| action 14 | 12 ×2 (8 frames apart) | 6 | 18 |
| action 10 (R/L during action 2, not close) | 7 ×2 via +0x414 | 1 via +0x410 | — |

## Functions named with confidence

| address | name | evidence |
|---|---|---|
| 0x4E6B0 | temjin_dash_rshot | param+0x3CC, called by act31_dash with obj+0x174 = 1; fire flag at 0x4E8A8/0x4E908; runs spcdfR, spcdsR |
| 0x4E910 | temjin_dash_lshot | param+0x3D0; fire flag 0x4EB10; runs spcdfL, spcdsL |
| 0x4EB20 | temjin_dash_cshot | param+0x3D4; fire flag 0x4EC0C; runs spcdfC, spcdsC |
| 0x4E170 | temjin_air_rshot | param+0x3D8, act24_fall with obj+0x17E = 1; fire 0x4E330; run spcjR |
| 0x4E350 | temjin_air_lshot | param+0x3DC; fire 0x4E3F4; run spcjL |
| 0x4E4B0 | temjin_air_cshot | param+0x3E0; fire 0x4E5A4; run spcjC |
| 0x4D240 | temjin_close_rl | param+0x3E4 and +0x3E8 (actions 2/3); no projectile, writes obj+0x1B4.. at counters 24-30; runs spccR, spccL, spcmel |
| 0x4BD80 | temjin_close_c | param+0x3EC (action 4); kind 13 at f2562; run spccC |
| 0x4C740 | temjin_act14_rshot | param+0x424; kind 12 ×2; run spciR |
| 0x4C570 | temjin_act14_lshot | param+0x428; kind 6; run spciL |
| 0x4C910 | temjin_act14_cshot | param+0x42C; kind 18; run spciC |
| 0x4D7A0 | temjin_act10_r | param+0x414 (action 10, obj+0x174 = 3); kind 7 ×2; run spcc2F |
| 0x4D850 | temjin_act10_l | param+0x410 (action 10, obj+0x174 = 2); kind 1; run spcc2L |
| 0x4B3B0 | temjin_rshot_stand | param+0x3A8; fire flag 0x4B470; code-13 → action 9 at 0x4B4C0; runs spccRb (kind 7 at f2546), spcvcSa/b (kind 7 at f2611) |
| 0x2FBC0 | act10_dispatch | action 10 handler: calls +0x408/+0x40C/+0x410/+0x414 by obj+0x174; run spcc2F/L |
| 0x2F910 | act09_to_close | action 9 handler: approach, then action 2 or 3 at frame 21 (code) |
| 0x2FC40 | act11 | action 11 handler: → 12 / 13 on codes 7 / 8 (code) |
| 0x44FC0 | (name state12_set_end_action rejected by the verifier: that state 12 / actions 41-42 are an "end" is not established; neutral: state12_set_action_41_42) | called by 0x25C50 in game state 12; writes action 41/42/0 by 0x51C9D0 and control kind (code) |

## Open questions

- What 0x51C9D0 holds (it selects action 41 or 42 in state 12) and what actions 41/42 show.
- The melee record obj+0x1B4..+0x1C0 written by temjin_close_rl: its reader and whether it damages (no hit in the
  runs here; the CPU moved away, distance jumped from ~1 to ~187 within 60 frames in spccR/L/S for a reason not
  established).
- Purpose of the per-frame routines +0x434 (0x693A0) and +0x438 (0x69670).
- Actions 5-8, 9, 11-13, 38-40 and 27/30 were not measured for Temjin here (code only). Temjin's +0x3F0..+0x3FC are
  all 0x4D520 and its close routine maps codes 1 and 3 to action 7 only; codes 2/4 (follow-ups in action 3) are not
  consumed by 0x4D240.
- Backward-dash shots (obj+0x176 = 1: kinds 10 / 4 / 16 by the table) were not measured.
- Other machines' special routines were not read or measured here.
