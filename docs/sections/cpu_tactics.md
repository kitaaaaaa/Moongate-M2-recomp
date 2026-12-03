# CPU tactic routines (tactic table 0x78AAC, choosers, reaction checks)

Verified by an independent check: 118 claims re-checked (ROM tables 0x72C80/0x72FA0/0x84ED0/0x78AAC and the 22
movement/tactic tables; xref reader lists of all P values; pseudo-C of 0x82B90, 0x82A90, 0x83D40, 0x82C70, 0x83280,
0x83430, 0x839E0, 0x83710, 0x84E78, 0x790F8, 0x78FC8-0x790B8, 0x79C80 (Temjin), 0x7A990 (Temjin, machine 4), 0x7D3E0
(start), 0x82240, 0x808D0, 0x81D00/0x81D50 (Temjin), 0x7E8F0 (0x82240 path), 0x7DE20 (gate), 0x84F00, 0x84F60 (ring),
0x85CB0 (constants), 0x86520, 0x86730, 0x87268, 0x87590, 0x73840 (call order and check gates), tactics 8, 13, 18, 19,
22, 29, 33, 34, 42; every measured count/sequence re-measured in new runs tacv1 = tacv2 and tacvs1 = tacvs2, whose logs
are identical to tac1/tac2 and tacs1/tacs2 apart from the link-name line); changed: call order at the period end
(0x75A90 runs before 0x83710, not after), the 0x7E8F0 → 0x82240 conditions, the 0x7DE20 gate (three DA0 ranges
missing), 0x83430's caller condition, the 0x84F60 record +6 field, the D78 reader note, "sidestep" wording; names
0x82240 cpu_ai_sidestep and 0x7D3E0 cpu_ai_circle_target rejected (interpretations not shown by code or runs). Tactic
rows not listed above were not re-checked.

Continues docs/sections/cpuai.md (AI block 0x504D60.., periods, phases, movement pattern 0x504D94 → sticks, weapon
pattern 0x504D98 → buttons). Abbreviations as there: D60 = f32 0x504D60 (distance CPU ↔ opponent), D64/D68 =
bearing of the opponent relative to the CPU yaw and its sector (0x74138, 0..9), D6C/D70 = the same seen from the
opponent, D80 = tactic, D84 = "tactic finished" flag, D94 = movement pattern, D98 = weapon pattern, D9C = check
level (below), DA4/DA8 = button / check enables, DB4/DB8 = period counter / length, DBC = K (difficulty × match),
DC0 = "aggression" (label only), DC8 = 1 if CPU obj+0xA0 != 0, E20/E24 = index of the 0x505060 entry nearest the
CPU / the opponent (−1 = none), E28/E2C = their flags, E30 = flag word of 0x77580 (bit 1 = CPU +0x1DD bit 0, bit 2 =
+0x1DF bit 0, bit 3 = +0x1DE bit 1, bit 4 = +0x1DD bit 1, bit 5 = +0x1DF bit 1), E50 = slot-scan flags (0x78870).
"Pnn" below = the s16 per-machine value at **0x504DD4 + 2·nn** (copied from 0x72C80 + CPU machine × 72, table
below). "sector(a)" = 0x74138 of the s16 angle a. "cmd 10/29/30/62" = copro commands (cmd 10 = atan2 angle, 29 =
sin·s, 30 = cos·s, 62 = distance of (x1, x2, z1, z2), notes "Copro"). "rng" = 0xF5C98. "Entry e" = the 0x505060 entry
e: (x, z, r) = three s16 (meaning of r **unknown**; cpuai.md). The CPU object is g0 (0x5040D0 in the runs), the
opponent its +0x74. obj+0x8/+0x10 and obj+0x14/+0x1C are both read as x/z by this code (which of the two pairs is
the position in the notes' sense is as in notes "Robot object fields").

Sources: pseudo-C from tools/pseudoc.py (dumps in work/scratch/tac/f_*.c, compacted c_*.txt), ROM tables read from
work/prog.bin, and four two-board runs (all with tools/run2.sh, coin f1600, start f1700, CPU = stage-1 Temjin
(machine 0), player machine 0, difficulty NORMAL, K = 3):

| run | script | logged | result |
|---|---|---|---|
| **tac1**, **tac2** | none (idle player) | M2_WW 0x504D78-0x504DBC, M2_CALLS, f2390-6720 | the two logs are identical apart from the link-name line (diff of the whole file) |
| **tacs1**, **tacs2** | player right shot (IN2 = fe) for 6 frames every 40 frames from f2420 to f6680 | M2_WW 0x504D78-0x504DBC, 0x509B20-0x509B38, 0x504E48-0x504E4C, f2390-6720 | identical apart from the link-name line |
| tacv1, tacv2 / tacvs1, tacvs2 (verifier; work/scratch/tacv/runs.sh, runs_shot.sh) | as tac / tacs | as tac / tacs | identical to tac1 / tacs1 apart from the link-name line |

Scripts: work/scratch/tac/runs.sh, runs_shot.sh; analysis: tacstat.py, calls.py; write logs tac1_W.txt, tacs1_W.txt.

## Per-machine values 0x72C80 (P00..P35) and who reads them

Rows (CPU machine 0..9) read from ROM (36 s16 each); only the indices that the code reads are listed. Readers from
tools/xref.py of 0x504DD4 + 2·nn (plus the ldq/ldl loads named in the routines below).

| P | addr | T(0) | V2(1) | Bel(2) | Rai(3) | Dor(4) | Fei(5) | Aph(6) | BBB(7) | 8 | 9 | read by |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 01 | 0x504DD6 | 200 | 200 | 200 | 150 | 250 | 200 | 100 | 150 | 150 | 150 | 0x79270, 0x79300, 0x793C0, 0x82C70, 0x840E0, 0x848F0 |
| 02 | 0x504DD8 | 300 | 300 | 350 | 300 | 300 | 300 | 150 | 300 | 300 | 300 | 0x79370, 0x7D790, 0x82C70, 0x84B80 |
| 06 | 0x504DE0 | 3 | 2 | 3 | 3 | 2 | 3 | 3 | 3 | 3 | 3 | 0x75E30 (×5 limit, cpuai.md) |
| 08 | 0x504DE4 | 25984 | 25984 | 24576 | 24576 | 24576 | 25984 | 25984 | 20480 | 25984 | 24576 | 0x7E8F0, 0x7EFC0, 0x80B70 |
| 10 | 0x504DE8 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 0x80100 |
| 12 | 0x504DEC | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 0x80100, 0x808D0, 0x81400 |
| 16 | 0x504DF4 | 90 | 100 | 100 | 100 | 95 | 90 | 90 | 100 | 100 | 100 | 0x7EFC0, 0x7F640 |
| 17 | 0x504DF6 | 90 | 100 | 100 | 100 | 95 | 90 | 90 | 100 | 100 | 100 | 0x80B70 |
| 18 | 0x504DF8 | 25 | 15 | 15 | 15 | 15 | 15 | 160 | 15 | 15 | 15 | 0x77730, 0x794C0, 0x79660, 0x7B010, 0x7D790, 0x7DE20, 0x81340, 0x82C70, 0x83430, 0x83D40, 0x84220, 0x84480, 0x846F0, 0x84CE0 |
| 19 | 0x504DFA | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 0x7A470 |
| 20 | 0x504DFC | 300 | 300 | 300 | 300 | 300 | 300 | 300 | 300 | 300 | 300 | 0x7A260, 0x7A350 |
| 24 | 0x504E04 | 30 | 30 | 30 | 30 | 30 | 30 | 30 | 30 | 30 | 30 | 0x7A840, 0x7A8F0 |
| 25 | 0x504E06 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 0x7A840, 0x7A8F0, 0x80100, 0x81400 |
| 28 | 0x504E0C | 75 | 200 | 250 | 220 | 400 | 160 | 150 | 60 | 220 | 160 | 0x79A00, 0x7A990, 0x7C4D0, 0x7D7F0, 0x7DAE0, 0x7DC10, 0x82C70, 0x84480 |
| 29 | 0x504E0E | 250 | 300 | 100 | 50 | 130 | 100 | 150 | 50 | 50 | 50 | 0x7A540, 0x7A6C0, 0x7D880, 0x7DA40 |
| 30 | 0x504E10 | 800 | 800 | 800 | 800 | 800 | 800 | 800 | 800 | 800 | 800 | 0x7A540, 0x7A6C0 |

Every use of these values below is as a distance threshold against D60 (or a radius), except P06 (counter limit),
P08 (read in the reaction code, compared with an angle value: **not decoded**) and P16/P17 (reaction code, **not
decoded**). What the designers meant by each is **unknown**.

## Per-opponent table 0x72FA0 (0x504E34..0x504E41) and weapon classes

0x769C0 copies 14 bytes from 0x72FA0 + (opponent machine & 7) × 14 (0x76CF0-0x76D5C; mode 4). Their readers fix the
layout:

| bytes | read by | use |
|---|---|---|
| +0..+3 (0x504E34..37) | 0x81400 (loop 0x81478-0x8165C) | up to four u8 "kind block starts" b: a slot kind k counts when b ≤ k ≤ b+5 (b = 0 skipped) |
| +4..+5 (0x504E38..39) | 0x80100 (0x80150-0x80204), 0x7DE20 (0x7DE84) | the same, two blocks |
| +6..+7 (0x504E3A..3B) | 0x7E8F0 (0x7E938-0x7EA78), 0x7DE20 (0x7DE34) | the same, two blocks |
| +8, +0xA, +0xC (0x504E3C/3E/40) | 0x7F640 (0x7F704-0x7F790) | three s16, compared in 0x7F640 (**not decoded**) |

Rows (bytes): 0 [13,0,0,0, 1,0, 7,0, 50,60,50], 1 [31,19,0,0, 0,0, 25,0, 60,60,60], 2 [49,55,0,0, 37,0, 43,0,
80,80,60], 3 [73,0,0,0, 61,0, 67,0, 90,100,60], 4 [79,0,0,0, 91,97, 85,0, 60,60,60], 5 [103,109,127,133, 0,0,
115,121, 100,100,100], 6 [151,0,0,0, 139,0, 145,0, 60,60,60], 7 [157,169,175,0, 0,0, 163,0, 60,60,60] (rows 8/9 are
not reachable through "& 7"). So the "misaligned" values noted in cpuai.md are u8 fields, not s16.

The kind numbers come in blocks of 6 (Temjin: L kinds 1-6, R 7-12, C 13-18, docs/sections/weapons.md). For Temjin as
the opponent the blocks are C 13 → 0x81400, L 1 → 0x80100, R 7 → 0x7E8F0.

**Damage classes (0x86520, every frame from 0x84F00).** The CPU's incoming hit record (CPU obj+0x48 = slot<<8 |
kind, +0x4A = damage, docs/sections/damage.md) is added to one of six accumulators: d = +0x4A (0 while +0x190 != 0;
× (param+0x63C / 100) in CPU action 11, × (param+0x640 / 100) in action 14), added as d / (1 + 0x503A78), each clamped
to 10000:

| accumulator | when | read by (gate > 499) |
|---|---|---|
| 0x509B20 | +0x48 == 10 (the 0xDFCB0 hit path of damage.md, or a slot-0 kind-10 hit) | 0x808D0 (thresholds 700, 1500, 2500), 0x74200 |
| 0x509B24 + 4·(c − 1) | c = **0x87268**(kind = +0x48 & 0xFF), c = 1..5 | c = 1 0x81400, 2 0x80100, 3 0x81D00, 4 0x7F640, 5 0x7E8F0 |

0x87268(k): j = (k − 1) % 6; j = 1, 2, 3 → 4; j = 4 → 3; j = 0 or 5 → u8 table **0x84ED0**[(k − j + 5)/6] (bytes 6 2
5 1 1 5 1 2 5 1 1 2 5 1 1 5 2 2 1 1 5 5 1 1 2 5 1 1 5 1 1 1 5 1 5 1 2 2 1 0; index 0 (k = 0) gives 6, which no
accumulator takes). With the Temjin kind list of weapons.md: j = 1..3 are the action-31 (dash) variants, j = 4 the
action-24 variant, j = 0 default, j = 5 action 14. So for a Temjin attacker: L kinds 1/6 → class 2, R 7/12 → 5,
C 13/18 → 1, dash shots → 4, action-24 shots → 3. Every 256 frames (0x5024E8 & 0xFF == 0) **0x86730** weights them
into six values, index 0 B20, 1 B24·5/3, 2 B28·2, 3 B30·5/4, 4 B2C·5/3, 5 B34·5/3 (integer; note index 3 is class 4
and index 4 is class 3), and sets 0x504E48 = the index of the largest when (largest − third largest) > 499, else 6
(0x86730-0x86828).

Measured (tacs1 = tacs2): the player's right shot hit the CPU at f2451, 2491, 2671, 2716; 0x509B34 = 140, 280, 420,
560 (written at 0x86714); 0x504E48 = 6 at f2606 (0x86814), 5 from f2862 on (0x86820). In tac1/tac2 (idle player)
all six accumulators were still 0 in the f6720 dump and 0x504E48 = 6.

## Choosing the tactic

Order at each period end (call counts from tac1 = tacv1, f2390-6720): when DB4 < 0 (0x738C8), 0x73840 clears D94
and D98, then calls **0x75A90 first (0x738E8, 482 calls) and 0x83710 after it (0x738F0, 482)**. 0x75A90 runs the
phase and the tactic routine (0x78A90, 211 calls) and, on the D8C count, 0x82C70 (15) and 0x83280 (11); then 0x83710
→ 0x82B90 → (0x839E0 or, in phase 5, 0x82A90) → switch on the finished tactic when D84 == 1.

### 0x82B90 (phase select, D78/D7C)

Reads D78, D7C (ldl 0x504D78) and DC0, DC4, DC8, DCC (ldq 0x504DC0); writes both with stl at 0x82C60:
- D7C == 6 and D60 < 60.0: D78 = 2 (3 if DC8 == 1).
- else D7C is 3, 5 or 6: DC8 == 1 → D78 = 3 (and D7C 3 → 4); DCC == 1 and D7C 5/6 → D78 = 2; D7C 5/6 and old D78
  != 1 → D78 = 1, D7C = 6 if DC0 > 149 else 0, D88 = 0 (0x82C40); otherwise D78 = 1.
- other D7C: D78 = 0. Finally DC8 == 1 → D78 = 3.
D78 has no other direct reference than 0x82B90 itself (xref: 0x76BE0 init, 0x82B90); the whole AI block
0x504D60..+0xF4 is also copied by mem_copy in 0x78A10/0x78A50.

### 0x83710 additions

- t = 0x503A14 ≤ 59, mode 4, K > 6, CPU machine ≤ 8 → **0x839E0** (opening move, below). Not reached in the runs
  (K = 3).
- else D7C == 5 → **0x82A90**. The finished-tactic switch (table in cpuai.md) also calls 0x82A90 for 5, 7 and for 6,
  8, 9, 10 when 0x504E1C != 0. Measured tac1: 0x82A90 from 0x83764 18×, from 0x83888 31×.

