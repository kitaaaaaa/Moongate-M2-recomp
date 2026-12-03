# Weapons and projectiles

Verified by an independent check: about 115 claims were re-checked against the code and against new runs weaponsv1/v2
(same script as weaponsH1, writes to the player object, aux arrays, opponent +0x48..+0x51 and +0x1D0 logged, frames
2449-2700), weaponsv3 (M2_CALLS at f2477) and weaponsv4 (aux writes + snapshots at f2476/f2477). 14 were wrong or
unsupported and were corrected or set to **unknown**: the reproducibility caveat, aux +0x28 (not the opponent-spawn
distance), the 0x9EA80 spawn point and which kinds use 0x9EA80, the ids 8/9 table sharing, the obj+0x88..+0x9C
range and the predicted y, the "camera yaw" label, the action 22..25 clear condition of obj+0xA0, the obj+0x180
codes, the step order in 0x9FCA0, the +0x24 "hit radius" label, the obj+0x138 decrement, the "per machine" kind
grouping, and the ×0.5 factor in the bit-14 height test. All other values were confirmed.

Sources: code addresses (tools/pseudoc.py) and runs `weapons*` (tools/run2.sh). Run inputs: left shot
`2450-2455:in1=fe`, right shot `2550-2555:in2=fe`, both `2650-2655:in1=fe,in2=fe` (runs weaponsH1, weaponsv1);
weaponsW2 = left shot with writes to the player object logged (frames 2449-2500); weaponsH3 = left shot with opponent
+0x48..+0x4F, +0x1D0 and slot 1 logged. Machine values are Temjin (id 0) unless stated.

**Reproducibility (re-checked):** weaponsv1 and weaponsv2 (same script, two invocations) gave identical logs (apart
from the link name line) and identical work RAM at f2700. The snapshots weapons0_f2449 and weapons0b_f2449 are
identical. The final dumps of weapons0 and weapons0b differ only because those runs ended at different frames (2530
and 2460). weaponsv1 reproduces the H3 hit at f2524 with the same values. Why weaponsH2 and weaponsH4 show no hit is
**unknown**: their scripts were not recorded.

## Three weapons per robot

The robot has three weapon channels. The button that selects each one comes from the latch code in 0x25C50 and
0x37E10, and the per-channel parameters come from 0x4B050:

| channel | button (latch) | fire flag | heat | cost (param) | max (param) | gauge % | ready flags | spawn dispatcher |
|---|---|---|---|---|---|---|---|---|
| R | right shot, obj+0x138 | obj+0x1AB | obj+0x1EC | +0x5D0 (10) | +0x5DC (300) | obj+0x1E4 | obj+0x1DE | 0xBFB10 (table 0xBD990) |
| L | left shot, obj+0x139 | obj+0x1AC | obj+0x1EA | +0x5D4 (300) | +0x5E0 (580) | obj+0x1E2 | obj+0x1DD | 0xBFA20 (table 0xBD8A0) |
| C | both shots, obj+0x13A | obj+0x1AD | obj+0x1EE | +0x5D8 (180) | +0x5E4 (360) | obj+0x1E6 | obj+0x1DF | 0xBFC00 (table 0xBDA80) |

### Button latches (0x25C50, 0x27014-0x27264; base fp+0x140 = obj+0xEC, so r15+0x4C = obj+0x138)

- Right shot newly pressed: obj+0x13F = 0xFF and obj+0x141 += 1 (0x270E4). Left shot newly pressed: obj+0x13E = 0xFF
  and obj+0x140 += 1 (0x2712C). Both decrement by 1 per frame while above 1 (0x270A8, 0x270C4).
- If both obj+0x13F and obj+0x13E are > 0xFB (both pressed within 4 frames), both are cleared and **obj+0x13A = 0xFF**
  (0x27184).
- Otherwise, a value of 1..0xFD in obj+0x13F gives **obj+0x138 = 0xFF** (0x271DC) and one in obj+0x13E gives
  **obj+0x139 = 0xFF** (0x27208).
- obj+0x139 and obj+0x13A decrement each frame while non-zero (0x27074, 0x27090). obj+0x138 also decrements, but
  it is set back to 1 when it reaches 0 while the right shot is still held (0x27024-0x27054). While the right shot is
  not held, obj+0x138 and obj+0x13F are cleared (0x27108). While the left shot is not held, obj+0x139 and obj+0x13E
  are cleared (0x27150), and so is obj+0x13A (0x271B4).
- Measured (weaponsW2): left shot pressed at f2450, and obj+0x170 = 3 was written at f2452 (0x38A5C).

### Gauges, 0x4B050 (Temjin param+0x444, called from 0x33440 at 0x35978)

Per channel X (R, L, C), each frame:
- heat -= 1 while > 0, then clamp to max (0x4B064-0x4B0FC);
- if fire flag == 1: heat += cost (0x4B108-0x4B144);
- ready bit 0 = (heat <= max − cost) (0x4B148-0x4B1C8);
- ready bit 1 is set if all of these hold: obj+0x80 (height difference) is between −9.0 and 9.0, distance obj+0x7C <=
  param +0x5B0/+0x5B4/+0x5B8, |obj+0x84 − yaw obj+0x184| <= s16 param +0x5BC/+0x5BE/+0x5C0, and the per-machine pointer
  +0x3E4/+0x3E8/+0x3EC != 0 (0x4B1CC-0x4B2FC);
- gauge % = (max − heat)·100 / max (0x4B300-0x4B398).

Measured (weaponsW2): at f2477 obj+0x1EA = 300 (0x4B12C), then −1 per frame (0x12B at f2478 ...). obj+0x1E2 fell to
0x30 = 48 = (580 − 300)·100/580.

This whole block (0x35924-0x35A10) is skipped when obj+0x30 == 3 (0x35920). Before calling 0x4B050, 0x33440 clears
a fire flag whose ready bit 0 is clear (0x35924-0x3595C). After the call:
- if r9+0x64 is 8 or 9 (0x3597C; which object r9 holds was not identified), bit 1 of all three ready flags is cleared;
- if obj+0x1AB is set: sound code param+0x488 (or +0x48C when obj+0x68 != 0) goes to obj+0x1FC, then sound_cmd and
  0xBFB10 (0x359B4-0x359F0). Temjin: 0x1200 / 0x1228;
