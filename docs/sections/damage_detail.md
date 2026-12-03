Verified by an independent check: 62 claims re-checked (code of 0x37870, 0x378F0, 0x32F60, 0x326E0, 0x32540, 0x32950,
0x33110, 0x33440 hit code 0x33F94-0x34530 and 0x35B28-0x364DC, 0xDFCB0, 0x4BD80, 0x3F900, 0x3FAE0, 0x40228, 0x542B0,
0x6AB60, 0x6C000, 0x5B3B0, 0x19B40, 0x9EA80, 0x24970; the ROM tables; the claimed run pairs re-compared, all identical;
new runs dmgvjmp1/2 (identical, and identical to the start of dmgjmp1), dmgvmt1/2 (identical, identical to the start of
dmgmt2510), dmgvk200a/b/c (a had no hit; b and c identical and match dmgk200a/b) (runs disagreed)); changed: Temjin
action-4 record counters (30..34 / 28..32, not 29..33, and a second record table), +0x190 on leaving action 26 (2, not
param+0x664), action 26 counter clamp, +0x170 in action 26, action 41's +0x19A formula, 0xDFDB0 removed from the
0x3F900 callers, 0x542B0 is also action 30's routine, "twist"/"yaw" for obj+0x34 removed, action 19 speed detail,
+0x4A source = attacker's param block, the CPU's action 20 length.

## Damage details and hit reactions (follow-up to damage.md)

Sources: code addresses (tools/pseudoc.py on work/prog.bin) and measured runs. Every measured value below was seen
identically in at least two runs of the same script (the run names are given). Anything not established is
**unknown**. Machine values are Temjin (id 0) unless stated. Scratch, wrappers and parsers: work/scratch/dmg/
(r.sh, r2.sh, an.py, hits.py, scan.py; the scripts are in *_script.txt).

Measurement note: the build logs at most **16** M2_WW ranges (mbuild/src/cpu/i960_rt.c, `dbg_w[16][2]`, `n < 16` in
dbg_parse). Extra ranges are dropped without a warning. A first batch of runs went over that limit, so it was
thrown away and run again.

### Runs

All runs go through tools/run2.sh (coin f1600, start f1700). Wrappers: work/scratch/dmg/r.sh logs the player object's
hit and reaction fields, both aux arrays 0x565320-0x565B9F, 0x503A74 and 0x503AB4. r2.sh logs the same player
fields plus the CPU object's hit and reaction fields.

| runs (identical write logs) | script after coin/start | backup | used for |
|---|---|---|---|
| dmgidle1, dmgidle2, dmgidle4534 (to f4533, dump) | none | fresh | v writers and formula, hits on the idle player |
| dmgid1a-d, dmgid2a-b, dmgid3a-d, dmgid4a-c, dmgid5a/b/d (16 of 20 identical) | none | fresh | reproducibility only |
| dmgS1, dmgS2 | none | MATCH COUNT 1P = 1 (work/scratch/dmg/bk_mc1.bin) | S in round 2, single-hit action 19 |
| dmgDM1, dmgDM2 | none | death-match (work/scratch/damage/bk_dm.bin) | action 18 variant 1, KO |
| dmgjmp1, dmgjmp2 | levers outward (in1=7f, in2=bf) f2450+145k for 61 frames | fresh | action 26 |
| dmgk50a, dmgk50b | f2450-2500 in1=bf,in2=bf | fresh | action 18 variant 1, accumulated action 19 |
| dmgv150a, dmgv150b | f2450-2600 in1=df,in2=df | fresh | accumulated action 19 |
| dmgk200a, dmgk200b | f2450-2650 in1=bf,in2=bf | fresh | the CPU's kind-16 hit on the player |
| dmgmt2510, e, f, g, h (5 of 10 identical) | both shots f2510-2514 | fresh | the player's kind-16 hit on the CPU |
| dmgvjmp1/2 (r.sh, to f5150), dmgvmt1/2 (r2.sh, to f2720), dmgvk200b/c (r2.sh, to f5650; dmgvk200a had no hit) | as dmgjmp / dmgmt2510 / dmgk200 | fresh | re-check by the verifier |
| dmgfyb1, dmgfyb2 | Fei-Yen select (machine_5.md) + both shots every 100 frames f8800-12000 | death-match | absorber +0x192 |

