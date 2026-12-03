# CPU opponent AI (control kind 1)

Verified by an independent check: about 150 claims re-checked against the code (pseudoc/xref of the cited functions; stick rows 7 and 22 and the 0x75E30 switches only spot-checked) and
against runs cpuaiv1/cpuaiv2 (same settings as cpuai3, writes 0x504D60-0x504E53, f2130-6900) and cpuaiv3 (0x503A14/18,
0x5770F0). Corrected: weapon patterns 20/21 (no press when DB4 is reset), slot-scan bit 0 (counts all non-zero slots),
0x780A0 threshold (15.5, not 15.0), 0x503A80 reset (at 10, not 9; more writers), M index (0x503A94 only in mode 4),
0x82C70 call condition, 0x78D50 branch, 0x73AD0 pre-steps, 0x504E48/0x504E1C writers, 0x784E0 description, movement
pattern 28, first health loss in cpuai5 (f3662), reproducibility. Interpretations ("seconds", "maximum", "pause",
"level", "per-match counter", "in front", "between", "angle limit") rewritten as code facts or **unknown**.
Rejected name: cpu_ai_obstacle.

Sources: code addresses (pseudo-C from tools/pseudoc.py, raw decode where marked) and runs **cpuai1** (M2_CALLS, f2600),
**cpuai2** (AI block writes f2130-4000), **cpuai3** (AI/robot fields f2390-6800), **cpuai4/cpuai5** (health reads),
**cpuai6** (M2_CALLS f2398-4400, call counts). All runs: no player input after coin/start; CPU = machine 0, player =
machine 0 (0x503A98 = 0x503A9C = 0, dump of cpuai3), difficulty byte 0x1D00021 = 0 (NORMAL). Scratch scripts and
pseudo-C dumps: work/scratch/cpuai/.

**Some runs diverged**: the idle player's first health loss (0x503CA2) was at f3662 (cpuai5: reads at f3662 already
return 0x3DE; cpuai2 shows a 0x504DC4 ramp from f3664), f4579 (cpuai3) and f4284 (cpuai3b, same settings as cpuai3).
cpuaiv1 and cpuaiv2 (same settings as cpuai3, run in parallel) gave identical logs (apart from the link-name line) with the first loss at
f4579, and the same per-frame D80/D94/D98/D7C/obj+0x108/action counts as cpuai3 in f2390-6800 (table "Measured idle
fight"; 0xFFFF 868 vs 867 because cpuai3 ended at f6799). Frame numbers below are
therefore per run. Cause of the divergence of cpuai2/cpuai3b/cpuai5 **unknown**.

## Where the CPU's inputs come from

- 0x25C50 (controls, called by 0x37E10 for every robot) copies 0x50249C/0x5024A4 to obj+0xEC/+0xF0 for every
  kind (0x25C68/0x25C7C; measured written into the CPU object 0x5041BC each frame in cpuai2). Then, outside states
  12 and 20, **kind 1 calls 0x73840** (0x25CE4-0x25CEC) instead of building obj+0x108 from the stick bits.
- At the end of 0x25C50, kind 1 (and kind 0 in state 20, any kind in state 12) calls **0x73AD0** (0x26F20-0x26F50) and
  returns, instead of the player's button code at 0x26F60 ff. 0x73AD0 does the same work as that player code (dash
  heat obj+0x1F0, obj+0x1E0, obj+0x1E8, button timers obj+0x138..+0x143, dash latch obj+0x137) but reads two AI
  words instead of the I/O bits (below).
- 0x28000 (CPU handler) after 0x37E10 copies 0x504DB0 → 0x503805, 0x504DAC → 0x503804, obj+0x108 → 0x503806,
  +0x1D0/+0x1D2/+0x1D8, +8/+0xC/+0x10, +0x2E (as float) → 0x503808..0x50381C (0x28010-0x28098); readers of
  0x503804.. **not traced**.

So the CPU produces exactly two things per frame: **obj+0x108** (stick codes, left<<8 | right, same codes as the
player) and the **button words 0x504DAC (left lever) / 0x504DB0 (right lever)**.

### Button words 0x504DAC / 0x504DB0 (written by 0x75490, read by 0x73AD0)

| bits | meaning | source |
|---|---|---|
| 0..2 | shot: 1 = not pressed, 2 = pressed this frame, 4 = held | 0x759D4-0x75A20 (2 when the previous word had bit 0 set, else 4) |
| 3..5 | turbo: 8 = not pressed, 0x10 = pressed this frame, 0x20 = held | 0x75A20-0x75A64 (0x10 when the previous word had bit 3 set) |