- if obj+0x1AC is set: 0xBFA20 (0x35A00);
- if obj+0x1AD is set: 0xBFC00 (0x35A10).
The fire flags are cleared each frame at 0x346A8-0x346B0.

### Fire decision, 0x37E10 (0x38764-0x38B60)

| latch | ready bit 1 (close) | ready bit 0 only |
|---|---|---|
| obj+0x138 (R) | action 2 if obj+0x170 == 1 and param+0x3E4 != 0 (0x38804) | obj+0x170 = 2 if obj+0x170 == 1 (0x388A0); action 15 → 16, 17 → 0 |
| obj+0x139 (L) | action 3 if obj+0x170 == 1 and param+0x3E8 != 0 (0x38994) | obj+0x170 = 3 if obj+0x170 == 1 (0x38A5C); action 15 → 16, 17 → 0 |
| obj+0x13A (C) | action 4 if obj+0x170 == 1 and param+0x3EC != 0 (0x38B14) | action 1 if obj+0x170 == 1 (0x38B40) |

Other cases in the same code set obj+0x180 (values 1..15, "Request codes obj+0x180 / +0x182" below) and sometimes obj+0x182 (0..3) instead: current
action 2, 3 or 20 with one of the param words +0x3F0..+0x420 non-zero, or obj+0x170 already 2 or 3 (for example L
latch with obj+0x170 == 2 → obj+0x180 = 5 at 0x38A48; R latch with obj+0x170 == 3 → obj+0x180 = 6 at 0x3888C). What they do is in "Request codes obj+0x180 / +0x182" below. Measured: obj+0x170 is 1 in the idle stand. The write at
0x38A5C requires obj+0x170 == 1, and 0x4B8F8 sets it back to 1 at f2494.

**obj+0x170** is therefore the shot state. 2 = right shot and 3 = left shot are set here. 5 is set by 0x4B940; 6 is set at
0x383FC (action 14 path); 4 = a left shot queued behind a right shot (below, runs sh4b/sh4c). This replaces the "walk variant" reading in notes.md: the stand handler
(0x301B0) and the walk handler (0x30750) call the per-machine routine for the current shot state:

| obj+0x170 | in stand (0x301B0) | in walk (0x30750) | Temjin routine | sets |
|---|---|---|---|---|
| 2 | +0x3A8 | +0x3AC | 0x4B3B0 / 0x4B5C0 | obj+0x1AB (0x4B470 / 0x4B69C) |
| 3 | +0x3B0 | +0x3B4 | 0x4B7F0 / 0x4B980 | obj+0x1AC (0x4B928 / 0x4B9D8) |
| 4 | +0x3C0 | +0x3C4 | 0x4BAA0 / 0x4BB50 | obj+0x1AC (0x4BAD8 / 0x4BBA8) |
| 5 | +0x3B8 | +0x3BC | 0x4BC20 / 0x4BCC0 | obj+0x170 = 2 (0x4BC90, run sh5a) |

**Shot states 4 and 5, measured (Temjin, machine 0, standing; M2_WW on 0x503C40-0x503C54 and the fire flags 0x503C7B-D):**

| run | input | +0x170 writes | fire flags |
|---|---|---|---|
| sh4c | right shot f2450-2455 | 2 at f2452 (0x388A0); 1 at f2514 (0x4B594) | +0x1AB at f2461 (0x4B470) |
| sh4b | right shot f2450-2455, left shot f2465-2470 | 2 at f2452; +0x180 = 5 at f2467 (0x38A48, left press while 2); 4 at f2505 (0x4B51C, end of the right-shot routine with +0x180 == 5, which clears +0x180); 3 at f2526 (0x4BB28); 1 at f2539 (0x4B8F8) | +0x1AB at f2461, +0x1AC at f2522 (0x4BAD8) |

So state 4 runs the left shot (routine +0x3C0, 0x4BAA0) after the right shot: the right shot ends at f2505 instead
of f2514, the left fire flag is set 17 frames into state 4, and the left-shot routine finishes it (state 3, then 1).
| sh5a | left shot f2450-2455, right shot f2465-2470 | 3 at f2452 (0x38A5C); +0x180 = 6 at f2467 (0x3888C, right press while 3); 5 at f2479 (0x4B940, left-shot counter 28 with +0x180 == 6, clears +0x180); 2 at f2492 (0x4BC90); 1 at f2591 (0x4B594) | +0x1AC at f2477 (0x4B928), +0x1AB at f2493 and again at f2538 (both 0x4B470) |

State 5 is the mirror case: a right shot queued behind a left shot. The routine for state 5 (+0x3B8, 0x4BC20) sets
state 2 after 13 frames and the right-shot routine then runs. Why the right fire flag was set twice in sh5a is explained in "Right-shot refire" below. Machines other than Temjin were not measured.

Other callers: action 1 (0x30560) calls +0x3C8 (Temjin 0x4C230, which sets obj+0x1AD at 0x4C448). Actions 2/3/4
(0x2F080/0x2F1C0/0x2F320) call +0x3E4/+0x3E8/+0x3EC. Action 14 (0x30090) calls +0x424/+0x428/+0x42C (Temjin
0x4C740/0x4C570/0x4C910).

### Temjin left shot while standing, 0x4B7F0 (measured weaponsW2)

- obj+0x178 is a frame counter (0x4B83C/0x4B88C/0x4B8E0). It selects an animation pair: 0x47600 for frames up to 19,
  0x47608 for frames up to 29 (frame − 20), and 0x47610 for frames up to 41 (frame − 30). The animation goes to
  0x51AB08/0x51AB0C/0x51AB10/0x51AB12.
- At counter 26 it sets **obj+0x1AC = 1** (0x4B928). Measured: counter 1 at f2452, flag at f2477, and the projectile
  was spawned the same frame.
- At counter 28: obj+0x170 = 5 if obj+0x180 == 6; action 9 if obj+0x180 == 13 (0x4B934-0x4B970).
- After counter 41: action 0, obj+0x170 = 1, counter 0 (0x4B8F0-0x4B918). Measured at f2494, 42 frames after f2452.

## Projectile slots (inside the robot object)

**obj+0x200 .. obj+0x5FF: 32 slots of 0x20 bytes** (player 0x503CD0, opponent 0x5042D0), plus a parallel **aux
array of 32 × 0x2C bytes** at 0x565320 (player) and 0x5658A0 (opponent) (0xBFAE0/0xBFAF4, 0xBE3B0/0xBE4A4).

