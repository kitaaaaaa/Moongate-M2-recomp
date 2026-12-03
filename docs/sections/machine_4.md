# Machine id 4 (VR.DORKAS) as the player

Verified by an independent check: 72 claims re-checked (runs m4dorkasv_sel1/2, walk3/4 (+walk1/2), mvc1/2/3 (+mv1/2,
mvb1/2), dsb1/2 (+ds1/2), dg1/2, shL1/2/3, shR1/2, shC1-6, sho1/2/3, a301/a302; code 0x5E000, 0x4B050, 0x37E10,
0x25C50, 0x5F720, 0x5E360, 0x5E8C0, 0xACD90.., 0xAD030.., 0xAD8D0, 0xAAC30, 0xBFD50; params.py 3a0 680; kind tables);
changed: action-30 trigger for action 1 (+0x17A ≤ 6, not > 6); forward-dash end reason; dash-heat clamp timing
(not "one frame late"); walk-back dz vs vz numbers; L projectile speed at age 2; L return speed (runs disagreed);
"toward the opponent" for L homing set to unknown; 0x61 chain timing (one 7-frame gap, one 31-frame life); run
agreement note for the shot runs. Verifier scratch: work/scratch/m4dorkasv/.

Sources: code (tools/pseudoc.py, listings in work/scratch/m4dorkas/) and runs `m4dorkas_*` (tools/run2.sh through
work/scratch/m4dorkas/r.sh, which adds the select script and the write log; tables made with
work/scratch/m4dorkas/tab.py, slots.py, spd.py). Parameter block 0x19270[4] = **0xEAA0** (obj+0x6C = 0xEAA0 in the
f2400 dumps of m4dorkas_walk1/walk2/ds1). Values not measured or not read are **unknown**.

**Run agreement.** Every measured value below was seen in two runs with the same script:
walk1 = walk2, ds1 = ds2, sh1 = sh2, shR1 = shR2, shC1 = shC2, a30a = a30b and sel1 = sel2 (identical write logs).
mv1, mv2 and mv3 used the same script. mv1 and mv3 have identical logs. In mv2 the CPU opponent's distance obj+0x7C
went a different way from f2335. The only player value it changed is the speed on the last frame of the forward dash
(f2368: 2.2145 in mv2, 2.75 in mv1/mv3). The majority value (mv1/mv3) is used and marked.
Verifier re-runs: walk3 has the same write log as m4dorkas_walk1 (walk4 diverged in the opponent distance from f2084);
mvc2 = mvc3 = m4dorkas_mv1 for every player field (mvc1 diverged from f2116); dsb1 = dsb2 = m4dorkas_ds1. The
movement script used for mvc was `2060-2119:in1=ef,in2=df;2150-2230:in1=7f,in2=bf;2300-2304:in1=dd,in2=dd;
2450-2454:in1=ed,in2=ed` and for dsb `2060-2064:in1=7d,in2=7d;2200-2204:in1=bd,in2=bd` (turbo + lever for 5 frames,
then nothing).

## Selecting Dorkas (cursor 1)