Runs that did not agree with their twin are only listed as such: dmgmt2510b/c/d/i/j, dmgwb*, dmgsr*, dmgv50/100/200,
dmgk100/150, dmgid2c/2d/4d/5c, and dmgmel*/dmgmelB* (no kind-16 hit).

### 1. The per-slot value v (0x565348 / 0x5658C8 + slot·0x2C)

- v is **aux field +0x28** of the projectile aux arrays (0x565320 player, 0x5658A0 opponent, 32 × 0x2C;
  docs/sections/weapons.md), so 0x565348 = 0x565320 + 0x28.
- Writers (all `st x,0x28(g2)`, found by scanning every store with offset 0x28 in the init routines,
  work/scratch/dmg/scan.py): 0x9EC70 (in 0x9EA80), 0x9EE78 (0x9EC80), 0x9F070 (0x9EE80), 0x9F278 (0x9F080),
  0x9F3D4 (0x9F280), 0x9F60C (0x9F4B0), 0x9F83C (0x9F6E0), 0xA1C6C (0xA1AF0), 0xA1EEC (0xA1D70), 0xA2FCC (0xA2C90,
  base g0). It is written **once, when the projectile is spawned**. The earlier damage runs logged from f2390 with
  too narrow a window; dmgidle1/2 caught every write.
- Formula: v = copro cmd 31 result with the arguments (T+0x14, T+0x18, T+0x1C, Sx, Sy, Sz), where T is the
  firing robot's opponent (r6/g13 = obj+0x74) and S is the spawn point (aux +0..+8). The arguments are sent in that
  order at 0x9EC18-0x9EC60. Cmd 31's argument order is (x1, x2, y1, y2, z1, z2) (geom.md, measured), so
  **v = sqrt((T14 − T18)² + (T1C − Sx)² + (Sy − Sz)²)**. Measured: dmgidle4534 (state after f4533; dmgidle1/2
  identical to that frame) T = (0.12457, 10.50781, −60.18896), S = (77.84398, 11.99219, 298.92432). The formula gives
  318.5764 and the logged v_opp[5] is 318.5764 (0x439F49C8, written by 0x9EC70 at f4533). The true distance T-S is
  367.43. So v is **not** the distance between the robot and the spawn point; what the game meant it to measure is
  **unknown**.
- Its use (0xBF08C-0xBF0D4, damage.md): `+0x4A = clamp((int)(base + slope·v), min, max)`. Measured (dmgidle1/2):

| spawn (writer) | slot / kind | v | hit frame | base + slope·v | +0x4A |
|---|---|---|---|---|---|
| f4533 (0x9EC70) | 5 / 7 | 318.58 | 4579 | 175 − 0.25·318.58 = 95.4 | 95 |
| f5433 (0x9EC70) | 5 / 7 | 158.98 | 5464 | 135.3 | 135 |
| f5478 (0x9EC70) | 5 / 7 | 159.02 | 5509 | 135.2 | 135 |
| f5904 (0x9EE78) | 5 / 8 | 140.62 | 5910 | 320 − 1.2·140.62 = 151.3 | 151 |
| f5912 (0x9EE78) | 5 / 8 | 128.63 | 5917 | 165.6 | 165 (discarded, +0x190 != 0) |

### 2. 0x503A74 and the damage scale S

- 0x503A74 = **rounds played in this match** (docs/sections/stages.md): 0 in state 7 (0x1975C), +1 in state 11
  (0x1B230). 0x19B40 (state 8, once per round) sets S = 0x503AB4 = 100 / 105 / 110 for 0x503A74 = 0 / 1 / ≥2
  (0x19B70-0x19B98). It also sets the cap 0x503AB8 = 600 (0x19BA4). So S rises by round within a match.
- Measured (dmgS1/2, MATCH COUNT 1P = 1, idle player): round 1 lost on time; 0x503A74 = 1 at f6718 (0x1B230);
  **S = 105 at f6989** (0x19B98). Round-2 hits: f7268 +0x4A 260 → d = **300**; f10639 70 → 80, f10658 72 → 83,
  f10667 73 → 84.