Slot ranges by channel, from the bases passed to the free-slot search 0xBFCF0:

| channel | Temjin | other machines |
|---|---|---|
| L | slots 0-1 (0xA12F0: base +0, count 2) | **not read** |
| R | slots 2-5 (0xA1590: base +0x40, count 4) | **not read** |
| C | slot 6 (0xA17F0: base +0xC0, count 1) | **not read** |

0xBFCF0 (g0 base, g1 n) returns the highest index < n whose kind byte is 0, or −1 if there is none. Measured: the left
shot went to slot 1 (0x503CF0), the right shot to slot 5 (0x503D70) and both shots to slot 6 (0x503D90) (weaponsH1).

### Slot fields

| off | size | meaning | source |
|---|---|---|---|
| +0x00 | u8 | kind (0 = free, 1..0xCC; above 0xCC → "HAND_MOVE ID ERROR" and the slot is cleared) | 0xBE384-0xBE3F0 |
| +0x02 | u16 | flags (below); bits 0-4 cleared every frame before the move handler | 0xBE3C4 |
| +0x04 | u16 | age: +1 per frame in flight; in the end state a countdown from 0xB3 | 0x9FDD4, 0x9FD1C, 0x9FE10 |
| +0x06 | s16 | pitch (homing and aimed kinds) | 0x9EBE0, 0x9FA48 |
| +0x08 | s16 | heading: obj+0x184, or the angle to the opponent when obj+0xA0 != 0 | 0x9F364, 0x9EB78 |
| +0x0A | s16 | 0 at spawn (0xFFFFD000 for Temjin kind 13) | 0x9F36C, 0xA1864 |
| +0x0C,+0x0E | u16 | written by the floor query 0x6FA10 (meaning **unknown**) | 0x6FAB4/0x6FAC0 |
| +0x10,+0x14,+0x18 | f32 | position x, y, z | 0x9F2F8.., 0x9FDA8 |
| +0x1C | f32 | floor height under the projectile (0x6FA10 result) | 0x9FD98, 0x9FAF4 |

