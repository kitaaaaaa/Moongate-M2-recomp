# Machine ids 8 and 9 (the two non-selectable opponents)

Verified by an independent check: 64 claims re-checked (runs m89v_selA, m89v_selB; params.py output identical to
params_all.txt; pseudoc of 0x28160, 0x19C30, 0x280B0, 0x3E200, 0x3F210, 0x3E360, 0x3B140, 0x33440, 0x25C50, 0x6F260,
0x44980, 0x44A30, 0x33110, 0x33170, 0xBFD50, 0xBD800, 0xBD820, 0x1D110, 0x1CD60, 0xE2D60, 0xE2C80, spawn routines,
AI compare sites); changed: weapon-name strings (R-WEAPON, not HAR-WEAPON; Temjin "BEAM RIFLE" is one string),
0x44980 step is +0.02 (not +0x02), the `% 30` sites in 0x3E360 are not taken of rng_next, 0x3E360 also calls an
action table 0x3E150 and KO sends three sounds, the "only one machine-9 robot" inference removed, 0x25C50 →
cpu_ai_frame condition, +0x448 "not used" qualified, 0x83744 preconditions, the selection check added, two names
marked rejected.

Code and ROM tables only, except the selection check below. Ids 8/9 cannot be selected as the player
(docs/sections/select.md), and stage indexes 5 and 9, where they are the 1P opponent, were not reached in any run.
So **no value of id 8 / 9 here is measured**. Each value comes from an instruction or table address given in the row.

Selection check (runs m89v_selA and m89v_selB, same script `1690-1900:in2=bf;1950-1952:in2=fe;2000-2002:in2=fe`,
the two logs are identical): IN2 right held for 210 frames (enough for more than 7 steps), the shot at f1950 writes
0x503A98 = **3** (RAIDEN, cursor 7) at pc 0xCE4FC; 0x503A9C = 0 at f2003; 0x503A00 = 10 at f2264. The cursor did
not go past 7, so id 8 / 9 was not reachable this way (agrees with select.md). The id comes from table 0xC9EB0
indexed by the cursor (0xCE4DC-0xCE4FC).

Scratch: work/scratch/m89/ (all.dis = disassembly of every discovered function, made by alldis.py with
tools/i960discover + tools/i960dis; params_all.txt = `tools/params.py work/prog.bin 0 700`; p_3f210.c, p_3e360.c,
p_248f8.c = pseudoc listings).

## Which name goes with which id

The code ties them. Every parameter block 0x19270[id] holds the machine's name as a NUL-terminated string at
**block + 0x6BC**:

| id | block | string at +0x6BC | address |
|---|---|---|---|
| 0..7 | 0x56E0 .. 0x15730 | TEMJIN, VIPER2, BELGDOR, RAIDEN, DORKAS, FEI-YEN, APHARMD, BAL-BAS-BOW (same order as the 0xD4AA0 names in notes.md) | block + 0x6BC |
| 8 | 0x16920 | **JAGUARANDI** | 0x16FDC |
| 9 | 0x17A30 | **ZIG-RAHT** (spelled this way in the block) | 0x180EC |