0x73AD0 uses them like the player code uses the masks 0x3CA4/0x3CA8/0x3CD4/0x3CD8 (compare 0x270CC-0x27264):
0x504DB0 bit 1 → obj+0x13F = 0xFF, obj+0x141 += 1 (player: right shot new press, 0x270D0); 0x504DAC bit 1 → obj+0x13E
= 0xFF, obj+0x140 += 1 (left shot, 0x27110); bit 2 = held; bit 4 → obj+0x142 / obj+0x143 = 0xFF (left / right turbo,
0x27210); bit 5 decrements them toward 1. Both obj+0x13E and +0x13F > 0xFB → obj+0x13A = 0xFF (0x73D3C, same as
0x27158). Dash direction obj+0x136 from obj+0x108 (switch 0x73E3C-0x7401C); obj+0x137 latched and heat += param
+0x60C when turbo is new (> 0xEE) with obj+0x106 == 0xFFFF, or > 0xF5 in action 15, 16 or 31 (0x74020-0x740AC).
Measured values: 1 at init; 9, 0xA, 0xC, 0x11, 0x21 in the fight (cpuai2/cpuai3).
Before that, 0x73AD0 itself: when 0x503A04 == 2 and mode 4, it overwrites 0x504DAC / 0x504DB0 with the sign-extended
bytes at 0x5024F0 + (I/O byte 0x1A14002 bit 0) × 0x700 + 0x514 / +0x515 (0x73AD0-0x73B30; meaning **unknown**); in
state 20 it calls 0x88ED8 (obj+0x30 == 0) or 0x88F48 (obj+0x30 == 1) with 0x504DAC/0x504DB0 (0x73B38-0x73B74); in
state 12 it sets both words to 1 (0x73B88). Values 0x22, 0x14, 0x24 were also measured (cpuai3 f5866-5870).
0x88DE8 stores both words each frame into a 120-entry ring at 0x561E90 (12-byte entries, index 0x51C9B0 % 120,
0x73AB8); in state 20 0x88E88 / 0x88F48 are used instead (0x25CD4, 0x73B74). Purpose of the ring **unknown**.

## Per-frame order (0x73840)

Measured call order at f2600 (cpuai1) and call counts over f2398-4400 (cpuai6, 2003 frames):

1. Mode 1 or state 23: runs only on 15 of every 30 frames, which half chosen by obj+0x68 and 0x5024E8 % 30
   (0x73840-0x7388C). 0x5024E8 is incremented once per call of 0x1380 (0x147C).
2. **0x771C0** sense (every frame).
3. **0x78870** scan of slots (every frame) → 0x504E50.
4. 0x84F00 (mode 4, state 10, CPU machine != 9; every frame; calls 0x84F60, 0x86830, 0x85500, 0x85740, 0x86520):
   purpose **unknown**.
5. If **0x504DB4 < 0** (period over): 0x504D94 = 0x504D98 = 0, **0x75A90** (phase step), **0x83710** (next tactic).
   189 times in 2003 frames.
6. If 0x504DA8 == 1 and machine != 9: 0x85CB0 (fight, 0x504E42 == 0), then the checks gated by 0x504D9C:
   0x808D0 if D9C ≤ 5, 0x81400 if ≤ 4, 0x7F640 if ≤ 2, 0x80100 if ≤ 3, 0x81D00 if ≤ 1, 0x7E8F0 if ≤ 0 (with
   extra conditions on 0x504E28, the CPU action, 0x5770F0 and 0x504E50 bit 7, 0x73998-0x739F8). 222 frames in cpuai6.
   What each does is **not decoded**.
7. Fight: 0x87590 (every frame, **unknown**).
8. If 0x504DB4 ≤ 0 and 0x504E42 == 0: **0x75E30** (direction override, below).
9. If 0x504DB8 > 0 and 0x504DB4 < 0 → 0x504DB4 = 0. If 0x504DB4 ≥ 0: **0x74200** (stick output) and **0x740C8**
   (period tick) (0x73A58-0x73A90, raw decode).
10. **0x77730** (every frame; overrides, below).
11. If 0x504DA4 == 1: **0x75490** (buttons; 612 of 2003 frames in cpuai6).
12. 0x88DE8(0x504DAC, 0x504DB0) (ring store above).

## AI state block 0x504D60.. (one block; only the CPU object uses it)

Initialised by **0x769C0** (installed by 0x28160 for kind 1). Writers from cpuai2 (tools/owners.py).

