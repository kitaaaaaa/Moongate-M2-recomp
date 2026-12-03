Verified by an independent check: 64 claims re-checked (parameters/kind/spawn tables with tools/params.py and ROM reads; code of 0x651D0, 0x4B050, 0x65970, 0x65500, 0x660F0, 0xB5C80, 0xB6E80, 0xB7670, 0xB3BB0, 0xB7C70, 0xBFD50, 0x9EA80, 0x26B8C-0x26BE8; runs m7balbasv_wfw1/wfw2, wbk1/wbk2, wlf1/wlf2, jmp1/jmp2, dfw1/dfw2, dlf3/dlf4, dhf1/dhf2, trn1/trn2, sL1/sL2, sR1/sR2, sC1/sC2/sC3 (sC1 diverged from f2211, sC2 = sC3), all agreeing on the machine select); changed: start position (base z is −60.0, −60.5 is obj+0x1C), walk-start fwd vz (peaks then falls), dash fwd vz (not constant: 1.3 from f2148), dash+turbo speed at f2140, pod free age, pod-shot hits (runs disagreed), 0xB7C70 spawn kind (= pod kind + 6, not always 175), right-shot repeat condition. Not re-run: walk right, dash back/right, pod positions, projectile speed curves, L/C hit records, cursor-move frames, 0xA47B0.

# Machine id 7 (VR.BAL-BAS-BOW, select cursor 5) as the player

Sources: code (tools/pseudoc.py, listings in work/scratch/m7balbas/) and two-board runs (tools/run2.sh through
work/scratch/m7balbas/r.sh, which adds the select script and logs player-object writes; tables made with
work/scratch/m7balbas/tab.py, slots.py, dyaw.py). Every measured value below was seen in two runs with the same script
(names given as `x` / `y`); where two runs disagreed a third was run and the majority is given. Parameter block
0x19270[7] = **0x15730**. Opponent: stage-1 CPU TEMJIN (id 0). Anything not established is **unknown**.

## Selecting the machine

