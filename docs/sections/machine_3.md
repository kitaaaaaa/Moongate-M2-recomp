Verified by an independent check: 108 claims re-checked (runs m3raidenv_mv1-4, m3raidenv_jp1-4, m3raidenv_sh1-4,
m3raidenv_dl1/dl2, same scripts as below; agreeing pairs: mv2 = mv4, jp1 = jp3 = jp4, sh1 = sh3 = sh4, dl1 = dl2 (W logs
identical); mv1, mv3, jp2, sh2 diverged and were not used. The agreeing logs are also identical to the original
mv1/mv2, jp2/jp3, sh1/sh2, dl1/dl2 in the overlapping window). Changed: 0xA6270 proximity test (flag bit 5 meaning was
reversed); dash heat values f2403-2405; walk-back speed frame; turn-rate values after f2663 and after release;
robot_input action-1 claim (jump part unknown); 0x4F010 "identical" claim; 0x4F450 animation pointers; action-1
sound selector (obj+0x68, not "colour side"); +0x1AE first frame; "not read" entries reworded (the code does load them).

# Machine id 3 (VR.RAIDEN): parameters, per-machine code, measured movement and shots

Every value gives its source: a code address, a ROM table address, or measured runs (tools/run2.sh, run names below,
frame). A measured value is reported only when two runs with the same script agree. Anything not established is
**unknown**. Temjin values for comparison are from docs/notes.md, weapons.md and moves.md.

## Runs

Scripts: work/scratch/m3raiden/scripts.sh. Select part (all runs): `1690-1815:in2=bf;1840-1842:in2=fe;1870-1872:in2=fe`.

| runs | extra input (active low, IN1 = left lever, IN2 = right lever) | log | agreement |
|---|---|---|---|
| m3raiden_sel1, _sel2 | select only | W 0x503A00, 0x503A98 | identical |
| m3raiden_mv1, _mv2 | 2190-2260 both up (df/df); 2300-2370 both down (ef/ef); 2410-2480 both left (7f/7f); 2520-2590 both right (bf/bf); 2630-2690 L down + R up (ef/df) | W obj 0x503AD0-0x503CD0, f2134-2720 | W logs identical |
| m3raiden_jp1, _jp2, _jp3 | 2200-2290 L left + R right (7f/bf, jump); 2400-2405 dd/dd (up+turbo); 2560-2565 ed/ed (down+turbo); 2720-2725 5d/5d; 2880-2885 bd/bd (right+turbo) | W obj, f2134-3050 | jp2 = jp3 identical. jp1 differs from f2367 (first difference: obj+0xA4, opponent x, at 0x33458); the player's action, +0x1C4 and position steps in 2398-2960 are identical in jp1 and jp2 |
| m3raiden_dl1, _dl2 | 2400-2405 7d/7d (left+turbo) | W obj, f2390-2520 | identical |
| m3raiden_sh1, _sh2 | 2200-2203 in1=fe (left shot); 2350-2353 in2=fe (right shot); 2500-2503 both (fe/fe) | W obj + slots 0x503AD0-0x503F50, aux 0x565320-0x565690, f2134-2800 | identical |

Note: `5d` is left **and up** and turbo (0x7F & 0xDF & 0xFD); the left dash was re-measured with `7d` (runs dl1/dl2).

Tables of the logs were made with work/scratch/m3raiden/tab.py, steps.py and slot.py.

## Selection (task 1)

- Cursor 7 → id 3 (table 0xC9EB0). The right lever held from f1690 moves the cursor 1..7 (f1690..f1810, select.md);
  the right-shot press at f1840 confirmed: **0x503A98 = 3 written at f1840 by 0xCE4FC** (sel1, sel2).
- The second press at f1870 left the select: 0x503A00 = 5 at f1870 (0xCE754), 6/7/8 at f1871-1873, 9 at f2014,
  **10 (fight) at f2134** (0x1A304) (sel1, sel2).
- Work RAM at the last frame (mv1, mv2, jp2, sh1): 0x503A98 = 3, 0x503A9C = 0 (opponent TEMJIN), obj+0x64 = 3,
  obj+0x6C = 0x7AF0 (= 0x19270[3]).

## Per-machine code pointers (block 0x7AF0)