### 0x82A90 (chooser dispatch)

Mode 4, state 10 and E42 == 0 → 0x859C0 first (part of the recorder, below). Then (E42 == 0) switch on the CPU
machine (table 0x82AE4): 0 **0x83D40**, 1 0x83F40, 2 0x840E0, 3 0x84220, 4 0x84480, 5 0x846F0, 6 0x848F0, 7
0x84B80, 8 0x84CE0, 9 0x84E78. Only 0x83D40 and 0x84E78 were decoded; 0x84CE0 reads D60, D7C, DC0, P18, E30 and
writes D80, D8C, D90, D98, 0x504E1C (rw scan only).

### 0x83D40 (Temjin chooser)

1. DC0 ≤ 149 and opponent action 19 or 20 → D98 = 0, return (0x83D58-0x83D74).
2. 0x504E1C = 1.
3. D7C == 5: D60 < P18 → D80 = 0x83430(CPU machine); else D60 < 200.0 → **18**; else r = rng % 10: r > 3 → **33**; else
   (E28 == 1 and E20 == E24) → **27**, else **19** (0x83D94-0x83E3C). D8C/D90 unchanged.
4. other D7C: r = rng % 17; D60 < P18 → 0x83430(machine); D60 < 200.0 → 18; r ≥ 14: DC0 > 120 → 0x83430(machine), else r even
   → 33, odd → **34**; r ≤ 13: r % 6 > 3 and E30 bit 1 → (27 if E28 == 1 and E20 == E24, else 19); otherwise 33.
   Then D8C = 0, D90 = 15 (0x83E40-0x83F28).

### 0x82C70 (per-machine choice on the D8C count; called from 0x75DB0)

Switch on the CPU machine (table 0x82C90). "close" = D60 < P18 → D80 = 0x83430(machine) (0x8321C).

| machine | rule (D80 written) |
|---|---|
| 0 Temjin (0x82CB8) | close; D60 < 200.0 → 18; rng % 10 > 3 → 33, else 19 |
| 1 (0x82CFC) | close; rng % 4: 0 → call 0x7A990 (D80 unchanged), 1 → 28, 2 → 26, 3 → 21 |
| 2 (0x82D50) | close; P01 − 20 < D60 → 32; else 38 (the 33 branch at 0x82DA8 cannot be reached) |
| 3 (0x82DBC) | close; D60 < 250.0 → 18; E28 == 1 and rng % 10 > 3 → 42; else rng % 5: 35, 19, 36, 40, 42 |
| 4 (0x82E78) | close; E28 == 1 and rng % 10 > 3 → 27; r = rng % 10: r ≤ 3 and D60 < P28 → 27 (E28 == 1 and E20 == E24) else 19; r > 6 → 28 (E28 == 1) else 37; r 2..6 → 27/19 as before; r 0..1 → 21 |
| 5 (0x82F60) | close; D60 < 200.0 → 18; rng % 5: 0, 1 → call 0x7A990; 2 → 28; 3 → 26; 4 → 21 |
| 6 (0x82FFC) | P01 − 20 > D60 → 0x83430(6); D60 < 200.0 → 18; r = rng % 10: r > 7 → 25; r ≤ 2 → 33; else 27 (E28 == 1 and E20 == E24) or rng % 3: 0, 1 → 40, 2 → 19 |
| 7 (0x830E8) | close; E30 bit 1 → 26 (E28 == 1) or 37; else D60 > P02 and E30 bit 2 → 39; else 33 |
| 8 (0x83164) | r = rng % 8; close; r > 4 and E30 bit 2 → 32; r > 0 and E30 bit 1 → 37; else 33 |
| 9 (0x831F0) | 43 |
| other (0x83200) | close; rng % 3: 0 → 20, 1 → 19, 2 → 33 |

### 0x83430(m) (returns the new D80 in g0)

Callers (xref, 19 call sites): mostly after a D60 < P18 test (0x82C70 machine 6: P01 − 20 > D60 instead); 0x83D40
also calls it when rng % 17 ≥ 14 and DC0 > 120, with no distance test (0x83E88-0x83EA0).

Per machine (table 0x83448): 0: rng % 3 ≤ 1 → 13 + rng % 3 (13, 14 or 15), else rng % 10 ≤ 2 → 30, else 29;
1-4: rng % 10 ≤ 4 → 30 else 29; 5: rng % 10 ≤ 1 → 29 else 30; 6: D60 ≥ 15.0 → 13, else as machine 0 but the first
case is always 13; 7: rng % 10 ≤ 5 → 30 else 29; 8: 30; 9 and above: 29.
Then, with the **old** D80: if (old 29 and E30 bit 3 and DC8 == 1) or (old 30, E30 bit 4, DC8 == 1) or (old 13-15 or
31, E30 bit 5, DC8 == 1) or (old 13-15, DC8 == 1 and (D60 < 120.0 or (m == 6 and D60 < P18))): D98 = 6 (old 13-15),
17 (old 30), 18 (old 31) or 16 (others), DB4 = −1, DB8 = 20 (0x83640-0x836D4). Machine 3 with E30 bit 2 and E30 & 0x18
→ D98 = 6, DB8 = 20. Not called in tac1/tac2 (no CPU–player distance below P18 = 25 at a choice).

### 0x83280 (after 0x82C70 when D60 < 200.0 and D80 is not 13, 14, 15, 21, 29, 30, 31, 36, 43)

ldq 0x504DA0 (DA0, DA4, DA8, DAC):
- DA4 == 0 and DA8 == 0 → D80 = 8.
- DA4 == 0 and DA8 == 1 → D80 = 4 (D70 ≤ 4) or 3.
- CPU machine 1 or 5 with E20 != −1: cmd 62 distance CPU ↔ entry E20 < 100.0 → call 0x7A990; return either way.
- otherwise D60 < 100.0 → D94 = 0x733E0[D68]; else D94 = 0x733B0[sector(D64 − 0x4000)] (D70 ≤ 4) or [sector(D64 +
  0x4000)]; DB8 = 30; call 0x79C80.

### 0x839E0 (opening move: fight frame ≤ 59, K > 6; not reached with K = 3)

A random value s per CPU machine (table 0x83A04; r = rng): 0 s = r % 4; 1 s = r % 4 + 4 (7 when the opponent is
machine 3); 2 s = r % 5, 4 → 5 or 2 (opponent 3); 3 s = r % 7 with 4/6 → 6, and 2 when the opponent is 0, 1, 5 or 6;
4 s = r % 6 with 4 → 3 (opponent 3), 5 → 6 or 2 (opponent 3); 5 s = r % 8 with >3 → 3 (opponent 3), 6 → 4; 6 s = r %
8 with 4 → 2 (opponent 3), 5 → 3 (opponent 3), 7 → 6; 7 s = r % 5, 4 → 2 (opponent 3); 8 s = r % 7. Then (table
0x83BEC): s 0/1/2/3 → D94 = 5/6/2/3, 0x79C80, DB8 = 30; 4 → D98 = 1, D94 = 0, DB8 = 10; 5/6 → D98 = 2/3, D94 = 0,
DB8 = 20; 7 → D94 = 7, 0x7A990, DB8 = 30; other → D98 = 1, DB8 = 10, D94 = 0. CPU machine 3 with D98 == 9 → 12 (no
path above writes 9). Finally an opponent of machine 0 forces D98 = 1, DB8 = 10, D94 = 0 (0x83D10-0x83D30).

### 0x84E78 (machine 9 chooser)