| address | meaning | source |
|---|---|---|
| 0x504D60 | f32 horizontal distance CPU ↔ opponent: copro cmd 62 with (own +8, opp +8, own +0x10, opp +0x10); equal to the CPU's obj+0x7C every frame (cpuai3: 120.0 at f2390, both) | 0x771C0-0x77210 |
| 0x504D64 | s16 bearing of the opponent relative to the CPU yaw: cmd 10 (opp z − own z, own x − opp x) − obj+0x184 | 0x77230-0x7725C |
| 0x504D68 | sector 0..9 of 0x504D64 (0x74138) | 0x77268 |
| 0x504D6C / 0x504D70 | the same seen from the opponent (bearing of the CPU relative to the opponent's yaw) and its sector | 0x772B0/0x772BC |
| 0x504D74 | counter in 0x75E30, limit param 0x504DE0 × 5 | 0x75F34-0x75F50 |
| 0x504D78 / 0x504D7C | written together by 0x82B90 (u64); 0x504D7C = phase 0..7, switch of 0x75A90 | 0x82C60, 0x75AC8 |
| 0x504D80 | tactic index 0..43 (dispatch table 0x78AAC, below) | 0x78A90 |
| 0x504D84 | 1 at init; set to 1 by tactic routines (e.g. 0x7AE64); when 1, 0x83710 runs its switch and clears it | 0x83768, 0x839CC |
| 0x504D88 | 30 then 0 at init; 0x78CC0 stores min((3000 in phase 4 or 7, else 100) / 0x504DC0, 90), or 1 when 0x504DC0 > 120; 0x75A90 decrements it (minimum 1, 0x75D10-0x75D28) | 0x76B20, 0x78CC0 |
| 0x504D8C, 0x504D90 | −1 at init; 0x504D8C counted in 0x75A90 against 0x504D90 (15 when tactic 5, 6 or 8 is chosen, 0x839B8) | 0x75D7C |
| 0x504D94 | **movement pattern** (0..33) → stick codes in 0x74200 | 0x74244 |
| 0x504D98 | **weapon pattern** (0..23) → shot requests in 0x75490 | 0x755A8 |
| 0x504D9C | 7 set by 0x78CC0; 0 when the period ends (0x740F0); gates step 6 above; meaning **unknown** | 0x78D30, 0x740F0 |
| 0x504DA4 | buttons enabled (0x75490 runs only when 1): 0x75A90 starts with (0x504DC0 > 150); cleared at period end when 0x504D98 != 0 and 0x504DC0 ≤ 99 | 0x75A9C, 0x74114 |
| 0x504DA8 | gates step 6: per phase, e.g. (0x504DC0 > 120) | 0x75AF4 ff |
| 0x504DAC / 0x504DB0 | left / right button words (above) | 0x75A40/0x75A78 |
| 0x504DB4 | frame count in the current period; −1 when it ends | 0x740C8 |
| 0x504DB8 | period length (set with each pattern: 5, 10, 30, 0x35.. measured); −1 when it ends | 0x740C8 |
| 0x504DBC | difficulty × match multiplier (below); 3 in the runs | 0x76AEC |
| 0x504DC0 | "aggression" (a label only, meaning **unknown**; formula below); 0x504DC4 = its signed term | 0x7747C |
| 0x504DC8 | 1 if CPU obj+0xA0 != 0 | 0x772E4 |
| 0x504DCC / 0x504DD0 | 0x76DE0(CPU, opponent x, z) / 0x76DE0(opponent, CPU x, z): returns 1 or 0 from a test that uses the object's yaw ±0x6000, the constants 15.0 and 1500.0, and a float 0x45000000..0x46800000 chosen by 0x504DC0 thresholds; exact meaning **unknown** | 0x772D4, 0x773C0, 0x76DE8-0x76F74 |
| 0x504DD4..0x504E1B | 72 bytes from **0x72C80 + CPU machine × 72** (36 s16, below) | 0x76C28-0x76C58 |
| 0x504E1C | 1 at init (0x76C68) and set to 1 by 0x75A90 (0x75D30); cleared by 0x75490 when D98 != 0 and DB4 == DB8 − 1 (0x75A64-0x75A70) | |
| 0x504E20 / 0x504E28 | 0x784E0(CPU): index (−1 if none) of the 0x505060 entry nearest to the CPU (copro cmd 62, < 10000.0) among the entries with a non-zero third value that pass an angle test made from the *other* robot's position and yaw (+0x184) plus the u16 at 0x504D70; flag = 1 when that entry is nearer than 0x504D60 and passes a second test against two points ±0x3000 around it scaled by its third value (cmd 29/30), else 0. Meaning of both tests **unknown** | 0x784E0-0x7886C, 0x77584/0x77594 |
| 0x504E24 / 0x504E2C | the same for the opponent | 0x775B0/0x775B8 |
| 0x504E30 | flags: 1, +2 if CPU +0x1DD bit 0, +4 if +0x1DF bit 0, +8 if +0x1DE bit 1, +0x10 if +0x1DD bit 1, +0x20 if +0x1DF bit 1 (meaning of +0x1DD..+0x1DF **unknown**) | 0x775A8-0x7763C |
| 0x504E34..0x504E41 | 14 bytes from 0x72FA0 + (opponent machine & 7) × 14 (mode 4), or by 0x503A98/0x503A9C (other modes); layout **unknown** | 0x76CF0-0x76DB8 |
| 0x504E42 | when != 0, 0x74200 → 0x85FF8 and 0x75490 → 0x860D0 instead (0 in all runs) | 0x74200, 0x75490 |
| 0x504E48 | 6 at init (0x76DD0); written by 0x86730 (6 at 0x86814, a computed value at 0x86820); read e.g. by 0x75490 (== 3 test, 0x756E4) | |
| 0x504E4C | sector of the opponent's (+0x3C − +0x184) >> 12: 0→0, 2→2, 4→3, 6→4, 8→1, 10→7, 12→6, 14→5, odd values unchanged | 0x77644-0x77714 |
| 0x504E50 | flags from 0x78870 (below) | |
| 0x505060..0x505091 | 0x73030 + 0x5770F0 × 50: 8 entries of three s16 (0x784E0 compares the first two with obj +8 / +0x10, i.e. x and z; an entry with third value 0 is skipped; meaning of the third value **unknown**) and one s16 (400 in the runs) | 0x76CA8-0x76CE8, 0x78520-0x78540 |

0x5770F0 is written by 0x19740 (0x19A2C) and was 7 in the runs; which stage it denotes is **unknown**. 0x73030 rows
3, 8 and 9 have no entries; row 7 (measured in 0x505060): (−180,180,30) (−100,0,60) (−180,−180,30) (180,180,30)
(100,0,60) (180,−180,30).

### 0x74138: angle → sector

s16 angle a: 0 if 0 ≤ a ≤ 0x38D; 1 ≤ 0x1554; 2 ≤ 0x3FFF; 3 ≤ 0x5FFF; 4 above; 5 if a < −0x6000; 6 < −0x4000;
7 < −0x1555; 8 < −0x38E; 9 for −0x38E..−1 (0x74138-0x741F0). Which sign is left or right is **not established**.

## Difficulty and match multiplier (0x769C0)

`0x504DBC = D × M`, times 18/20 (integer) when 0x509B80 ≥ 0x503A80 and 0x503A74 == 0 (0x76AB4-0x76AE8). M index =
0x503A80 + (0x503A94 in mode 4, else 0) + (1 if 0x503A6C > 0) (0x76A00-0x76A34).

| 0x1D00021 | D | | M index | M |
|---|---|---|---|---|
| 1 HARD | 8 | | 0 | 1 |
| 2 VERY HARD | 30 | | 1 | 2 if the machine (+0x64) of the object at CPU obj+0x74 (the opponent object, notes) is 1, 2 or 5, else 3 |
| 3 EASY | 2 | | 2 | 8 |
| other (NORMAL) | 4 | | 3 | 32 |
| | | | 4, 5 | 64 |
| | | | 6 and above | 99 |

Measured: NORMAL, index 0, 0x509B80 = 0x503A80 = 0x503A74 = 0 → 4 × 1 × 18 / 20 = **3** (0x504DBC = 3, cpuai2).
0x503A80 is incremented by 0x1B380 at 0x1B774-0x1B784 and reset to 0 when it exceeds 9 (0x1B780-0x1B790); it is
also written at 0x1902C, 0x1B7EC (= 6), 0x2E8DC, 0xE516C, 0xE66B4, 0xE6958. It was 0 in the runs (no write in
cpuaiv3 f1700-2600); its meaning is **unknown**. 0x503A94 is written by 0x1AEF0 (0x1B130) and 0xCF2A0; 0x503A6C by
0x19740 and 0x1AEF0 (meaning **unknown**). Initial 0x504DC0 = min(0x504DBC + 80, 300) (0x76AEC-0x76B18).

## Aggression 0x504DC0 (0x771C0, every frame)

With p = player +0x1D2 / +0x1D8 and c = CPU +0x1D2 / +0x1D8 (s16 at 0x503CA2/0x503CA8 and 0x5042A2/0x5042A8; +0x1D2
is the value the notes measured falling when hit; +0x1D8 is set from the param block at init (notes, 0x28320), whether
it is a maximum is **unknown**), K = 0x504DBC, t = fight frame counter 0x503A14 (+1 per frame from 0 at the fight start, written at
0x1A440), T = 0x503A18 (90 in the runs, set by 0x19740):

1. `v = ((0.4·K/15 + 0.6)·p − c) · 40` (0x77314-0x773B4);
2. `v ×= 2 + (t/48)/T` (raw decode 0x77400-0x77424: two `addrl 1.0`); in mode 1 the factor is 1.0;
3. `s = trunc(v)·3/2` (0x77434-0x77448; integer, rounded toward zero), or 100 when K > 20 → **0x504DC4 = s**;
4. `0x504DC0 = clamp(s + 80 + K, 1, 300)` (0x77454-0x7747C);
5. not mode 1: if CPU +0x1D0 < +0x1D8/4, or `T − (t/48 + 1) ≤ 19`, and 0x504DC0 ≤ 99 → 101 (0x77488-0x774E0);
6. K ≤ 2 and > 85 → 90; else K ≤ 4 and > 90 → 100 (0x774E8-0x7751C);
7. +10 if the opponent's machine is 0, 3, 4 or 6, or 0x503A80 == 2 (0x77524-0x7755C).

Checked against cpuai2: f2397 s = −37 (K = 3, p = c = 1: −12.8 × 2 = −25.6 → −25 × 3 / 2 = −37), 0x504DC0 = 46
then 56 (+10, opponent machine 0); f2534 s = −39 (t = 136; cpuaiv3: 0x503A14 = 0 at f2398, 0x88 at f2534). From f3664 s fell from −43 to −76 by f3697
and was −76/−78 to f4000 (cpuai2); in cpuai5 (a different run) 0x503CA2 read 0x3DE, 0x3D4, 0x3CA, 0x3C0 at
f3662-3665.

Thresholds on 0x504DC0 found in the code: > 150 enables buttons for a phase (0x75A9C); > 120 several gates (0x75AF4,
0x77804, 0x74C5C); ≤ 99 / > 99 (0x74104, 0x78D58, 0x75C88); ≤ 149 for the hold rule below (0x77BF8, only when 0x503A80 == 0); 0x76DE0
steps at 0x4F, 0x54, 0x59, 0x5E, 0x63.

## Decision structure

- **Period**: 0x740C8 adds 1 to 0x504DB4 each frame; when it exceeds 0x504DB8, both become −1, 0x504D9C = 0, and if
  0x504D98 != 0 and 0x504DC0 ≤ 99, 0x504DA4 = 0 (raw decode 0x740C8-0x7411C). The next frame 0x73840 sees DB4 < 0
  and makes a new choice. Measured periods (cpuai2): 0x504DB8 = 5 (6 frames), 10 (11 frames), 30 (31 frames),
  0x35/0x37/0x38 (from 0x78CC0).
- **Phase** 0x504D7C (0x75A90, switch 0x75AD4, 8 cases): sets 0x504DA4/0x504DA8 from 0x504DC0, moves the phase on
  (3, 5, 6, 7 ...) and calls **0x78A90** (run the current tactic) or 0x78CC0 (0x504D94 = 0, 0x504D98 = 0, 0x504D9C =
  7, 0x504DB8 = 0x504D88 frames; 0x78D1C-0x78D38). Then, for tactics 5..11 and 13..43, 0x504D8C += 1 (or = 0x504D90
  + 1 when 0x504D9C != 0); only when it then exceeds 0x504D90 it calls 0x82C70 (switch on the CPU machine id at
  0x82C90; what it chooses is **not decoded**), then, when 0x504D60 < 200.0 and the tactic is not 13, 14, 15, 21, 29,
  30, 31, 36 or 43, 0x83280, and sets 0x504D8C = 0 (0x75D64-0x75E10). For other tactics 0x504D8C = −1 (0x75E20).
- **Tactic** 0x504D80: 0x78A90 calls table 0x78AAC (index > 43 → 0x78FF8):

  | D80 | routine | D80 | routine | D80 | routine | D80 | routine |
  |---|---|---|---|---|---|---|---|
  | 0 | 0x78FC8 | 11 | 0x793C0 | 22 | 0x7AE58 | 33 | 0x7AF48 |
  | 1 | 0x78FF8 | 12 | 0x78FF8 | 23 | 0x7AEA8 | 34 | 0x7A8F0 |
  | 2 | 0x79038 | 13 | 0x79448 | 24 | 0x7AEF8 | 35 | 0x7D0A0 |
  | 3 | 0x79078 | 14 | 0x794C0 | 25 | 0x7BC50 | 36 | 0x7D790 |
  | 4 | 0x790B8 | 15 | 0x79660 | 26 | 0x7C060 | 37 | 0x7D880 |
  | 5 | 0x79270 | 16 | 0x7A350 | 27 | 0x7C4D0 | 38 | 0x7D7F0 |
  | 6 | 0x79300 | 17 | 0x7A470 | 28 | 0x7CB40 | 39 | 0x7DA40 |
  | 7 | 0x79370 | 18 | 0x7A260 | 29 | 0x79808 | 40 | 0x7DAE0 |
  | 8 | 0x7B010 | 19 | 0x79A00 | 30 | 0x798B8 | 41 | 0x7DC10 |
  | 9 | 0x7B620 | 20 | 0x7A540 | 31 | 0x79988 | 42 | 0x7DCA8 |
  | 10 | 0x7B9C0 | 21 | 0x7A840 | 32 | 0x7A6C0 | 43 | 0x7E550 |

  Small ones decoded: 0x78FF8: D94 = 0x732C0[D68], DB8 = 5; 0x79038: D94 = 0x73380[D68], DB8 = 10 (tables below);
  0x78D50: if 0x504DC0 > 99 or 0x504DD0 != 0 → phase 3, D94 = 12 (D68 ≤ 4) or 13, DB8 = 5; else phase 2, and when
  (D6C + 0x3FFF) & 0xFFFF ≤ 0x7FFE it calls 0x79078 (D6C ≥ 0) or 0x790B8 (D6C < 0); otherwise the sector of the
  bearing to a point 150.0 from the opponent at its yaw ±0x4000, relative to the CPU yaw → D94 = 0x73560/0x73590
  [sector], DB8 = 5 (0x78D50-0x78FAC).
  The others are **not decoded**. 0x7B010 (tactic 8) sets D80 = 9 (0x7B138, measured).
- **Next tactic** 0x83710 (each period end): 0x82B90 (phase/0x504D78); if t ≤ 59, mode 4, K > 6 and CPU machine ≤ 8 →
  0x839E0; else phase 5 → 0x82A90. If 0x504D84 == 1: switch on the finished D80 (table 0x83788, 44 entries):

  | finished D80 | effect |
  |---|---|
  | 0-4, 12-18, 29-31, 40-42 | D80 = 8 |
  | 5, 7 | 0x82A90 |
  | 6, 8, 9, 10 | 0x504E1C == 0 → phase 0x504D7C = 7; else 0x82A90 |
  | 11 | 0x84CE0 |
  | 19 | CPU machine 4: D98 = 3, then D80 = 8 (0x504DC0 ≤ 120), 28 (0x504E28 == 1) or 37; other machines: D98 = 2, D80 = 8 |
  | 20, 35, 36 / 21, 25, 33, 34 / 22 / 23 / 24 / 26, 37 | D98 = 3 / 1 / 13 / 14 / 15 / 2, then D80 = 8 |
  | 27 | machine 4: D98 = 3, D80 = 28; else D98 = 2, D80 = 8 |
  | 28 | machine 4: D98 = 2; else D98 = 3; D80 = 8 |
  | 32 | machine 8: D98 = 3, D80 = 20; else D80 = 8 |
  | 38 / 39 | D98 = 2, D80 = 32 / D98 = 3, D80 = 37 |
  | 43 | 0x84E78 |

  (0x83784-0x8399C.) D80 5, 6 or 8 → 0x504D90 = 15 and 0x504D8C = 0; 0x504D84 = 0 (0x839A4-0x839CC). Random numbers come from **0xF5C98** (multiplicative
  generator on 0x5785D0, factor 0x5D588B65, 31 bits), called in 0x82C70 (`% 10`, `% 4`) and 0x75490.

### Movement pattern 0x504D94 → obj+0x108 (0x74200, switch 0x74248)

Codes are left<<8 | right with the stick direction codes of the notes (0 up, 1 up-left, 2 left, 3 down-left, 4 down,
5 down-right, 6 right, 7 up-right, 0xFF centred).

| D94 | output | extra |
|---|---|---|
| 0, 24, 25, > 33 | 0xFFFF | |
| 1 | 0x0000 (0xFFFF while DB4 ≤ 1) | probe ahead (yaw + 0); blocked → D94 = 8 |
| 2 | 0x0101 (0xFFFF while DB4 ≤ 1) | probe yaw + 0x2000; blocked → D94 = 18 |
| 3 | 0x0707 | probe yaw − 0x2000; blocked → 19 |
| 4 | 0x0404 | probe yaw + 0x8000; blocked → 9 |
| 5 | 0x0202 | probe yaw + 0x4000; blocked → 10 |
| 6 | 0x0606 | probe yaw − 0x4000; blocked → 11 |
| 7 | distance < 100.0 and opponent action 22..25 → D94 = 0x733B0[sector of the yaw difference ± 0x5000], DB8 = 30; opponent action 2..13 → D94 = 0x73710[D68], DB8 = 30 (0x79C80 first if DA4 == 1); otherwise 0x0206 when the CPU action is 0, 15, 16 or 17, else 0xFFFF (D94 = 0 for some opponent/CPU machine pairs, 0x74AF8-0x74B60); then CPU action 22..25 → D94 = 11 (even CPU machine id) or 10 | 0x749FC-0x74C08 |
| 8 | 0x0000 | |
| 9 | 0x0404 | |
| 10 | 0x0202 (0x73770 is all 0x202) | DB8 = 5 when D9C > 0 |
| 11 | 0x0606 (0x73790 is all 0x606) | |
| 12 / 26 | 0x0400 | switch 12 ↔ 26 by D68 in 3..6, 0x504DC0 > 120, D9C > 0, machine not 8/9 |
| 13 / 27 | 0x0004 | the same, 13 ↔ 27 |
| 14, 15, 16, 17 | 0x0100, 0x0007, 0x0405, 0x0304 | |
| 18, 19 | 0x0101, 0x0707 (0x0000 for CPU machine 3 or 8) | |
| 20, 21 | 0x0303, 0x0505 (0x0404 for machine 3 or 8) | |
| 22 | depends on the opponent's action (11, 2..13), 0x509B20, 0x504DC8, 0x504E30 and 0x5024E8 % 300 → 0x0602, 0x0404, 0x0202, 0x0606, 0xFFFF or sets DB4 | 0x74DC4-0x751E8 |
| 23 | 0x0602 on odd DB4, 0xFFFF on even | |
| 28 | DB4 ≤ 1 and CPU +0x170 not 0, 3 or 5: 0xFFFF and DB4 = 1; otherwise 0x0206 when DB4 % 6 > 2, else 0xFFFF | 0x75264-0x752A0 |
| 29 | +0x170 0, 4, 5 or 6: 0x0602 when DB4 % 6 > 2, else 0xFFFF; other +0x170: 0xFFFF and DB4 = 1; +0x170 == 6 → DB4 = DB8 | 0x752A4-0x75320 |
| 30, 31, 32, 33 | 0x0000, 0x0404, 0x0202, 0x0606 once DB4 > 3 (31: > 5) and the CPU action is 0, 4 or 5; action 4 → DB4 = DB8; other actions → 0xFFFF, DB4 = 1 | |

"Probe": 10 points at 0, 10, … 90 along the direction from the CPU position, each passed to 0x6F910; if (result −
own y) ≥ 1000.0 or within 15.0..1000.0 the pattern is switched (only when D9C == 0) (0x742E0-0x743E0). What 0x6F910
returns is **not traced**.

Tables: 0x732C0[D68] = 8 18 12 12 12 13 13 13 19 8; 0x73380 = 9 16 12 12 12 13 13 13 17 9; 0x733B0 = 1 2 5 5 4 4
6 6 3 1; 0x73710 = 11 11 9 8 11 10 8 9 10 10; 0x73560 = 13 13 13 10 10 12 13 13 13 13; 0x73590 = 12 12 12 12 12 13
11 11 12 12; 0x737B0 (u16) = 0 0x101 0x202 0x202 0x404 0x404 0x606 0x606 0x707 0.

**0x75E30** (when DB4 ≤ 0): 0x780A0 projects the CPU position along the current D94 direction by 5 × obj+0x1C4
(÷2 when obj+0x18E > 5; 100.0 at DB4 == 0 for D94 1..6) and calls floor_query 0x70320 there: result 1 (floor −
own y ≥ 1000.0), 2 (15.5 ≤ … < 1000.0; constant 0x402F0000 at 0x784B8) or 0 (0x78484-0x784D4). Result 1 with D9C !=
0 and 0x504E50 bit 6: D94 = 7, 0x7A990, DB8 = 30 (0x75E64-0x75E94); other non-zero cases: a replacement D94 from
switches at 0x75EC4..0x76958 (not re-checked in detail), DB8 = 10 or 40; and 0x504D74 += 1, when it exceeds 0x504DE0 ×
5: D94 = 0x733B0[sector of D64 + 0x1800 (D70 ≤ 4) or − 0x1800], 0x79C80, DB4 = 0, 0x504D74 = 0, DB8 = 30
(0x75F30-0x75FC0). Measured rarely (D94 = 8, 9 at 0x76920 twice in cpuai2).

**0x77730** (every frame, CPU machine != 9) overrides. While the CPU action is 19 or 20: CPU machine 6, distance
> 80.0 and D98 4..6 or 16..18 → D98 = 23; else 0x504E50 bit 6 → D94 = 0, D98 = 23; else opponent machine 3 and
distance < 100.0 → D94 = 7 (0x7774C-0x777F4). Then (any action) a **hold rule**: if 0x503A80 == 0, 0x504DC0 ≤ 149, D98 != 0, `L = T − (t/48 + 1) > 20` and CPU
+0x1D0 > +0x1D8/4, then D98 = 23 unless (L > 45 and 0x5024E8 % 300 ≤ 45) or (L ≤ 45 and 0x5024E8 % 300 ≤ 90)
(0x77BEC-0x77CB4). Whether L counts seconds is **unknown** (the notes did not find the round timer). Measured: D98 was set to 23 by
0x77CB4 in the same frame it was chosen in most periods (cpuai2/cpuai3). The rest of 0x77730 (0x777FC-0x7809C,
sets D94 to 1..6 via switch 0x78034 and writes obj+0x108 = 0xFFFF when D94 is then 0) is **not decoded**.

### Weapon pattern 0x504D98 → shots (0x75490, switch 0x755AC)

Request per pattern (L = left shot, R = right shot, B = both; otherwise none). Before the switch: 0x7DE20 always;
D98 = 0 when 0x504E28 == 1, D98 == 1 and the opponent's action is not 22..25 (0x754B4-0x75500);
0x79C80 when D94 is 1..6, D98 is not 7..12 and not 23, and DA4 == 1 (afterwards D94 == 4 → D98 = 1 if D98 is 0 or
23); 0x7A990 when D94 == 7, D98 == 0, DA4 == 1 and 0x504DC0 > 120 (0x75508-0x75590).

| D98 | request |
|---|---|
| 0, 22, 23 | none |
| 1 | CPU machine 1, 5, 7: R when DB4 != 0 (or DB4 == 0 and a button word == 1); others: R when DB4 % 6 ≤ 2 |
| 2 | L when DB4 > 1 (DB4 = 1 while CPU action 1 or +0x170 == 2) |
| 3 | DB4 = 1 when CPU +0x170 is 2 or 3 and the CPU action is not 31; D98 = 23 and no press when opponent machine is 0 or 3, (opponent action != 31 or 0x504E4C != 0), 0x504E48 == 3 and CPU machine 3; else B when DB4 > 1 (0x7569C-0x75718) |
| 4, 5, 6 | R, L, B when DB4 > 0 |
| 7, 8, 9 | R, L, B when DB4 > 4 |
| 10, 11, 12 | R, L, B when CPU +0x17A > 7 |
| 13, 14, 15 | R, L, B when the CPU action is 22..25 |
| 16, 17 | R, L when DB4 > 1 |
| 18 | B when the CPU action is 0, 15, 16 or 17 |
| 19 | R when DB4 % 10 > 4 |
| 20 | none and DB4 = 1 when +0x170 is not 0 or 2 (0x758C8-0x758D8); else L when DB4 > 2 |
| 21 | none and DB4 = 1 when +0x170 is not 0 or 3 (0x75900-0x75910); else B when DB4 % 6 > 2 (0x504E50 bit 2 → DB4 = DB8) |

Turbo: pressed (0x10/0x20) when D94 is 1..6, 22, 26 or 27 and DB4 % 4 ≤ 1, or D94 30..33 and DB4 3..7; else 8
(0x75958-0x759D0). Measured (cpuai2 f2511-2540, D94 3/2 from tactic 18): left and right words 0x11, 0x21, 9, 9
repeating every 4 frames; the CPU action went 15 → 34 (f2515) → 31 (f2538) in cpuai3.

Measured shots: cpuai2 f3634 both words 0xA then 0xC to f3648 (D98 = 6, B); f3919 left 0xA (D98 = 8). cpuai3: right
presses at f4517, 4522, 5417, 5422, 5472, 5477 (D98 = 1), 5866 (word 0x22), 6084 (D98 = 7 set at f5862 by 0x7A1EC;
the hold rule did not apply: t = 3464, L = 90 − 73 = 17 ≤ 20). cpuaiv1 reproduced these frames.

## 0x78870: slot scan → 0x504E50

Scans 32 slots of 0x20 bytes at opponent obj+0x200 and at the CPU's own obj+0x200 (type byte +0, flags u16 +2)
(0x78870-0x78A00). Opponent slots: bit 3 = a slot with +2 bit 13; bit 6 = type 0x49..0x4E; bit 7 = type 0x78 or 12.
Own slots: bit 4 = any non-zero slot; bit 2 = one with +2 bit 13; bit 5 = type 0x8B..0x90 or 0x3D..0x42; bit 0 = more
than 20 non-zero slots in both robots together (the counter at 0x788C0/0x78980 counts every non-zero slot). What the
slots are is **unknown**. Measured 0x504E50: 0 and 0x10 (cpuai2); 0, 0x10, 0x14 (cpuaiv1).

## Measured idle fight (cpuai3, f2390-6800, per-frame last values)

| field | values seen (frames) |
|---|---|
| D80 tactic | 8 (39), 0x21 (18), 9 (17), 0x12 (16), 0x13 (10), 3 (3), 4, 0x22 |
| D94 movement | 0xB (107), 0 (97), 0xD (65), 0xC (62), 8 (49), 0xA (39), 0x12 (26), 0x13 (15), 9, 5, 1, 2, 3, 0x10, 0x11, 4 |
| D98 weapon | 0x17 (556), 0 (446), 1 (6), 7 (4), 2 (1) |
| D7C phase | 2 (176), 6 (158), 7 (69), 3, 4, 5, 0 |
| obj+0x108 | 0x606 (987), 0xFFFF (867), 0x004 (570), 0x202 (538), 0x400 (427), 0x000 (420), 0x101 (261), 0x707 (190), 0x404 (84), 0x304, 0x405 |
| action (0x504242) | 0, 15, 16, 17, 31, 32, 33, 34 (as in the notes) |

(counts are numbers of write frames in the log, not durations.)

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x73840 | cpu_ai_frame | per-frame CPU input generation for control kind 1 (obj+0x108, 0x504DAC/0x504DB0) | 0x25CEC; run cpuai1 |
| 0x769C0 | cpu_ai_init | AI block init: difficulty × match → 0x504DBC, per-machine/stage tables | 0x28160; code |
| 0x771C0 | cpu_ai_sense | distance, bearings, sectors, 0x504DC0 (name "aggression" is a label only), 0x784E0 results 0x504E20-0x504E2C and flag words | code; cpuai2 |
| 0x740C8 | cpu_ai_period_tick | 0x504DB4 += 1, end of period at > 0x504DB8 | code; cpuai2 |
| 0x74200 | cpu_ai_sticks | movement pattern 0x504D94 → obj+0x108 | code; cpuai2 |
| 0x75490 | cpu_ai_buttons | weapon pattern 0x504D98 + turbo rule → 0x504DAC/0x504DB0 | code; cpuai2 |
| 0x73AD0 | cpu_button_timers | AI button words → obj+0x136..+0x143 timers, dash heat (kind 1 replacement of the player button code) | 0x26F50; code |
| 0x74138 | angle_sector10 | s16 angle → sector 0..9 | code |
| 0x75A90 | cpu_ai_phase | phase 0x504D7C step at period end | code; cpuai2 |
| 0x78A90 | cpu_ai_run_tactic | tactic 0x504D80 → routine table 0x78AAC | code |
| 0x83710 | cpu_ai_next_tactic | choose the next 0x504D80 at period end | code; cpuai2 |
| 0x78870 | cpu_ai_scan_slots | obj+0x200 slot scan → 0x504E50 | code |
| 0x780A0 | cpu_ai_probe_move | floor_query at the projected position along the movement pattern (0/1/2) | code 0x780A0-0x784D4 |
| 0x88DE8 | button_ring_store | store two button words in the 120-entry ring 0x561E90 | code |
| 0xF5C98 | rng_next | multiplicative random number (state 0x5785D0) | code |

Not named: 0x784E0 (proposed cpu_ai_obstacle) — the code does not show that the 0x505060 entries are obstacles,
and its angle test is made from the other robot's yaw, so "ahead" and "between the robots" are not established.

## Open questions

- The tactic routines (most of table 0x78AAC), 0x82C70 (per-machine choice with the 0x72C80 values), 0x83280,
  0x83D40, 0x839E0, 0x82A90, and the reaction checks 0x808D0/0x81400/0x7F640/0x80100/0x81D00/0x7E8F0, 0x85CB0,
  0x84F00, 0x87590, 0x7DE20, 0x79C80, 0x7A990 are not decoded.
- Meaning of the 0x72C80 per-machine values (only readers are known: +2 0x504DD6, +36 0x504DF8 compared with the
  distance in 0x82C70 and many tactics; +12 0x504DE0 limit in 0x75E30), and of the 0x72FA0 rows (14-byte stride,
  values look misaligned for machines 1, 2, 4, 5, 7).
- What 0x5770F0, 0x503A80, 0x503A94, 0x503A6C, 0x509B80, 0x509B20 are.
- What 0x6F910 returns (probe test in 0x74200) and the exact test in 0x76DE0.
- Meaning of the obj+0x200 slots and of obj+0x1DD..+0x1DF.
- Why some runs diverged (player hit at f3662 / 4284 / 4579; cpuai3, cpuaiv1, cpuaiv2 agree on f4579).