Flag bits used by the code (+0x02): **bit 15** = end state (0x9FCA8; set with 0x8010); **bit 14** = end-state hit
radius from the table 0x2BE7490[age] (0xBF194); **bit 13** = homing (0x9F93C; set by 0x9EBC0 when aimed, cleared at
the kind's lifetime 0x9FC84); **bit 12** = other end-state hit shape (0xBF17C); **bits 8-11** = removal requests:
bit 8 floor/height hit in 0x9F910 (0x9FB30), bit 10 robot hit (0xBED94/0xBF104), bit 11 end countdown reached 48
(0x9FE00); **bits 0-1** = floor hit type in 0x9F910 (3 if the floor was more than 2.0 above, else 2; 0x9FB5C/0x9FB6C).
Spawn values: Temjin L 0x4008, R 8, C 0x2008.

### Aux fields (0x2C per slot)

| off | meaning | source |
|---|---|---|
| +0x00..+0x08 | spawn point x, y, z | 0x9F2F4-0x9F304 |
| +0x0C, +0x0E, +0x10 | copies of slot +6, +8, +0xA | 0x9F310, 0x9F360, 0x9F368 |
| +0x14 | vy (0x9F280 kinds: kind +0x10) or speed (0x9EA80 kinds: kind +0x00, then re-set by copro cmd 63 while age <= kind +0x08) | 0x9F484, 0x9EC14, 0x9FC4C |
| +0x18, +0x20 | vx = −sin(heading)·speed, vz = cos(heading)·speed (cmd 29 / 30) | 0x9F414, 0x9F464 |
| +0x24 | vy change per frame (kind +0x14) | 0x9F49C |
| +0x28 | cmd 31 result with the arguments (opp x, opp y, opp z, spawn x, spawn y, spawn z) in that order. With the cmd 31 argument order in notes.md (x1,x2,y1,y2,z1,z2) this is sqrt((ox−oy)² + (oz−sx)² + (sy−sz)²), not the opponent-spawn distance. Measured weaponsv4 f2477: 102.71, which matches that formula; the true opponent-spawn distance was about 115. Used as the distance term of the flight damage | 0x9F3D4, 0x9EC70 |

## Kind tables (copied from ROM at boot by 0xBE1D8, measured f301 in run weaponsT1)

| RAM | ROM | stride | entries | what |
|---|---|---|---|---|
| 0x562CB0 | 0x13B3F8 | 0x30 | 205 (0x99C words) | per-kind motion parameters |
| 0x565ED0 | 0x13A728 | 0x10 | 205 (0x334 words) | per-kind damage: base f32, per-distance f32, min s32, max s32 |
| 0x565E30 | 0x13DA68 | 0x10 | 10 (40 words) | per-machine target volume (the target's machine id), 4 f32 |
| 0x566BA0 | 0x12A728 | 4 | 0x4000 words | **unknown** |

Motion fields (0x562CB0 + kind·0x30): +0x00 speed, +0x04/+0x08 speed-curve arguments (cmd 63; +0x08 is also the
frame limit for that curve), +0x0C/+0x0E s16 homing turn limits per frame (heading/pitch), +0x10 initial vy, +0x14
vy change per frame, +0x1C lifetime in frames, +0x24 an argument of the flight test cmd 71 (sent with x, z, y; its
meaning is **unknown** because cmd 71 is not decoded), +0x28 end-state hit radius (added to volume +0xC and compared
with the distance, 0xBF1A8), +0x2C u16 pitch override for aimed 0x9EA80 spawns (0x8000 = keep the cmd-37 pitch; 0x9EB8C-0x9EBB8),
+0x2E u16 pitch for non-aimed 0x9EA80 spawns (0x9EBD4). The +0x18 and +0x20 fields are **unknown**.

Temjin kinds (ROM values):

| kind | spawn routine / when | move | speed | vy0 | dvy | life | r(+0x24) | damage base / per dist / min / max |
|---|---|---|---|---|---|---|---|---|
| 1 | L default (0xA12F0) | 0x9FCA0 | 3 | 0 | −0.05 | 120 | 5 | 100 / 0 / 0 / 999 |
| 2 | L, action 31 with obj+0x188 == 0 | 0x9FCA0 | 6.8 | 0 | −0.1 | 120 | 5 | 150 / 0 / 0 / 999 |
| 3 | L, action 31, other obj+0x188 | 0x9FCA0 | 5.5 | 0.05 | −0.04 | 120 | 5 | 75 |
| 4 | L, action 31, obj+0x188 == 1 | 0x9FCA0 | 5 | 0 | −0.01 | 120 | 5 | 75 |
| 5 | L, action 24 | 0x9FCA0 | 3 | −1 | −0.05 | 120 | 5 | 100 |
| 6 | L, action 14 | 0x9FE20 | 1.8 | 2.06 | −0.08 | 90 | 5 | 180 |
| 7 | R default (0xA1590) | 0x9F910 | 4 (curve 14, 72 f) | | | 150 | 5 | 175 / −0.25 / 80 / 140 |
| 8 | R, action 31 dir 0 | 0x9F910 | 9 (16, 54 f) | | | 150 | 5 | 320 / −1.2 / 100 / 260 |
| 9 | R, action 31 other | 0x9F910 | 3.5 | | | 150 | 5 | 150 / −0.3 / 60 / 90 |
| 10 | R, action 31 dir 1 | 0x9F910 | 3 | | | 150 | 5 | 125 / −0.25 / 50 / 100 |
| 11 | R, action 24 | 0x9F910 | 3.2 | | | 150 | 5 | 175 / −0.25 / 80 / 140 |
| 12 | R, action 14 | 0x9F910 | 10 | | | 20 | 5 | 150 / −0.3 / 60 / 120 |
| 13..18 | C, same six cases (0xA17F0..0xA1A80) | 0x9F910 | 5, 8, 9, 6, 6.5, 10 | | | 48, 48, 80, 48, 48, 48 | 9.9 | 20 / 0 / 0 / 999 |

The case selection is from 0xBFA20/0xBFB10/0xBFC00. Each per-machine table has 6 words: default, action 31 with
obj+0x188 == 0, action 31 with another obj+0x188, action 31 with obj+0x188 == 1, action 24, action 14 (the action is
obj+0x172). Spawn tables for all machines: 0xBD8A0 (L), 0xBD990 (R), 0xBDA80 (C), 24 bytes per machine, indexed by
obj+0x64. Ids 8 and 9 have the same six L routines (0xB8A90..0xB9250); id 9's R and C entries are all 0xBD800 and
0xBD820, different from id 8's. Only Temjin's kinds were read. The kind handler table 0xBDB70 (8 bytes per kind: move
handler, second handler) has kinds 1-5 → 0x9FCA0, 6 → 0x9FE20, 7-18 → 0x9F910, 19-24 → 0xA1F10, 25 → 0x9F910. Which
machine uses kinds 19 and above is **not read**.

Init routines used by the Temjin spawn routines: kind 1 and 6 → 0x9F280 (g3 = 3); kinds 2-4 → 0x9F4B0; kind 5 →
0x9F6E0; kinds 7, 13, 18 → 0x9EA80 (g3 = 2); kinds 8-10, 14-16 → 0x9EC80; kinds 11, 17 → 0x9EE80; kind 12 → 0x9F080
(calls at 0xA134C..0xA1AE0). Spawn flags: kinds 1-5 0x4008, kind 6 0x4028, kinds 7-12 8, kinds 13-18 0x2008. Slot
+0x0A = 0xD000 for kinds 13-16, 0x4000 for kind 18 (0xA1864, 0xA1904, 0xA1984, 0xA1A04, 0xA1AE8). Only 0x9F280,
0x9EA80 and 0x9F910/0x9FCA0 were read; the other init routines are **not read**.

## Spawn (left shot, measured weaponsW2 / weaponsC1 f2477)

The call chain is 0x33440 → 0xBFA20(obj) → 0xA12F0(obj, obj+0x200, 0x565320) → 0xBFCF0(base, 2) → slot 1 → kind 1,
flags 0x4008 → **0x9F280(obj, slot, aux, 3)**.

0x9F280:
- copro cmd 56 with the three u16 at 0x562436 + g3·12. The table 0x562430.. is filled by 0x8E970/0x8EBF0
  (0x8EBA8/0x8EEF8). The result is the spawn point, written to slot +0x10.. and aux +0.. . Measured: (−2.203, 22.678,
  −55.48);
- heading = cmd 10 toward the opponent when obj+0xA0 != 0, else yaw obj+0x184. Measured: 0x519;
- vx/vz from kind speed (cmd 29/30), vy0 and dvy from the kind table, and a cmd 31 result in aux +0x28 (see the aux
  table: not the opponent-spawn distance).

0x9EA80 (Temjin kinds 7, 13 and 18): spawn point from cmd 56 with the table entry g3; Temjin's R and C routines pass
g3 = 2 (0xA15D8, 0xA1850), the L routine passes g3 = 3, so it is a different entry from the left shot's. Measured
right-shot spawn point: **not logged**. When obj+0xA0 != 0, pitch and heading are computed toward the opponent
(cmd 37; pitch replaced by kind +0x2C unless it is 0x8000) and flag bit 13 (homing) is set. Otherwise pitch = kind
+0x2E and heading = yaw.

obj+0xA0 is written by 0x24590 (called each frame after the robot handler). It is 1 (0x247C8) when obj+0x84 − the
word at 0x504BAA (recorded as robot yaw in notes.md) is within ±0x1FF to set, or ±0x17FF to keep, and a second test
using 0x504BA8 and a vertical angle from cmd 10 passes. It is cleared (0x246D0) when the action is 22..25 and that
cmd 10 angle is above 0x1B80 (0x245F0-0x24620), and when the window tests fail (0x2487C). In the same call (g1 =
obj+0x88), obj+0x88/+0x8C/+0x90 receive the opponent position and obj+0x94/+0x98/+0x9C a point ahead of it, with t =
obj+0x7C / 6.0: x + opp+0x1C8·t, y + opp+0x150·t·t, z + opp+0x1CC·t (0x2474C-0x247C4). Which code reads that point is
**not traced**.

## Motion per frame

0xBE360 (player) and 0xBE440 (opponent; skipped when 0x503A7C != 0) call `0xBDB70[kind].move(obj, slot, aux)` for each
of the 32 slots (state 10 order: 0xBEE20 hit test first, then 0xBE360). 0xBF910 calls the second handler
`0xBDB70[kind]+4 (slot)` for both robots unless flag bit 8 is set ("HAND_PUT ID ERROR" string at 0xBF8D0; purpose
**unknown**).

**0x9FCA0** (kinds 1-5):
1. In flight, the projectile is ended (flags = (flags & 0xF0FF) | 0x8010, age = 0xB3) if flag bits 9-11 are set or
   age >= the kind's lifetime (0x9FCB4-0x9FD1C).
2. Otherwise y += aux+0x14 is stored first (0x9FD30); then if the floor at x+vx, z+vz (0x6FA10) is above the new y,
   the projectile is ended the same way (0x9FD64-0x9FD90).
3. Otherwise slot +0x1C = floor, x += vx, z += vz, aux+0x14 += aux+0x24, and age += 1.
4. In the end state: age −1 per frame; bit 11 is set at 48; the slot is freed at 0.

Measured kind 1 (weaponsW2/H1):
- frame steps (−0.375, 0, +2.98), speed 3.0;
- y changes 0, −0.05, −0.10, −0.15 ...;
- end state at f2508 (age 30, floor), slot freed at f2688 (0x9FDF4), 180 frames later.

**0x9F910** (kinds 7-18 and others):
1. Flag bits 8-11 free the slot.
2. With bit 13 set, the heading and pitch turn toward the opponent (cmd 37), limited per frame by kind +0x0C/+0x0E.
3. The velocity comes from cmd 69 (pitch, heading, speed).
4. If the floor is above the new y, or the current y (before the move) is above 1000.0, the code sets bit 8 plus bits 0-1 (0x9FB08-0x9FB6C). Otherwise the position moves.
5. While age <= kind +0x08, speed = cmd 63(age, +0x08, +0x04, +0x00).
6. At the kind's lifetime, bit 13 is cleared. There is no age-based removal in this function.

Measured kind 7: spawned f2561 in slot 5, flags 0x103 written at f2621 (bit 8 at 0x9FB34, then bits 0-1 at 0x9FB60),
slot freed f2622 at 0x9F930 (weaponsH1, weaponsv1).

## Hits: 0xBEE20 (per frame in state 10, before the move loops)

For the player's slots against the opponent (0xBEF2C-0xBF3AC; the mirror for opponent slots against the player is at
0xBF46C.., using 0xBEDA0, and is skipped when 0x503A7C != 0, 0xBF3B0). The player-slot loop reads aux +0x28 from the
fixed base 0x565320 (0xBF090), the mirror from 0x5658A0 (0xBF574). 0xBED20 and 0xBEDA0 are identical code; only their
call sites differ (0xBF394, 0xBF878):
- The target is tested only when target +0x2 == 0. Copro cmd 70 is loaded with the target position and the target
  volume from 0x565E30[target machine]. Field +4 of that volume is ×0.5 when the target's action is 14, otherwise ×1.0.
- Skipped slots: free slots, slots with flags & 0xF00, and slots with age bit 15 set.
- Flight (flag bit 15 clear): copro cmd 71(x, z, kind +0x24, y); a result of 0 leads to the hit record. Damage = int(base + aux+0x28
  × per-distance), clamped to [min, max] of 0x565ED0[kind] (0xBF08C-0xBF0D4).
- End state (bit 15 set): distance (cmd 31) from the projectile to the target is compared with a radius that depends
  on the flags:
  - bit 14: 0x2BE7490[age] + volume +0xC, plus the height test target y + volume +4 × (0.5 in action 14, else 1.0)
    >= projectile y (0xBF1E4-0xBF1FC);
  - bit 12: a shape built with cmds 10/30/29/31, with the same height test (0xBF36C-0xBF384);
  - otherwise: volume +0xC + kind +0x28.
  A hit calls 0xBED20 with damage = int(base) only.
- Hit record on the target robot: **+0x4A = damage**, **+0x48 = slot<<8 | kind**, +0x4C = 1, +0x50 = an angle (slot
  heading in flight; cmd 10 from projectile to target in 0xBED20). The slot gets flag bit 10. Measured weaponsv1 f2524:
  +0x50 = 0x5869.
- Measured (weaponsH3): the kind-1 projectile in slot 1, in its end state since f2508, hit the CPU opponent at
  f2524 (written by 0xBED30). Target +0x4A = 100, +0x48 = 0x101, +0x4C = 1, slot flags 0xC400. The same frame,
  0x33440 (0x34470) set opponent +0x1D0 from 1000 to 900, and +0x4A was cleared (0x343B4).
- Damage applied: 0x33440 turns +0x4A into r4 (0x33F18-0x340D4) using 0x503AB4, 0x503A20, param +0x63C/+0x640 and
  0x503AB8, then +0x1D0 −= r4 (0x34470). The scaling is in the damage section.

## Per-machine weapon parameters (block 0x19270[id])

| off | meaning | Temjin | Viper2 | Belgdor | Raiden | Dorkas | Fei-Yen | Apharmd | Balbas |
|---|---|---|---|---|---|---|---|---|---|
| +0x5B0/+0x5B4/+0x5B8 | close range R/L/C (ready bit 1) | 55/15/100 | 45/45/30 | 40/25/30 | 50/25/50 | 60/30/50 | 45/65/65 | 55/15/140 | 45/45/30 |
| +0x5BC/+0x5BE/+0x5C0 | close angle R/L/C (s16) | 0x3000/0x3000/0x4000 | **not split** | | | | | | |
| +0x5D0/+0x5D4/+0x5D8 | heat per shot R/L/C | 10/300/180 | 20/340/280 | 40/600/120 | 40/240/225 | 15/240/280 | 18/200/180 | 75/300/180 | 40/60/420 |
| +0x5DC/+0x5E0/+0x5E4 | heat max R/L/C | 300/580/360 | 200/340/280 | 200/2400/240 | 320/535/225 | 250/240/280 | 160/400/180 | 250/580/360 | 400/240/420 |
| +0x3A8..+0x3C8 | shot routines (table above) | | | | | | | | |
| +0x3E4/+0x3E8/+0x3EC | close-range routines R/L/C (0 = none) | 0x4D240/0x4D240/0x4BD80 | | | | | | | 0x66B30/0x66800/0 |
| +0x424/+0x428/+0x42C | action-14 routines R/L/C | 0x4C740/0x4C570/0x4C910 | | | | | | | |
| +0x444 | gauge routine | 0x4B050 | | | | | | | |
| +0x488/+0x48C | R fire sound (colour side 0/1) | 0x1200/0x1228 | | | | | | | |

(`python tools/params.py work/prog.bin 3a0 3f0` and `5a0 5f0` print all machines.)

## Functions

| addr | name | purpose | source |
|---|---|---|---|
| 0x4B050 | temjin_weapon_gauges | heat / ready / gauge % of the three channels (param +0x444) | code |
| 0x4B7F0 | temjin_lshot_stand | left-shot stand routine: counter obj+0x178, fire flag at 26, ends after 41 | code, run weaponsW2 |
| 0xBFA20 | fire_weapon_l | pick the per-machine L spawn routine (0xBD8A0) by action | code, run weaponsC1 |
| 0xBFB10 | fire_weapon_r | same for R (0xBD990) | code |
| 0xBFC00 | fire_weapon_c | same for C (0xBDA80) | code |
| 0xBFCF0 | proj_find_free_slot | highest free slot index below n, or −1 | code |
| 0xA12F0 | temjin_spawn_l | kind 1 in slot 0-1, flags 0x4008, 0x9F280 | code, run weaponsW2 |
| 0xA1590 | temjin_spawn_r | kind 7 in slot 2-5, flags 8, 0x9EA80 | code, run weaponsH1 |
| 0xA17F0 | temjin_spawn_c | kind 13 in slot 6, flags 0x2008, 0x9EA80 | code, run weaponsH1 |
| 0x9F280 | proj_init_heading | spawn point (cmd 56), heading, horizontal velocity, vy | code, run weaponsW2 |
| 0x9EA80 | proj_init_aimed | spawn point, pitch/heading toward the opponent and homing bit when obj+0xA0 | code |
| 0x9FCA0 | proj_move_drop | move handler kinds 1-5 (vy change, floor, lifetime, end countdown) | code, run weaponsW2 |
| 0x9F910 | proj_move_steer | move handler kinds 7-18 and others (homing turn, cmd 69 velocity) | code, run weaponsH1 |
| 0xBE360 | proj_move_all_p1 | per-frame move loop over obj 0x503AD0's 32 slots ("HAND_MOVE") | code |
| 0xBE440 | proj_move_all_p2 | same for obj 0x5040D0 | code |
| 0xBF910 | proj_put_all | second-handler loop over both robots' slots ("HAND_PUT") | code |
| 0xBEE20 | proj_hit_check | projectile vs robot tests, writes the hit record | code, run weaponsH3 |
| 0xBED20 | proj_hit_record_p1 | hit record for a player projectile (end-state path) | code, run weaponsH3 |
| 0xBEDA0 | proj_hit_record_p2 | same for opponent projectiles | code |
| 0xBE1D8 | weapon_tables_init | copy the kind/damage/volume tables ROM → RAM | code, run weaponsT1 |

## Open questions

- Copro commands 37, 56, 63, 69, 70 and 71: arguments are listed above. Their SHARC handlers are **not decoded**.
- 0x2BE7490 (end-state hit radius by age) is outside work/prog.bin: values **unknown**.
- Purpose of the second kind handler (0xBF910, "HAND_PUT") is **unknown**. Kind 1's is 0xA0090.
- obj+0x180 / +0x182 codes: see "Request codes" below for what is measured and what is not. Actions 2/3/4 and 14 (close-range
  and action-14 shots) were not measured.
- Kinds 2-6 and 8-12/14-18 (dash, air and action-14 shots) were not measured. Other machines' kinds were not read.
- obj+0x13B and obj+0x13C (used in the 0x37E10 action-14/jump paths) were not traced.
- The run-to-run differences described at the top are unexplained. notes.md records two identical runs (idA/idB).

## Right-shot refire (workflow wf_b54b3ba9-3ab, runs dfa-dfe, checked by vdfc/vdfc2)

Temjin's right shot standing, **0x4B3B0**, is a phase machine on obj+0x17C with obj+0x178 as frame counter:
- Phase 0 (wind-up, anim 0x47560): at the end of its animation counter = 0, phase 1, and **obj+0x141 is cleared**
  (0x4B420 / 0x4B428 / 0x4B440).
- Phase 1 (anim 0x47568): at counter 0 the fire flag obj+0x1AB = 1 (0x4B468-0x4B470). At its end: obj+0x180 == 13 →
  action 9 (0x4B4AC-0x4B4D4); else if obj+0x141 != 0 and (obj+0x1DE & 0xFF) == 1 → phase 1 again (0x4B4FC), obj+0x141
  cleared (0x4B500), counter reset (0x4B528), so the flag is set again; else phase 3 (0x4B50C; state 4 if obj+0x180 ==
  5, 0x4B51C).
- Phase 3 (anim 0x47570) end: obj+0x170 = 1, obj+0x17C = 0 (0x4B58C / 0x4B594).
- The animation lengths are behind pointers outside prog.bin; measured lengths: phase 0 8 frames, phase 1 45, phase 3
  9, the state-5 routine 13.

**obj+0x141** counts right-shot presses: +1 on each new right press (0x270EC / 0x270F0, the path that sets obj+0x13F =
0xFF at 0x270E4). The state-5 routine **0x4BC20** ends with obj+0x170 = 2, obj+0x17C = 1, obj+0x178 = 0 (0x4BC90 /
0x4BC98 / 0x4BC9C): it enters the right shot at phase 1 and skips phase 0, which is the only clear of obj+0x141 before
the first shot. So the right press that queued state 5 is still counted at the end of phase 1 and the shot fires again:

| run | fire | end of phase 1 | second fire | phase 3 | state 1 |
|---|---|---|---|---|---|
| dfc (sh5a script: L f2450, R f2465) | f2493 | f2537: obj+0x141 != 0 → phase 1 again (0x4B4FC), 0x141 = 0 | f2538 | f2582 | f2591 |
| dfd (sh4c script: R f2450) | f2461 (0x141 cleared at f2460 by 0x4B440) | f2505 → phase 3 | — | f2505 | f2514 |

- obj+0x141 after the f2465 press was 1 in dfc but 0x0A / 0x0D in the checker's reruns (what set the earlier values is
  **unknown**); what matters is that it is non-zero at f2537. obj+0x1DE was 1 at f2537 in all runs (0x4B170 writes 1
  each frame; 0x4B27C sometimes writes 3 after it, e.g. vdfc f2530).