- These values need the time factor to be 1.10 in round 2. The fight counter t = 0x503A20 is **not reset per round**.
  Its only writers are 0x18CA4 (state 0), 0x19688 / 0x196DC (state 6, once per match), 0xD3188 (attract),
  0x1A418 (copy from 0x502500 on another branch) and the +1 / hold at 0xF00 in state 10 (0x1A450 / 0x1A460). So after
  the first 2880 fight frames of a match the factor stays 110: 260·105·110/10000 = 300.3 → 300. Round 1 would give
  260·105/100 = 273 if t had been reset.
- 0x1A3C8: t is not advanced while 0x504CC8 != 0 (meaning of 0x504CC8 **unknown**).
- S = 110 (third round) was not reached in a run. It comes from the code only.

### 3. Hit reactions on the player (measured)

Thresholds (Temjin params, damage.md): +0x648 = 150, +0x64C = 180, +0x650 = 260, +0x654 = 260, +0x664 = 24,
+0x668 = 32. "d" is the scaled damage (+0x1D6). "acc" is +0x4E.

| run pair | frame | source (+0x48, +0x4C) | +0x4A → d | before | result (writer) | +0x150 | +0x17E | +0x176 | next actions |
|---|---|---|---|---|---|---|---|---|---|
| dmgidle1/2 | 5910 | 0x508, 1 | 151 → 166 | action 0 | **18** (0x342D4) | – | 0 | 1 | 0 at f5921 (0x32650): 11 frames |
| dmgk50a/b | 5898 | 0x106, 1 | 180 → 198 | walk | **18** (0x342F0) | – | 1 | 3 | 0 at f5921: 23 frames |
| dmgDM1/2 | 9381 | 0x508, 1 | → 211 | – | **18** (0x342F0) | – | 1 | – | 0 at f9404: 23 frames |
| dmgk50a/b | 6087 / 6097 / 6107 | 0x509 / 0x409 / 0x309 | 90 → 99 each | 0 | acc 99, 188 (178 after decay), **277** → **19** (0x34228) | 0.8 (0x34278) | 1 | 0 | 20 at f6178 (0x32938), 21 at f6242 (0x32D0C), 0 at f6272 (0x32F20) |
| dmgv150a/b | 6326 / 6332 | 0x508, 1 | 100 → 110 each | 0 | acc 208 (202 after decay), **312** → **19** (0x34228) | 0.8 | 1 | 3 | 20 at f6403, 21 at f6467, 0 at f6497 |
| dmgS1/2 | 7268 | 0x508, 1 | 260 → 300 | 0 | d ≥ 260 → **19** (0x34330), +0x174 = 0 | 0.8 | 0 | – | 20 at f7339, 21 at f7403, 0 at f7433 |
| dmgk200a/b | 5434 (written) / 5435 (applied) | **10, 16** | 350 → 385 | 0 | d ≥ 260 → **19** (0x34330), +0x174 = 0 | 0.8 (0x343AC) | **16** (0x3435C) | 1 | 20 at f5515, 21 at f5579, 0 at f5609 |
| dmgjmp1/2 | 4974 | 0x106, 1 | 180 → 192 | **23** (rising, +0x150 = 0.12) | **26** (0x342A0) | **0.5** (0x342B4) | 0 | – | landed f5032, 21 at f5071 (0x330BC), 0 at f5101 |
| dmgk200a/b | 3076-3103 | 0x509, 0x409, 0x309, 0x209 | 60 → 60 each | – | acc 60, 110, 161, 213: below 260, no reaction | – | – | – | – |
| dmgjmp1/2 | 6577 | 0x509, 1 | 60 → 66 | **24** (falling) | no action change; **+0x190 = 32** (param+0x668, 0x3421C) | – | – | – | hits at f6585 / f6593 (60 each) discarded |
| dmgfyb1/2 (Fei-Yen) | 11312 | 0x101, 1 | 100 → 110 | action 1, +0x192 = 250 | absorber 250 → **140** (0x340FC), d = 0, health unchanged 345 | – | – | – | – |