Script (board 0, after run2.sh's coin 1600 / start 1700): `1690-1695:in2=bf;1715-1717:in2=fe;1745-1747:in2=fe`.
- The cursor moved 0 → 1 at f1690 (0xCE324). The start press at f1700 was ignored (move cooldown).
- The right shot at f1715 confirmed: **0x503A98 = 4 at f1715 (written at 0xCE4FC)**, cursor +2 → 3 (0xCE584).
- The shot at f1745 left the select (state 5 at f1745, 0xCE754). States 6/7/8 came at f1746/1747/1748, 9 at f1889 and
  **10 (fight) at f2009** (0x1A304).
- Measured the same in m4dorkas_sel1 and sel2. The opponent was 0x503A9C = 0 (TEMJIN) in the walk1/walk2/ds1 dumps.

All fight inputs below start at f2060 or later. Stick bytes: `ef` down, `df` up, `7f` left, `bf` right. With turbo they
are `ed`, `dd`, `7d`, `bd`. `fe` is shot. (`5d`/`9d` include the up bit. In mv1-3 they gave forward-diagonal dashes,
not side dashes.)

## Measured movement vs parameters

obj = 0x503AD0. Columns: measured value, then the parameter it should come from (Dorkas value, Temjin value in
brackets), then whether they match.

| quantity | measured | parameter (offset, Dorkas [Temjin]) | match | source |
|---|---|---|---|---|
| health at start (obj+0x1D0, +0x1D8) | 1300, step +0x1D4 = 13 | +0x44C = 1300 [1000] | yes | dumps ds1 f2400 (walk1/2: 1177 after hits) |
| walk start back (action 15, obj+0x188 = 1), speed obj+0x1C4 | 1.8, 15 frames (f2060-2074) | +0x538 = 1.8 [3.0] | yes | walk1/2 |
| walk start forward (dir 0) | 2.4, 15 frames (f2150-2164) | +0x534 = 2.4 [3.1] | yes | walk1/2 |
| walk start left / right (dir 2 / 3) | 2.2 / 2.2, 15 frames each (f2220-2234, f2300-2314) | +0x530 = 2.2 [2.3] | yes | walk1/2 |
| walk back (16) | obj+0x1C4 = 1.7; vz −1.4450 (f2076) rising to −1.5021 (f2119) (position change dz −1.4437 / −1.5008 on those frames, walk1-4) | +0x544 = 1.7 [1.7] | yes | walk1/2 |
| walk forward (16) | 2.8 at f2189 (distance 71.8); 2.3785..2.7416 while distance < 70 | +0x540 = 2.8 [2.9] | yes (the <70 values are 2.8·(d+130)/200, e.g. f2166 2.8·(65.83+130)/200 = 2.7416) | walk1/2 |
| walk left / right (16) | 2.15 / 2.15; dx −1.8157 (f2238) .. −1.8678 (f2269); +1.7133 .. +1.8678 (f2316-2349) | +0x53C = 2.15 [1.78] | yes | walk1/2 |
| walk stop (17) | 15 frames (f2120-2134, back) | — | — | walk1/2 |
| move direction obj+0x188 | 1 back, 0 forward, 2 left, 3 right (right walk began with 2 at f2300 and changed to 3 at f2302) | — | — | walk1/2 |
| jump crouch (22) | f2150-2152 (3 frames); obj+0x150 = 1.24 | +0x614 = 1.24 [1.8] | yes | mv1/mv3 (mv2 same) |
| jump gravity | obj+0x150 −0.02 per frame in 23 and 24 | +0x62C = 0.02 [0.03] | yes | mv1/mv3 |
| rising (23) | f2153-2216 (64 frames), obj+0x1C4 ramps 1.29 → 1.6 (1.6 from f2179) | +0x54C = 1.6 [1.95] | speed yes | mv1/mv3 |
| apex | y (obj+0x18) 49.8794 at f2214-2215 (take-off y 9.70 at f2153; rise ≈ 40.2); levers held f2150-2230 | — | — | mv1/mv3 |
| falling (24) | f2217-2277 (61 frames), speed 1.6, vy −0.04 → −1.24 | +0x54C | yes | mv1/mv3 |
| landing (25) | f2278-2296 (19 frames), then 0 | — | — | mv1/mv3 |
| time in the air (23 + 24) | 125 frames | — | — | mv1/mv3 |
| dash forward (31, +0x174 = 0, +0x176 = 0) | 2.75 per frame (vx 2.5978, vz −0.9022), f2300-2367 = 68 frames, then action 0 at f2368. Turbo and lever were held only f2300-2304, so the end is not caused by a release at f2367 (what ends it is **unknown**). With the lever (no turbo) held on from f2305, action 33 came at f2337 instead (mv1/mv2 of the verifier) | +0x570 = 2.75 [3.2] | yes | mv1/mv3 (mv2: 2.2145 on f2368 only, distance < 70) |
| dash back (+0x176 = 1) | 2.0, f2450-2516 = 67 frames, then 0 | +0x574 = 2.0 [2.0] | yes | mv1/mv3, mv2 |
| dash left / right (+0x176 = 2 / 3, obj+0x188 = 2 / 3) | 2.9 (vx ∓2.9), f2060-2126 and f2200-2266 = 67 frames each, then 0 | +0x56C = 2.9 [3.5] | yes | ds1/ds2 |
| dash phases obj+0x17E | 0: 13 frames, 1/2/3: 8 frames each, 4: 30 (31 for the forward dash) | — | — | mv1/mv3, ds1/ds2 |
| dash heat obj+0x1F0 (turbo held 5 frames, f2300-2304) | 40, 79, 118, 157, 160, then 120 (f2305), then −1 per frame | +0x60C = 40 [30], +0x610 = 120 [120] | step 40 yes; the clamp to 120 is not immediate: with turbo held f2300-2367 (mvb1 = mvb2) the heat stayed 160 on f2304-2309 and was 120 at f2310. The rule is **unknown** | mv1/mv3, ds1/ds2 |
| stick turn (L back + R forward, f2060-2119) | obj+0x10A = 3, 7, 13 … 213 (f2075), 240 (f2076), then +1 about every 2 frames up to 260 (f2119); yaw obj+0x184 += obj+0x10A each frame (0x5C7 → 0x6B8 = +241 at f2077) | +0x514 = 480 [496] | yes: every value equals trunc(480·(c/1536)²), c = stick hold counter (+64 per frame, the hold-counter step +0x4A8 = 64 [100], up to 0x440, then +1) | mv1/mv3 |

Notes on the table:
- Walking speed in position units is obj+0x1C4 × the stick command, and the command ramps up. Back walk at f2119:
  vz/1.7 = 0.8836 = 1131/1280. 1131 is the hold counter after 60 frames (16 frames at +64 to 0x400, then +64, then
  +1 per frame). This uses the notes.md formula forward = (Y_L + Y_R)/5120 with Y = 2·c.
- During walk start (15) the frame-to-frame position change is not equal to vx/vz (for example f2224: dx −0.85, vx
  −0.52). What adds the rest is **unknown**.
- Why +0x514 is chosen for the stick turn: 0x26B04-0x26B8C picks +0x514 when neither turbo timer (obj+0x142/+0x143)
  is set and obj+0xA0 != 0. obj+0xA0 was 1 at the start of the fight (shR1, shC1).

## Weapons (parameters, spawn routines, measured)

### Parameters (block 0xEAA0)

| offset | meaning | Dorkas [Temjin] |
|---|---|---|
| +0x5B0/+0x5B4/+0x5B8 | close range R/L/C | 60 / 30 / 50 [55/15/100] |
| +0x5BC/+0x5BE/+0x5C0 (s16) | close angle R/L/C | 0x3800 / 0x4200 / 0x2000 [0x3000/0x3000/0x4000] |
| +0x5D0/+0x5D4/+0x5D8 | heat per shot R/L/C | 15 / 240 / 280 [10/300/180] |
| +0x5DC/+0x5E0/+0x5E4 | heat max R/L/C | 250 / 240 / 280 [300/580/360] |
| +0x488/+0x48C | R fire sound | 4630 / 4670 = 0x1216 / 0x123E [0x1200/0x1228] |
| +0x5A4 | speed used by the action-30 routine (below) | 2.0 [3.45] |
| +0x448 | **unknown** | 0.85 [1.0] (Dorkas is the only id 0-7 with a value other than 1.0) |

L heat per shot equals L max (240 = 240), and C heat per shot equals C max (280 = 280). Ready bit 0 is
heat ≤ max − cost, so each of these two weapons is ready again only when its heat is back at 0.

### Per-machine code pointers (params.py 3a0 450)

| offset | Dorkas | what (from the callers in weapons.md / moves.md) | read here |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x5E360 / 0x5E5A0 | R shot, stand / walk | 0x5E360 measured |
| +0x3B0 / +0x3B4 | 0x5E8C0 / 0x5EA80 | L shot, stand / walk | 0x5E8C0 measured |
| +0x3B8 / +0x3BC | 0x5EE30 / 0x5EED0 | obj+0x170 = 5, stand / walk | no |
| +0x3C0 / +0x3C4 | 0x5EC70 / 0x5ED40 | obj+0x170 = 4, stand / walk | no |
| +0x3C8 | 0x5EF90 | action 1 (both shots) | measured |
| +0x3CC/+0x3D0/+0x3D4 | 0x61660 / 0x61890 / 0x61B90 | dash shots (+0x174 = 1/2/3) | no |
| +0x3D8..+0x3E0 | 0x60FA0 / 0x611B0 / 0x61430 | **unknown** | no |
| +0x3E4/+0x3E8/+0x3EC | 0x5FBD0 / 0x5F8F0 / 0 | close-range R/L/C (actions 2/3/4); C is 0, so no action 4 | no |
| +0x3F0..+0x41C | 0x601C0 0x5FE80 0x60020 0x60390 0x60560 0x60620 0x60920 0x607B0 0x60860 0x60700 0x609E0 0x60C80 | +0x180 request routines (moves.md) | no |
| +0x420 | 0 | (action 40 routine: none) | — |
| +0x424/+0x428/+0x42C | 0x5F360 / 0x5F160 / 0x5F540 | action 14 R/L/C | no |
| +0x430 | **0x5F720** | action 30 (Dorkas only, see below) | yes |
| +0x434 / +0x438 | 0x6D3A0 / 0x6D850 | called from 0x33440 (notes.md) | no |
| +0x43C / +0x440 | 0x44610 / 0x44730 | +0x440 is called by action 41 (moves.md) | no |
| +0x444 | **0x5E000** | weapon gauges | yes |

### Gauge routine 0x5E000 vs Temjin 0x4B050

The two listings are the same except for two points:
1. The order. Dorkas does the −1 decay (0x5E00C-0x5E058), then adds the cost for each fire flag (0x5E05C-0x5E0A0),
   then clamps to max (0x5E0A4..). Temjin clamps before it adds.
2. At the end, if **obj+0x1B0 != 0, the L ready byte obj+0x1DD = 0** (0x5E34C-0x5E354).

obj+0x1B0 is set to 1 by every Dorkas L spawn routine (0xACDF4 ...). The L move handler clears it when it frees the
slot (0xAB004). So the L weapon cannot fire while its projectile is out. Measured (sh1): +0x1B0 = 1 at f2069, 0 at
f2219.

### Spawn routines (tables 0xBD8A0 / 0xBD990 / 0xBDA80, entry 4)

The case order is the one in 0xBFA20: default, action 31 with obj+0x188 = 0, action 31 with another obj+0x188,
action 31 with obj+0x188 = 1, action 24, action 14.

| channel | routines | kinds | slots (base, count to 0xBFCF0) | flags / init |
|---|---|---|---|---|
| L | 0xACD90, 0xACE00, 0xACE70, 0xACEE0, 0xACF50, 0xACFC0 | 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54 (79-84) | slot 0 only (obj+0x200, 1) | 0x2008. Init 0xAAA20 (g3 = 3). Sets obj+0x1B0 = 1 |
| R | 0xAD030 | 0x55 (85) | slots 1-11 (obj+0x220, 11) | 8. Init 0x9EA80 (g3 = 2) |
| R | 0xAD090 | 0x56 | same | init 0x9EC80 |
| R | 0xAD0F0 | 3 × 0x57, headings h, h+0x1000, h−0x1000 | same; only when 0xBFD50 (used-slot count) ≤ 8 | 0x2008 / 0x2000 / 0x2000 |
| R | 0xAD480 | 0x58 | same | init 0x9EC80 |
| R | 0xAD4E0 | 3 × 0x59 (same spread as 0xAD0F0) | same | |
| R | 0xAD870 | 0x5A | same | init 0x9F080 |
| C | 0xAD8D0 (default) | 6 × 0x5B and 2 × 0x61 | slots 12-31 (obj+0x380, 20); only when none of the 20 is in use (0xAD8F0) | see below |
| C | 0xADEB0, 0xAE4A0, 0xAE7B0, 0xAEC70, 0xAF280 | 0x5C/0x62, 0x5D/0x63, 0x5E, 0x5F/0x65 and others | same | **not read** in detail |

0xBFD50 (g0 base, g1 n) counts the slots among the n whose kind byte is not 0 (code 0xBFD50-0xBFDA4).

Kinds (ROM 0x13B3F8 motion, 0x13A728 damage, 0xBDB70 handlers; +0x08 printed as an int):

| kind | move / 2nd handler | speed +0x00 | +0x04 / +0x08 | turn +0x0C/+0x0E | vy0 / dvy | life +0x1C | damage base / per dist / min / max |
|---|---|---|---|---|---|---|---|
| 0x4F (L default) | 0xAAC30 / 0xAB670 | 4 | 16 / 128 | 0xE0 / 0x138 | 0 / 0 | 150 | 180 / 0 / 0 / 999 |
| 0x50-0x54 (L other cases) | 0xAAC30 | 6, 4, 4, 1, 10 | | | | 150,150,150,350,24 | 225, 140, 140, 120, 80 |
| 0x55 (R default) | 0xA47B0 / 0xAB8F0 | 2 | 13 / 120 | 0x50 / 0x60 | | 75 | 112 / −0.2 / 60 / 100 |
| 0x57 / 0x58 | 0x9F910 | 2.5 | 7.5 / 72 | | | 150 | 52 / −0.2 / 30 / 50; 62 / −0.2 / 40 / 60 |
| 0x5B (C) | 0xAB0F0 / 0xAC3D0 | 4 | | | 1.8 / −0.06, +0x18 = 0.6 | 0 | 225 / 0 / 0 / 999 |
| 0x61 (C) | 0xAB370 / 0xACA00 | 4 | | | 1.8 / −0.06, +0x18 = 0.6 | 0 | 180 / 0 / 0 / 999 |

### Measured shots while standing (fight start, distance 120, obj+0xA0 = 1)

The press is at f2060. The shot latch and obj+0x170 change 2 frames later (f2062), as for Temjin. The action stays 0
for L and R. All three runs pairs agree. (Verifier: shR1 = shR2; the left-shot runs shL1/2/3 and both-shot runs
shC1-6 diverged in the opponent's movement; the values below were taken where at least two agree, see marks.)

| | left shot (sh1/sh2) | right shot (shR1/shR2) | both shots (shC1/shC2) |
|---|---|---|---|
| state | obj+0x170 = 3 at f2062 (0x38A5C); routine 0x5E8C0; counter obj+0x178 1..51; fire flag obj+0x1AC at counter 8 (f2069, 0x5E9DC); obj+0x170 = 1, counter 0 at f2113 (0x5EA6C) | obj+0x170 = 2 at f2062 (0x388A0); routine 0x5E360; counter 1..9, 0, 1..29, 0, 1..9; fire flag obj+0x1AB once at f2072; obj+0x170 = 1 at f2111 (0x5E56C) | action 1 f2060-2114 (55 frames, → 0 at f2115); routine 0x5EF90; fire flag obj+0x1AD at f2075 |
| heat | obj+0x1EA = 240 at f2069, then −1 per frame | obj+0x1EC = 15 at f2072, then −1 | obj+0x1EE = 280 at f2075, then −1 |
| spawn | kind 0x4F, slot 0, flags 0x2008, f2069 | kind 0x55, slot 11, flags 8 → 0x2008 (homing bit set at 0x9EBC4), f2072 | f2075: kind 0x5B in slots 25, 26, 27 (heading yaw − 0xE00) and 29, 30, 31 (yaw + 0xE00); kind 0x61 in slots 24 and 28 |
| speed | 4.000 at age 1 and 2, then +0.125 per frame (age 83: 14.125) (shL1 = shL3) | 2.000 at age 1-2, then +0.1083 per frame (age 75: 9.908) | 0x5B: horizontal 4.0 (step (1.3476, 3.7662)); vy0 0.6 / 1.2 / 1.8 by slot, −0.06 per frame |
| flight | heading/pitch (slot +0x08/+0x06) change every frame, pitch by up to 0x138 (= kind +0x0E); that the change is toward the opponent is **unknown** (not compared) | homing: heading step up to 0x50 per frame (kind +0x0C) | 0x5B: arc. 0x61: starts with vy 0 (1.8 − 3·0.6) and goes down |
| end | f2153 (age 83) (shL1 = shL3; f2145 in shL2): the test against the 0x6FA10 result at 0xAAE58 (called a floor query in other sections; 0x6FA10 is **unknown** in functions.md) sent it to 0xAAE7C (flags |3 at 0xAAEC0); return phase (slot +1 = 1, age from −1); each frame the projectile moves 1/(64 − age) of the way to the robot in x and z (0xAB00C-0xAB0C0); horizontal step 10.3477 per frame in shL3, 10.3385 in shL1 (runs disagreed; depends on the robot's position); slot freed at age 64, f2219 (0xAB000), +0x1B0 cleared (0xAB004) (shL1 = shL3; f2211 in shL2) | at age 75 (= life) flags 0xA000 (end state) and age 31 counting down (f2148, 0xA48A0/0xA48AC); freed f2180 (0xA4B84); no hit | 0x5B: end state 0x8010 on floor contact (f2109 / 2125 / 2143 for vy0 0.6 / 1.2 / 1.8), bit 11 45 frames later, freed 16 frames after that (0xAB254). 0x61: end state f2096 (slots 24 and 28), then pairs of new 0x61 projectiles in free slots at f2104, 2112, 2120, 2128, 2136, 2143, 2151 (slot byte +1 = 1..7; gaps 8 except 7 before f2143); frees at 0xAB5E8 came 32 frames after the end state for the first pair (f2128) and 32 frames after the start for the chain pairs except the f2136 pair (freed f2167, 31) (shC4 = shC6; why the 7/31 is **unknown**) |
| hits | — | — | flag bit 10 (0xBED98) on slots 28 (f2097), 22 (f2116), 29 (f2119) |

The same right shot with the opponent out of view (sh1/sh2, f2400, distance 370, obj+0xA0 = 0) went straight along
the yaw with flags 8. It reached the end state at age 75 (f2488) and was freed at f2520. The speed increase per
frame matched kind +0x04 / +0x08 in both measured kinds (16/128 = 0.125, 13/120 = 0.1083). That is a numerical
match only. The copro curve (cmd 63) was not decoded.

## Dorkas-only code path: action 30 (param +0x430 = 0x5F720)

- **Trigger** (0x384D0-0x385A0): machine id 4; obj+0x1B0 = 0 (no L projectile out); ready bit 0 set on all three
  weapons (0x1DF, 0x1DE, 0x1DD); action 0/15/16/17, 2..13, or 1 with obj+0x17A **≤ 6** (0x38524-0x38530 branches
  to the accept path 0x38554 when +0x17A ≤ 6; corrected by the verifier; moves.md has the same wrong "> 6"). The stick code obj+0x108 must be
  **4** = left code 0 (up) and right code 4 (down), changed at most 6 frames ago (obj+0x134 ≤ 6). The both-shots
  timer obj+0x13A must be > 0xF9, and param+0x430 != 0. It sets action 30 and clears +0x178/+0x17A/+0x17E/+0x1B2.
- **Measured** (a30a = a30b): input L up + R down f2060-2100 with both shots f2062-2064. Action 30 started at
  f2062 (0x38590) and action 0 came at f2186 (0x5F7AC), 124 frames.
- **0x5F720 per frame** (code): counter obj+0x17A +1 (only while obj+0x1DB and obj+0x1DC ≤ 0xF9). When it is > 118:
  action 0, obj+0x170 = 1. At counter 6: obj+0x1AE = 5. At 100: obj+0x1AE = 6. From counter 20 to 99: sub-state
  obj+0x1B2 = 13 (turn toward the opponent), speed obj+0x1C4 = **param+0x5A4 (2.0)**, obj+0x19C = 1, obj+0x1AF = 3.
  From 30 to 99, if obj+0x1DB == 0: obj+0x1B4 = 0x4AFC0, obj+0x1C0 = obj+0x84 (angle to the opponent),
  obj+0x1B8 = 0.9, obj+0x1BC = 16, obj+0x1BE = sound 0x1215 (0x123D when obj+0x68 != 0). **Every frame the three
  heats are set to their max** (+0x5DC/+0x5E0/+0x5E4 at 0x5F8D4-0x5F8E4), so no weapon is ready during action 30.
- Measured: speed 2.0 with sub-state 13 written on 85 frames (f2081-2165). That is counter values 20..99 plus 5
  frames (f2123-2127) right after the hit on which the counter did not advance. The code stalls it while
  obj+0x1DB/+0x1DC > 0xF9. Which of the two was set was not logged. Heats 250/240/280 were rewritten every frame
  and read 249/239/279 after the gauge decay. The yaw turned toward the opponent. **The opponent's health
  0x5042A0 went 1000 → 725 at f2122** (0x34470, the damage apply in 0x33440). Which code made that hit record was not
  logged. The fields +0x1B4..+0x1C0 look like the 0xDFCB0 hit path (damage.md: the attacker's +0x1C0 is the hit
  angle), but that link is **not verified**.

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x5E000 | dorkas_weapon_gauges | Dorkas param+0x444: heat/ready/gauge for R/L/C; adds before it clamps; clears L ready while obj+0x1B0 | code; sh1 |
| 0x5E8C0 | dorkas_lshot_stand | param+0x3B0: counter obj+0x178, L fire flag at 8, ends after 51 | code 0x5E9D4/0x5EA6C; sh1/sh2 |
| 0x5E360 | dorkas_rshot_stand | param+0x3A8: R fire flag, ends obj+0x170 = 1 at 0x5E56C | code; shR1/shR2 |
| 0x5EF90 | dorkas_act1_cshot | param+0x3C8: action 1, C fire flag (0x5F094), back to action 0 (0x5F138) | code; shC1/shC2 |
| 0x5F720 | dorkas_act30 | param+0x430: the action-30 routine described above | code; a30a/a30b |
| 0xACD90 | dorkas_spawn_l | kind 0x4F in slot 0, flags 0x2008, init 0xAAA20, obj+0x1B0 = 1 | code; sh1 |
| 0xAD030 | dorkas_spawn_r | kind 0x55 in slots 1-11, flags 8, 0x9EA80 | code; shR1 |
| 0xAD8D0 | dorkas_spawn_c | 6 × kind 0x5B + 2 × kind 0x61 in slots 12-31 when all 20 are free | code; shC1 |
| 0xAAC30 | dorkas_proj_move_l | move handler kinds 0x4F-0x54 (0xBDB70 entries 0x4F-0x54): steered flight (target of the steering **unknown**); 0x6FA10 test or y > 1000 → return to the robot over 64 frames; frees the slot and clears obj+0x1B0 | code 0xAAC30-0xAB0D8; sh1 |
| 0xBFD50 | proj_count_used | number of non-zero kind bytes among n slots | code |

## Open questions

- The routines that were not read: 0xAAA20 (L init), 0xA47B0 (R move), 0xAB0F0 / 0xAB370 (C moves, the 0x61 chain
  rule), 0x9EC80, 0x9F080. Also the walk, dash, close-range and action-14 shot routines, and +0x434..+0x440
  (0x6D3A0, 0x6D850, 0x44610, 0x44730).
- Why the L projectile reached the floor at age 83 in sh1 (it was homing on the opponent at that time).
- Where the 275 damage in action 30 comes from (0xDFCB0 path not logged). What obj+0x1AE/+0x1AF/+0x19C and
  +0x1B4..+0x1BE mean.
- param+0x448 (0.85 for Dorkas only).
- The extra position change during walk start (15) beyond vx/vz.
- Dash heat reached 160 before the clamp to 120 (one frame at f2304 with turbo released at f2305; f2304-2309 with
  turbo held, mvb1/mvb2). What triggers the clamp in 0x25C50 was not traced.
- Dash phase 4 lasted 31 frames forward and 30 in the other three directions. The cause is not traced.
