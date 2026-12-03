# Machine 2 (VR.BELGDOR as player)

Verified by an independent check: 96 claims re-checked (runs m2belgdorv_sel_a/b, walkF/walkB/walkL/walkR/jump/jumpT/
dashF/dashB/dashL/dashR/turn _a/_b, shotL_a/b/c, shotR_a/b, shotC_a/b/c; params.py, pseudoc of 0x56560, 0x4B050,
0x568C0, 0x56D00, 0x57270, 0xA58E0, 0xA5BE0, 0xA5F80, 0xA5E20, 0xA5ED0, 0xBFD50, 0xBFCF0, 0xA4420, 0xA4520, 0x37E10 and
the movement functions; ROM tables 0xBDB70, 0xBD8A0/0xBD990/0xBDA80, 0x13B3F8, 0x13A728; scratch in
work/scratch/m2belgdorv/); changed: walk-start counter parameter (+0x4AC = 64), forward walk position change (falls
from f2138, not +0.002), walk-stop length (15 frames back), frames with y > 0 (105, f2124-2228), turn ramp start and the
unlocked turn end value, obj+0x1DD write frames, L-chain robot hit (runs disagreed), C kind +4/+8 ranges, the L-shot
length pointer, missing machine-id compares 8/9 at 0x35980/0x35988.

Sources: code (tools/pseudoc.py listings in work/scratch/m2belgdor/: f_56560, f_568c0, f_56d00, f_57270,
spawn_l/r/c, spawn_c2, a4520) and two-board runs (tools/run2.sh). Every measured value below was seen identically in
two runs `m2belgdor_<test>_a` and `m2belgdor_<test>_b` (same script, separate invocations) unless marked. The
helper work/scratch/m2belgdor/t.sh runs both; an.py / sum.py / ev.py / step.py / cmp.py read the write logs.
Parameter values: `python tools/params.py work/prog.bin 3a0 690` (Belgdor block 0xCCD0 = 0x19270[2]).

Where a/b differed, it was the CPU opponent first (its distance obj+0x7C from f2151 in walkB, dashF, dashB, dashR);
the player fields (+0x8..+0x10, +0x172, +0x188, +0x1C4, +0x184, +0x1F0, +0x1B2, +0x1C8, +0x1CC) were identical in
every pair over f2100-2240 (cmp.py) except dashF from f2161, where run a's robot touched the CPU (x pushed 0.99)
and run b's did not. Speed and duration still agree.

## Selecting the machine