- Two projectiles were spawned one after the other, both kind 7 in slot 5 (0x503D70): at f2493 (0xA15C4 / 0xA15DC)
  and at f2538, freed at f2599. Whether the second one gets the homing bit 13 (0x9EBC4, only when obj+0xA0 != 0 at
  0x9EB14) varies: obj+0xA0 was cleared at f2500 in dfe/dfc/dfa/vdfc (no bit), but stayed 1 until f2554 in vdfc2
  (bit set at f2538).
- Runs with the same script differ in detail (dfa: the first projectile hit at f2504; dfc/dfe: no hit); the shot
  state and fire-flag frames were the same.
- **Unknown:** whether a right press during a plain right shot's phase 1 also refires (the code says it should when
  (obj+0x1DE & 0xFF) == 1; not run); the walk variants 0x4B5C0 / 0x4BCC0; other machines; why bit 1 of obj+0x1DE must
  be clear.
- M2_WW detail: the high end of a range is exclusive (0x503C0F-0x503C11 does not log 0x503C11).

## Request codes obj+0x180 / +0x182 (workflow wf_b54b3ba9-3ab, runs cc*, checked)

Inputs below: `$I` = the action-14 entry `2450-2450:in1=bf,in2=7f;2451-2453:in1=be,in2=7e;2454-2460:in1=bf,in2=7f`,
then the listed presses; Temjin vs the stage-1 CPU. "bit1" = the close-range bit of the shot channel (special_shots.md).