Durations measured: action 18 is 11 frames with +0x17E = 0 and 23 frames with +0x17E = 1. Action 19 is 71
frames (accumulated or slot hit) or **80** frames (kind-16 hit). On the player, action 20 was 64 frames (Temjin
param+0x644 = 64; 0x32A70 ends it at counter ≥ param+0x644 of obj+0x6C) and action 21 was 30. The CPU (also Temjin,
obj+0x6C = 0x56E0) had action 20 for 60 frames and 21 for 27 (f2622 → f2682 → f2709, dmgmt2510 and dmgvmt1/2), so the
64 is not a fixed length; what ends the CPU's action 20 earlier is **unknown**. Action 26 was 58 frames in the air plus 39 on the ground, then action 21 for 30 frames.

Ignore timer: the hit sets +0x190 = 2 (0x33FD0) and 0x34530 decrements it the same frame. Actions 19/20/21/26 write
2 every frame (19: 0x32948, 26: 0x330F4). On the frame that leaves 26, 0x330DC writes param+0x664 but 0x330F4
overwrites it with 2 in the same frame (dmgjmp1/2 and dmgvjmp1/2 f5071: 24 then 2), so it leaves 26 with 2. The second hit at f7278 in
dmgS1/2 (+0x4A = 248, during 19) and the one at f6257 in dmgk50a/b (during 21) were written by the hit test and then
discarded.

Not reached in any run: +0x174 = 1 (single hit with d > 500); a hit during action 11 or 14; action 18 from a kind-16
hit (d < param+0x648); action 26 from a kind-16 hit. Kind-16 hits are skipped while the target is in action 22-24
(0xDFCC0-0xDFCEC).

### 4. Action 19 and 26 motion (code, checked against the runs)

- **+0x150 is the vertical velocity.** Each frame the pre-handlers add it to y = obj+0xC. Measured dmgjmp1/2
  f4975-4980: y 53.25 → 53.65 → 54.00 → 54.30 → 54.55 → 54.75 while +0x150 was 0.40, 0.35, 0.30, 0.25, 0.20.
- Action 19 pre-handler **0x37870**: if vy > −param+0x624 then vy −= param+0x634. Then y += vy and a floor query
  (0x70320). If floor ≥ y: y = floor and +0x17C = 1, else +0x17C = 0. Temjin +0x634 = 0.05 and +0x624 = 1.8.
  Measured (dmgk50a/b etc.): 0.8, 0.75, ... −1.85 at 0x378A0.
- Action 26 pre-handler **0x378F0**: only while +0x17E == 0. If vy > −param+0x620 then vy −= param+0x630. Then
  y += vy. On the floor: y = floor, +0x17E = 1, +0x178 = +0x17A = 0, vy = 0 (0x37964-0x37970). Temjin +0x630 = 0.05,
  +0x620 = 1.8. Measured dmgjmp1/2: vy 0.5 at f4974 falling 0.05 per frame (0x3792C); y −0.45 at f5032 → floor 0
  (0x3795C) and +0x17E = 1 (0x37964).
- Action 26 handler **0x32F60**: +0x170 = 0 on entry (0x32F60); +0x190 = 2 and +0x1C4 = 0.1 every frame
  (0x330F0-0x33100).
  - In the air (+0x17E == 0) it uses animation param+0x340/+0x344 and the counter +0x17A advances by 1 every frame
    (not clamped); only the frame index written to 0x51AB10/0x51AB12 is clamped at frames−1 (0x32FCC-0x32FDC).
    Every 8th frame +0x1AF = 1.
  - On the ground it uses param+0x348/+0x34C. At counter 1 it sets +0x19A = 2 + (rng & 0xFF) mod (n − 2), with n =
    *(obj+0x70)+0x34 (when n > 2 and obj+0x30 != 3).
  - At counter ≥ frames−1: action 21, +0x170 = 1, +0x178 = +0x17A = 0 (0x330B8-0x330D4); +0x190 = param+0x664
    (0x330DC) is overwritten with 2 at 0x330F4 in the same call.