Code that reads it: 15 places load `0x19270[id·4]` and then `lda 0x6BC(g0)` and pass the result to 0xE4630 or
0xE4640 (0xE4630 → 0x1D110, which calls 0x1CD60 once for each byte up to the NUL). They are in 0xE47B0 (strings
"TODAY'S  BEST  PILOTS", 99'99"99), 0xE4A00, 0xE4B70, 0xE6320, 0xE66D0, 0xE69E0, 0xE6E00 and 0xE72A0. In 0xE47B0 the id
is the byte at record +3 (0xE48F8 `ldob 0x3(r5)[r7]`). In each case the id indexes the same table as the parameter
block that robot_init installs (obj+0x6C = 0x19270[id]). So id 8 = JAGUARANDI and id 9 = ZIG-RAHT / Z-GRADT. The
unreferenced tables agree on the order: 0x18170 (pointer [8] = 0x18150 "JAGUARANDI", [9] = 0x18160 "Z-GRADT") and
0x192A0 (16-byte names, [8] JAGUARANDI, [9] Z-GRADT). The 0xD4AA0 "VR." name table has only 8 entries; after
entry 7 come other strings ("GENERAL AERODYNE", ...).

The code (the +0x6BC string) spells id 9 "ZIG-RAHT", while the 0x18160 / 0x192A0 tables spell it "Z-GRADT". Which
spelling the screen shows was **not measured**.

Each block also has three 16-byte strings at block + 0x68C / + 0x69C / + 0x6AC, just before the name. Temjin:
"BEAM RIFLE", "BOMB", "SWORD" (0x5D6C..). Ids 8 and 9 both have "R-WEAPON", "L-WEAPON", "RL-WEAPON" (0x16FAC..,
0x180BC..). (The bytes 00 00 48 41 before them are the float 12.5 of +0x688, not part of the string.) Whether
any code reads these strings, and what they name, was **not checked**.

## Parameter blocks (tools/params.py, offsets as in notes.md; Temjin for comparison)

| quantity | param offset | Temjin (0) | id 8 | id 9 | source |
|---|---|---|---|---|---|
| block address | 0x19270[id] | 0x56E0 | 0x16920 | 0x17A30 | ROM table |
| anim/model pointers +0x000..+0x06C | | all set | all set except +0x030/+0x034/+0x068/+0x06C = 0 | only +0x010 (0x17630), +0x020/+0x02C (0x177D0), +0x048 (0x17700), +0x058/+0x064 (0x17900) set; +0x014 = 26, +0x04C = 26 (others 8) | params_all.txt |
| per-action code pointers +0x3A8..+0x3C4 | | 0x4B3B0 .. 0x4BB50 | +0x3A8 0x568C0, +0x3AC 0x56AD0, +0x3B0 0x56D00, +0x3B4 0x56E20, +0x3B8..+0x3C4 = 0 | all 0 | params_all.txt |
| code pointers +0x3C8..+0x430 | | all set except +0x408/+0x40C | +0x3C8 0x57270, +0x3CC 0x59AE0, +0x3D8 0x59560, rest 0 | all 0 | params_all.txt |
| +0x3E4/+0x3E8/+0x3EC (needed for ready bit 1, weapons.md) | | 0x4D240, 0x4D240, 0x4BD80 | 0, 0, 0 | 0, 0, 0 | params_all.txt |
| +0x434 (called from 0x33440 at 0x34870) | | 0x693A0 | **0x6F260** | 0 | params_all.txt |
| +0x438 (called at 0x34EF8) | | 0x69670 | 0 | 0 | params_all.txt |
| +0x43C (action 42, 0x33170) | | 0x430B0 | **0x44980** | 0 | params_all.txt; 0x3317C |
| +0x440 (action 41, 0x33110) | | 0x432A0 | **0x44A30** | 0 | params_all.txt; 0x3311C |
| +0x444 (gauge routine, 0x35978; also 0x3E134 in 0x3B140) | | 0x4B050 | 0x68E60 | 0x69180 | params_all.txt |
| +0x448 (initial obj+0xAC) | | 1.0 | 1.8 (robot_init writes 0.1 for id 8 instead; 0x283F4 is the only `0x448(` load in the discovered code, so no reader of id 8's value was found) | 1.0 | 0x283E4-0x283F8 |
| health +0x44C + i·4, i = 0..7 | | 1000,1000,850,1000,1100,900,950,850 | 3000 ×8 | 1600, 900, 1900, 2600, 1000, 1350, 1100, 1125 | params_all.txt |
| +0x46C, +0x470 (i = 8, 9) | | 1000, 1000 | 10000, 10000 | 10000, 10000 | params_all.txt |
| +0x474..+0x480 (meaning **unknown**) | | 12, 9, 30, 50 | 23, 19, 70, 100 | 23, 19, 70, 100 | params_all.txt |
| +0x488 / +0x48C sound codes (weapons.md) | | 0x1200 / 0x1228 | 0x1220 / 0x1220 | 0x1200 / 0x1228 | params_all.txt |
| hold counter +0x4A8..+0x508 | | 100, 96, 80, ... | 64, 64, 12, 64, ... | 32 everywhere, +0x508 = 16 | params_all.txt |
| turn rates +0x50C..+0x520 | | 1280, 400, 496, 2560, 416, 464 | 1152, 352, 384, 1408, 608, 640 | 1024, 352, 352, 1280, 608, 608 | params_all.txt |
| +0x524..+0x52C (**unknown**) | | 2560, 2560, 2048 | 2048, 1024, 2048 | 2048, 1024, 2048 | params_all.txt |
| walk start +0x530 / +0x534 / +0x538 | | 2.3 / 3.1 / 3.0 | 1.5 / 2.1 / 0.5 | 1.0 / 1.4 / 1.0 | params_all.txt |
| walk side / fwd / back +0x53C / +0x540 / +0x544 | | 1.78 / 2.9 / 1.7 | 1.9 / 2.8 / 0.7 | 1.9 / 2.0 / 1.9 | params_all.txt |
| +0x548 / +0x54C / +0x550 | | 1.6 / 1.95 / 1.6 | 1.7 / 1.5 / 0.7 | 0 / 0 / 0 | params_all.txt |
| speeds while shooting +0x554..+0x568 | | 1.5, 1.8, 1.3, 1.2, 0.95, 1.1 | 1.8, 2, 0.6, 1.8, 2, 0.6 | 1.75, 1.9, 1.7, 1.75, 1.9, 1.7 | params_all.txt |
| dash +0x56C / **+0x570** / +0x574 | | 3.5 / 3.2 / 2 | 2.2 / 3.5 / 2 | 2.2 / 2.2 / 3 | params_all.txt |
| +0x578..+0x5A4 | | (various) | 2.2, 3.5, 2, 2.2, 3.5, 2, 2.2, 3.5, 2, 2, 2, 2 | 2.2, 2.2, 3, ..., 2.2, 2.2, 3, 0.1, 0.1, 0.1 | params_all.txt |
| ready-bit range +0x5B0 / +0x5B4 / +0x5B8 | | 55 / 15 / 100 | 15 / 15 / 15 | 8 / 8 / 8 | params_all.txt |
| ready-bit angle +0x5BC..+0x5C0 (s16) | | 0x3000, 0x3000, 0x4000 | 0x2000, 0x2000, 0x2000 | 0x2000, 0x2000, 0x2000 | params_all.txt |
| +0x5C4..+0x5CC | | 250, 380, 350 | 520, 520, 520 | 200, 200, 200 | params_all.txt |
| weapon cost R / L / C +0x5D0..+0x5D8 | | 10 / 300 / 180 | 30 / 600 / 30 | 5 / 5 / 5 | params_all.txt |
| weapon max R / L / C +0x5DC..+0x5E4 | | 300 / 580 / 360 | 340 / 6000 / 60 | 200 / 240 / 150 | params_all.txt |
| +0x5E8..+0x608 | | 28, 32, 28, 28, 24, 32, 12, 12, 16 | 32 ×9 | 8 ×9 | params_all.txt |
| dash heat +0x60C / clamp +0x610 | | 30 / 120 | 160 / 160 | 160 / 160 | params_all.txt |
| jump vy +0x614 / +0x618 / +0x61C..+0x628 | | 1.8 / 3.8 / 1.8, 1.8, 1.8, 1.2 | 1.24 / 3.2 / 1.24 ×4 | 1.7 ×6 | params_all.txt |
| gravity +0x62C / +0x630..+0x638 | | 0.03 / 0.05, 0.05, 0.08 | 0.02 / 0.02 ×3 | 0.03 / 0.03, 0.03, 0 | params_all.txt |
| damage modifiers +0x63C / +0x640 (damage.md step 2) | | 10 / 80 | 10 / 80 | 100 / 100 | params_all.txt |
| +0x644 | | 64 | 50 | 16 | params_all.txt |
| reaction +0x648 / +0x64C / +0x650 / +0x654 | | 150 / 180 / 260 / 260 | 540 / 640 / 800 / 400 | 215 / 260 / 400 / 8000 | params_all.txt |
| +0x658 / +0x65C / +0x660 | | 15 / 5 / 70 | 10 / 10 / 80 | 10 / 10 / 80 | params_all.txt |
| +0x664 / +0x668 / +0x66C | | 24 / 32 / 16 | 24 / 32 / 16 | 16 / 28 / 16 | params_all.txt |
| +0x670 / +0x674 / +0x678 | | 1.2 / 1.6 / 2.4 | 1.3 / 2.3 / 0.1 | 0.6 / 1.6 / 0.1 | params_all.txt |
| +0x67C..+0x688 (→ obj+0x54..+0x60, robot_init 0x284C4) | | 25, 50, 0.7, 12.5 | 25, 80, 0.8, 12.5 | 25, 90, 1.0, 12.5 | params_all.txt |

Where these values are used for id 9 is open, because id 9 does not run 0x33440 (see below). For id 8 every reader
is the normal robot code.

## Health

The CPU opponent is set up by state 8 with g2 = 1, g3 = 0x503A9C and **g4 = 0x503A98 (the player's id)**
(0x19DF8-0x19E24, 0x19ECC-0x19EF8). robot_init then uses r6 = g4 as the health index
(0x28304/0x28324 `ld 0x44C(g4)[r6*4]`). So:

| | id 8 | id 9 | source |
|---|---|---|---|
| start health obj+0x1D0 = +0x1D8 | 0x503AC0 == 0: param[0x44C + player·4] = **3000** for every player id; == 1: 3000·2/5 = **1200**; any other value: **600** (0x258) | param[0x44C + player·4]: player TEMJIN 1600, VIPER2 900, BELGDOR 1900, RAIDEN 2600, DORKAS 1000, FEI-YEN 1350, APHARMD 1100, BAL-BAS-BOW 1125 (no 0x503AC0 rule) | 0x282E8-0x28330; params_all.txt |
| obj+0x1D4 | +0x1D0 / 100 | +0x1D0 / 100 | 0x28344-0x28350 |
| damage taken (damage.md step 3) | ×115/100 when 0x503AC0 == 1, ×130/100 when 2, ×150/100 when > 2 | no such rule | 0x34038-0x340BC |
| own hit handling | normal (0x33440) | its own code in 0x3E360: when obj+0x190 == 0 and obj+0x4A != 0: sound 0x1155, v = obj+0x4A (÷10 when 0x51ACB4 − 17 > 30 unsigned), capped at 600, obj+0x1D6 = v, +0x190 = 16, +0x4A = 0, +0x1D0 −= v (0x3EA34-0x3EB38); at +0x1D0 ≤ 0 and obj+2 ∉ {2,3}: obj+2 = 2, +0x1D0 = 0, action 6, +0x17A = +0x18C = 0, sounds 0x1157, 0x115A, 0x1155 (0x3EB44-0x3EB9C). That obj+0x4A is the incoming damage is **not shown** here | code |

0x503AC0 is +1 for each match lost at stage index 5 (the id-8 stage) with continue ON (0x1B658, stages.md), and is
reset to 0 by mode 3 (0x18FE0). The player's own health index is not needed here.

## obj+0xAC (matrix scale) for id 8

obj+0xAC is the argument of copro cmd 0x2A ("rows ×= s", geom.md), sent right after the position at 0x346E4-0x3470C
and 0x35494 (0x33440). robot_init sets it to **0.1** (0x3DCCCCCD) for id 8, and to param+0x448 for every other id
(1.0 for ids 0 and 9) (0x283E0-0x283F8). It is copied to the link block 0x5033B0 (0x28674).

- **0x6F260** (id 8's param+0x434, called every frame from 0x33440 at 0x34870): unless the action is 41 or 42,
  `obj+0xAC = min(obj+0xAC + 0.02, cap)` while it is below the cap. The cap depends on 0x503AC0: 0 → 1.85,
  1 → 1.35, 2..14 → 0.95, > 14 → 0.5 (0x6F288-0x6F308).
- **0x44980** (id 8's param+0x43C, action 42 = 0x33170): on the first frame (obj+0x17A == 0) it picks obj+0x17E =
  rng & 3. Each frame it sets 0x51AB08/0x51AB0C from the 8-byte table 0x44950[obj+0x17E] and 0x51AB10/12 =
  (old obj+0x17A) % s16 at (0x44954[obj+0x17E·8] + 4), then **obj+0xAC += 0.02** with no cap in this routine
  (0x449D4-0x44A18).
- **0x44A30** (id 8's param+0x440, action 41 = 0x33110): on the first frame it picks obj+0x17E = rng & 1 (table
  0x44970). Each frame **obj+0xAC −= 0.02**, and it is set to 0.2 when it falls below 0.2 (0x44A70-0x44B04).

Which events put id 8 into actions 41 / 42 was **not traced** (moves.md: action 41 is entered at health ≤ 0).

## Per-frame handler and machine-9 code

robot_init (0x28160) chooses the handler by the control kind g2:
- g2 = 0 or 1 with obj+0x64 == 9: handler **0x280B0** and a call to **0x3E200** (0x28200-0x28214,
  0x2824C-0x28260). With g2 = 1, 0x769C0 (cpu_ai_init) is called as well (0x28274).
- id 8 uses the normal handlers (0x27970 / 0x28000).

0x3E200 (machine-9 init): zeroes 0x51AB3C, 0x51AB40, 0x51AB50/54, 0x51AB84, 0x51AB88, 0x51ABB0/B4, 0x51ABDC,
0x51ABE0, 0x51AC08/0C, 0x51AC10, 0x51AC34, 0x51AC58, 0x51AC7C, 0x51ACA0, 0x51ACA4, 0x51ACAC, 0x51ACB0,
0x51ACB4, 0x51ACC0..0x51ACDC, 0x51ACE0, 0x51ACF8, 0x51AB20, obj+0x170, obj+0x172. It sets 0x51ACA8 = 0x51ACE4 = −1
and 0x51ACE8 = 0x2BFEA68 (colour side obj+0x68 != 0) or 0x2BFE744, with 0x51ACEC/F0/F4 = that + 0x54 / +0x240 /
+0x258 (0x3E200-0x3E358). These are fixed addresses, not fields of obj. (Whether more than one machine-9
robot can exist is **unknown**.)

0x280B0 (machine-9 handler): 0x248F8(obj), **0x3F210**(obj), copies 0x504DB0/0x504DAC → 0x503805/0x503804, obj+0x108,
+0x1D0, +0x1D2, +0x1D8, +0x8, +0xC, +0x10 and (float)obj+0x2E → 0x503806..0x50381C, then **0x3E360**(obj). It does
not call 0x37E10 or 0x33440 (compare 0x28000: 0x37E10, 0x33440, 0x24280).

0x3F210 (machine-9 entry sequence, then controls). It sets 0x51AB14 = obj+0x6C. c = 0x51AB20, counted from 0 by
0x3E200:
- c ≥ 0: calls 0x25BA8, then
  - c ≤ 119: obj+0xC (y) = 70.0, obj+0x10 (z) = (120 − c)·20 + 100 + 384, obj+0x34 = 0x4000; c += 1 (0x3F24C-0x3F314);
  - 120 ≤ c ≤ 199: y = 70.0, z = (200 − c)·4.8 + 100, obj+0x34 −= 0x80; c += 1 (0x3F2AC-0x3F314);
  - c ≥ 200 (c no longer counts): while obj+0x34 > 0: z = 100.0, y −= obj+0x150, obj+0x150 += 0.05, obj+0x34 −= 0x80.
    Then while y > 0: y −= obj+0x150, obj+0x150 += 0.05, obj+0x34 = 0. Then (y ≤ 0): 0x504BD8 = 32,
    0x504BDA = 0, sound 0x1152 and 0x1120, **c = −1**, y = 0 (0x3F320-0x3F40C);
  - obj+0x154 = 0.
- c < 0: calls 0x25C50 (the normal controls; with obj+0x30 == 1 and 0x503A00 not 12 or 20 it calls cpu_ai_frame
  0x73840 at 0x25CEC).
- Then (every frame) it counts down obj+0x1DB / +0x1DC and, from 0x3F450, runs its own action logic: obj+0x32 =
  2·obj+0x186, and it reads and writes obj+0x172 at 0x3F45C-0x3F7C0. That part is **not decoded**.

The x coordinate is not written during the sequence. obj+0x34's meaning is **unknown**.

0x3E360 (3756 bytes; per frame after 0x3F210): calls 0x39620, 0x39760, 0x399E0, 0x39B20, 0x39EE0, 0x3A048,
0x3A0C0, 0x3A480, 0x3B140 (12292 bytes; it calls param+0x444 at 0x3E134 and 0x8E970), 0x3E170, 0x3F900, 0x3FD50,
and rng_next 0xF5C98 twice (0x3E528, result & 0x7F == 0 → sound 0x1105; 0x3E608, result & 0x3F == 0 → sound 0x1106).
The `% 30` at 0x3E574, 0x3E650, 0x3E718, 0x3E7EC are taken of obj+0x18C shifted right (by 3, 4, 3, 2), and the one at
0x3E96C of 0x5024E8 >> 6; **none of them is of an rng_next result**. For obj+0x172 in 0..7 it calls the handler
table **0x3E150**[obj+0x172] (0x3EBE0-0x3EBEC): 0x38B80, 0x38F70, 0x390C0, 0x39220, 0x392F0, 0x39520, 0x3A5B0,
0x3A540 (not decoded). It writes copro FIFO 0x884000, adds to vx/vz obj+0x1C8/+0x1CC (0x3EAD4-0x3EB20, with
param+0x670), and does the hit/KO code above. The functions 0x39620..0x3E170 listed above have no caller other than
0x3E360 / 0x3B140 in funcs_raw.tsv (0x3F900 is shared with 0x33440 and others). Their behaviour is **not decoded**.

## Weapons (spawn tables, 24 bytes per id, weapons.md)

| channel | table | id 8 routines (default, a31 dir0, a31 other, a31 dir1, a24, a14) | id 8 kinds | id 9 |
|---|---|---|---|---|
| L | 0xBD8A0 | 0xB8A90, 0xB8CD0, 0xB8E30, 0xB8F90, 0xB90F0, 0xB9250 | 0xB5..0xBA (181..186), flags 8, n = 4 slots; each routine first requires 0xBFD50(base, 4) == 0 (no L slot in use); 0xB8CD0..0xB9250 fill 4 slots (init 0x9EC80 / 0x9EC80 / 0x9EC80 / 0x9EE80 / 0x9EA80, g3 = 3) | **same six routines as id 8** (0xBD8A0 + 9·24) |
| R | 0xBD990 | 0xB93B0, 0xB9410, 0xB9470, 0xB94D0, 0xB9530, 0xB9590 | 0xBB..0xC0 (187..192), flags 8, n = 6 slots at base +0x80; init 0x9EA80, 0x9EC80 ×3, 0x9EE80, 0x9EA80 (g3 = 2) | all 0xBD800 |
| C | 0xBDA80 | 0xB95F0, 0xB9AA0, 0xB9F60, 0xBA420, 0xBA8E0, 0xBAD90 | 0xC1..0xC6 (193..198), n = 10 slots at base +0x140; each first requires 0xBFD50(base, 10) == 0 | all 0xBD820 |

- 0xBD800 and 0xBD820 do nothing: they only return (`lda ret,g14; bx (g14)`, 0xBD800-0xBD810,
  0xBD820-0xBD830). So the R and C spawn routines are empty for id 9.
- 0xBFD50(base, n) returns how many of the n slots have a non-zero kind byte (0xBFD50-0xBFDA4).
- Kind handler table 0xBDB70 (8 bytes: move handler, second handler): kinds 181-186 → 0xB7DD0 / 0xB8520;
  187-192 → 0xA47B0 / 0xA6960; 193-198 → 0xA67C0 / 0xA70A0. None of these handlers were read.
- The fire_weapon_* routines are called from 0x33440 (weapons.md), which id 9's handler does not run. Whether id 9
  ever uses the L table is **unknown**. Its own code path is 0x3E360 / 0x3B140.
- When **the opponent** (r9 = obj+0x74, the only write to r9 in 0x33440, at 0x3344C) is id 8 or 9, 0x33440 clears
  bit 1 of this robot's three ready flags obj+0x1DD/+0x1DE/+0x1DF every frame (0x3597C-0x359B0). This answers the
  open "which object r9 holds" in weapons.md.

## Other places that test id 8 or 9

Found by scanning every compare with 8 or 9 whose register was last loaded from obj+0x64, 0x503A98 or 0x503A9C in
the same function (search script in the scratch folder; compares on registers loaded further away were not found
by it).

| address | test | effect | source |
|---|---|---|---|
| 0x19E34, 0x19F08 (state 8, 0x19C30) | 0x503A9C == 8 | after the opponent's robot_init, calls 0xE2D60 again for colour slots 5/7 (or 1/3) with **the player's** id·4 + 2/3 (or + 0/1). These are the slots robot_init had just filled with id 8's entries, so the id-8 opponent ends up with the player's entries | 0x19E40-0x19E6C, 0x19F14-0x19F3C |
| 0x282EC, 0x283E4 | obj+0x64 == 8 | health rule, obj+0xAC = 0.1 (above) | robot_init |
| 0x28204, 0x28250 | obj+0x64 == 9 | handler 0x280B0 + 0x3E200 (above) | robot_init |
| 0x3403C | obj+0x64 == 8 | damage ×115/130/150 % by 0x503AC0 | 0x33440 |
| 0x35980, 0x35988 | opponent id 8 or 9 | ready flags bit 1 cleared | 0x33440 |
| 0x738BC | obj+0x64 == 9 | skips the call 0x84F00 (made only when 0x5039F4 == 4 and 0x503A00 == 10) | cpu_ai_frame 0x73840 |
| 0x73904 | obj+0x64 == 9 | skips the block 0x73908-0x73A1C (0x85CB0 when 0x5039F4 == 4, 0x503A00 == 10, 0x504E42 == 0; ...) | 0x73840 |
| 0x7773C | obj+0x64 == 9 | 0x77730 returns at once | 0x77730 |
| 0x74C7C/84, 0x74CDC/E4 | id 8 or 9 | skips the stick-code writes 0x0400 / 0x0004 to 0x1C(r6) | cpu_ai_sticks 0x74200 |
| 0x74D58, 0x74D74, 0x74D98, 0x74DB4 | id 3 or 8 | different stick-code cases (0x101, 0, 0x303, 0x505) | 0x74200 |
| 0x74DF4 | id ≤ 9 | switch 0x74E08[id]: id 8 → 0x74E88 (same as id 6), id 9 → 0x74E98 (same as ids 0, 4, 7) | 0x74200 |
| 0x77EC8, 0x77F24 | id 8 | extra cases (0x504DC0 > 120 with action 18; 0x504D60 < 100.0 ...) | 0x77730 |
| 0x79274, 0x7B018 | id 8 | calls 0x793C0 instead of the rest (0x7B010 also sets 0x504D80 = 11) | 0x79270, 0x7B010 |
| 0x79C90, 0x7A9A0, 0x7DF74, 0x82AD0, 0x82C74 | id ≤ 9 | per-id switches 0x79CAC, 0x7A9BC, 0x7DF88, 0x82AE4, 0x82C90 (ids 8 and 9 have their own entries: 0x7A1D8/0x7A1E8, 0x7AE34/0x7AE44, 0x7E234/0x7E290, 0x82B6C/0x82B78, 0x83164/0x831F0) | jump tables |
| 0x7A630/0x7A678, 0x7A7A8/0x7A7F0 | id 8 / id 9 | 0x504D98 = 3, 0x504DB8 = 20, 0x504D84 = 1 when 0x504DC8 == 1 or 0x504D68 is outside 2..7 (id 8) / 3..6 (id 9) (0x7A630-0x7A6B4) | 0x7A540, 0x7A6C0 |
| 0x7D9A0/0x7D9A8, 0x7ED04-0x7ED6C | id 8 or 9 | extra cases (0x7D880: D98 = 2, D80 = 30; 0x7E8F0: call 0x82240) | 0x7D880, 0x7E8F0 |
| 0x7F8B4 | id 8 | 0x504D9C = 3, 0x504DA0 = 100, 0x504D94 = 0x733B0[0x504D68], call 0x79C80 | 0x7F640 |
| 0x80238, 0x8179C, 0x81908 | id 8 | skips a block | 0x80100, 0x81400 |
| 0x809D8 | id 8 | 0x504D94 = 0x504D98 = 1 | 0x808D0 |
| 0x83744 | id > 8 (9) | only reached when the tests at 0x83730 (== 4) and 0x8373C (0x504DBC > 6) pass; then id 9 skips 0x839E0, ids ≤ 8 call 0x839E0 (switch 0x83A04, 9 entries; id 8 → 0x83BB4) | cpu_ai_next_tactic 0x83710 |
| 0x8394C | id 8 | finished D80 32: D98 = 3, D80 = 20 (cpuai.md) | 0x83710 |

The CPU-AI rows (0x73840-0x83A04) are listed with addresses only. What they do as behaviour belongs to
docs/sections/cpuai.md and is **not decoded** here.

## 0xE2D60 (colour slots)

0xE2D60(slot, k) = 0xE2C80(slot, 0x142E94[k]). It copies 64 byte-triples through the u16 table 0x5775B0 to
0x1810000 + slot·0x200, 0x1814000 + slot·0x200 and 0x1818000 + slot·0x200 (each value also at +0x100)
(0xE2C80-0xE2D14). robot_init calls it with k = id·4 + (0,1) for slots 1/3, or id·4 + (2,3) for slots 5/7 when
the colour side g5 != 0 (0x28360-0x2839C). Table 0x142E94: k = 32..35 (id 8) → 0x2FB5590, 0x2FB5650, 0x2FB5590,
0x2FB5650. k = 36..39 (id 9) → 0x2FB5890, 0x2FB5950, 0x2FB5890, 0x2FB5950 (both colour sides use the same data for
ids 8 and 9). That the targets are palette RAM is **not established** here.

## Names

| address | name | purpose | source |
|---|---|---|---|
| 0x3E200 | m9_init | machine-9 init: clears the 0x51AB20.. globals, 0x51ACE8 data pointer by colour side | code |
| 0x3F210 | m9_entry_control | machine 9: entry sequence by counter 0x51AB20 (y 70 → falls, z → 100), then 0x25C50 controls and own action logic | code |
| 0x3E360 | m9_update | machine 9 per-frame logic after 0x3F210 (own hit/KO, own action table 0x3E150, 0x3B140; rng only gates sounds 0x1105/0x1106) | code |
| 0x6F260 | m8_scale_grow | id 8 param+0x434: obj+0xAC += 0.02 up to a cap chosen by 0x503AC0 | code |
| 0x44980 | m8_act42_cb | id 8 param+0x43C (action 42): random entry of 0x44950, obj+0xAC += 0.02 | code |
| 0x44A30 | m8_act41_cb | id 8 param+0x440 (action 41): random entry of 0x44970, obj+0xAC −= 0.02, floor 0.2 | code |
| 0x33170 | act42 | action 42: calls param+0x43C | code; table 0x33190 entry 42 |
| 0xBFD50 | proj_count_used | number of slots with a non-zero kind among n | code |
| 0xBD800 | spawn_none_r | empty spawn routine (id 9 R table) | code |
| 0xBD820 | spawn_none_c | empty spawn routine (id 9 C table) | code |
| 0x1D110 | put_string | calls 0x1CD60 for each byte of a NUL-terminated string | code |
| 0xE2D60 | colour_slot_load (**rejected by the verifier**: that the slots hold colours is not established) | 0xE2C80(slot, 0x142E94[k]) | code |
| 0xE2C80 | rgb64_copy (**rejected by the verifier**: that the triples are R/G/B is not established) | 64 byte-triples via 0x5775B0 → 0x1810000/0x1814000/0x1818000 + slot·0x200 | code |

## Open

- Which spelling of id 9's name is shown on screen (ZIG-RAHT from the block, or Z-GRADT from the tables).
- What 0x3E360 / 0x3B140 / 0x39620..0x3E170 do (id 9's whole fight logic), and what 0x68E60 / 0x69180 (+0x444) do.
- What the id-8 kind handlers (0xB7DD0, 0xA47B0, 0xA67C0, ...) do.
- What triggers actions 41 / 42 for id 8.
- All values here are from code. Stage indexes 5 and 9 were never reached in a run.