- **Writers.** A scan of every discovered instruction finds the robot's +0x180 / +0x182 only in robot_input 0x37E10,
  the generic action handlers (0x2F910, 0x2FC40, 0x30A60, 0x30E60, 0x31290, 0x32950, 0x32D50), robot_move 0x33440,
  the pre-handlers 0x37720, 0x377E0, 0x37A10, 0x37BC0, 0x37C90, the per-machine weapon routines 0x4B3B0-0x67780, and
  0xCF758 (attract state 12). 0x37E10 writes codes **1..15**: 7 at 0x38130, 8 at 0x38160, 9 at 0x38188, 15 at
  0x384C8, 10/11/12 at 0x38794 / 0x38924 / 0x38AE0, 3/2 at 0x387C0 / 0x387E4, 1/4 at 0x38950 / 0x38974, 5 at 0x38A48,
  6 at 0x3888C, 13 and 14 at 0x38828 / 0x389C0 / 0x389DC / 0x38A30.
- **+0x182** is written only with code 13 or 14 (0x38830 = 2, 0x389C8 = 1, 0x389E4 = 3, 0x38A34 = 0), never cleared,
  and only read to copy it to obj+0x174 when code 13 (action 9) or 14 (action 10) is consumed.

| code | set when | Temjin result (measured) | runs |
|---|---|---|---|
| 1 | L press with L bit1 during action 2 (0x38950) | action 7 at counter 42 (0x4D3E8), +0x180 cleared (0x4D41C); action 7 (0x2F6D0 → +0x3F8 = 0x4D520) → action 2 (0x4D564) → 0 | cc1c/d (f2608, 7 at f2643, 2 at f2679, 0 at f2702) |
| 2 | R press with bit1 during action 3 (0x387E4) | not consumed (0x4D240 tests only 1, 3, 14); still 2 at f2800 | cc2a/b |
| 3 | R press with R bit1 during action 2 (0x387C0) | as code 1 | cc3a/c/d |
| 4 | L press with bit1 during action 3 (0x38974) | not consumed; still 4 at f2800 | cc4c/d |
| 5 / 6 | L / R press during an R / L shot (0x38A48 / 0x3888C) | shot state 4 / 5 (above). Set during action 14 they are not consumed and are cleared by the next shot start (0x388F4 / 0x38AB0) | sh4b, sh5a, cc13La/b, cc5ia/b, cc6ia/b |
| 7 / 8 | R / L with bit1 during action 11 (0x38130 / 0x38160) | action 11 (0x2FC40) → 12 / 13 at its end (0x2FDA8) → (+0x400/+0x404 = 0x4D670) action 2 with counter 21 (0x4D724, cleared 0x4D744) → 0 | cc7b/c/d, cc8c/d |
| 10 / 11 / 12 | R / L / C press during action 20 (0x38794 / 0x38924 / 0x38AE0) | with bit1: action 39 / 38 / 40 (0x32BA4, cleared 0x32BAC) → 0; without bit1: action 21 (0x32D0C). Codes set while action 20's counter < param+0x644 / 2 are cleared each frame (0x32A5C). Action 20 was forced by M2_POKE (0x503C40 = 0x00140000, +0x17A = 60), not reached by play | cc10p/pb, cc11pa/b, cc12pb, cc10fa/b |
| 13 | shot with bit1 while +0x170 is 2 or 3; +0x182 = 0 R→R, 1 R→L, 2 L→R, 3 L→L | consumed by the R routine at the end of its shot phase (action 9, 0x4B4C0) or the L routine at counter 28 (0x4B95C): +0x174 = +0x182, +0x176 = −1; action 9 → action 2 (+0x174 0/2) or 3 (1/3) after 16 frames (0x2FB54 / 0x2FB40, cleared 0x2FB64) | cc13Ra/b, cc13L2c/d, cc13LRc, cc13LLc/d |
| 14 | the same stores as 13 | action 10 with +0x174 = +0x182 (cc1a/b: an L press one frame before L bit1 was set gave 14 / +0x182 = 2) | cc1a/b |