| offset | Raiden | Temjin | use (from the sections) |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x4F010 / 0x4F220 | 0x4B3B0 / 0x4B5C0 | right shot, stand / walk (obj+0x170 = 2) |
| +0x3B0 / +0x3B4 | 0x4F450 / 0x4F550 | 0x4B7F0 / 0x4B980 | left shot, stand / walk (obj+0x170 = 3) |
| +0x3B8 / +0x3BC | 0x4F7F0 / 0x4F890 | 0x4BC20 / 0x4BCC0 | obj+0x170 = 5 |
| +0x3C0 / +0x3C4 | 0x4F670 / 0x4F720 | 0x4BAA0 / 0x4BB50 | obj+0x170 = 4 |
| +0x3C8 | 0x4F950 | 0x4C230 | action 1 (both shots) |
| +0x3CC / +0x3D0 / +0x3D4 | 0x52070 / 0x52420 / 0x526B0 | 0x4E6B0 / 0x4E910 / 0x4EB20 | shot during a dash (+0x174 = 1/2/3) |
| +0x3D8 / +0x3DC / +0x3E0 | 0x51B80 / 0x51D40 / 0x51E70 | 0x4E170 / 0x4E350 / 0x4E4B0 | loaded and called at 0x30D08-0x30D58; use **unknown** (that code was not analysed) |
| +0x3E4 / +0x3E8 / +0x3EC | 0x50510 / 0x501E0 / **0** | 0x4D240 / 0x4D240 / 0x4BD80 | close-range R / L / C (actions 2 / 3 / 4) |
| +0x3F0..+0x41C | 0x50B50 0x50970 0x507D0 0x50DF0 0x51090 0x51150 0x51520 0x51390 0x51440 0x512E0 0x51600 0x518E0 | | +0x180 request codes (moves.md) |
| +0x420 | 0 | 0x4DC80 | action 40 (both shots after 20) |
| +0x424 / +0x428 / +0x42C | 0x4FE20 / 0x4FC50 / 0x50010 | 0x4C740 / 0x4C570 / 0x4C910 | action 14 R / L / C |
| +0x430 | 0 | 0x4CC80 | action 27 routine (only machines 0/1 reach +0x180 = 15, moves.md) |
| +0x434 / +0x438 | 0x69C80 / 0x6A190 | 0x693A0 / 0x69670 | called from 0x33440 (0x34868, 0x34EF0); **not read** |
| +0x43C / +0x440 | 0x433B0 / 0x43510 | 0x430B0 / 0x432A0 | +0x440: action 41 (moves.md); +0x43C loaded at 0x3317C, use **unknown** (not analysed) |
| +0x444 | 0x4ECB0 | 0x4B050 | weapon gauges |

Consequences visible in the code: +0x3EC = 0, so both shots at close range never give action 4; with 0x1DF bit 0 they
give action 1 (0x38B40 path, moves.md). +0x420 = 0, so +0x180 = 12 (both shots during action 20) is never set
(0x38AB8 needs param+0x420).

## Parameters read by the movement and weapon code (python tools/params.py work/prog.bin 448 680)