0x504E1C = 1, D80 = 43, D90 = 15, D8C = 0, D9C = 7.

## Tactic routines (table 0x78AAC)

Common sub-routines: **0x78FF8** D94 = 0x732C0[D68], DB8 = 5; **0x79038** D94 = 0x73380[D68], DB8 = 10; **0x79078**
D94 = 0x735C0[D68], DB8 = 10; **0x790B8** D94 = 0x73620[D68], DB8 = 10; **0x790F8(m)** sets D84 = 1 when E30 & mask:
mask bit 1 for machines 0 and 6, bit 2 for 1 and 3, bits 1|2 for 2, 4, 5, 7, 8, 9 (switch 0x79110).

Tables (u32 × 10, index D68 unless noted): 0x73260 8 18 10 10 9 9 11 11 19 8; 0x73290 8 18 10 10 4 4 11 11 19 8;
0x732F0 8 8 18 20 9 9 21 18 8 8; 0x73350 9 9 11 11 8 8 10 10 9 9; 0x733E0 4 4 6 6 1 1 5 5 4 4; 0x73410 6 6 1 1 6 5 1
1 5 5; 0x73470 8 12 12 12 12 13 13 13 13 8; 0x734A0 8 18 12 12 12 13 13 13 19 8; 0x734D0 9 12 12 12 12 13 13 13 13
9; 0x73500 0 12 12 12 12 13 13 13 13 0; 0x73530 18 12 12 12 12 13 13 13 13 19; 0x735C0 10 10 12 12 12 13 13 13 10 10;
0x735F0 19 8 18 12 12 13 13 13 19 19; 0x73620 11 11 12 12 12 13 13 13 11 11; 0x73650 18 12 12 12 12 13 19 19 8 18;
0x736E0 13 13 12 13 12 13 12 13 13 13; 0x73740 30 30 32 32 31 31 33 33 30 30; per machine: 0x737D0 19 24 38 19 38
24 19 39 37 37, 0x73800 27 24 38 19 28 24 27 39 37 37. (0x732C0, 0x73380, 0x733B0, 0x73560, 0x73590 in cpuai.md.)

"F=1" = D84 = 1 (tactic finished, 0x83710 runs its switch at the next period end). "Hidden test" and "point" terms
are code descriptions only; what the 0x505060 entries are is **unknown**.