- Action 21 (0x32D50) tests codes 10 / 11 / 12 at the end of its animation (0x32E6C-0x32EF0: 10 → action 0 with +0x170
  = 2, 11 → +0x170 = 3, 12 → action 1; otherwise action 0 with +0x170 = 1, 0x32F20). Both writers of action 21
  (0x32D0C, 0x330BC) clear +0x180 first or come from action 26, so no path reaching those tests with a code was found.
- **Per machine** (+0x3E4 / +0x3E8 close routines): 1 → action 5, 2 → 6, 3 → 7, 4 → 8 for Raiden (0x50510, 0x501E0),
  Belgdor (0x57EA0, 0x57B70), Dorkas (0x5FBD0, 0x5F8F0) and Bal-Bas-Bow (0x66B30, 0x66800; code 1 also sets +0x1AE = 2,
  +0x1A4 = 0 at 0x66D68). Temjin 0x4D240 and Apharmd 0x63960: 1 and 3 → action 7 only. Viper2 (+0x3F0 / +0x3F4 = 1):
  code 2 → action 2 with counter 20 (0x54810), code 1 → action 3 with counter 20 (0x54AF0). Fei-Yen: 2 → 6 (0x5BCFC),
  1 → 5 (0x5BFCC). All: 14 → action 10 with +0x174 = +0x182. R stand/walk routines test 13 and 5 for Temjin, Raiden,
  Belgdor, Dorkas, Apharmd, only 5 for Viper2, Fei-Yen, Bal-Bas-Bow; the L routines of all eight test 6 and 13.