| offset | meaning (reader) | Raiden | Temjin |
|---|---|---|---|
| +0x44C | start health, index r6 = 0 (0x28320) | 1400 | 1000 |
| +0x4A8+d·4 | hold counter increase, d = 0..7 (0x25C50) | 88 48 56 40 88 40 56 48 | 100 96 80 52 ... |
| +0x4C8+d·4 / +0x4E8+d·4 | hold counter decay | 88 24 32 24 88 24 32 24 / 88 52 72 52 88 52 72 52 | |
| +0x50C / +0x510 / +0x514 / +0x518 / +0x51C / +0x520 | turn rates (0x26B24-0x26D20) | 1344 / 416 / 480 / 2560 / 432 / 464 | 1280 / 400 / 496 / 2560 / 416 / 464 |
| +0x524 / +0x528 / +0x52C | yaw steps toward the opponent (0x33440 sub-states) | 0x900 / 0x800 / 0x800 | 0xA00 / 0xA00 / 0x800 |
| +0x530 / +0x534 / +0x538 | walk start side / fwd / back (0x30650) | 1.95 / 2.3 / 2.2 | 2.3 / 3.1 / 3.0 |
| +0x53C / +0x540 / +0x544 | walk side / fwd / back (0x30750) | 2.1 / 2.4 / 1.5 | 1.78 / 2.9 / 1.7 |
| +0x548 / +0x54C / +0x550 | air speeds (23/24 use +0x54C) | 1.55 / 1.6 / 1.6 | 1.6 / 1.95 / 1.6 |
| +0x554..+0x568 | walk while shooting | 1.2 1.2 1.0 0.9 1.0 0.9 | |
| +0x56C / +0x570 / +0x574 | dash, +0x176 other / 0 / 1 (0x31704) | 3.0 / 2.8 / 2.0 | 3.5 / 3.2 / 2.0 |
| +0x578..+0x598 | dash with +0x174 = 1/2/3 | 2.1 2.35 2.0 / 1.6 1.6 2.0 / 2.0 2.0 2.0 | |
| +0x59C..+0x5AC | actions 38/39/40 etc. | 2 3 2 1 0.8 | |
| +0x5B0 / +0x5B4 / +0x5B8 | close range R / L / C | 50 / 25 / 50 | 55 / 15 / 100 |
| +0x5BC / +0x5BE / +0x5C0 (s16) | close angle R / L / C | 0x2000 / 0x2000 / 0x2000 | 0x3000 / 0x3000 / 0x4000 |
| +0x5C4 / +0x5C8 / +0x5CC | 0xDFCB0 hit damages (damage.md) | 230 / 300 / 250 | 250 / 380 / 350 |
| +0x5D0 / +0x5D4 / +0x5D8 | heat per shot R / L / C | 40 / 240 / 225 | 10 / 300 / 180 |
| +0x5DC / +0x5E0 / +0x5E4 | heat max R / L / C | 320 / 535 / 225 | 300 / 580 / 360 |
| +0x5E8..+0x608 | post-dash lock by direction | 20 24 28 16 24 28 26 28 30 | |
| +0x60C / +0x610 | dash heat per dash / max | 60 / 120 | 30 / 120 |
| +0x614 / +0x618 / +0x61C | jump vy / action-29 vy / fall reference | 1.6 / 3.8 / 1.6 | 1.8 / 3.8 / 1.8 |
| +0x62C | gravity | 0.03 | 0.03 |
| +0x648 / +0x64C / +0x650 / +0x654 | hit reaction thresholds (moves.md) | 200 / 225 / 250 / 220 | 150 / 180 / 260 / 260 |
| +0x658 / +0x65C / +0x660 | added to obj+0x4E on a dash / on a jump, cap (moves.md "Dash selectors") | 10 / 10 / 100 | 15 / 5 / 70 |
| +0x488 / +0x48C | R fire sound | 0x1206 / 0x122E | 0x1200 / 0x1228 |

## Weapon spawn routines (tables 0xBD8A0 / 0xBD990 / 0xBDA80, entry 3)

Order of the six words (weapons.md): default, action 31 with +0x188 = 0, action 31 other, action 31 with +0x188 = 1,
action 24, action 14.

| channel | routines | kinds | slots (base, count to 0xBFCF0) | flags | init |
|---|---|---|---|---|---|
| L | 0xA78F0 0xA7950 0xA79B0 0xA7A10 0xA7A70 0xA7AD0 | 61 62 63 64 65 66 | 0-1 (+0, 2) | 8; kind 65: 0x28 | 0x9F280 (61, 66), 0x9F4B0 (62-64), 0x9F6E0 (65); g3 = 3 |
| R | 0xA7B30 0xA7B90 0xA7BF0 0xA7C50 0xA7CB0 0xA7D10 | 67 68 69 70 71 72 | **2-11** (+0x40, 10) | 8 | 0x9EA80 (67), 0x9EC80 (68-70), 0x9EE80 (71), 0x9F080 (72); g3 = 2 |
| C | 0xA7D70 0xA8260 0xA89D0 0xA8E70 0xA9310 0xA9A80 | 73 74 75 76 77 78 | **12-19** (+0x180, 8) | first of each group 8, others 0 | inline (no init call) |