- Action 19 handler **0x326E0**:
  - Animation param+0x288/+0x28C + (+0x176 & 3)·32, or +0x290/+0x294 when +0x174 != 0.
  - The counter +0x17A advances depending on +0x17E:
    - +0x17E > 8: −1 per frame; the counter advances only when the old value & 3 == 0 (0x32794-0x327CC).
    - +0x17E 1..8: −1 per frame; the counter advances only on even old values (0x327D4-0x3280C, chkbit/be).
    - +0x17E == 0: the counter advances when +0x1DB ≤ 0xF9 and +0x1DC ≤ 0xF9.
  - So the kind-16 start value 16 costs 10 counter steps over 16 frames, and the start value 1 costs one frame. This
    explains 80 vs 71 frames.
  - Speed: +0x1C4 = 0 at 0x3276C, then param+0x674 (1.6) on the frames where the counter advances while +0x17E != 0;
    with +0x17E == 0 it is param+0x674 when +0x17C == 0 and param+0x674 / 3.0 when +0x17C != 0 (only on frames
    where the counter advances, 0x32844-0x32894).
  - At the end (counter ≥ frames, record halfword +4) and only when +0x17C != 0 (on the floor): +0x19A = 2 +
    (rng & 0xFF) mod (n − 2) (0x32930), then action 20, +0x170 = 0, +0x17A = 0 (0x32938-0x32940).

### 5. Kind-16 hits: 0xDFCB0 (attack records at attacker +0x1B4)

- 0xDFCB0(g0 = attacker), called once per robot per frame after its handler (notes.md order). It returns at once when
  attacker +0x1B4 == 0, or when the target's action is 22, 23 or 24 (0xDFCC0-0xDFCEC). 0x33440 clears +0x1B4 every
  frame (0x346B4), so a record is live only in the frame its routine writes it.
- +0x1B4 points to a 20-byte ROM record. Halfword +0 = shape 0..6 (switch 0xDFD94), +2 = point selector (0: obj
  +0x14.., 1: +0x158.., 2: +0x164.., else 0), +4 = damage selector, +8 = an angle offset. The attacker also gives
  +0x1B8 (f32), +0x1BC (s16), +0x1BE (sound code) and +0x1C0 (angle).
- On a hit (0xE2954-0xE2A2C) the target gets:
  - +0x4A = param+0x5C4 / +0x5C8 / +0x5CC of the **attacker's** parameter block (attacker obj+0x6C, 0xE2954-0xE297C)
    for selector 0 / 1 / 2, or int(0.8 · +0x5CC) for 3 (other selectors: +0x4A not written);
  - +0x50 = attacker +0x1C0, +0x4C = 16, +0x48 = 10;
  - +0x3E/+0x40/+0x42 = int of the point at 0x577570/74/78, +0x44 = int(attacker +0x1B8), +0x46 = attacker +0x1BC.
  The attacker gets **+0x1DB = 0xFF** (0xE2A04). Then 0xDFCB0 calls 0x3F900(point, attacker +0x1B8, +0x1BC) and
  sound_cmd(attacker +0x1BE).
- **Temjin's action-4 routine 0x4BD80** (param+0x3EC, close-range C, entered at 0x38B14) writes a record only when
  +0x1DB == 0. With +0x176 != 0: at action counters **30..34** (> 0x1D and ≤ 0x22, 0x4C100-0x4C12C) the record
  0x495B8 + 20·counter = 0x49810, 0x49824, ... 0x49860 (0x4C148). With +0x176 == 0: at counters **28..32**
  (0x4C194-0x4C1BC) the record 0x49650 + 20·counter = 0x49880 ... 0x498D0 (0x4C1D8). All ten records have shape 1,
  point 1 and damage selector 2. It also writes +0x1C0 = +0x184 + +0x34, +0x1B8 = 0.9, +0x1BC = 16 and +0x1BE =
  0x1227, or 0x124F when obj+0x68 != 0 (0x4C160-0x4C18C / 0x4C1F0-0x4C21C). Measured (dmgmt2510, dmgvmt1/2): counter
  30 and record 0x49810 at f2539.
- Measured, the player hits the CPU (dmgmt2510/e/f/g/h): action 4 at f2510, records from f2539. **Hit at f2542**:
  - CPU +0x4A = **350** (= Temjin +0x5CC), +0x48 = 10, +0x4C = 16, +0x46 = 16, +0x44 = 0, +0x3E/+0x40/+0x42 =
    −12/0/−31, +0x50 = 0;
  - the CPU (in dash action 31) took d = 350 (t = 144, S = 100) → action 19 (0x34330), +0x17E = 16, +0x150 = 0.8,
    +0x4E = 0, health 1000 → 650;
  - the CPU's 19 → 20 at f2622 (80 frames) → 21 at f2682.
  - The player's +0x1DB went 0xFF at f2542, then −1 per frame (0x37E54). Its action-4 counter stayed at 33 from
    f2542 to f2547 and went on at f2548.