- **Other clears** of +0x180: entry to action 11 (0x380F8, 0x30F44, 0x37854, 0x37A7C, 0x382A8 → 0x38AB0), entry to
  action 14 (0x38354 / 0x383B0 / 0x3840C), entry to action 2/3 (0x389AC), action 22 → 23 (0x30B64), 31 → 35 (0x316AC),
  the hit code (0x34274, 0x34388), action 9 → 2/3 (0x2FB64), the consumers, and 0xCF758.
- The melee actions 7, 12/13, 9 → 2/3 and 38/39/40 wrote no hit to the opponent in these runs; all opponent hits came
  from projectiles.
- **Unknown:** code 14 with +0x182 = 0 or 1 (cannot be set for Temjin: +0x408 / +0x40C = 0); codes 2/4 on machines
  other than Temjin/Apharmd and why those two ignore them; actions 38/39/40 by real play (only poked) and what
  0x4D930 / 0x4DC80 do in them; codes 9 and 15 not re-measured (moves.md). Runs cc3b, cc7a, cc12pa, cc13LRd diverged
  from their twins before the input.

## Hit source obj+0x48 (workflow wf_5be4770f-5e4, runs ht*, checked)

- **Projectile hits:** obj+0x48 = (attacker slot index << 8) | the slot's kind byte (slot record byte +0 at attacker
  obj+0x200 + slot·0x20). The high byte is the slot (0..31), not a machine; the low byte is the projectile kind that
  indexes the kind tables 0x562CB0 (motion) and 0x565ED0 (damage). Writers: flight hit 0xBF0D8-0xBF0E4 (loop index r8,
  0xBF398), its mirror 0xBF5C8-0xBF5D8, end-state hits 0xBED78-0xBED84 (in 0xBED20) and 0xBEDF8-0xBEE04 (in 0xBEDA0;
  g0 from 0xBF388 / 0xBF86C).
- **Attack records (kind-16 hits, close range and melee):** always the constant 10 (0xE29F8 / 0xE29FC) with +0x4C = 16;
  the damage comes from the record's selector: 0 → attacker param+0x5C4, 1 → +0x5C8, 2 → +0x5CC, 3 → 0.8·+0x5CC
  (0xE292C-0xE29A0; Temjin 250 / 380 / 350). So 0x00A does not identify the weapon.
- Other stores to +0x48: 0xBEF2C / 0xBEF30 (both robots cleared at the start of every 0xBEE20), 0x279DC (link copy),
  0x282BC (init); the block copy 0xF69C0 can also write it. Before the clear, 0xBEE20 calls 0xC5F40(robot, kind,
  0/1) for a non-zero kind of the previous frame, which fills an entry of the pool 0x576C50 from 0x13E170 + kind·32 and
  0x13DB08 + kind·8 (purpose **unknown**).
- Within one slot loop a slot that already hit is skipped (bit 10 of its +2 word, 0xBF108, test 0xBEFEC-0xBF000).
- A kind 1-5 projectile can hit in flight (0xBF0E4) and again in its end state the next frame (0xBED84); the second
  damage is discarded by the hit-ignore timer (0x3451C) (htDfL2 f5198/5199, htJL f2558/2559).

**Temjin, measured** (player firing at the CPU, CPU +0x48 = 0x504118 logged):

| channel (slots) | kind: when | +0x48 seen | +0x4A |
|---|---|---|---|
| L (0-1) | 1 stand / 2 forward dash / 3 side dash / 4 back dash / 5 jump (24) / 6 action 14 | 0x101 or 0x001 ... 0x106 | 100 / 150 / 75 / 75 / 100 / 180 |
| R (2-5) | 7 stand or walk / 8 fwd dash / 9 side dash / 10 back dash / 11 jump / 12 action 14 | 0x407/0x507, 0x408/0x508, 0x209..0x509, 0x40A/0x50A, 0x30B..0x50B, 0x50C | ROM 0x565ED0: 7 175−0.25v (80..140), 8 320−1.2v (100..260), 9 150−0.3v (60..90), 10 125−0.25v (50..100), 11 80..140, 12 60..120 |
| C (6) | 13 stand (action 1) / 14 fwd dash / 15 side / 16 back / 17 jump / 18 action 14 | 0x60D .. 0x612 | 20 |
| close / melee | action 2 close R (0x4D240, records 0x498F0.., sel 0), action 7 (0x4D520, 0x49980.., sel 0), action 4 close C (0x4BD80, 0x49810.. / 0x49880.., sel 2), action-14 C with +0x1DF bit 1 (0x4C910, 0x49B14 + 20·counter, sel 2) | 0x00A | 250 / 250 / 350 / 350 |

- These match the spawn-case table above (2/8/14 forward, 4/10/16 back, 3/9/15 side, 5/11/17 action 24, 6/12/18
  action 14). damage.md's 0x507 / 0x508 from the CPU Temjin are slot 5 kind 7 and kind 8; 0x101 is slot 1 kind 1.
- The machine is not in +0x48; it follows from the kind range (machine_*.md: Temjin 1-18, Viper2 19-36, Belgdor 37-60,
  Raiden 61-78, Dorkas 79-102, Fei-Yen 103-138, Apharmd 139-156, Bal-Bas-Bow 157-180, ids 8/9 181-198; from the
  docs, not re-measured) or directly from the attacker obj+0x74 → +0x64.
- **Unknown:** close L (action 3) hits (same routine and records as close R by code, no hit measured); the selectors of
  0x4D930 / 0x4DC80 / 0x4C230 / 0x4CC80; whether +0x44 / +0x46 tell kind-16 routines apart; 0xC5F40's effect; other
  machines' types. htXR (0x50C) and htXL (0x106) were seen in one run each.