C default routine 0xA7D70 (read): returns unless **0xBFD50(slot 12, 8) == 0**, i.e. all 8 slots are free (0xBFD50
counts slots with a non-zero kind byte). Then two groups (spawn point from copro cmd 56 with the entries at 0x562466
and 0x562472) of 4 projectiles each, kind 73, slot byte +1 = index 0..3, **age = −8·index** (0xA7FBC), position =
cmd-56 point + (−sin yaw, cos yaw)·6.48 (cmds 29/30 with 0x40CF7929), velocity = cmd 69 (pitch, yaw, kind speed);
pitch from cmd 10 toward the opponent when obj+0xA0 != 0, limited by kind +0x2C (0xF800), else 0.

Kind data (ROM 0x13B3F8 + k·0x30, damage 0x13A728 + k·16, handler 0xBDB70 + k·8):

| kind | move | speed (+0) | +4 / +8 | vy0 / dvy | +0x18 | life | +0x20 | damage base / per-dist / min / max |
|---|---|---|---|---|---|---|---|---|
| 61 | 0xA6270 | 3.3 | | 0 / −0.5 | 0 | 120 | 20 | 120 / 0 / 0 / 999 |
| 62 | 0xA6270 | 5 | | 0 / −0.5 | 0 | 120 | 20 | 160 |
| 63 | 0xA6270 | 3.3 | | 0 / −0.5 | 0 | 120 | 20 | 80 |
| 64 | 0xA6560 | 9 | | 0 / −0.5 | 0 | 165 | 60 | 150 |
| 65 | 0xA6270 | 3 | | 0.3 / −0.2 | 0 | 120 | 60 | 120 |
| 66 | 0xA6270 | 2 | | 2.1 / −0.1 | 0 | 165 | 5 | 200 |
| 67 | 0xA47B0 | 2 | 13 / 120 | | | 300 | 0 | 202 / −0.25 / 100 / 180 |
| 68 | 0xA47B0 | 4.5 | 10.5 / 120 | | | 300 | 0 | 212 / −0.2 / 160 / 200 |
| 69 / 70 / 71 | 0xA47B0 | 2 | 13 / 120 | | | 300 | 0 | 60/−0.4/30/50, 110/−0.2/60/90, 142/−0.2/80/120 |
| 72 | 0xA47B0 | 10 | 5 / 32 | | | 20 | 0 | 95 / −0.2 / 65 / 85 |
| 73..78 | 0xA67C0 | 13, 13, 13, 7.5, 8.5, 18.5 | | | | 0 | 0 | 500, 100, 180, 180, 300, 500 (per-dist 0) |

Homing turn limits (+0x0C/+0x0E): 67 0x50/0x58, 68 0x68/0, 69-71 0x50/0x50, 72 0x300/0x58; 61-66 and 73-78 0.
All of these move handlers differ from Temjin's (0x9FCA0 kinds 1-5, 0x9FE20 kind 6, 0x9F910 kinds 7-18):

- **0xA6270** (kinds 61-63, 65, 66): in flight, ended (flags = (flags & 0xF0FF) | 0x8010, age = 62) when flag bits
  8-11 are set, age ≥ life, or the opponent is closer than kind +0x20 (cmd 0x3E horizontal distance and
  |opponent y − y| < 2.5 when flag bit 5 is set; otherwise cmd 31 3-D distance) (0xA6294 `chkbit 5; be 0xA62FC`,
  0xA6350-0xA63F4; corrected by the verifier: bit 5 set takes the cmd-0x3E path). Floor query 0x6FA10 at x+vx,
  z+vz: ended if (floor < 0 and y < 0) or floor − y > 3.0 (0xA6420-0xA6484). Otherwise y += vy; if y < floor:
  **y = floor and vy ×= −kind +0x18** (0 for these kinds), so the shot slides along the floor (0xA64A0-0xA64C8);
  x += vx, z += vz, vy += dvy, age + 1. End state: age −1 per frame, flag bit 11 at 16, slot freed at 0.
- **0xA6560** (kind 64): same layout with floor query 0x6FC00 and a different end test; **not read in detail**.
- **0xA47B0** (kinds 67-72 and others): while age is negative, age + 1 and no move; ended (flags | 0x8000, age = 31)
  when flag bits 9-11 are set, age ≥ life, or the cmd-31 distance < kind +0x20; homing with flag bit 13 (cmd 37,
  steps kind +0x0C/+0x0E); velocity cmd 69 (pitch, heading, aux +0x14); floor above y + vy, or y > 1000 → end state
  with flags | 3 (floor − y > 2.0) or | 2; otherwise move, and while age ≤ kind +0x08 the speed aux +0x14 = cmd 63(age,
  +0x08, +0x04, +0x00); age + 1. End state: age −1, slot freed at 0.