- Measured, the CPU hits the player (dmgk200a/b): CPU action 4 at f5404 (0x38B14), hit written at **f5434** (0xE29A0;
  +0x4A = 350, +0x50 = −1204, +0x3E/+0x40/+0x42 = 298/18/−48, +0x46 = 16). It was applied by the player's 0x33440 at
  **f5435**, one frame later, because 0xDFCB0(obj1) runs after the player's handler. d = 350·110/100 = 385 → action 19
  (row in section 3).

### 6. Absorber obj+0x192

Writers (full scan of stores with offset 0x192; the reads at 0x699E4, 0x6B028 and 0x6F110 are on the obj+0x78
sub-block, not the robot):

| writer | value | when | machine |
|---|---|---|---|
| 0x28414 (robot_init) | 0 | init | all |
| 0x340FC / 0x34108 (hit code) | absorber − d, or 0 | on an applied hit | all |
| 0x54310 in 0x542B0 (param+0x430 of machine 1; called by the action 27 handler 0x31018 and the action 30 handler 0x31058) | **6000** | when +0x17E == 0 and +0x17A == 0; the same code sets +0x150 = floor (+0x154) + 2.0 | Viper2 |
| 0x6AC80 in 0x6AB60 (param+0x438 of machine 1) | 0 | when the action is not 27 and +0x192 != 0 | Viper2 |
| 0x5B41C in 0x5B3B0 (param+0x3C8 of machine 5) | **250** | action 1, first frame, when health < max/2 | Fei-Yen |
| 0x5B6AC in 0x5B3B0 | 0 | end of the routine's phase 2 | Fei-Yen |
| 0x6C2C0 in 0x6C000 (param+0x438 of machine 5) | 0 | when the action is not 1 and +0x192 != 0 | Fei-Yen |
| 0x27EBC in 0x27D40 (control kind 3) | copied from the partner block +0xB8 | each frame | link robot |

Readers on the robot object: the hit code (0x340DC/0x340F4), 0x6AB80 (Viper2 +0x438 in action 27 after counter 10:
extra copro output, not decoded), 0x6C208 (Fei-Yen +0x438 on odd frames: extra copro output, not decoded), and the
link copies 0x27BFC / 0x28710 (→ 0x5033D0).

Measured (dmgfyb1/2, Fei-Yen, death-match):
- Health fell to 345 (< 415) at f8757. Each both-shot press from f8800 started action 1 every 300 frames and set
  +0x192 = 250 (0x5B41C); phase 2 ended 119 frames later with +0x192 = 0 (0x5B6AC).
- f11312: a slot hit (+0x4A 100, d 110) during action 1 lowered +0x192 to **140** (0x340FC). The damage became 0:
  health was stored unchanged at 345 (0x34470), +0x1D6 = 0, +0x4E += 0, and there was no reaction.

Viper2's 6000 was not measured.

### 7. obj+0x19A: event index into a per-machine table

- Consumer: 0x33440 at 0x35B28-0x35B90, every frame. When obj+2 != 1, +0x19A ≥ 0 (bit 15 clear) and +0x19A < n =
  *(obj+0x70)+0x34, it reads record **R = *(obj+0x70)+0x30 + idx·12**: s32 kind, s32 index i, s32 p. p is a pointer
  into 0x2xxxxxx; what it points to is **unknown**.
  - A non-player robot (obj+0x30 != 0) then sets +0x19A = −1 (0x35B8C).
  - For the player, 0x27970 copies it to the link block 0x5033D2 and sets −1 (0x27C08, 0x27C18).
- Kind switch (table 0x35BA8; −2..2 → 0x36140, 0x36208, 0x35BBC, 0x35C6C, 0x35EBC):
  - −2 and 0 set obj+0xDA[i] = 1;
  - −1 and 1 set obj+0xB6[i] = 1;
  - 2 sets obj+0xB0[i] = 1;
  - −2 and −1 also store i in +0x19E.
  Each case sends a copro sequence built from the obj+0x78 sub-block entry i (cmd 0x2F, 22, 21, 20).