| D80 | routine | inputs | effect |
|---|---|---|---|
| 0 | 0x78FC8 | – | D94 = 0, DB8 = 1 |
| 1, 12, >43 | 0x78FF8 | D68 | above |
| 2 | 0x79038 | D68 | above |
| 3 | 0x79078 | D68 | above (0x735C0) |
| 4 | 0x790B8 | D68 | above (0x73620) |
| 5 | 0x79270 | machine, E30, D60, P01 | machine 8 → 0x793C0. Else 0x790F8; \|D60 − P01\| < 20.0 → F=1; D60 > P01 → 0x78FF8, else 0x79038 |
| 6 | 0x79300 | same | 0x790F8; \|D60 − P01\| < 20.0 → F=1; D60 < P01 → 0x79038, else 0x78FF8 |
| 7 | 0x79370 | P02 | 0x790F8; D60 < P02 → 0x79038; else F=1 |
| 8 | 0x7B010 | machines, health, E20/E2C, entry | machine 8 → D80 = 11, 0x793C0. Opponent machine 0 or 3 → D80 = 9, 0x7B620. Machines 1, 3, 4, 5 with E2C == 1 and CPU +0x1D0/+0x1D8 < opponent +0x1D0/+0x1D8 → D80 = 10, 0x7B9C0; other machines, same test → D80 = 9, 0x7B620. Else 0x790F8; E20 == −1 or DC0 ≤ 99 → 0x79300. Else, A = cmd 10(ez − oz, ox − ex) (angle from the opponent to entry E20), B = the same from the entry to the CPU: B within ±0x3FFF of A → point P = entry + r·(−sin A, cos A); CPU within 20.0 of P → D94 = 0x73500[D68], DB8 = 10, F=1; else D94 = 0x732F0[sector(angle to P − CPU yaw)], DB8 = 10. B outside → P = the nearer to the CPU of the points at A ± 0x4000 (radius r), D94 = 0x732F0[sector], DB8 = 10. Then D98 == 0, DA4 == 1, DC8 == 1, DC0 > 120: D60 < P18 → D80 = 0x83430, else D98 = 1 (0x7B010-0x7B618) |
| 9 | 0x7B620 | E24 entry | DB8 = 10. E24 == −1 or DC0 ≤ 99 → 0x79300. A = angle opponent → entry E24, B = entry → CPU, g = B − A: (g & 0xFFFF) ≤ 0x4000 → P at angle A + 0x1000, radius r + 60.0 from the entry; ((g + 0x4000) & 0xFFFF) ≤ 0x4000 → A − 0x1000; else F=1. D94 = 0x73260[sector(angle to P − CPU yaw)]; CPU within 20.0 of P → D80 = 0x737D0[machine] (Temjin 19) or 0x73800[machine] (Temjin 27) for the − case |
| 10 | 0x7B9C0 | E24 entry, D6C | E24 == −1 or DC0 ≤ 99 → 0x79300. A as in 9; points P1/P2 at A ± 0x6000, radius r + 60.0; g = opponent yaw + D6C − A: (g & 0xFFFF) ≤ 0x5000 → D94 = 0x73260[sector(angle to P1 − yaw)]; ((g + 0x5000) & 0xFFFF) ≤ 0x5000 → P2; DB8 = 10; else F=1 |
| 11 | 0x793C0 | P01, E28, D68 | \|D60 − P01\| < 20.0 → F=1; D60 > P01: E28 == 1 → 0x790B8 (D68 ≤ 4) or 0x79078, else 0x78FF8; else 0x79038 |
| 13 | 0x79448 | D68, E30, DC8 | D94 = 0x732C0[D68], DB8 = 5; E30 bit 5 and DC8 == 1 → F=1, D98 = 6, DB8 = 20 |
| 14 | 0x794C0 | D68, E30, DC8 | D94 = 0x735F0[D68], DB8 = 5; computes a point P18/1.5 from the CPU at yaw + 0x5000 and its sector and distance, but does not use them (results dropped, 0x795D8-0x7961C); E30 bit 5 and DC8 == 1 → F=1, D98 = 6, DB8 = 20 |
| 15 | 0x79660 | same | as 14 with 0x73650 and yaw − 0x5000 |
| 16 | 0x7A350 | P20, D68, DC8 | D60 < P20: DB8 = 5; D68 0, 1, 8, 9 with DC8 == 1 → F=1, 0x79C80, D94 = 1, DB8 = 30; D68 0/1 otherwise D94 = 18, 8/9 → 19; D68 2-4 → 12, 5-7 → 13. D60 ≥ P20 → 0x78FF8 |
| 17 | 0x7A470 | P19, D68, DC8 | D60 < P19: D94 = 0x73500[D68], DB8 = 5; D68 ≤ 1: DC8 == 1 → F=1, 0x79C80, D94 = 1, DB8 = 30, else D94 = 18; D68 ≥ 8: DC8 == 1 → F=1, 0x79C80, D94 = 3, DB8 = 30, else 19. D60 > P19 → 0x78FF8 |
| 18 | 0x7A260 | P20 | D60 < P20: F=1, rng % 8 → D94 = 1, 1, 2, 2, 3, 3, 5, 6; 0x79C80; DB8 = 30. Else 0x78FF8 |
| 19 | 0x79A00 | machine, P28, K, entry flags | machines 2, 4 → 0x7D7F0. Else point Q = CPU (+0x14, +0x1C) + P28·(−sin yaw, cos yaw); cmd 62 distance Q ↔ opponent (+8, +0x10) < max(69 − 6K, 5.0) → **fire**: F=1, D98 = 2 (3 for machine 4), D94 = 23 if E28 == 1 and machine != 4, else 0; DB8 = 25. Else D60 < P28 − 10 → 0x79038; D60 > P28 + 10 → 0x78FF8; else D68 1-4 → D94 = 13, 5-8 → 12, DB8 = 5; D68 0/9 → **fire** as above (0x79A00-0x79C70) |
| 20 | 0x7A540 | P29, P30, D68, DC8 | P29 < D60 < P30: DC8 == 1 → F=1, D98 = 3, D94 = 0, DB8 = 20; else D94 = 0x73500[D68], DB8 = 10, D68 0/9 → D98 = 3, DB8 = 20, F=1. D60 ≤ P29 → 0x79038; D60 ≥ P30 → 0x78FF8. Machine 8: DC8 == 1 or D68 outside 2..7 → D98 = 3, DB8 = 20, F=1; machine 9 the same with 3..6 |
| 21 | 0x7A840 | P24, P25 | D98 = 1, DB8 = 10; P24 < D60 < P25 → D94 = 0, F=1; D60 < P24 → 0x79038; D60 > P25 → 0x78FF8 |
| 22, 23, 24 | 0x7AE58, 0x7AEA8, 0x7AEF8 | – | F=1, D98 = 13 / 14 / 15, D94 = 7, DB8 = 30 |
| 25 | 0x7BC50 | E20 entry, D6C | E20 == −1 → 0x79370 (machines 2, 7) or 0x79300. A = angle opponent → entry, P1/P2 at A ± 0x2000 (radius r); s = opponent yaw + D6C − A, a1/a2 = angle opponent → P1/P2 − A; 0 ≤ s ≤ a1 or a2 ≤ s ≤ 0 → D94 = 0x73260[sector(A − (CPU yaw − 0x4000))] (+0x4000 when CPU–P1 ≥ CPU–P2), DB8 = 10; else D94 = 0x73500[D68], DB8 = 10, D68 0/9 → D98 = 1, F=1. Then DA4 == 1, DC8 == 1, DC0 > 120: D98 = 1 if it was 0; and if E28 != 1 also DB8 = 10, F=1 |
| 26 | 0x7C060 | as 25 + E30 | as 25, but outside: D68 0/9 with E30 bit 1 → D98 = 2, DB8 = 20 (machine 7: 30), else F=1; end: D98 0 → 1 (DA4, DC8, DC0 > 120); with E30 bit 1 and E28 != 1 → D98 = 2, DB8 = 20 (machine 7: DB8 = 60 and no F) else F=1 |
| 27 | 0x7C4D0 | P28, K, E20 entry, D6C | first the "fire" test of 19 → F=1, D98 = 3 (machine 4, D94 kept) or D98 = 2 and D94 = 23, DB8 = 25. Else E20 == −1 → 0x79370/0x79300 and F=1. Else angle s = opponent yaw + D6C − A (A = opponent → entry): within ±0x3FFF → P = opponent (+0x14, +0x1C) + r·(−sin A, cos A); CPU within 20.0 of P, or machine 4 with D60 < P28 → D94 = 0x73500[D68], DB8 = 10, D68 0/9 → fire as above + F=1; else D94 = 0x732F0[sector(angle to P − yaw)], DB8 = 10. Outside ±0x3FFF → the nearer to the CPU of the points at A ± 0x4000 around the entry; D94 = 0x732F0[sector], DB8 = 10. End: D98 0 → 1 under DA4/DC8/DC0 > 120 |
| 28 | 0x7CB40 | E20 entry, D6C | E20 == −1 → 0x79370/0x79300, F=1. As 27 without the fire test, P = opponent + (cmd 62 distance opponent ↔ entry + 60.0, + 10.0 for machines 4 and 5) along A; within 20.0 → D94 = 0x73500[D68], DB8 = 10, D68 0/9 → D98 = 3, DB8 = 20 (machine 4: D98 = 2, DB8 = 30; machine 7: DB8 = 30), F=1 |
| 29 | 0x79808 | D68, machine, E30, DC8 | D94 = 0x732C0[D68], DB8 = 5; machine 3 with E30 & 12 == 12 → D98 = 18, F=1, DB8 = 20; else E30 bit 3 and DC8 == 1 → F=1, D98 = 16, DB8 = 20 |
| 30 | 0x798B8 | same | as 29 with E30 bit 4 → D98 = 17 (machine 3 with E30 bit 2 → 18) |
| 31 | 0x79988 | D68, E30, DC8 | D94 = 0x732C0[D68], DB8 = 5; E30 bit 5 and DC8 == 1 → F=1, D98 = 18, DB8 = 20 |
| 32 | 0x7A6C0 | P29, P30, E30, D68 | E30 == 1 → F=1. P29 < D60 < P30 with E30 bit 2 and DC8 == 1 → D98 = 3, D94 = 0, DB8 = 20; else D60 < P29 → 0x79038; else D94 = 0x73500[D68], DB8 = 10, D68 0/9 → D98 = 3, DB8 = 20, F=1. Machine 8/9 additions as 20 |
| 33 | 0x7AF48 | DC8, D68, K | DC8 == 1: F=1, D98 = 1, DB8 = min(22 + K, 60) for machines 1, 2, 4, 5, 7, else 10. DC8 == 0: D94 = 12 (D68 1-4) or 13 (DB8 unchanged) |
| 34 | 0x7A8F0 | P24, P25, D70, DC8 | D60 < P24 → 0x79038; D60 > P25 → 0x78FF8; D70 ≤ 3 → 0x790B8; D70 ≥ 6 → 0x79078; D70 4/5 with DC8 == 1 → D98 = 2 (machine 7) or 1 |
| 35 | 0x7D0A0 | E20 entry | E20 == −1 → 0x79370/0x79300; inside test of 25 → D94 = 0x73260[sector(A − (yaw ∓ 0x4000))], DB8 = 10; outside → 0x7D3E0 |
| 36 | 0x7D790 | P02, D68, P18 | D60 < P02 and D68 not 2..7: D60 < P18 → D80 = 0x83430(machine), else 0x7D3E0; otherwise 0x78FF8 |
| 37 | 0x7D880 | E30, P29, D70 | E30 bit 1 clear → 0x7B010. D60 < P29 → 0x79038, then DC8 == 1 and E30 bit 1 → D98 = 2, DB8 = 30, F=1 (not machine 7). Else D94 = 0x73260[sector(opponent yaw − (CPU yaw ∓ 0x5000))] (DC8 == 1) or 0x73500[D68], DB8 = 10; machines 8/9: DC8 == 1 or D68 outside 3..6 → D98 = 2, DB8 = 30, F=1 (not 7); others: DC8 == 1 and E30 bit 1 → the same |
| 38 | 0x7D7F0 | P28, D68, DC8 | D60 > P28 → 0x78FF8; else D94 = 0x73530[D68], DB8 = 10; DC8 == 1 → D98 = 2 (3 for machine 4), DB8 = 25, F=1 |
| 39 | 0x7DA40 | E30, P29 | E30 bit 2 clear → 0x7B010. D60 < P29 → 0x79038, and DA4 == 1, DC8 == 1 and 0x5024E8 % 240 ≤ 59 → D98 = 1. Else F=1, D98 = 3, DB8 = 30 |
| 40 | 0x7DAE0 | E50 bit 5, P28 | E50 bit 5 clear: D60 < P28 → 0x79038, else D94 = 0x73470[D68], DB8 = 10, DC8 == 1 → D98 = 2, DB8 = 25. Bit 5 set: D94 = 0x733B0[sector(opponent yaw − (yaw ∓ 0x5000))] (machine 3) or 0x733B0[D68], 0x79C80, DB8 = 30, F=1 |
| 41 | 0x7DC10 | E50 bit 5, P28 | bit 5 set → 0x7A990, F=1. D60 < P28 → 0x79038. Else D94 = 0x73470[D68], DB8 = 10, DC8 == 1 → D98 = 2, DB8 = 25 |
| 42 | 0x7DCA8 | D68, E30 | D68 in 3..6 or E30 bit 2 clear → D94 = 0x734A0[D68], DB8 = 10; else D94 = 1, D98 = 9, DB8 = 30, F=1 (stq of 0x504D90..9C at 0x7DD14) |
| 43 | 0x7E550 | D64, D68, D60, health, t, T, 0x51C930 | D94/DB8 from D64 (D64 in one of four ±0x49E windows → 0x736E0[D68], DB8 = 40), else D60 > 70.0 → 0x73260[D68], DB8 = 40, else D94 = 0, DB8 = 20. Step s = clamp(0x51C930 + 1, 0, 24). CPU +0x1D0/+0x1D8 > 0.4 and T − (t/48 + 1) > 25 → 25-step script (table 0x7E6BC): s 0-3, 5-7, 11-13, 15-17 D98 = 19; 4, 8, 14, 18 D98 = 20; 9, 19 D98 = 23 and D94 = 28; 10, 20 D98 = 21; 21 D94 = 0x73740[sector(cmd 10(−z, x) − yaw)] (toward x = z = 0), DB8 = 40, D98 = 23; 22 D94 = 0 (CPU action 4 → s − 1); 23 D94 = 29; 24 D94 = 0 and s = 0 unless +0x170 == 6. Else a 10-step script (table 0x7E7B0): 19, 19, 19, 19, 20, (23/28), 21, (toward 0,0), D94 29, then s = 0 unless +0x170 == 6 |