- **0xA67C0** (kinds 73-78 and 193-198): while age is negative, age + 1 only if the robot's action is 1, 14 or 42 or
  0x503A00 == 32, **otherwise the slot is freed** (0xA67D4-0xA6804). In flight: no lifetime test; floor above y + vy
  or y > 1000 → flags | 3 or | 2, then | 0x8400, +0x0A = min(age, 7), age = 7; otherwise x/y/z += aux velocity.
  End state: age −1, freed at 0.

## Per-machine routines (code compared with Temjin's)

| routine | Raiden | vs Temjin |
|---|---|---|
| gauges (+0x444) | 0x4ECB0 | same steps as 0x4B050, but the order differs: heat −1, then **+cost, then clamp to max** (0x4ED0C-0x4EDA4). 0x4B050 clamps before adding. So Raiden's heat never exceeds max after a shot |
| right shot, stand (+0x3A8) | 0x4F010 | same length (132 words) as 0x4B3B0; the words differ only at 0x4F014 (its own return address 0x4F21C vs 0x4B5BC) and the animation table addresses (0x479D0/0x479D8/0x479E0 vs 0x47560/0x47568/0x47570). Phase obj+0x17C: 0 (anim length), 1 (fire flag 0x1AB on its first frame, 0x4F0D0; if +0x141 != 0 and 0x1DE bit 0 → phase 1 again, else 3), 3 (anim length) → +0x170 = 1. Phase lengths are u16 at anim +4 (outside work/prog.bin) |
| left shot, stand (+0x3B0) | 0x4F450 | **different**: one animation (0x2572744 to 0x51AB0C; 0x2611CE4 = +0x9F5A0 to 0x51AB08, whose +4 is the length); fire flag 0x1AC when counter obj+0x178 == 17 (0x4F48C); at the end of the animation action 0, +0x170 = 1, +0x194 = 0 (0x4F4D4-0x4F4E8); at counter 28: +0x180 = 6 → +0x170 = 5, +0x180 = 13 → action 9 (0x4F504-0x4F544). Temjin 0x4B7F0: three animations, flag at 26 |
| action 1 (+0x3C8) | 0x4F950 | **different**: 4 phases in obj+0x17C: 0 (anim 0x2563700 length − 1), 1 (+0x1AE = 1; fire flag 0x1AD at counter 13, sound 0x1207 when obj+0x68 == 0, else 0x122F (what obj+0x68 is: **unknown** here), 0x4FAD8-0x4FB00; ends after counter 19), 2 (ends after counter 49), 3 (+0x1AE = 2; at the anim length +0x17C = −1). Temjin 0x4C230: flag at 30 |
| robot_input 0x37E10 | — | in action 1, **machine 3 returns at once** (0x37FC8 → 0x380FC), skipping the block 0x37FCC-0x380F8 that sets action 31 (dash, 0x37FE0) or action 11 (0x380DC): no dash and no action 11 out of action 1. That block has no jump (22) store, so whether a jump out of action 1 is possible is **unknown** (verifier). No other `obj+0x64 == 3` test was found in 0x24000-0x39000 (scan: work/scratch/m3raiden/scan64.py) |

## Measured values (task 3)

Position = obj+0x8/+0xC/+0x10 (x, y, z); "step" = horizontal position change per frame. Distance = obj+0x7C.