Script (board 0, besides run2.sh's coin f1600 / start f1700): `1690-1775:in2=bf;1800-1802:in2=fe;1830-1832:in2=fe`.

- Cursor moves 1..5 at f1690, 1710, 1730, 1750, 1770 (0xCE324); the start press at f1700 is ignored (move cooldown).
- Right shot at f1800 confirms: **0x503A98 = 7 written at f1800 by 0xCE4FC** (run m7balbas_sel1, and every run below,
  e.g. m7balbas_wfwb, m7balbas_jmpb).
- Second right shot at f1830 leaves the select: state 5 f1830 (0xCE754), 8 f1833, 9 f1974, **10 (fight) f2094**
  (0x1A304) (m7balbas_sel1, m7balbas_wfwb, m7balbas_jmpb, m7balbas_sCb).
- At fight start: player health obj+0x1D0 = **600** (= param +0x44C), base position obj+0x8/+0xC/+0x10 = (0, 0, **−60.0**) (body point obj+0x14/+0x18/+0x1C = (0, 15.73, −60.5); verifier runs m7balbasv_wfw1/wfw2, jmp1, trn2 at f2094),
  distance obj+0x7C = 120, yaw 0 (m7balbas_idle1, all runs). The CPU opponent starts moving at about f2170, so all
  inputs below start at **f2100**.

Note on position fields: obj+0x8/+0xC/+0x10 is the base position (obj+0xC = 0 on the ground, rises by vy in a jump).
obj+0x14..+0x1C is a copro-transformed body point (written at 0x355CC from copro cmd 22/21/20 + 32 with the angles at
0x562430..), which includes animation offsets (standing y 15.5..16.5, crouch 9.5). Horizontal steps of both equal
the logged vx/vz.

## Measured values vs. parameters

"step" = per-frame base-position change; it equals the vx/vz the action writes (obj+0x1C8/+0x1CC), i.e.
speed scalar obj+0x1C4 × the stick command (obj+0xF4/+0xF8, from the hold counters, not yet 1.0 in these runs) ×
the distance factor when obj+0x7C < 100 (notes.md). The parameter is compared with obj+0x1C4.

| quantity | value (measured) | parameter (offset, value) | match | source |
|---|---|---|---|---|
| health at start | 600 | +0x44C = 600 | yes | idle1, all runs (dump/log) |
| walk start fwd (action 15, obj+0x188 = 0) | +0x1C4 = 2.2; vz 0.089 (f2100) rising to 1.791 (f2121), then falling to 1.523 (f2131) while d < 100 (verifier wfw1/wfw2) | +0x534 = 2.2 | yes | m7balbas_wfwa / wfwb f2100-2130 |
| walk start back (188 = 1) | 2.6; vz −0.106 → −2.137 | +0x538 = 2.6 | yes | wbka / wbkb |
| walk start left / right (188 = 2 / 3) | 2.5; vx ∓0.141 → ∓2.143 | +0x530 = 2.5 | yes | wlfa / wlfb, wrta / wrtb |
| walk start duration | **31 frames** (15 at f2100 by 0x37228 → 16 at f2131 by 0x306CC), all four directions | animation length: ends when +0x17A ≥ (u16 at anim param[+0x7C + dir·8] +4) − 1 (0x306B4); the animation data is outside prog.bin | n/a (Temjin: 15) | all eight walk runs |
| walk fwd (action 16) | +0x1C4 = 1.4 (×(d+130)/200 once d < 70: 1.369 at d 65.6, f2150); step 0.95 → 0.73 (d < 100) | +0x540 = 1.4 | yes | wfwa / wfwb f2132-2179 |
| walk back | 1.75; step 1.440 (f2132) → 1.504 (f2179) | +0x544 = 1.75 | yes | wbka / wbkb |
| walk left / right | 1.7; step 1.458 → 1.521 | +0x53C = 1.7 | yes | wlfa / wlfb, wrta / wrtb |
| walk stop (17) | 32 frames (f2180 0x374E4 → 0 at f2212 0x309F8), +0x1C4 = 0 | animation length (0x309E4) | n/a (Temjin 15) | all walk runs |
| obj+0x188 | 0 fwd, 1 back, 2 left, 3 right (written with action 15) | | | all walk runs |
| jump crouch (22) | 5 frames (f2100 0x381E4 → 23 at f2105 0x30B58) | animation length (0x30B4C); vy preset +0x614 (0x30BA0) | n/a | m7balbas_jmpa / jmpb (outward levers `in1=7f,in2=bf` f2100-2199) |
| jump initial vy | **2.7** (obj+0x150 from f2100; first rise step +2.64) | +0x614 = 2.7 | yes | jmpa / jmpb |
| gravity | **0.06**/frame (vy 2.64, 2.58, 2.52 …) | +0x62C = 0.06 | yes | jmpa / jmpb |
| apex height (obj+0xC) | **59.4** at f2149-2150 (vy 0) | 0.06·(1+…+44) = 59.4 | yes | jmpa / jmpb |
| air speed scalar (23/24) | +0x1C4 = 3.5 (no stick input) | +0x54C = 3.5 | yes | jmpa / jmpb |
| rise / fall / landing | 23 f2105-2152 (47 frames, → 24 at 0x377B0 with vy −0.12); 24 f2152-2196 (44, → 25 at 0x37860); 25 f2196-2205 (9, → 0 at 0x30F6C) | | | jmpa / jmpb |
| frames in the air | obj+0xC > 0 from f2106 to f2194 (89 frames); fall vy reaches −2.70 | | | jmpa / jmpb |
| dash fwd speed (31, +0x176 = 0) | +0x1C4 = **2.3** for the whole dash; vz = 2.3 to f2147, then **1.3** from f2148 (d 9.6, close to the CPU; cause **unknown**) (verifier dfw1/dfw2, same in dfwa) | +0x570 = 2.3 | yes | m7balbas_dfwa / dfwb (`in1=dd,in2=dd` f2100-2104) |
| dash back (+0x176 = 1) | 2.7 | +0x574 = 2.7 | yes | dbka / dbkb (`ed`) |
| dash left / right (+0x176 = 2 / 3) | 3.5 (vx ∓3.5) | +0x56C = 3.5 | yes | dlfa / dlfb (`7d`), drta / drtb (`bd`) |
| dash duration, lever released | **71 frames**: 31 at f2100 (0x370D0), phase +0x17E 1/2/3/4 at f2125/2130/2135/2140 (0x316FC), → **0** at f2171 (0x316CC); same in all four directions; +0x1C4 constant through phase 4 (vx/vz constant in the left dash, verifier dlf3/dlf4) | phase lengths from animations (data **unknown**) | n/a (Temjin ~99) | dfw/dbk/dlf/drt a+b |
| dash fwd, lever + turbo held f2100-2249 | 31 → **33** at f2140 (0x31684, end of phase 3) → **16** at f2153 (0x37B44; 33 lasted 13 frames; +0x1C4 = 1.817 at f2140, not explained (**unknown**), then +0x540·(d+130)/200 from f2141, e.g. 1.0986 at d 26.95; verifier dhf1/dhf2) → 17 at f2250 → 0 at f2282 | +0x540 in 33 | yes | m7balbas_dhfwa / dhfwb |
| dash heat | 0x27578 adds +120 on every frame the dash input is held, 0x26F78 −1, 0x26F9C clamps to 120 at the next frame: effective heat **120** after the input ends, then −1/frame to 0 (f2105 120 → f2225 0 in the tapped runs); gauge obj+0x1E8 = (120 − heat)·100/120 | +0x60C = 120, +0x610 = 120 | yes | dfwa / dfwb, dhfwa / dhfwb |
| stick turn (L back + R fwd, `in1=ef,in2=df` f2100-2199) | yaw obj+0x184 step = turn rate obj+0x10A each frame: 2, 4, 8 … 220 (f2119) … 229 (f2140); **611 from f2141**, rising to 680 (f2199), then decaying after release (658 f2200 … 375 f2215) | rate = int(v²·param), v from the hold counters (0x26B9C/0x26BF8): **+0x514 = 480** while obj+0xA0 = 1 (until f2140, 0x26B8C), **+0x50C = 1280** after obj+0xA0 became 0 at f2140 (yaw 0x1885; 0x26BE8) | yes (611/229 = 1280/480 within the truncation) | m7balbas_turna / turnb |
| turn input action | 15 at f2100 (0x37228), 0 at f2101 (0x38658) | | | turna / turnb |

## Weapons (standing, distance 120, no close-range flag)

| quantity | left shot (`in1=fe` f2100-2102) | right shot (`in2=fe`) | both (`in1=fe,in2=fe`) |
|---|---|---|---|
| runs | m7balbas_sLa / sLb / **sLc** (a and b diverged from f2182, CPU movement; c = b) | m7balbas_sRa / sRb (identical up to f2181; all values below are before that) | m7balbas_sCa / sCb (identical logs) |
| obj+0x170 / action | 3 at f2102 (0x38A5C) → 1 at f2157 (0x65B74); action stays 0 | 2 at f2102 (0x388A0) → 1 at f2130 (0x656F8) | action **1** at f2100 (0x38B40, +0x170 = 0) → 0 at f2152 (0x661FC, +0x170 = 1) |
| routine | +0x3B0 = 0x65970: three phases by obj+0x17C (anims 0x493A0/0x493A8/0x493B0); counter obj+0x178 0..11, 0..31, 0..11 measured | +0x3A8 = 0x65500: phases by +0x17C (anims 0x49320/0x49328/0x49330); counter 0..8, then 0..9 twice | +0x3C8 = 0x660F0 (action 1): phases +0x17E with anims at 0x49480 |
| fire flag | obj+0x1AC = 1 at f2134 (phase 1, counter 20, 0x65A68) | obj+0x1AB = 1 at f2111 (phase 1, counter 0, 0x655A8) | obj+0x1AD = 1 at f2111 (phase +0x17E becomes 1, 0x6613C-0x661BC) |
| fire sound | 0x1205 (0x122D if obj+0x68 ≠ 0) sent by 0x65A90, stored in obj+0x1FC | param +0x488 = 0x1218 / +0x48C = 0x1240 (sent by 0x33440, weapons.md) | 0x1219 / 0x1241 sent by 0x661E4 |
| heat added | obj+0x1EA 0 → **60**, −1/frame (0 at f2194); gauge obj+0x1E2 75 | obj+0x1EC → **40**; gauge obj+0x1E4 90 | obj+0x1EE → **420**; gauge obj+0x1E6 0 |
| parameter | +0x5D4 = 60, max +0x5E0 = 240: (240−60)·100/240 = 75, yes | +0x5D0 = 40, max +0x5DC = 400: 90, yes | +0x5D8 = 420, max +0x5E4 = 420: 0, yes |
| spawn routine (default entry of 0xBD8A0/0xBD990/0xBDA80 for id 7) | 0xB5C80 | 0xB6E80 | 0xB7670 |
| kind / slot | kind **157** (0x9D), slot **9** (slots 0-9, highest free) | kind **163** (0xA3), slot **21** (slots 10-21) | two kind **169** (0xA9) objects in slots **22 and 23**, flags 0x2288 / 0x2208 |
| spawn flags | 0x2008 (bit 13 homing set by 0x9EA80 because obj+0xA0 = 1) | 0x2008, bit 13 cleared at age 1 (kind lifetime 0) | see the pods below |
| speed | aux+0x14: 1.0 at age 0-1, +0.0469/frame, 4.0 from age 64 (= kind +0 1.0 + +4 3.0·age/+8 64) | 4.5, +0.0703/frame (4.5 + 4.5·age/64), 5.766 at age 19 | — |
| flight / end | homing toward the CPU; **hit the CPU at f2186** (age 52; flags 0xA400, end countdown 31 → freed f2218) in sLb and sLc; in sLa it ended at f2237 (flags 0xA002, floor-type bits) and was freed f2269 (runs disagreed: a ≠ b = c) | **hit the CPU at f2131** (age 20, flag bit 10, slot freed the same frame) | — |
| hit record on the CPU | +0x4A = 80, +0x48 = 0x99D (slot 9, kind 0x9D); CPU health 850 → 770 | +0x4A = 93, +0x48 = 0x15A3; 850 → 757 | first kind-175 hit at f2221: +0x4A = 99, +0x48 = 0x1EAF (slot 30); 850 → 751 |
| damage table (kind) | 157: base 80, per-dist 0, [0, 999] → 80 | 163: base 102.5, per-dist −0.1, [50, 100] → 93 | 175: 101.5, −0.05, [80, 100] → 99 |

The CPU TEMJIN had health **850** at the start of these fights (dump of m7balbas_idle1, obj 0x5040D0 +0x1D0/+0x1D2 =
850), not 1000; the code that sets it was not traced here. The hits were applied unscaled (fight counter < 1440,
damage.md step 1).

### Centre weapon pods (kind 169, move handler 0xB3BB0)

Measured (sCa / sCb): both pods rise 1.0 per frame from f2111 (age 0-31), move to about (−55.5, 40.0, 80.0) for slot
22 by age 96 (what that point is relative to the CPU was not logged), stay there to about age 127, then return to the
robot and are freed at **f2303** (code: when the slot age +4 equals 0xBF, 0xB4088), when obj+0x1B0 is cleared (0xB4094) (verifier sC2/sC3). Code (0xB3BB0): phase in slot
byte +1 switches at age 31, 0x5F (95), 0x7F (127); in phase 2 (hover) it aims with copro cmd 37 and calls **0xB7C70**
when (age & 7) == 3 for the pod without flag bit 7, == 7 for the pod with it; phase 3 moves the pod back to the
robot over (192 − age) frames and frees it at age 0xBF.

- 0xB7C70 spawns kind = calling pod's kind + 6 (0xB7CBC; so **175** (0xAF) for the kind-169 pods) into slots **24-31** (base obj+0x500, count 8; aux 0x565740 when the robot is 0x503AD0, else 0x565CC0). It is also called by 0xB40B0 / 0xB45C0 (kinds 172/173). Measured: 8 shots
  at f2211, 2215, 2219, 2223, 2227, 2231, 2235, 2239 (every 4 frames, alternating pods), in slots 31, 30, 29, 31,
  30, 28, 31, 29; speed 4.8 rising 0.025/frame (kind 175: 4.8, +4 = 1.2, +8 = 48); one hit at f2221 (runs disagreed: verifier sC2 = sC3 = sCa/sCb as stated; sC1 fired into slots 31, 30, 31, 30, 31, 30, 29, 31 and hit at f2217, 2221, 2224, 2229, 2236, 2244, ...).
- While obj+0x1B0 ≠ 0 the gauge routine clears all three ready flags (0x65440-0x65450): measured obj+0x1DD/+0x1DE/
  +0x1DF = 0 from f2112 to the pods' return, so no weapon can fire for 192 frames.
- 0xB7670 spawns only when 0xBFD50(slot 22, 2) == 0, i.e. both pod slots are free.

## Per-machine code (block 0x15730)

| offset | Bal-Bas-Bow | Temjin | caller / meaning (weapons.md, moves.md) |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x65500 / 0x65730 | 0x4B3B0 / 0x4B5C0 | R shot stand / walk (+0x170 = 2) |
| +0x3B0 / +0x3B4 | 0x65970 / 0x65B90 | 0x4B7F0 / 0x4B980 | L shot stand / walk (+0x170 = 3) |
| +0x3B8 / +0x3BC | 0x65F90 / 0x66030 | 0x4BC20 / 0x4BCC0 | +0x170 = 5 |
| +0x3C0 / +0x3C4 | 0x65DD0 / 0x65EA0 | 0x4BAA0 / 0x4BB50 | +0x170 = 4 (0x65680 sets 4 when +0x180 = 5) |
| +0x3C8 | 0x660F0 | 0x4C230 | action 1 (both shots) |
| +0x3CC / +0x3D0 / +0x3D4 | 0x68230 / 0x68660 / 0x68430 | 0x4E6B0 / 0x4E910 / 0x4EB20 | shot during a dash (+0x174 = 1/2/3) |
| +0x3D8 / +0x3DC / +0x3E0 | 0x688C0 / 0x68C70 / 0x68A70 | 0x4E170 / 0x4E350 / 0x4E4B0 | **not traced** |
| +0x3E4 / +0x3E8 / +0x3EC | 0x66B30 / 0x66800 / **0** | 0x4D240 / 0x4D240 / 0x4BD80 | close-range R / L / C (actions 2/3/4); no action 4 for this machine |
| +0x3F0..+0x41C | 0x67230 0x66E50 0x67050 0x67470 0x676B0 0x67780 0x67AB0 0x678F0 0x679A0 0x67840 0x67BC0 0x67EF0 | | +0x180 request routines (moves.md) |
| +0x420 | **0** | 0x4DC80 | (+0x180 = 12, both shots in action 20) |
| +0x424 / +0x428 / +0x42C | 0x665B0 / 0x663B0 / 0x66260 | 0x4C740 / 0x4C570 / 0x4C910 | action 14 R / L / C |
| +0x430 | **0** | 0x4CC80 | action 27 / +0x180 = 15 path needs it non-zero |
| +0x434 / +0x438 | 0x6E9E0 / 0x6ECE0 | 0x693A0 / 0x69670 | called from 0x33440 (**not traced**) |
| +0x43C / +0x440 | 0x447E0 / 0x448E0 | 0x430B0 / 0x432A0 | +0x440 is called by action 41 (moves.md) |
| +0x444 | **0x651D0** | 0x4B050 | weapon gauges |
| +0x484 | 0 | 1 | **unknown** (also 0 for Fei-Yen) |

### Spawn tables for id 7 (24 bytes each; entry order: default, action 31 with +0x188 = 0, action 31 other, action 31 with +0x188 = 1, action 24, action 14)

| channel | routines | kinds | slots | init |
|---|---|---|---|---|
| L (0xBD8A0 + 7·24) | 0xB5C80 0xB5CE0 0xB5FD0 0xB6400 0xB6780 0xB6B00 | 157, 158, 159, 160, 161, 162 | 0-9 (the five non-default routines first return when 0xBFD50(slots 0-9) > 8; they spawn several projectiles each, not measured) | 0xB5C80: 0x9EA80 (g3 = 3); others: copro set-up + 0xBFCF0 per projectile, flags 0x2008 / bit 13 |
| R (0xBD990) | 0xB6E80 0xB6EE0 0xB6F40 0xB72C0 0xB7320 0xB7610 | 163, 164, 165, 166, 167, 168 | 10-21 | 0x9EA80 (163), 0x9EC80 (164, 166), 0x9F080 (168); 165/167 not read |
| C (0xBDA80) | 0xB7670 0xB7740 0xB7810 0xB78E0 0xB79B0 0xB7BA0 | 169, 170, 171, 172, 173, 174 (two pods each) | 22-23 (pod shots 24-31) | 0xB3400 |

Kind table entries (ROM 0x13B3F8 + kind·0x30, damage 0x13A728 + kind·0x10, handlers 0xBDB70 + kind·8):

| kind | move / second handler | speed (+0) | curve +4 / +8 | turn +0xC/+0xE | life (+0x1C) | +0x20 | r (+0x24) | damage base / per dist / min / max |
|---|---|---|---|---|---|---|---|---|
| 157 | 0xA47B0 / 0xB4C90 | 1.0 | 3.0 / 64 | 256 / 256 | 450 | 5.0 | 5 | 80 / 0 / 0 / 999 |
| 158 | 0xA47B0 / 0xB4C90 | 2.4 | 4.0 / 64 | 256 / 256 | 450 | 0 | 5 | 96 / 0 / 0 / 999 |
| 159 | same | 0.8 | 3.2 / 64 | 128 / 256 | 320 | 5.0 | 5 | 64 |
| 160 | same | 1.0 | 3.0 / 64 | 96 / 256 | 320 | 10.0 | 5 | 40 |
| 161 | same (+0x2E = 0xE800) | 1.0 | 3.0 / 64 | 224 / 256 | 450 | 5.0 | 5 | 64 |
| 162 | same | 1.0 | 3.0 / 64 | 256 / 256 | 450 | 5.0 | 5 | 80 |
| 163 | 0x9F910 / 0xB4FF0 | 4.5 | 4.5 / 64 | 0 / 0 | 0 | 0 | 9.9 | 102.5 / −0.1 / 50 / 100 |
| 164 | same | 5.4 | 4.1 / 48 | 0 | 0 | 0 | 9.9 | 122.5 / −0.1 / 75 / 120 |
| 165 | same | 3.6 | 6.4 / 48 | 0 | 0 | 0 | 7 | 72.5 / −0.1 / 40 / 70 |
| 166 | same | 4.5 | 4.5 / 48 | 0 | 0 | 0 | 7.5 | 82.5 / −0.1 / 40 / 80 |
| 167 | same (+0x2E = 0xE800) | 4.5 | 4.5 / 64 | 0 | 0 | 0 | 9.9 | 102.5 / −0.1 / 50 / 100 |
| 168 | same (+0x2C = 0x600) | 4.5 | 4.5 / 64 | 0 | 0 | 0 | 9.9 | 102.5 / −0.1 / 50 / 100 |
| 169-171, 174 | 0xB3BB0 / 0xB5360 | 0 | | | | | 0 | 0 / 0 / 0 / 999 |
| 172 / 173 | 0xB40B0 / 0xB45C0, second 0xB5360 | 0 | | | | | 0 | 0 / 0 / 0 / 999 |
| 175, 176 | 0x9F910 / 0xB5700 | 4.8 / 4.3 | 1.2 / 48 | 0 | 0 | 0 | 5 | 101.5 / −0.05 / 80 / 100 |

The "curve" columns read the same way as Temjin's kind 7 in weapons.md; the measured speeds fit speed + (+4)·age/(+8)
up to age +8 (kinds 157, 163, 175), but copro cmd 63 itself is not decoded. 0xA47B0 (also used by kinds 67-72, 85,
86, 89, 90, 96, 145-150, 180, 187-192) ends a projectile (flag bit 15, age 31) when flag bits 9-11 are set, age ≥
kind +0x1C, or the cmd-31 distance to the opponent is < kind +0x20 (0xA4870-0xA48B4), and on the floor test at
0xA4A3C-0xA4AD0 (bits 0-1 = 3 or 2); in the end state the slot is freed when the countdown reaches 0 (measured 31 →
0 then free, sLb/sLc).

## What differs from Temjin's code path

1. **Gauge routine 0x651D0** (vs 0x4B050, diff of the listings): heat is increased by the cost **before** the clamp to
   max (Temjin clamps, then adds), so heat never exceeds max; there is **no centre close-range test** (+0x5B8/+0x5C0/
   +0x3EC); instead, while **obj+0x1B0 ≠ 0** (pods out, set by 0xB7670 at 0xB772C) all three ready flags are cleared.
2. **Left shot** is a three-phase routine (obj+0x17C) that fires at phase-1 counter 20 and sends its own sound; the
   whole shot took 55 frames (Temjin 0x4B7F0: one counter, fire at 26, 42 frames).
3. **Right shot routine 0x65500**: at the end of phase 1: if obj+0x138 ≠ 0 and obj+0x1DE bit 1 is set → action 9
   (0x655FC, +0x174 = 0); else if obj+0x138 ≠ 0 and obj+0x1DE == 1 → phase 1 again (another shot); else if obj+0x139 ≠ 0
   and obj+0x1DD bit 1 → action 9 with +0x174 = 1 (0x65650); else phase 3 (0x65670). Meaning of obj+0x138/+0x139 not
   established here. Not measured (only a 3-frame press was used).
4. **Projectiles**: L kind 157 is aimed and homing (0x9EA80, move 0xA47B0, 10 slots); R kind 163 in 12 slots; the
   centre weapon is two pods (kind 169) that fire eight kind-175 shots and lock all weapons until they return.
5. **Durations** (animation lengths from the data ROM): walk start 31 and walk stop 32 frames (Temjin 15/15), dash 71
   frames (Temjin ~99), dash-to-walk (33) 13 frames (Temjin 25), crouch 5 frames.
6. Pointers +0x3EC, +0x420 and +0x430 are 0, so action 4, the +0x180 = 12 path and the +0x180 = 15 / action 27 path
   are not available to this machine (conditions in moves.md require them non-zero).
7. Dash heat: +0x60C = +0x610 = 120, so one dash fills the heat and obj+0x1E0 (heat ≤ max − cost) allows the next
   dash only at heat 0 (120 frames after the dash input ends, measured heat 0 at f2225 in dfwa/dfwb).

## Functions (named from the code and the runs above)

| address | name | purpose | source |
|---|---|---|---|
| 0x651D0 | balbas_weapon_gauges | param +0x444 of id 7: heat / ready / gauge % of the three channels; clears the ready flags while obj+0x1B0 | code; sCa/sCb |
| 0x65970 | balbas_lshot_stand | param +0x3B0: three-phase left shot, fire flag at phase-1 counter 20, sound 0x1205/0x122D | code; sLa/sLb/sLc |
| 0x65500 | balbas_rshot_stand | param +0x3A8: right shot, fire flag at phase-1 counter 0 | code; sRa/sRb |
| 0x660F0 | balbas_cshot_act1 | param +0x3C8: action-1 routine, fire flag on entering phase 1, sound 0x1219/0x1241, action 0 at phase 6 | code; sCa/sCb |
| 0xB5C80 | balbas_spawn_l | kind 157 in slots 0-9, flags 8, 0x9EA80 (g3 = 3) | code; sLa/sLb |
| 0xB6E80 | balbas_spawn_r | kind 163 in slots 10-21, flags 8, 0x9EA80 (g3 = 2) | code; sRa/sRb |
| 0xB7670 | balbas_spawn_c | two kind-169 pods in slots 22-23 (flags 0x2208 / 0x2288, 0xB3400), sets obj+0x1B0 = 1 | code; sCa/sCb |
| 0xB3BB0 | balbas_pod_move | move handler of kinds 169-171/174: rise, travel, hover and fire (0xB7C70), return, free + clear obj+0x1B0 at age 0xBF | code; sCa/sCb |
| 0xB7C70 | balbas_pod_fire | spawns a projectile of kind (pod kind + 6) in slots 24-31 (175 for kind-169 pods); also called by 0xB40B0/0xB45C0 | code; sCa/sCb, verifier sC2/sC3 |
| 0xBFD50 | proj_count_used | number of non-free slots among g1 slots at g0 | code |

## Open questions

- Durations of walk start/stop, crouch, landing and the dash phases come from animation headers in the data ROM
  (not in prog.bin); their values are known only as measured frame counts.
- The non-default spawn routines (dash, air, action-14 shots: kinds 158-162, 164-168, 170-174) and the close-range,
  action-14 and +0x180 routines were not measured.
- What +0x3D8/+0x3DC/+0x3E0, +0x434/+0x438, +0x43C and +0x484 do.
- Where the CPU opponent's health 850 (not param 1000) comes from.
- Copro cmd 63 (speed curve) and cmd 37 are still not decoded; the speed fit above is from measurements only.
- The stick turn rate did not reach its maximum within 100 frames (680 of 1280 at f2199); hold-counter ramp per
  notes.md.
- Run nondeterminism: sL and sR runs a/b diverged at f2181/2182 (CPU movement), so the L-shot end needed a third run.