**0x7D3E0** (from 35, 36): target T = entry E24 (x, z, r) when E24 != −1 and E2C == 1, else the opponent with radius
30.0; radius 60.0 when the CPU is closer than 200.0 to T with E24 == −1, or when E20 == E24. g = sector(opponent yaw
+ D6C − opponent +0x2E). Unless E2C == 1 (with E24 != −1) or E28 == 1 or (opponent action 31 with E4C > 1): D68 0/9
with g 0/9, D68 1 with g 1-3, or D68 8 with g 6-8 → D98 = 3, DB8 = 20, D94 = 0, F=1. Otherwise points at r13 ±
0x2000 around T (r13 = an angle from cmd 10 at 0x7D4C8), the one chosen by g > 4; D94 = 0x73500[sector], DB8 = 10;
D68 0/9 (with the same action-31 condition) → D98 = 3, DB8 = 20, F=1.

### Shot choosers called by the tactics

**0x79C80** (weapon pattern 7/8/9 = R/L/B after DB4 > 4, cpuai.md), r = rng % 10, switch on the CPU machine (table
0x79CAC). Temjin (0x79CD4): if 200.0 < D60 < 320.0 and E30 bit 1: D98 = 8 when (D94 1-3 and D68 not 2-7) or (D94 5
and D68 2-3) or (D94 4 and D68 4-5) or (D94 6 and D68 2-3), else unchanged; otherwise D60 ≥ 200.0 → 7; D60 < 200.0
→ 8 when r > 6 and E30 bit 1, else 7. Other machines: the same kind of rules on D60 (100.0, 200.0, 300.0 etc.), r,
E30 bits 1/2, D94, D68, D9C, the opponent's action (31) and E4C (not tabulated here; 0x79DA8-0x7A1C4). Machine 8
always 7, machine 9 always 7. After it: opponent action 31, opponent machine 3, CPU machine 6 → D98 7/8/9 → 10/11/12.
Measured tac1: D98 = 7 written at 0x7A1EC 14×, 8 at 0x7A08C 3×.

**0x7A990** (weapon pattern 13/14/15 = R/L/B while the CPU is in actions 22-25), r = rng % 10, switch 0x7A9BC.
Temjin (0x7A9E4): E30 bit 1 and \|D60 − 2·P28\| ≤ 5.0 → 14; else 13. Other machines use D60 thresholds (100.0,
150.0, 200.0, 400.0), r, E30 bits, the opponent's action 22-25 and machine; machine 9 (0x7AE44) writes nothing.
Machine 4 (0x7AB8C): 14 / 15 / 13 from D60 and r, forced to 13 when D9C == 3.

## Reaction checks (0x73840 step 6) and the check level D9C

The checks run only while 0x504DA8 == 1 and the CPU machine != 9 (0x738F4-0x73904). Each is called only while D9C
≤ its gate, and when it acts it writes **its own level** to D9C (and DA0, the reacted-to kind or 100). D9C = 0 at
each period end (0x740F0) and 7 from 0x78CC0, so in one period a check can act only when no check of the same or a
higher level has acted. Each check returns at once unless its damage accumulator is > 499 (except 0x808D0):

| level | routine | gate (D9C ≤) | needs | what it looks at | sets |
|---|---|---|---|---|---|
| 6 | 0x808D0 | 5 | (decoded below) | opponent action, machine, P12 | D9C = 6, DA0 = 100, DB4 = −1 |
| 5 | 0x81400 | 4 | 0x509B24 > 499 | nearest opponent slot whose kind is in the E34..E37 blocks, with flag and ±0x7FF heading tests; then by that kind (0x4D, 0xAD/0xB3 and others, 0x81678 ff.) | D9C = 5, DA0, D94, D98, DB4, DB8; calls 0x7A990, 0x79C80, 0x80B70, 0x81340, 0x82300, 0x82760 |
| 4 | 0x80100 | 3 | 0x509B28 > 499 | nearest opponent slot with kind in the E38/E39 blocks (cmd 62 to the CPU); P10, P12, P25, E48, 0x562CD8 | D9C = 4, DA0, D94, D98, DB8; calls 0x79C80, 0x81340, 0x83430 |
| 3 | 0x7F640 | 2 | 0x509B30 > 499 | E3C/E3E/E40, P16, D64, D94, E30, E48, E4C, 0x5770F0 (switches 0x7F6E0, 0x7FC40, 0x7FFDC) | D9C = 3, DA0, D94, D98, DB8 |
| 2 | 0x81D00 → 0x81D50 | 1 | 0x509B2C > 499 and opponent action 22-25 | D60, E50 bit 3, machines (switch 0x81E00 on the CPU machine) | D9C = 2, DA0 = 100, D94, D98, DB8 = 10 (or 30 with D94 = 7 + 0x7A990) |
| 1 | 0x7E8F0 | 0 (extra gate below) | 0x509B34 > 499 | nearest opponent slot with kind in the E3A/E3B blocks | D9C = 1, DA0, D94, D98, DB8 |

Extra gate of 0x7E8F0 (0x73998-0x739F8): called when D9C ≤ 0 and (E28 != 1, or the CPU action is 22-25, or
0x5770F0 is 4 or 9, or E50 bit 7). After the checks, 0x504E42 is cleared when its bit 10 is set and D9C rose during
this frame (0x739FC-0x73A14).

The per-kind branches of 0x81400, 0x80100 and 0x7F640 are **not decoded** (only gates, inputs and outputs above).