| quantity | value | parameter (offset, value) | source |
|---|---|---|---|
| health at fight start | 1400 (obj+0x1D0, +0x1D2, +0x1D8) | +0x44C = 1400; match | dumps mv1/mv2/jp2 (f2720/3050); sh1 had 1292 after a hit |
| walk start forward | action 15 for 15 frames (f2190-2204), +0x1C4 = 2.3, +0x188 = 0 | +0x534 = 2.3; match | mv1 = mv2 |
| walk start back / left / right | 15 frames each; +0x1C4 = 2.2 / 1.95 / 1.95; +0x188 = 1 / 2 / 3 | +0x538 = 2.2, +0x530 = 1.95; match | mv1 = mv2 (f2300, 2410, 2520) |
| walk start step | rises 0.158 per frame (0.158, 0.316, ... 1.897 at the 12th frame), then +0.0018 per frame | = +0x1C4 × (Y_L+Y_R)/5120 with the hold counter +88 per frame (+0x4A8 = 88) up to 1056, then +1 per frame (notes.md formula); 2.3 × 4224/5120 = 1.8975 | mv1 = mv2 f2190-2202 |
| walk forward | action 16 from f2205; +0x1C4 = 2.4; step 1.989 at distance 100.5 | +0x540 = 2.4; match | mv1 = mv2 |
| walk back | action 16 from f2315 (+0x1C4 still 2.2 that frame), +0x1C4 = 1.5 (f2316-2370); step 0.99-1.16 at distance 79-89 (distance factor active) | +0x544 = 1.5; match | mv1 = mv2 |
| walk left / right | +0x1C4 = 2.1; step 1.78-1.80 (left, distance 104-130), 1.75-1.83 (right) | +0x53C = 2.1; match | mv1 = mv2 |
| speed reduction near the opponent | +0x1C4 = 2.4·(d + 130)/200 when d < 70 (2.3818 at d = 68.48, f2221) | notes.md 0x366B0 formula; match | mv1 = mv2 |
| walk stop (action 17) | step 0 at once; 16 frames fwd (2261-2276), 15 back (2371-2385), 16 left, 16 right → 0 (0x309F8) | **unknown** source of the length | mv1 = mv2 |
| left walk into a wall | at x = −79.6 (f2465) the motion turned into +z at the same step (wall slide) | | mv1 = mv2 |
| stick turn (L down + R up) | no action change; yaw obj+0x184 += obj+0x10A: 4, 17, 39 ... 635 at f2641, then 636..660 (+1 per frame), from f2663 204..214, f2690 248, then 210, 175 ... 3 at f2701, 0 from f2702 | rate = v²·param, v = (Y_R − Y_L)/6144: 0.4727 × 1344 = 635 (+0x50C), 0.4917 × 416 = 204 (+0x510); match. The switch 0x50C → 0x510 is the test ((g6 + 0x17FF) & 0xFFFF) > 0x2FFE at 0x26BB0 (g6 not traced); obj+0xA0 = 0 and no turbo held (else +0x514/+0x518/+0x51C/+0x520) | mv1 = mv2 f2630-2700 |
| jump trigger | L left + R right at f2200: action 15 then 22 the same frame (0x381E4) | | jp1 = jp2 = jp3 |
| jump crouch (22) | 3 frames (f2200-2202), obj+0x150 = 1.6 | +0x614 = 1.6; match | jp1-3 |
| jump rise (23) | f2203-2257 (55 frames); vy 1.6 − 0.03 per frame (first y step 1.57); +0x1C4 = 1.6 | +0x62C = 0.03, +0x54C = 1.6; match | jp1-3 |
| apex | y = 41.87 at f2256 (53 frames after 2203) | = Σ(1.6 − 0.03k), k = 1..53; Temjin 53.1 | jp1-3 |
| fall (24) | f2258-2309 (52 frames), vy −0.05 ... −1.58 | gravity +0x62C | jp1-3 |
| landing (25) | f2310, y snapped from −0.53 to 0; 19 frames → 0 at f2329 (0x30F6C) | | jp1-3 |
| frames in the air | 107 (f2203-2309) | | jp1-3 |
| dash forward (up+turbo, dd) | action 31 at f2400 (0x370D0, no action 34); +0x1C4 = 2.8, step 2.80 straight along the yaw; 68 frames → 0 at f2468 (0x316CC); +0x17E 1/2/3/4 at +13/+21/+29/+37 frames | +0x570 = 2.8 (+0x176 = 0); match | jp2 = jp3 (jp1 same values) |
| dash back (ed) | +0x176 = +0x188 = 1; +0x1C4 = 2.0, step 2.00; 67 frames (f2560-2626) → 0 | +0x574 = 2.0; match | jp2 = jp3 (jp1 same) |
| dash right (bd) | +0x176 = +0x188 = 3; +0x1C4 = 3.0, step 3.00; 67 frames (f2880-2946) → 0 | +0x56C = 3.0 (other); match | jp2 = jp3 (jp1 same) |
| dash left (7d) | +0x176 = +0x188 = 2; +0x1C4 = 3.0, step 3.00 along −x; 67 frames (f2400-2466) → 0 | +0x56C = 3.0; match | dl1 = dl2 |
| dash up-left (5d) | +0x176 = 0, +0x188 = 0, +0x1C4 = 2.8; reached the wall at x = −79.07 at f2737 → action 32 (0x36B20, wall branch) for 31 frames → 0 (0x318C8) | +0x570 | jp2 = jp3 (jp1 same) |
| dash heat | +60 at 0x27578 on every frame the turbo + lever input was held (f2400: 60, 2401: 119, 2402: 178), −1 per frame (0x26F78); from f2403 each frame is −1, clamp to 120 (0x26F9C), +60 while the input is held, so the
end-of-frame value was **180 at f2403-2405**; 120 at f2406 (input released), then −1 per frame; can-dash +0x1E0 = 1 again at f2468 (heat 58 ≤ 60) | +0x60C = 60, +0x610 = 120; match | jp2 = jp3 |
| left shot, stand | press f2200 → +0x170 = 3 at f2202 (0x38A5C), counter 1; fire flag 0x1AC at f2219 (counter 17 → 18); action 0 / +0x170 = 1 at f2242 (0x4F4D4/0x4F4DC), 40 frames after f2202 | 0x4F450 | sh1 = sh2 |
| left shot heat / gauge | obj+0x1EA = 240 at f2219, −1 per frame; gauge +0x1E2 100 → 55; ready bit 0 stayed 1 | +0x5D4 = 240, (535 − 240)·100/535 = 55; match | sh1 = sh2 |
| left projectile | **kind 61 in slot 1** (0xA7924), flags 8, spawn (−11.08, 11.04, −64.81), velocity (−0.347, 0, 3.282) = 3.30 per frame; y −0.5, −1.0, −1.5 ... reached the floor at age 8 (f2227), then slid on the floor (y = 0, vy reset each frame); ended at **age 118** (f2338, before the lifetime 120) by the floor test at 0xA6478, position (−52.07, 0, 322.42); bit 11 at f2385; slot freed **f2401** (0xA6530) | speed 3.3, dvy −0.5, life 120 (kind 61); match | sh1 = sh2 |
| right shot, stand | press f2350 → +0x170 = 2 at f2352 (0x388A0); phase 0 13 frames; phase 1 from f2365, fire flag 0x1AB at f2366; phase 3 from f2399; +0x170 = 1 at f2413 (0x4F1F4) | 0x4F010 | sh1 = sh2 |
| right shot heat / gauge | obj+0x1EC = 40 at f2366, −1 per frame; gauge 100 → 87 | +0x5D0 = 40, (320 − 40)·100/320 = 87; match | sh1 = sh2 |
| right projectile | **kind 67 in slot 11** (0xA7B64), flags 8 (homing bit 13 clear), spawn (3.74, 18.49, −45.85), straight +z; speed 2.0 then +0.1083 per frame (11.10 at age 85) | kind 67 +0 = 2, +4 = 13, +8 = 120; (13/120 per frame measured; cmd 63 not decoded) | sh1 = sh2 |
| right projectile end | ended f2452, **age 85** (life 300), floor test 0xA4A8C, flags 0x8002, z = 501.80; slot freed **f2484** (0xA4B84) | | sh1 = sh2 |
| both shots, stand | both pressed f2500 → **action 1** (0x38B40), +0x170 = 0; phase 0 f2500-2506, phase 1 from f2507 (+0x1AE = 1 written from f2508, 0x4FA50), fire flag 0x1AD at f2520 (counter 13), phase 2 from f2527, phase 3 from f2577; action 0 / +0x170 = 1 at **f2584** (0x30598/0x305A0): 84 frames (Temjin 60) | 0x4F950 | sh1 = sh2 |
| both shots heat / gauge | obj+0x1EE = 225 at f2520, gauge 100 → 0, ready 0x1DF = 0 (heat > max − cost = 0) | +0x5D8 = 225, +0x5E4 = 225; match | sh1 = sh2 |
| both-shots projectiles | **8 × kind 73 in slots 19..12** at f2520: slots 19-16 at (−7.75, 15.61, −52.10), slots 15-12 at (+7.75, 15.61, −52.10); ages 0, −8, −16, −24 per group, so each pair started 8 frames apart (f2520, 2528, 2536, 2544); velocity (0, 0, 13) = 13 per frame | kind 73 speed 13; match | sh1 = sh2 |
| both-shots end | each pair ended after 44 frames of flight (f2564, 2572, 2580, 2588) at z = 506.90 by the floor test (0xA68B0/0xA68C4, flags 0x8402); freed 8 frames later (f2572 ... f2596, 0xA6944) | no lifetime (kind life 0) | sh1 = sh2 |