Script (board 0, after run2.sh's coin 1600 / start 1700): `1690-1735:in2=bf;1760-1762:in2=fe;1800-1802:in2=fe`.
Measured (m2belgdor_sel1, m2belgdor_sel2, identical): cursor 1/2/3 at f1690/1710/1730 (0xCE324), right-shot
confirm at **f1760: 0x503A98 = 2** (0xCE4FC), state 4 → 5 at f1800 (0xCE754), 8 at f1803, 9 at f1944, **10 (fight)
at f2064** (0x1A304). Dumps at the end of every test run: 0x503A98 = 2, obj+0x64 = 2, obj+0x6C = 0xCCD0,
opponent 0x503A9C = 0 (TEMJIN). All test inputs start at f2120.

## Movement and weapon values

"Command" below = the stick command (obj+0xF8 / +0xF4) that multiplies obj+0x1C4 (notes.md, Controls). The
per-frame position change is obj+0x1C4 × command; the command ramps with the hold counters (measured ramp 0.0547·n
during walk start in all four directions; Belgdor +0x4A8 = 70, +0x4AC = 64, +0x4B0 = 70: 4·70·n/5120 = 0.0547·n fits 70,
which offset feeds which counter is **unknown**) and is about 0.823 on the first walk frames.

| quantity | value | parameter (offset, value) | source |
|---|---|---|---|
| walk start fwd, obj+0x1C4 | 2.5 for 15 frames (action 15 f2120-2134, 16 at f2135) | +0x534 = 2.5, match | walkF_a/b |
| walk start back / side | 1.21 / 2.2 (15 frames) | +0x538 = 1.21, +0x530 = 2.2, match | walkB, walkL, walkR a/b |
| walk start position change | linear ramp: fwd 0.1367·n, back 0.0662·n, side 0.1203·n (n = frame of action 15) = speed × 0.0547·n | step 70 fits (+0x4A8 = 70, +0x4B0 = 70; +0x4AC = 64); which offset: **unknown** | same runs, m2belgdorv_walk* a/b |
| walk fwd, obj+0x1C4 | 2.45 (from f2136) | +0x540 = 2.45, match | walkF a/b |
| walk back | 1.85 | +0x544 = 1.85, match | walkB a/b |
| walk left / right | 2.75 / 2.75 | +0x53C = 2.75, match | walkL, walkR a/b |
| walk position change (first full frame) | fwd 2.0155 (f2137), back 1.5219 (f2137), side 2.2645 (f2138); back and side then +~0.0015-0.002/frame while held; fwd instead falls from f2138 (2.0079, 1.9691, 1.9304 … 1.4639 at f2154) while obj+0x1C4 stays 2.45, cause **unknown** | = speed × 0.823 | same runs, m2belgdorv_walkF/B/L/R a/b |
| obj+0x188 | fwd 0, back 1, left 2, right 3 | — | same runs |
| walk below distance 70 | obj+0x1C4 = 2.45·(d+130)/200 (e.g. 2.4484 at d 69.87, f2154) | 0x366B0 (notes.md) | walkF a/b |
| walk stop | action 17 the frame after release (f2201); action 0 at f2217 fwd / left / right (16 frames), f2216 back (15 frames); jump run (walk after landing): 17 at f2300, 0 at f2316 | — | m2belgdorv_walkF/B/L/R, jump a/b |
| jump crouch | action 22, 3 frames (f2120-2122) | — | jump, jumpT a/b |
| jump initial vy | first rise step +1.57 (f2124) = 1.6 − 0.03 | +0x614 = 1.6, match | jump a/b |
| gravity | −0.03 per frame (rise and fall) | +0x62C = 0.03, match | jump a/b |
| apex | y = 41.87 at f2176 (53 frames after 23 began); 24 (fall) from f2178 | from 1.6 / 0.03 | jump a/b |
| air speed obj+0x1C4 | 1.7 in 23 and 24 | +0x54C = 1.7, match | jump a/b |
| frames in the air | y > 0 f2124-2228 (105 frames; y = −0.53 written at f2229, 0 at f2230); action 23 f2123-2177, 24 f2178-2229, 25 (landing) f2230-2248 (19 frames), then 0 | — | jump a/b |
| jump hold vs tap | same: a 3-frame tap (jumpT) gave the same apex and frames as holding 180 frames (jump) | — | jumpT a/b, jump a/b |
| dash fwd speed | 2.7 per frame, straight | +0x570 = 2.7, match | dashF a/b |
| dash back speed | 2.0 | +0x574 = 2.0, match | dashB a/b |
| dash left / right speed | 3.05 | +0x56C = 3.05, match | dashL, dashR a/b |
| dash duration (3-frame input, then released) | action 31 from f2120; action 0 at f2188 fwd (68 frames), f2187 back/left/right (67 frames). No 32/33. Temjin: ~99 | which value sets it: **unknown** | dashF/B/L/R a/b |
| dash end action | 0 | — | same |
| dash distance scaling | none: 2.7 per frame also at distance < 70 (f2140-2160) | — | dashF a/b |
| dash heat | +60 on each frame the dash input was held (60, 119, 178 at f2120-2122, written at 0x27578), clamped to 120 at f2123 (0x26F9C), then −1 per frame | +0x60C = 60, +0x610 = 120, match | dashF a/b |
| stick turn rate (L back + R fwd), locked (obj+0xA0 = 1) | obj+0x10A ramps 3, 7, 12, 19, 28, 39, 51 … (f2121-2127) to 179 at f2134, then +~0.35/frame to 201 (f2198); yaw obj+0x184 changes by exactly obj+0x10A each frame | +0x514 = 384 (written at 0x26BA8, the +0x514 path 0x26B8C), match: 384 × v² with v = 4c/6144 | turn, turn2 a/b |
| stick turn rate, not locked (obj+0xA0 = 0 from f2198) | 657 at f2199 (0x26C04), then +~1.2/frame; with the input held to f2250 (m2belgdorv_turn a/b) it reached 709 at f2242 and dropped to 209 at f2243 (cause **unknown**); the end value 0x2BC was not reproduced | +0x50C = 1248, match (657 / 1248 = 0.526 = v²) | turn2 a/b |
| health obj+0x1D0 / +0x1D2 | 1000 / 1000 at the run ends (no hits taken) | +0x44C..+0x470 all 1000 | walkF, turn, jump dumps (a/b) |
| L heat per shot / max | heat 0 → 600 at fire (0x565E8), gauge obj+0x1E2 = 75 | +0x5D4 = 600, +0x5E0 = 2400, match ((2400−600)·100/2400) | shotL a/b |
| R heat per shot / max | 0 → 40, gauge obj+0x1E4 = 80 | +0x5D0 = 40, +0x5DC = 200, match | shotR a/b |
| C heat per volley / max | 0 → 120 (f2151), 112 → 232 (f2159, second volley), gauge 50 after the first | +0x5D8 = 120, +0x5E4 = 240, match | shotC a/b/c |

### Shots while standing (input at f2120, 3 frames)

| | left shot (in1=fe) | right shot (in2=fe) | both shots |
|---|---|---|---|
| routine | +0x3B0 = 0x56D00 (obj+0x170 = 3 at f2122, 0x38A5C) | +0x3A8 = 0x568C0 (obj+0x170 = 2 at f2122, 0x388A0) | action 1 at f2120 (0x38B40) → 0x30560 → +0x3C8 = 0x57270 |
| fire frame | f2137 (counter obj+0x178 = 15, 0x56D34) | f2132 (start of phase obj+0x17C = 1, 0x56980) | f2151 (end of phase 1, 0x573F0) and f2159 (end of phase 2, 0x57494) |
| routine ends | f2162 (action 0, obj+0x170 = 1, 0x56DA0) | f2157 (phase 0, obj+0x170 = 1, 0x56AA4) | f2167 (action 0 via obj+0x17C = −1, 0x30598): 47 frames |
| spawn routine | 0xA58E0 (0xBD8A0[2] entry 0) | 0xA5BE0 (0xBD990[2] entry 0) | 0xA5F80 (0xBDA80[2] entry 0) |
| kind, slot | 37 in slot 5 (flags 8) | 43 in slot 13 (flags 8, then 0x2008: homing set by 0x9EA80) | 49 in slots 19 and 18 (f2151), 55 in slots 17 and 16 (f2159); flags 0x2008 |
| speed | 3.0 horizontal ((0.219, 2.992) per frame), vy 0 then −0.08 per frame | 5.0, +0.09375 per frame to 8.0 at age 32 | 49: 3.5, +0.0958 per frame; 55: 2.5, +0.1838 per frame (steering toward the opponent) |
| end | floor at f2155 (18 frames, 0xA4668); see "left-shot chain" | floor at f2168 (bits 8 + 1, 0x9FB34/0x9FB70), freed f2169 (36 frames) | runs a, c: floor (bit 8, 0x9FB34) at f2204 (19 and 18, 17), f2230 (16), f2244 (19); **(runs disagreed: b)**: in b slots 17 and 16 (kind 55) hit the robot (bit 10, 0xBF108) at f2187 / f2189 |
| kind table | 37: speed 3, dvy −0.08, life 0, move 0xA4520 | 43: speed 5, curve +4 = 3 over +8 = 32 frames, life 64, move 0x9F910 | 49: 3.5 (+11.5 over 120), life 100; 55: 2.5 (+12.5 over 68), life 150; move 0x9F910 (measured 3D speed 49: 3.5 then +0.0958; 55: 2.5 then +0.1838, m2belgdorv_shotC a/b) |

Kind parameters from ROM 0x13B3F8 + kind·0x30 (copied to 0x562CB0 at boot) and damage 0x13A728 + kind·0x10:

| kind | spawned by | move / 2nd handler (0xBDB70) | speed (+0) | +4 / +8 | vy0 / dvy | life | damage base / per dist / min / max |
|---|---|---|---|---|---|---|---|
| 37 | L default | 0xA4520 / 0xA4BA0 | 3 | 0 / 0 | 0 / −0.08 | 0 | 220 / 0 / 0 / 999 |
| 38, 39, 40 | L, action 31 (obj+0x188 = 0 / other / 1) | same | 3 | | 0 / −0.08, −0.12, −0.12 | 0 | 250, 180, 180 |
| 41 | L, action 24 | same | 2 | | 0 / −0.08 | 0 | 220 |
| 42 | L, action 14 | same | 4.5 | | 0 / −0.06 | 0 | 250 |
| 43..48 | R (default, 31 dir 0, 31 other, 31 dir 1, 24, 14) | 0x9F910 / 0xA4F30 | 5, 6, 7.5, 3, 3.5, 12 | 3, 3, 2.5, 3, 2.5, 3 / 32, 32, 30, 30, 30, 30 | | 64 | 91.5/−0.05/70/90, 121.5/−0.05/90/110, 73.2/−0.05/56/72, 91.5/−0.05/50/70, 73.2/−0.05/56/72, 91.5/−0.05/45/45 |
| 49..60 | C (two per volley, below) | 0x9F910 / 0xA53F0 (53, 59: 0xA5160; 54, 60: 0xA5660) | 3.5, 4.2, 3.5, 3.5, 2.8, 4.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2 | +4: 11.5, 13.8, 11.5, 11.5, 9.2, 10.5, 12.5, 12.5, 12.5, 7.5, 9.5, 13.0 / +8: 120 (49-54), 68, 80, 100, 100, 100, 80 | | 100, 150, 150, 150, 150, 60, 150, 180, 180, 180, 180, 72 | 120, 250, 100, 80, 100, 120, 250, 250, 180, 160, 180, 200 (per dist 0, min 0, max 999) |

(+8 is stored as an integer: 32 = 0x20 etc.; the params.py float display shows it as a denormal.)

### Left-shot chain (kind 37, move handler 0xA4520; measured shotL a/b, identical)

- In flight (code 0xA4600-0xA472C): y += vy, then floor query 0x6FA10 at (x+vx, z+vz); floor above y → end state;
  else x += vx, z += vz, vy += dvy, age + 1. No lifetime check (kind life 0). Flag bits 9-11 also end it (0xA4550).
- End state entry (0xA4640-0xA46E4): flags = (flags & 0xF0FF) | 0x8010, age = 31, y += 10.0, aux point = slot
  position, aux vx/vz × 3.0. Measured f2155: y −1.29 → 8.71, aux velocity (0.657, 8.976) = 9.0 per frame.
- End state (0xA4730-0xA47AC): age −1 per frame; the aux point moves by aux vx/vz; at age 24, if slot +1
  (generation) ≤ 6: aux y = 0x6FB10(aux x, aux z) and **0xA4420** copies the slot into the highest free slot of
  0-5 with generation + 1, flags | 0x10, age 31, at the aux point. At age 0 the slot is freed and, if its generation is
  7, obj+0x1B0 = 0 (0xA4748).
- Measured: generation 1..7 spawned at f2163, 2171, 2179, 2187, 2195, 2202, 2210 in slots 4, 3, 2, 1, 5, 4, 3
  (0xA446C), each 63.0 units further along the shot direction (e.g. (−1.14, 0, 46.12) → (3.46, 0, 108.95)), y = 0.
  Last piece freed and obj+0x1B0 = 0 at **f2242** (105 frames after firing). Generation 1 got flag bit 10 (robot
  hit, 0xBED98) at f2164 **(runs disagreed: m2belgdorv_shotL_a had no bit 10; m2belgdor_shotL_a/b and
  m2belgdorv_shotL_b/c had it - majority: hit)**; all other chain values were identical in all five runs.
- The spawner 0xA58E0 first calls **0xBFD50**(obj+0x200, 6) (number of used slots of 0-5) and fires nothing unless
  it is 0. It sets obj+0x1B0 = 1 (0xA5954). Measured: obj+0x1B0 = 1 f2137-2241; obj+0x1DD (L ready) written 0 at
  0x568B4 on f2138-2241 (from f2139 after the 1 written at 0x566AC in the same frame); on f2242 only the 1
  (m2belgdorv_shotL a/b/c).

## Belgdor's per-machine routines (block 0xCCD0)

| param | Belgdor | Temjin | role (from the caller, notes.md / weapons.md / moves.md) |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x568C0 / 0x56AD0 | 0x4B3B0 / 0x4B5C0 | right shot, stand / walk |
| +0x3B0 / +0x3B4 | 0x56D00 / 0x56E20 | 0x4B7F0 / 0x4B980 | left shot, stand / walk |
| +0x3B8 / +0x3BC | 0x57110 / 0x571B0 | 0x4BC20 / 0x4BCC0 | obj+0x170 = 5 |
| +0x3C0 / +0x3C4 | 0x56F50 / 0x57020 | 0x4BAA0 / 0x4BB50 | obj+0x170 = 4 |
| +0x3C8 | 0x57270 | 0x4C230 | action 1 (both shots) |
| +0x3CC / +0x3D0 / +0x3D4 | 0x59AE0 / 0x59CF0 / 0x59FA0 | 0x4E6B0 / 0x4E910 / 0x4EB20 | dash shots (action 31, obj+0x174 = 1/2/3) |
| +0x3D8 / +0x3DC / +0x3E0 | 0x59560 / 0x59720 / 0x59870 | 0x4E170 / 0x4E350 / 0x4E4B0 | **not read** |
| +0x3E4 / +0x3E8 / +0x3EC | 0x57EA0 / 0x57B70 / **0** | 0x4D240 / 0x4D240 / 0x4BD80 | close-range R / L / C (actions 2 / 3 / 4); Belgdor has no action 4 (0x38B14 needs +0x3EC ≠ 0) |
| +0x3F0..+0x41C | 0x584A0, 0x58300, 0x58160, 0x58700, 0x589A0, 0x58A60, 0x58E60, 0x58CA0, 0x58D50, 0x58BF0, 0x58F70, 0x592C0 | (Temjin has 0 at +0x408/+0x40C) | obj+0x180 request routines (meaning **unknown**) |
| +0x420 | **0** | 0x4DC80 | action 40 (both shots at the end of 20) |
| +0x424 / +0x428 / +0x42C | 0x57760 / 0x57560 / 0x57940 | 0x4C740 / 0x4C570 / 0x4C910 | action 14 R / L / C |
| +0x430 | **0** | 0x4CC80 | action 27 / +0x180 = 15 path (0x384C8 needs machine 0 or 1 anyway) |
| +0x434 / +0x438 / +0x43C / +0x440 | 0x6B2D0 / 0x6B690 / 0x43DF0 / 0x44050 | 0x693A0 / 0x69670 / 0x430B0 / 0x432A0 | called from 0x33440 / action 41; **not read** |
| +0x444 | 0x56560 | 0x4B050 | weapon gauges |
| +0x488 / +0x48C | 0x120D / 0x1235 | 0x1200 / 0x1228 | R fire sound (0x359B4) |
| +0x490 / +0x494 | 0x1119 / 0x113D | 0x1117 / 0x113B | dash-jump sound (moves.md) |

Spawn tables (24 bytes at 0xBD8A0/0xBD990/0xBDA80 + 2·24; entries: default, action 31 dir 0, 31 other, 31 dir 1,
24, 14):

| channel | routines | slots (base, count) | kinds | init |
|---|---|---|---|---|
| L | 0xA58E0, 0xA5960, 0xA59E0, 0xA5A60, 0xA5AE0, 0xA5B60 | obj+0x200, 6 → slots 0-5, only when all 6 are free (0xBFD50) | 37..42 | 0x9F280 (37, 42; g3 = 3), 0x9F4B0 (38-40), 0x9F6E0 (41); flags 8; obj+0x1B0 = 1 |
| R | 0xA5BE0, 0xA5C40, 0xA5CA0, 0xA5D00, 0xA5D60, 0xA5DC0 | obj+0x2C0, 8 → slots 6-13 | 43..48 | 0x9EA80 (43, g3 = 2), 0x9EC80 (44-46), 0x9EE80 (47), 0x9F080 (48); flags 8 |
| C | 0xA5F80, 0xA5FA0, 0xA5FD0, 0xA6000, 0xA6030, 0xA6060 | obj+0x3C0, 6 → slots 14-19; nothing if more than 4 are used (0xBFD50) | two per call | 0xA5E20 → 0xA3F10 (g3 = 4) + 0xA3F10 (g3 = 5); 0xA5ED0 → 0xA4190 (g3 = 4, 5); flags 0x2008 |

C kind choice: 0xA5F80 (default): 49 if obj+0x17C == 2 else 55 (measured: 49 then 55); 0xA5FA0 / 0xA5FD0 /
0xA6000 (dash): 50 / 51 / 52 if obj+0x17A == 45 else 56 / 57 / 58, via 0xA5ED0; 0xA6030 (action 24): 53 if
obj+0x178 == 33 else 59; 0xA6060 (action 14): 54 if obj+0x17A == 33 else 60.

### Differences from Temjin's code path

- **Gauges 0x56560** (code diff against 0x4B050): heat += cost before the clamp to max (Temjin clamps first, then
  adds, 0x4B108); and at the end (0x568AC-0x568B4) obj+0x1DD (L ready flags) = 0 while obj+0x1B0 ≠ 0. The ready /
  close / gauge % part is the same code.
- **Left shot**: stores 0x2572744 at 0x51AB0C and 0x2572744 + 0x9F5A0 = 0x2611CE4 at
  0x51AB08 (0x56D04-0x56D1C); the routine ends when counter obj+0x178 reaches the s16 at [0x51AB08] + 4 (0x56D60-0x56D80;
  that this is an animation length is **unknown**), fire at counter 15 (Temjin 26), sound 0x120B /
  0x1233 by colour side (0x56D40-0x56D5C); kind 37 moves with 0xA4520 (floor contact turns it into the chain
  above) instead of 0x9FCA0.
- **Right shot 0x568C0**: phases obj+0x17C 0 → 1 → 3 → 0 with animation pairs at 0x48210 / 0x48218 / 0x48220; the
  shot is fired on the first frame of phase 1. At the end of phase 1, if the right-shot press count obj+0x141 ≠ 0
  and obj+0x1DE == 1, phase 1 repeats (another shot) and obj+0x141 is cleared (0x569EC-0x56A14); this repeat was
  **not measured**. obj+0x180 == 13 → action 9; == 5 → obj+0x170 = 4.
- **Both shots 0x57270**: phases 0..3; first volley at the end of phase 1; obj+0x1A6 = 1 when the C heat obj+0x1EE
  was 0 at that moment (0x573BC-0x573E8), and then a second volley at the end of phase 2 (0x57470-0x57494).
  Measured: heat 0 → two volleys (4 projectiles). With heat > 0 only one volley is expected (code; **not measured**).
  Sound 0x120C / 0x1234. obj+0x1AE = 1 in phase 0, 2 in phase 3 (meaning **unknown**).
- Movement (0x25C50, 0x33440, 0x37E10 and the action handlers 0x301B0..0x31A70) has no branch on machine id 2: the
  id compares found are 8 (0x3403C), 5 (0x34D18), 0 (0x36B3C, 0x36BCC, 0x36E58, 0x36F00), 3 (0x37FC8), 0/1/4
  (0x38440-0x384D0), 7 (0x30F58) and 8/9 (0x35980/0x35988, missing in the first version; found by the verifier with a
  search for ld 0x64(..) in these functions). Belgdor runs the shared code with its own parameters; every measured speed
  above equals its parameter.

## Functions (named from the code above)

| address | name | purpose | source |
|---|---|---|---|
| 0x56560 | belgdor_weapon_gauges | param+0x444: heat −1, + cost, clamp, ready flags, gauge %, L ready cleared while obj+0x1B0 | code; shotL/R/C |
| 0x56D00 | belgdor_lshot_stand | param+0x3B0: counter obj+0x178, L fire flag at 15, ends at the animation length | code; shotL a/b |
| 0x568C0 | belgdor_rshot_stand | param+0x3A8: phases obj+0x17C, R fire flag on phase 1, repeat on another press | code; shotR a/b |
| 0x57270 | belgdor_both_shots | param+0x3C8 (action 1): phases 0..3, one or two C volleys | code; shotC a/b/c |
| 0xA58E0 | belgdor_spawn_l | kind 37 in slots 0-5 when all are free, sets obj+0x1B0 | code; shotL a/b |
| 0xA5BE0 | belgdor_spawn_r | kind 43 in slots 6-13 via 0x9EA80 | code; shotR a/b |
| 0xA5F80 | belgdor_spawn_c | two projectiles, kind 49 (obj+0x17C == 2) or 55, via 0xA5E20 | code; shotC |
| 0xA5E20 | spawn_pair_a3f10 | two slots of 14-19 (if ≤ 4 used), kind g3, flags 0x2008, init 0xA3F10 with g3 = 4 then 5 | code; shotC |
| 0xA5ED0 | spawn_pair_a4190 | same with init 0xA4190 | code |
| 0xBFD50 | proj_count_used | number of non-free slots among the n from base | code |
| 0xA4520 | proj_move_chain | move handler kinds 37-42: drop, floor → end state with a 9.0/frame aux point, child at age 24 | code; shotL a/b |
| 0xA4420 | proj_chain_child | copies a slot into a free slot 0-5 with generation + 1 at the aux point | code; shotL a/b |

## Open questions

- What sets the dash duration (67/68 frames for Belgdor, ~99 for Temjin); the animation lengths are outside
  work/prog.bin (0x2xxxxxx).
- Init routines 0x9F4B0, 0x9F6E0, 0x9EC80, 0x9EE80, 0x9F080, 0xA3F10, 0xA4190 and the second handlers 0xA4BA0,
  0xA4F30, 0xA53F0, 0xA5160, 0xA5660 were not read. Spawn points were logged but not related to a table.
- The walk shot routines (+0x3AC, +0x3B4), +0x3B8..+0x3C4, the dash shots, close-range routines (+0x3E4/+0x3E8),
  action 14 routines and +0x3F0..+0x41C, +0x434..+0x440 were not read or measured.
- The R-shot repeat and the single-volley C case were not measured.
- Damage done by the L chain hit at f2164 (opponent +0x1D0 not logged); which r6 index selects health
  (+0x44C + r6·4) does not matter here (all 1000).
- In shotC run b the CPU opponent differed and two kind-55 projectiles hit it; a and c agreed (floor). Re-run
  m2belgdorv_shotC a/b/c gave the same split (a, c floor at f2204/f2230/f2244; b robot hits at f2187/f2189). Cause of the
  divergence: **unknown** (two-board runs, notes.md).