- Then: if the flag was 0 before, it calls 0x40228(30, p) and 0x3FAE0(1.5, 4). If it was > 0, it calls 0x3FAE0(1.5, 6)
  and 0x3FB80(1, +0x184 + +0x34 + 0x8000, 0.5) (0x36474-0x364D8; what obj+0x34 is, is **unknown**). A kind outside
  −2..2 takes the −1 case (0x35B98). What these flag arrays and pools show is **unknown**
  (not viewed).
- Tables (ROM, obj+0x70 = block or block+0x38; both sides point to the same table):

| machines | table | n | idx 0 | idx 1 | idx 2.. |
|---|---|---|---|---|---|
| 0 Temjin | 0x5240 | 14 | (−1, 2) | (2, 1) | (0, 0..6), (1, 4/5/7/8/11) |
| 1 Viper2 | 0xA020 | 14 | (−1, 2) | (2, 1) | same layout |
| 2 / 3 | 0xC830 / 0x7650 | 14 | (−1, 6) | (2, 1) | (0, 0..6), (1, 13/1/3/4/7) |
| 4 Dorkas | 0xE640 | 13 | (−1, 6) | (2, 1) | (0, 0..6), (1, 1/3/4/7) |
| 5 / 6 | 0x114D0 / 0x13360 | 12 | (−1, 9) / (−1, 2) | (2, 1) | ... |
| 7 Bal-Bas-Bow | 0x15330 | 13 | (−2, 0) | (2, 1) | (0, 1..5), (1, 1/3/4/6/7/8) |
| 8, 9 | 0 | 0 | – | – | (n = 0: never used) |

- Writers:
  - health thresholds, only when n > 0: 0 (0x3440C) when a hit takes health from ≥ max/3 to < max/3, else 1
    (0x34464) from ≥ max/5 to < max/5;
  - random 2 + (rng & 0xFF) mod (n − 2) (only when n > 2 and obj+0x30 != 3): action 18 at counter 2 with
    probability rng & 15 == 0 (0x32620), the end of 19 (0x32930), the ground phase of 26 (0x3307C);
  - random (rng & 0xFF) mod n (no "2 +"): action 41 when frame counter 0x5024E8 & 7 == 0, n > 0 and obj+0x30 != 3
    (0x3313C-0x33164);
  - −1 at init (0x28434) and after use (0x28728, 0x27C18, 0x35B8C); the link copy 0x27EC4.
- Measured:
  - dmgk50a/b: 0 at f6464 (health 393 → 261, max/3 = 333) and 1 at f6572 (261 → 118, max/5 = 200);
  - dmgk200a/b: 0 at f5435 (591 → 206) and 1 at f5878 (206 → 96);
  - random: 7 at f6178 (end of 19, dmgk50), 10 at f6403 (dmgv150), 12 at f5515 (dmgk200) and 11 at f2622 (CPU,
    dmgmt2510);
  - action 41 after time-up: 7, 4, 5, 0, 0, 8, 3, 12, 1, 3 every 8 frames from f6726 (dmgidle1/2).

### 8. obj+0x1DA, obj+0x1DB and 0x3F900

- **+0x1DA** (u8): player only (+0x30 == 0). It is set to 0xFF when the opponent's +0x1D6 != 0 (0x33ED8); otherwise
  any robot's +0x1DA goes −1 per frame down to 0 (0x33EF0).
  - Because the opponent's 0x33440 runs after the player's and clears its own +0x1D6 first (0x33F04), the player sees
    it **one frame later**. Measured dmgmt2510/e-h: CPU +0x1D6 = 350 at f2542, player +0x1DA = 0xFF at f2543, then
    0xFE, 0xFD, ...
  - Reader 0x24970 (at 0x25B30, g12 = 0x503AD0): when +0x1DA > 0xC8 (the first 55 frames) and 0x503A60 != 0, it
    sets 0x504D50 = frame counter 0x5024E8 & 2 and calls 0x1F550 (purpose **unknown**).
- **+0x1DB** (u8): set to 0xFF on the **attacker** by a kind-16 hit (0xE2A04), −1 per frame (0x37E54). Actions
  18/19 (0x326A4, 0x32810) and the attacker's action-4 routine stop their counters while it is > 0xF9. The measured
  pause is above (section 5).