Projectile slots: left 0-1 (Temjin same), right **2-11** (Temjin 2-5), both **12-19** (Temjin 6).

## What Raiden does differently from Temjin (summary)

- Code: gauge clamp order (0x4ECB0); left-shot routine 0x4F450 (fire at counter 17, one animation); action-1 routine
  0x4F950 (4 phases, fire at phase-1 counter 13, 84 frames measured); action 1 cannot be left by dash or
  action 11 (0x37FC8; jump: **unknown**); no close-range C routine (+0x3EC = 0) and no +0x420 / +0x430 routines.
- Weapons: L kinds 61-66 slide on the floor and have a proximity end (0xA6270); R kinds 67-72 accelerate (2 → 13
  over 120 frames) and use 10 slots (0xA47B0); C fires 8 projectiles in two columns, 8 frames apart, only when all
  8 slots are free, and the waiting ones are removed if the robot leaves action 1/14/42 (0xA67C0).
- Movement values only (same handlers): see the parameter table; every measured value matched its parameter.

## Functions named with confidence (from the code)

| address | name | purpose | source |
|---|---|---|---|
| 0x4ECB0 | raiden_weapon_gauges | param+0x444 of id 3: heat −1, +cost, clamp, ready bits, gauge % | code; sh1/sh2 |
| 0x4F010 | raiden_rshot_stand | param+0x3A8 of id 3: right-shot stand phases, fire flag 0x1AB | code; sh1/sh2 |
| 0x4F450 | raiden_lshot_stand | param+0x3B0 of id 3: fire flag 0x1AC at counter 17, back to action 0 | code; sh1/sh2 |
| 0x4F950 | raiden_act1_shot | param+0x3C8 of id 3: action-1 phases, fire flag 0x1AD, sound 0x1207/0x122F | code; sh1/sh2 |
| 0xA78F0 | raiden_spawn_l | kind 61 in slots 0-1, flags 8, 0x9F280 | code; sh1/sh2 |
| 0xA7B30 | raiden_spawn_r | kind 67 in slots 2-11, flags 8, 0x9EA80 | code; sh1/sh2 |
| 0xA7D70 | raiden_spawn_c | 2 × 4 kind-73 projectiles in slots 12-19, delayed by 8 frames each | code; sh1/sh2 |
| 0xBFD50 | proj_count_used | number of slots with a non-zero kind among n slots from a base | code |
| 0xA6270 | proj_move_floor_slide | move handler kinds 61-63/65/66: gravity, floor clamp with bounce factor, proximity end | code; sh1/sh2 |
| 0xA67C0 | proj_move_delayed_line | move handler kinds 73-78/193-198: delayed start while the action is 1/14/42, straight flight to the floor | code; sh1/sh2 |

## Open questions

- Animation lengths (u16 at anim +4, addresses 0x25xxxxx/0x26xxxxx) are outside work/prog.bin, so phase lengths of
  0x4F010 / 0x4F450 / 0x4F950 are known only from the runs.
- What g6 in the turn-rate selection (0x26BB0) is; why walk stop lasted 15 frames backward and 16 in the other
  directions; why the forward dash lasted 68 frames and the others 67.
- Copro cmd 63 (speed curve) is not decoded; the measured 13/120 per frame for kind 67 is from the runs only.
- Not measured: kinds 62-66, 68-72, 74-78 (dash, air, action-14 shots), the close-range routines 0x50510/0x501E0
  (actions 2/3), the walk-shot routines (+0x3AC/+0x3B4), +0x434/+0x438/+0x43C, and hits of these projectiles
  (none of the logged projectiles reached the opponent). 0xA6560 (kind 64) not read in detail.
- What the cmd-56 table entries 4 and 5 (0x562466, 0x562472) and 3 (L) / 2 (R) are on the robot model.