**0x808D0** (level 6). o = the opponent: if o's action is 2..13, or (o's machine is 0 or 6 and o's action is 1, or
14 with o +0x170 == 6): when D60 < P12, or D60 < 7·P12 with o's machine 0 or 6 (Temjin P12 = 20: 20.0 / 140.0):
D9C = 6, DA0 = 100, DB4 = −1; then (0x509B20 > 2500, 0x504E48 != 0, o's machine != 7): D94 = 22 (CPU machine 8:
D94 = D98 = 1), DB8 = 30. Otherwise: CPU machine 0 or 6 against an opponent machine other than 0/6 with o +0x17A ≤ 9
→ D98 = 6, DB8 = 20. Otherwise D94 = 0x733B0[sector(o yaw − (CPU yaw ∓ 0x6580))] when 0x509B20 > 700, else
0x73350[D68]; DB8 = 30; DA4 == 1 → 0x79C80. If o's action is 27 or 30 and 0x509B20 > 1500: D9C = 6, DA0 = 100, DB4 =
−1, D94 = 7, 0x7A990, DB8 = 30 (0x808D0-0x80B60).

**0x81D50** (level 2): D60 > 250.0 or E50 bit 3 set: only CPU machines 1 and 5 act, and only against an opponent
that is not 1, 5, 6 or 7 → D94 = 7, 0x7A990, DB8 = 30, D9C = 2, DA0 = 100; all others return. Otherwise (D60 ≤
250.0, bit 3 clear) a switch on the CPU machine (table 0x81E00); Temjin (0x81E20): (opponent machine 2 in action 24 with +0x17E != 0) → D94 = 0x733B0[D68]; else D94 = 0x734D0[D68] and,
with DC8 == 1, D94 = 23 and D98 = 1 (D60 < 200.0) or D94 = 8; then DB8 = 10, D9C = 2, DA0 = 100.

**0x7E8F0** (level 1), the path measured in tacs1/tacs2: the slot scan found a kind k (r6) in an E3A/E3B block; when
none of the earlier special branches took it (r7 action 14 with r7 machine 0/3, 0x7EA98-0x7EB2C; k = 0x92 except CPU
machine 6, k = 0x44, k = 0x56 except CPU machines 4/6, 0x7EB30-0x7EB84; (block start 0x55 with k != 0x56, or k = 0xA3) with CPU machine 6,
0x7EB88-0x7EBE4; block start 0xA3 with CPU machine 3/6, 0x7EBE8-0x7EC90), **0x82240** is called (0x7ED28) when
0x5024E8 % 480 ≤ 239, CPU machine not 3 or 7, 0x509B34 > 500, a slot was found (distance r4 != −1.0), (k − 1) % 6 != 4
and the block start is not 0x43, 0x55 or 0xA3 (0x7EC94-0x7ECFC); otherwise CPU machines 8 and 9 still reach 0x82240
when a slot was found (0x7ED00-0x7ED24). **0x82240**: D68 3..6 → D94 = 0x733B0[sector(D64 ∓ 0x4000)] (− when D70 ≤ 4),
DB8 = 30, 0x79C80; else D70 == 2 → D94 = 18, D70 == 7 → 19, otherwise 18 when 0x5024E8 % 240 ≤ 119 else 19. Then DA0 =
0, D9C = 1, and DC8 == 1 → D98 = 1 (0x7ED28-0x7ED54).

**0x7DE20** (start of 0x75490, every frame with DA4 == 1): tests whether DA0 is in the E3A/E3B blocks and in the
E38/E39 blocks (the E34..E37 loop at 0x7DED8 has no effect); then, when D9C != 0, DA4 == 1, DC0 > 120, D94 is not
12/13, DB4 ≤ 0, DA0 != 100, DA0 is not in the E38/E39 blocks and DA0 is not in 0x49..0x4E, 0xA9..0xB4 or 19..24
(0x7DF50-0x7DF6C), a switch on the CPU machine (table 0x7DF88) can set
D98 = 3, 2, 1 or 0 from E30 bits, DC8, E28/E2C and 0x5024E8 % 600 / % 240. No write by 0x7DE20 in tac1 or tacs1.

## The recorder (0x84F00, 0x85CB0, 0x87590)

**0x84F00** (mode 4, state 10, CPU machine != 9; body only when E50 bit 0 is clear): 0x84F60, 0x86830, 0x85500,
0x85740, 0x86520 (damage classes, above) every frame, 0x86730 every 256 frames.
- **0x84F60** reads this board's input words (0x5024A4 new presses, 0x50249C pressed; masks from 0x3CA0/0x3CD0) into
  four u16 at 0x509A60 (one per frame & 3; bits 0-5 per button, bit 6/7 for combinations) and, every 4th frame,
  stores a 16-byte record in a 60-entry ring at **0x5096A0** (index 0x509A68): +0 D70, +2 int D60, +4 E28<<8 | E2C,
  +6 int cmd-62 distance entry E20 ↔ opponent (+8, +0x10) (0 if E20 == −1), +8 flags from 0x853F0 and 0x509AC0/0x509B10, +0xA a sector, +0xC stick
  codes of the opponent object (+0x108; in action 31 the dash direction from +0x3C), +0xE opponent +0x1D0.
- 0x86830, 0x85500, 0x85740 read/write per-machine tables at 0x5050A0 (machine × 0x480), 0x5074A0 (machine × 0x440),
  0x509A80, 0x509A6C/0x509A70/0x509AC0/0x509B10 (**not decoded**).
- **0x85CB0** (from 0x73840 when DA8 == 1, mode 4, state 10, E42 == 0): E50 bit 0 clear, 0x5024E8 & 0xFF ≤ 10 and
  (CPU +0x1D0/+0x1D8) − (opponent +0x1D0/+0x1D8) ≥ 0.5: compares the current ring record with 8 stored records at
  0x5074A0 + machine × 0x440 + 0x84.. and, on enough matches, sets 0x504E42 = r | 0x400 and 0x504E44 (0x85EEC-0x85F00).
  With E42 != 0 the sticks and buttons come from 0x85FF8 / 0x860D0 (cpuai.md); those were **not decoded**.
- **0x87590** (every fight frame): 0x1CA28(51, 44) (text position, docs/sections/link.md), then 0x1DB70 or 0x1DBF0
  with g0 = 0x2FD8872 / 0x2FD8876, g1 = 1, g2 = 2, chosen by E42 bits 8, 9, 10. What is printed is **unknown**.