- **0x3F900(g0 x, g1 y, g2 z, g3 value, g4 type)**: returns if type > 20. Otherwise it takes the first free record
  (+2 bit 15 set) of the pool **0x51AD10** (24 × 0x24). It stores x/y/z at +8/+0xC/+0x10, zeroes +0x14/+0x18/+0x1C,
  puts rng at +6, value at +0x20 and type at +0, sets flags +2 = 0x3F8D0[type] and +4 = 0.
  - Callers: 0x33440 (4 sites; the hit-code one at 0x3450C only when 0x503A7C != 0, +0x46 ≥ 0 and obj+2 != 1, using
    the integer copy +0x3E..+0x46; +0x46 is then set to −1 at 0x34514), 0x3B140, 0x3E360, 0x6C000, 0xD6CC0 and
    0xDFCB0 (0xE2A24, the kind-16 hit). (0xDFDB0 in work/funcs_raw.tsv is case 0 of the switch at 0xDFD90 inside
    0xDFCB0, not a separate caller.)
  - The pool is also used by 0x3F990, 0x3FAE0, 0x3FB80, 0x3FD50, 0x3FEE0, 0x400A8, 0x40118, 0x40180, 0x42B50 (called
    every fight frame) and 0x42FD8.
  - What the records show is **unknown** (not viewed).
- 0x3FAE0(g0 value, g1 type): same pool; the position is read back from copro cmd 32.
- 0x40228(g0, g1): pool **0x51B070** (24 × 0x38). It stores g0 at +2, g1 at +4 and 12 words read back from copro
  cmd 17.

### Functions

| address | name | purpose | source |
|---|---|---|---|
| 0x37870 | pre_act19_fall | action-19 pre-handler: vy −= param+0x634 down to −param+0x624, y += vy, floor → +0x17C | code; runs dmgk50, dmgv150 |
| 0x378F0 | pre_act26_fall | action-26 pre-handler while +0x17E == 0: vy −= param+0x630 down to −param+0x620, y += vy, floor → +0x17E = 1 | code; dmgjmp1/2 |
| 0x32F60 | act26_hit_in_air | action 26 (the only write of 26 found is the hit code 0x342A0, from 23/24/28): air phase, ground phase, → 21 (+0x190 leaves as 2) | code; dmgjmp1/2, dmgvjmp1/2 |
| 0xDFCB0 | atk_record_hit_test | tests the attacker's +0x1B4 record against the opponent; writes kind-16 hit fields (+0x4A from the attacker's param block) | code; dmgmt2510, dmgk200 |
| 0x4BD80 | temjin_act4_close_c | Temjin param+0x3EC (action 4): attack records 0x49810.. at counters 30-34 (+0x176 != 0) or 0x49880.. at 28-32 (+0x176 == 0), only when +0x1DB == 0 | code; dmgmt2510, dmgvmt1/2 |
| 0x3F900 | pool51ad10_add | add a record (position, value, type ≤ 20) to pool 0x51AD10 | code |
| 0x3FAE0 | pool51ad10_add_cmd32 | the same, with the position from copro cmd 32 | code |
| 0x40228 | pool51b070_add | add a record with 12 words from copro cmd 17 to pool 0x51B070 | code |
| 0x542B0 | (name rejected by the check: also action 30's routine) | Viper2 param+0x430, called by the action 27 and 30 handlers; +0x192 = 6000 when +0x17E == 0 and +0x17A == 0 | code |

Not named: 0x6AB60 / 0x6C000 (Viper2 / Fei-Yen param+0x438; they clear +0x192 but do much more, not read), 0x1F550,
0x42B50.

### Open

- Whether v (aux +0x28) was meant to be a distance. With the argument order used it is not one (318.58 vs 367.43).
- What the 0x51AD10 / 0x51B070 pools and the obj+0xB0/+0xB6/+0xDA flags show; what the +0x19A table pointers point
  to.
- S = 110 (third round), +0x174 = 1 (d > 500), action 18 from a kind-16 hit, a hit during actions 11 / 14, Viper2's
  6000 absorber: not measured.
- 0x504CC8 (stops the fight counter t), 0x1F550 (called while +0x1DA > 0xC8).