Not called in the runs: 0x85FF8, 0x860D0 (E42 stayed 0 in cpuai's runs; E42 was not logged here).

## Measured: what the stage-1 CPU Temjin picked (tac1 = tac2, idle player, f2397-6717)

Writes to D80 by writer (tools/owners.py on the W log; 0x839CC = the stq write-back in 0x83710, not counted):

| writer | tactic set | count |
|---|---|---|
| 0x8399C (0x83710 switch: finished tactic → 8) | 8 | 35 |
| 0x7B138 (tactic 8: opponent machine 0 → 9) | 9 | 35 (every tactic-8 run) |
| 0x83D40 phase-5 branch (0x83DE0 / 0x83DFC / 0x83E34) | 18 / 33 / 19 | 6 / 7 / 5 |
| 0x83D40 other branch (0x83F14 / 0x83F04 / 0x83EC0) | 18 or 33 / 19 / 34 | 11 + 12 / 7 / 1 |
| 0x82C70 Temjin (0x83044 / 0x83264 / 0x83274) | 18 / 19 / 33 | 11 / 1 / 3 |
| 0x83280 (0x832A0 / 0x832C4 / 0x832D4) | 8 / 4 / 3 | 4 / 1 / 3 (plus 3 times the D94 path at 0x83418) |

Per-frame last D80 values: 8 (39 frames), 33 (18), 9 (17), 18 (16), 19 (10), 3 (3), 4 (1), 34 (1) — the same counts
as cpuai3. Calls (M2_CALLS): 0x83D40 49, 0x82C70 15, 0x83280 11, 0x7B010 35, 0x7B620 50 (35 from 0x7B010), 0x79A00
(19) 60, 0x7A260 (18) 14, 0x7A8F0 (34) 16; 0x83430 0 (no choice with D60 < 25), 0x839E0 0, 0x79300 45 (from
0x7B620: E24 == −1 or DC0 ≤ 99). The reaction checks 0x808D0, 0x81400, 0x80100, 0x7F640, 0x81D00, 0x7E8F0 were
called on 1129 frames each and wrote nothing in 0x504D78-0x504DBB (all damage accumulators 0); 0x85CB0 1379 calls;
0x84F00 family and 0x87590 4320 frames; 0x86730 17 times.

Sequence (frame: writer → tactic) from tac1: 2403 →8, 2404 82C70→18, 83280→4; 2458 83D40→18; 2469 →8; 2500 →9,
83D40→18; 2511 →8; 2543 82C70→18, 83280→3; 3033 83D40→33; 3044 →8; 3055 →9, →33; 3061 →8; 3072 →9; 3078 →19; 3084
→33; 3090 →8; 3101 →9, →34; 3217 82C70→18; … 4307 82C70→19; 4483 82C70→33; … 4918, 5014, 5165, 5798 82C70→18 with
83280→8; 5904, 6122 82C70→18 with 83280→3 (full list: work/scratch/tac/tac1_W.txt, D80 = 0x00504D80).

So with an idle Temjin player the CPU Temjin cycles 8 → 9 → (18 | 33 | 19 | 34) → 8, with 82C70/83280 interrupting
on the D8C count. No tactic other than 3, 4, 8, 9, 18, 19, 33 and 34 was set in these runs.

Run tacs1 = tacs2 (player right shots): D80 decisions 8, 9, 18, 33, 19, 4 (0x83280); 0x7E8F0 acted 7 times
(f2746, 2758, 2791, 2800, 2839, 2881, 2892: D94 = 18 or 19 from 0x82240, DA0 = 0, D9C = 1, D98 = 1 at 0x7ED54) after
0x509B34 reached 560 at f2716.

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x82B90 | cpu_ai_phase_select | D78/D7C update from D7C, D60, DC0, DC8, DCC | code |
| 0x82A90 | cpu_ai_choose_dispatch | 0x859C0, then per-machine chooser (table 0x82AE4) | code; tac1 |
| 0x83D40 | cpu_ai_choose_temjin | Temjin's next tactic (18/19/27/33/34/0x83430) | code; tac1 |
| 0x82C70 | cpu_ai_count_choice | per-machine tactic on the D8C count | code; tac1 |
| 0x83280 | cpu_ai_near_choice | D60 < 200 override: D80 8/4/3, or D94 from 0x733E0/0x733B0 + 0x79C80 | code; tac1 |
| 0x83430 | cpu_ai_close_tactic | per-machine tactic 13-15, 29, 30 (callers mostly test D60 < P18; see above), D98 from the old tactic | code |
| 0x839E0 | cpu_ai_opening | fight-start move when K > 6 | code |
| 0x84E78 | cpu_ai_choose_m9 | machine 9: tactic 43 | code |
| 0x790F8 | cpu_ai_end_on_flags | D84 = 1 by E30 bits per machine | code |
| 0x79C80 | cpu_ai_pick_shot | D98 7/8/9 per machine | code; tac1 |
| 0x7A990 | cpu_ai_pick_jump_shot | D98 13/14/15 per machine | code |
| 0x7D3E0 | **unknown** (proposed cpu_ai_circle_target rejected by the verifier: "circling" is not shown by code or runs) | D94 toward one of two points at ±0x2000 around entry E24 or the opponent (tactics 35/36) | code |
| 0x82240 | **unknown** (proposed cpu_ai_sidestep rejected by the verifier: what D94 18/19 and 0x733B0 patterns do is not established) | D94 from D68/D70/D64 for 0x7E8F0 | code; tacs1 |
| 0x808D0 | cpu_ai_check6 | level-6 reaction check | code |
| 0x81400 | cpu_ai_check5 | level-5 reaction check (class 1, E34..E37 kinds) | code |
| 0x80100 | cpu_ai_check4 | level-4 reaction check (class 2, E38/E39 kinds) | code |
| 0x7F640 | cpu_ai_check3 | level-3 reaction check (class 4) | code |
| 0x81D00 | cpu_ai_check2 | level-2 reaction check (class 3, opponent action 22-25) | code |
| 0x7E8F0 | cpu_ai_check1 | level-1 reaction check (class 5, E3A/E3B kinds) | code; tacs1 |
| 0x84F00 | cpu_ai_recorder | opponent input/damage recording | code; tac1 |
| 0x84F60 | cpu_ai_record_ring | 16-byte records in the ring 0x5096A0 | code |
| 0x86520 | cpu_ai_damage_classes | CPU hit damage into 0x509B20..0x509B34 | code; tacs1 |
| 0x86730 | cpu_ai_top_damage_class | 0x504E48 from the accumulators | code; tacs1 |
| 0x87268 | kind_damage_class | slot kind → class 1..5 (0x84ED0) | code |
| 0x78FC8, 0x79270, 0x79300, 0x79370, 0x7B010, 0x7B620, 0x7B9C0, 0x793C0, 0x79448, 0x794C0, 0x79660, 0x7A350, 0x7A470, 0x7A260, 0x79A00, 0x7A540, 0x7A840, 0x7AE58, 0x7AEA8, 0x7AEF8, 0x7BC50, 0x7C060, 0x7C4D0, 0x7CB40, 0x79808, 0x798B8, 0x79988, 0x7A6C0, 0x7AF48, 0x7A8F0, 0x7D0A0, 0x7D790, 0x7D880, 0x7D7F0, 0x7DA40, 0x7DAE0, 0x7DC10, 0x7DCA8, 0x7E550 | cpu_tactic_NN (NN = the D80 index in the table above, e.g. 0x7B010 cpu_tactic_08) | tactic routine of table 0x78AAC | code |
| 0x79038, 0x79078, 0x790B8 | cpu_move_tab73380 / cpu_move_tab735C0 / cpu_move_tab73620 | D94 from a table by D68, DB8 = 10 | code |

## Open questions

- Meaning of the 0x505060 entries (x, z, r): several tactics move to points around the entry nearest to the CPU or
  the opponent, but what the entries are is **unknown** (cpuai.md).
- The per-kind branches of 0x81400, 0x80100, 0x7F640; the meaning of P08, P16, P17 and of E3C/E3E/E40.
- The other machines' choosers 0x83F40, 0x840E0, 0x84220, 0x84480, 0x846F0, 0x848F0, 0x84B80, 0x84CE0; the
  non-Temjin cases of 0x79C80 and 0x7A990 in full.
- The recorder tables 0x5050A0 / 0x5074A0 / 0x509A80 (0x86830, 0x85500, 0x85740, 0x859C0) and the replay 0x85FF8 /
  0x860D0; what 0x87590 prints.
- Meaning of obj+0xA0 (DC8), of the E30 source bits obj+0x1DD..+0x1DF, and of 0x503A78 (divisor of the accumulators).
- Tactics only reachable with other machines or K > 6 were not measured; the reaction checks 2-6 were not triggered
  in a run.
