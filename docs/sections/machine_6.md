# Machine id 6 (VR.APHARMD): parameters, measured movement and weapons

Verified by an independent check: 62 claims re-checked (runs m6apharmdv_sel1/2, wf1/2, wb1/2/3, wl1/2/3, wr1/2, j1/2,
df1/2, db1/2, dl1/2, dr1/2, t1/2, sl1/2/3, sr1/2, sb1/2, sbh1/2, sbg1/2, sbf1/2/3; parameter table re-read with
tools/params.py; code re-read at 0x25C50, 0x33440, 0x61E00, 0x62220, 0x626E0, 0x62C70, 0x62E90, 0xA47B0, 0xB28A0,
0xB2B30, 0xB2B90, 0xB2C10, 0xB30B0, 0xB32C0, 0xBFD50, kind tables); changed: jump air time 106 → 105 frames; action 4
ends at f2273 (not f2275); right projectile 9.237 at age 36 (not 35); left projectile heading is not the yaw (runs
disagreed); C slot base obj+0x5C0 (not obj+0x3C0); 0xB2B90/0xB30B0 cap the pitch at 0x800 (not "raise to ≥ 0x800");
ready bit 1 of obj+0x1DF also needs the angle (+0x5C0) and +0x3EC ≠ 0, so "action 4 because of +0x5B8" alone is
refuted; "wall branch" of the dash end rewritten as **unknown**; 0x62C70 writes +0x1B8..+0x1C0 every frame (only +0x1B4
is counter-limited); C projectile end at age 2 and "slot 31 twice" are position-dependent (other position: 20-frame
flight, second shot in slot 30); walk-command values depend on the CPU's position (diverged runs changed them).

Name from the name table 0xD4AA0 + 6·15 (notes.md). Parameter block **0x137E0** (0x19270[6]). Every value below is
from the ROM (instruction / table address) or from a measured run (tools/run2.sh, board 0 = player, obj 0x503AD0).
Each measured value was seen in two runs with the same script; where a run disagreed, a third run was made and the
majority is given, marked "(runs disagreed: ...)". Anything not established is **unknown**.

Scratch: work/scratch/m6apharmd/ (r.sh = select + script + write log of obj 0x503AD0..0x5040D0 and aux
0x565320..0x5658A0; mv.py = per-frame movement table; sl.py = per-frame projectile slots; an.py = field dump;
pseudo-C listings of the routines below).

## 1. Selecting the machine

Script (board 0, after the automatic coin f1600 / start f1700): `1690-1795:in2=bf;1820-1822:in2=fe;1850-1852:in2=fe`.
Right lever held moves the cursor at f1690..f1790 to 6; the start press at f1700 is ignored (move cooldown); the right
shot at f1820 confirms; the shot at f1850 leaves the select.

| event | frame | writer | runs |
|---|---|---|---|
| 0x503A98 = 6 | 1820 | 0xCE4FC | m6apharmd_sel1, m6apharmd_sel2 |
| 0x503A00 = 5 | 1850 | 0xCE754 | sel1, sel2 |
| 0x503A00 = 8 / 9 / **10 (fight)** | 1853 / 1994 / **2114** | 0x19A54 / 0x1A180 / 0x1A304 | sel1, sel2 |
| obj+0x64 = 6, obj+0x6C = 0x137E0, opponent obj+0x64 = 0 (TEMJIN) | dump f2400 | | sel1, sel2 |
| health obj+0x1D0 = 1100, +0x1D2 = 1100, +0x1D4 = 11 | dump f2400 | | sel1, sel2 |

All movement/weapon runs below use the same select prefix, so the fight starts at f2114 and inputs start at f2200.

## 2. Measured values compared with the parameters

Robot at the start of the fight: position obj+0x8/+0xC/+0x10 = (0, 0, −60), yaw 0, opponent distance obj+0x7C
≈ 113 at f2199 (all runs except where noted). "step" = horizontal change of obj+0x8/+0x10 in one frame.

| quantity | value | parameter (offset, value) | source |
|---|---|---|---|
| walk start, forward: obj+0x1C4 | 3.2, action 15 for 15 frames (f2200-2214) | +0x534 = 3.2 (match) | m6apharmd_wf1, wf2 |
| walk start, back | 1.86, 15 frames | +0x538 = 1.86 (match) | wb1, wb3 (runs disagreed: wb2 diverged in the CPU's distance from f2195; the player values were the same); m6apharmdv_wb2, wb3 (runs disagreed: wb1 had the CPU at distance 105.95 at f2199 and its forward command differed from f2203: −0.1412 vs −0.1437) |
| walk start, left / right | 2.3, 15 frames | +0x530 = 2.3 (match) | wl1, wl2 / wr1, wr2 |
| walk, forward: obj+0x1C4 | 3.25 (action 16 from f2215); lower once distance < 70: 3.2338 at d = 69.00 = 3.25·(d+130)/200 | +0x540 = 3.25 (match) | wf1, wf2 |
| walk, back | 1.65 | +0x544 = 1.65 (match) | wb1, wb3 |
| walk, left / right | 2.2 (left run: 2.1627 at f2238 when d < 70) | +0x53C = 2.2 (match) | wl1, wl2 / wr1, wr2; m6apharmdv_wl1, wl3 (runs disagreed: wl2 had the CPU at 109.58 at f2199 and its side command differed from f2206: 0.3676 vs 0.3719) / m6apharmdv_wr1, wr2 |
| walk step per frame | step = obj+0x1C4 × stick command (obj+0xF8 fwd / obj+0xF4 side), checked every frame. The command never reached 1.0 in a 60-frame hold: e.g. right f2258 step 1.9439 = 2.2 × 0.8836; back f2246 1.3948 = 1.65 × 0.8453; forward peak 2.6415 at f2209 = 3.2 × 0.8255, then reduced by the distance factor (d < 100) | | wr1/wr2, wb1/wb3, wf1/wf2 |
| command ramp per frame (first frames) | forward 0.0875, back 0.0359, left/right 0.0531 | = 4 × hold-counter increase / 5120 with +0x4A8 (dir 0) = 112, +0x4B8 (dir 4) = 46, +0x4B0 (dir 2) = +0x4C0 (dir 6) = 68 (match; Temjin 100/100/80) | wf1, wb1, wl1, wr1 (and their pairs) |
| move direction obj+0x188 | 0 fwd, 1 back, 2 left, 3 right (whole walk) | | walk runs |
| walk stop | action 17 for 15 frames after release (f2261-2275), then 0 | | all walk runs |
| jump | action 22 f2200-2202 (3 frames), 23 f2203-2257, 24 f2258-2309, 25 (landing) f2310-2328 (19 frames), then 0 | | m6apharmd_j1, j2 (L left + R right held 2200-2330) |
| jump initial vy obj+0x150 | 1.6 (set f2200); first rise 1.57 at f2204 | +0x614 = 1.6 (match; Temjin 1.8) | j1, j2 |
| gravity | −0.03 per frame rising and falling (vy 1.57, 1.54 ... −1.58 at f2309) | +0x62C = 0.03 (match) | j1, j2 |
| apex height (obj+0xC) | 41.87 at f2256 | follows from 1.6 and 0.03 | j1, j2 |
| frames in the air | 105 (y > 0 from f2204 to f2308; y = −0.53 at f2309, set to 0 at f2310 with action 25) | | j1, j2; m6apharmdv_j1, j2 |
| dash forward: obj+0x1C4 = step | 4.2 every frame of action 31 (90 frames, f2200-2289) | +0x570 = 4.2 (match; Temjin 3.2) | m6apharmd_df1, df2 |
| dash forward end | 31 → **32** at f2290 at z = 318.0 (position stopped changing), written at 0x36E34 in 0x33440 after vx/vz are rewritten (0x36DC8/0x36DF0); the branch needs action 31, a value g6 within ±0xFFF (what g6 is was not traced) and +0x17E == 0, or +0x17E > 0 with +0x174 == 0; 32 for 24 frames, then 0 (f2314, 0x318C8). Whether this is a wall: **unknown**; it is not the dash length (back/side dashes ran 99 frames). Back/side dashes ended at z = −258 / x = −297 without it | | df1, df2 |
| dash back | 2.0 for 99 frames (f2200-2298), then action 0 | +0x574 = 2.0 (match) | db1, db2, db3 (CPU distance differed in all three; the player's values identical) |
| dash left / right | 3.0 for 99 frames, then action 0 | +0x56C = 3.0 (match) | dl1, dl2 / dr1, dr3 (runs disagreed: dr2 differed only in the CPU distance) |
| dash phases obj+0x17E | 0 for 9 frames, 1, 2, 3 for 22 frames each, 4 from f2275 | | df1, dl1, db1 |
| dash heat obj+0x1F0 | +30 per frame at 0x27578 on f2200-2205 (turbo held 6 frames), −1 per frame at 0x26F78, clamped to 120 at 0x26F9C (written 120 at f2205/f2206) | +0x60C = 30, +0x610 = 120 (match) | df1, df2 |
| stick turn (L back + R forward) | yaw obj+0x184 change per frame = obj+0x10A: 1, 5, 11 ... 126 (f2209), 210 (f2218) ... 270 (f2260) | obj+0x10A = int(v² × rate), v = (Y_R − Y_L)/6144 from the hold counters (rates 112 fwd, 46 back). f2260: v = 2(1171+1096)/6144 = 0.738 → 0.5446 × **+0x514 = 496** = 270 (match). f2209 (command ≥ 0.1, walk start running): v = 0.514 → 0.2645 × **+0x520 = 480** = 126 (match; Temjin +0x520 = 464 would give 122). Choice of +0x514 / +0x520 in 0x25C50 at 0x26B8C / 0x26CC4 (no turbo timer, obj+0xA0 ≠ 0, and a cmd-31 magnitude of r4/r5 below / at or above 0.1 at 0x26AF8; r4/r5 are taken to be the stick commands — not traced — the forward command was 0.258 at f2209 and 0.026 from f2222; obj+0xA0 was 1 in the log) | m6apharmd_t1, t2 |
| turn side effect | the unequal rates give a small forward command (0.026): action 15 at f2203-2217, then 0 | | t1, t2 |
| left shot (standing) | press f2200; obj+0x170 = 3 at f2202; **kind 0x8B in slot 1** spawned f2226 (counter 25 of 0x626E0), flags 0x4008, spawn point (−3.80, 22.42, −58.47), heading 0 (m6apharmdv_sl1, sl3; runs disagreed: sl2 heading 0x135F with yaw 0 and the CPU at distance ≈ 140), so the heading is not simply the yaw; its source is **unknown** | spawn table 0xBD8A0[6] entry 0 = 0xB28A0 (kind 0x8B, slots 0-1, 0x9F280 g3 = 3) | m6apharmd_sl1, sl2 |
| left projectile motion | step 4.50 per frame; vy 0.5 then −0.07 per frame | kind 0x8B: speed 4.5, vy0 0.5, dvy −0.07 (match) | sl1, sl2 |
| left projectile end | floor contact at age 35 (f2261; flags 0xC010, age set to 179 = 0xB3), bit 11 at f2393; lifetime 120 not reached; no hit record | 0x9FCA0 | sl1, sl2 |
| left heat | obj+0x1EA = 300 at f2226, −1 per frame; gauge obj+0x1E2 = 48 | +0x5D4 = 300, +0x5E0 = 580 (match: (580−300)·100/580 = 48) | sl1, sl2 |
| left shot state | obj+0x170 back to 1 at f2244 (42 frames after f2202) | | sl1, sl2 |
| right shot (standing) | press f2200; obj+0x170 = 2 at f2202; **kind 0x91 in slot 29** spawned f2211, flags 0x2008 (homing bit 13 set: obj+0xA0 ≠ 0) | 0xBD990[6] entry 0 = 0xB2B30 (kind 0x91, slots 2-29, 0x9EA80 g3 = 2) | m6apharmd_sr1, sr2 |
| right projectile motion | speed 5.3 at spawn, +0.1125 per frame (aux speed 9.237 at age 36, f2247); heading turned +0x40 per frame every frame | kind 0x91: speed 5.3, curve +0x04 = 7.2, +0x08 = 64 (cmd 63; not decoded), turn limit +0x0C = 64 (match) | sr1, sr2 |
| right projectile end | age 36 (f2248): end state via the floor/height branch of 0xA47B0 (flags 0xA002), countdown 31, slot freed f2280; no hit record. Lifetime 110 not reached | 0xA47B0 | sr1, sr2 |
| right heat | obj+0x1EC = 75 at f2211; gauge obj+0x1E4 = 70 | +0x5D0 = 75, +0x5DC = 250 (match: 175·100/250 = 70) | sr1, sr2 |
| right shot state | obj+0x170 = 2 until f2271, 1 at f2272 | | sr1, sr2 |
| both shots at distance ≈ 112 | **action 4** (close-range C, routine +0x3EC = 0x62C70) f2200-2272 (73 frames), 0 at f2273 (0x62D48). Ready flag obj+0x1DF = 3 before the press. Bit 1 is set at 0x620A8 in 0x61E00 when distance obj+0x7C ≤ +0x5B8 (140) **and** an angle value (g6) is within +0x5C0 (0x5200) **and** param +0x3EC ≠ 0 (0x62070-0x620AC) | +0x5B8 = 140 (Temjin 100), +0x5C0 = 0x5200 | m6apharmd_sb1, sb2; m6apharmdv_sb1, sb2 |
| action 4 effects | hit record on the opponent at f2228 written by 0xE29A0 (in 0xDFCB0): +0x4A = 450, +0x4C = 16, +0x48 = 0x0A; opponent health 1000 → 500 (0x34470). 0x62C70 wrote obj+0x1B4 = 0x4A6F0 / 0x4A704 at f2227 / f2228 (0x62E40); 0xDFCB0 reads obj+0x1B4..+0x1C0 (0xDFCF0, 0xE29AC-0xE2A28). Kind 0x97 in slot 31 at f2234 and f2250 (0xB30DC), each hit the opponent (+0x4A = 20, +0x48 = 0x1F97, 0xBF0D4) one / six frames later | | sb1, sb2 |
| both shots at distance ≈ 161 | **action 1** f2290-2357 (68 frames), then 0. Kind 0x97 in slot 31 at f2319 and f2335 (counters 30 and 46 of 0x62E90), flags 0x2008, speed 5.0 then 5.312. Re-check with a different walk (m6apharmdv_sbf1/2/3, `2200-2245:in1=bf,in2=bf;2290-2292:in1=fe,in2=fe`, robot at x = 73.5): action 1 f2290-2357 in all three, also in sbf2 where the distance was 119.56 (≤ 140) and obj+0x1DF bit 1 was clear; spawns f2319 (slot 31) and f2335 (**slot 30**, slot 31 still in flight) | 0xBDA80[6] entry 0 = 0xB30B0 (kind 0x97, slots 30-31, 0x9EA80); kind 0x97 speed 5 (match) | m6apharmd_sbf1, sbf3 (runs disagreed: sbf2 diverged before the input — CPU distance 120.54 vs 118.11 at f2195 — and got action 4) |
| centre projectile end | each ended at age 2 by the floor test of 0x9F910 (flags 0x2103: bit 8 + bits 0-1, floor more than 2.0 above) and was freed the next frame; the robot stood at x ≈ 102 after walking right. Lifetime 64 not reached. Position-dependent: at x = 73.5 (m6apharmdv_sbf1/3) the first one flew f2319-2338 (ages 0-19) | | sbf1, sbf3 |
| centre heat | obj+0x1EE = 180 at f2319 (gauge 50); 344 at f2335 (gauge 4, ready bit 0 cleared) | +0x5D8 = 180, +0x5E4 = 360 (match) | sbf1, sbf3 |

## 3. Parameter block 0x137E0 (python tools/params.py work/prog.bin ...)

Values that differ from Temjin are in bold.

| offset | meaning (notes.md / sections) | Apharmd | Temjin |
|---|---|---|---|
| +0x44C | health | **1100** | 1000 |
| +0x488 / +0x48C | R fire sound (colour side 0/1) | **0x1211 / 0x1239** | 0x1200 / 0x1228 |
| +0x4A8..+0x4C4 | hold counter increase, dir 0..7 | **112, 128, 68, 54, 46, 54, 68, 128** | 100, 96, 80, 52, 100, 52, 80, 96 |
| +0x4C8..+0x4E4 | decay, no direction held | **48, 42, 28, 42, 42, 42, 28, 42** | 48, 48, 38, 48, 48, 48, 38, 48 |
| +0x4E8..+0x504 | decay, a direction held | **20**, 60, **32, 16, 16, 16, 32**, 60 | 42, 60, 44, 38, 40, 38, 44, 60 |
| +0x50C..+0x520 | turn rates | 1280, 400, 496, 2560, **512, 480** | 1280, 400, 496, 2560, 416, 464 |
| +0x524 / +0x528 / +0x52C | yaw steps toward the opponent | **0x900 / 0x800 / 0xC00** | 0xA00 / 0xA00 / 0x800 |
| +0x530 / +0x534 / +0x538 | walk start side / fwd / back | 2.3 / **3.2 / 1.86** | 2.3 / 3.1 / 3.0 |
| +0x53C / +0x540 / +0x544 | walk side / fwd / back | **2.2 / 3.25 / 1.65** | 1.78 / 2.9 / 1.7 |
| +0x548 / +0x54C / +0x550 | air speeds (actions 23/24/35/37) | **1.4 / 1.8 / 0.9** | 1.6 / 1.95 / 1.6 |
| +0x554..+0x568 | walk speeds while shooting | **1.4, 2.0, 1.2, 1.1, 1.8, 0.9** | 1.5, 1.8, 1.3, 1.2, 0.95, 1.1 |
| +0x56C / +0x570 / +0x574 | dash side / fwd / back | **3.0 / 4.2** / 2.0 | 3.5 / 3.2 / 2.0 |
| +0x578..+0x598 | dash speeds by +0x174/+0x176 | **2.6, 3.5, 2.0, 2.45, 3.15, 2.0, 2.0, 3.75, 2.0** | 2.7, 2.74, 1.8, 2.5, 2.7, 1.8, 2.3, 2.5, 1.7 |
| +0x59C / +0x5A0 / +0x5A4 | speeds of actions 38-40 | **3.0 / 3.0 / 5.0** | 2.9 / 4.8 / 3.45 |
| +0x5B0 / +0x5B4 / +0x5B8 | close range R / L / C | 55 / 15 / **140** | 55 / 15 / 100 |
| +0x5BC / +0x5BE / +0x5C0 (s16) | close angle R / L / C | 0x3000 / 0x3000 / **0x5200** | 0x3000 / 0x3000 / 0x4000 |
| +0x5C4 / +0x5C8 / +0x5CC | **unknown** | **200 / 200 / 450** | 250 / 380 / 350 |
| +0x5D0 / +0x5D4 / +0x5D8 | heat per shot R / L / C | **75** / 300 / 180 | 10 / 300 / 180 |
| +0x5DC / +0x5E0 / +0x5E4 | heat max R / L / C | **250** / 580 / 360 | 300 / 580 / 360 |
| +0x5E8..+0x608 | post-dash-shot lock by direction | 28, 32, **32, 24**, 24, **24, 8, 8, 12** | 28, 32, 28, 28, 24, 32, 12, 12, 16 |
| +0x60C / +0x610 | dash heat per dash / max | 30 / 120 | 30 / 120 |
| +0x614 / +0x618 / +0x61C..+0x624 / +0x628 | jump vy / action 29 vy / fall refs / **unknown** | **1.6 / 4.0 / 1.6, 1.6, 1.6 / 1.1** | 1.8 / 3.8 / 1.8 ×3 / 1.2 |
| +0x62C / +0x630 / +0x634 / +0x638 | gravity / ... | 0.03 / 0.05 / 0.05 / **0.1** | 0.03 / 0.05 / 0.05 / 0.08 |
| +0x644 | action 20 length | **48** | 64 |
| +0x648 / +0x64C / +0x650 / +0x654 | damage thresholds (damage.md) | **200 / 250 / 300 / 310** | 150 / 180 / 260 / 260 |
| +0x658..+0x688 | | same as Temjin (15, 5, 70, 24, 32, 16, 1.2, 1.6, 2.4, 25, 50, 0.7, 12.5) | |

### Per-machine code pointers

| offset | caller (sections) | Apharmd | Temjin | compared with Temjin |
|---|---|---|---|---|
| +0x3A8 | stand, obj+0x170 = 2 (R) | **0x62220** | 0x4B3B0 | same structure; fire flag obj+0x1AB on the first frame of phase 1 (+0x17C); phase 1 repeats while the right press count obj+0x141 ≠ 0 and obj+0x1DE == 1 (0x62394-0x623B8); the +0x180 == 5 → obj+0x170 = 4 check is at counter 32 inside phase 1 (Temjin: in the branch taken when phase 1 ends); animations 0x48670/0x48678/0x48680 |
| +0x3AC | walk, R | 0x62460 | 0x4B5C0 | not compared |
| +0x3B0 | stand, L | **0x626E0** | 0x4B7F0 | identical except: fire flag obj+0x1AC at counter **25** (Temjin 26), the +0x180 checks at counter **30** (Temjin 28), animations 0x486E0/0x486E8/0x486F0. Ends after counter 41 like Temjin (measured: 0x170 back to 1 at f2244) |
| +0x3B4 / +0x3B8 / +0x3BC / +0x3C0 / +0x3C4 | other shot states | 0x62870 / 0x62B10 / 0x62BB0 / 0x62990 / 0x62A40 | | not read |
| +0x3C8 | action 1 (both shots) | **0x62E90** | 0x4C230 | fire flag obj+0x1AD at counter 30 (only when obj+0x1DF bit 1 is clear, 0x630B8) and at 46 (0x630C8); sets obj+0x1F8 = 1 at counter 16 and obj+0x1FA = 1 at 24 (0x63098/0x630AC). Measured C spawns f2319/f2335 |
| +0x3CC / +0x3D0 / +0x3D4 | dash shots | 0x64B60 / 0x64DD0 / 0x64F40 | | not read |
| +0x3D8 / +0x3DC / +0x3E0 | | 0x646C0 / 0x64830 / 0x64990 | | not read |
| +0x3E4 / +0x3E8 | close-range R / L (actions 2/3) | 0x63960 / 0x63960 | 0x4D240 ×2 | not read (not reached: distance never ≤ 55 / 15 in these runs) |
| +0x3EC | close-range C (action 4) | **0x62C70** | 0x4BD80 | sound 0x120E/0x1236 at counter 0; obj+0x190 = 1 while +0x17E == 0; obj+0x1F8 = 1 at counter 16, +0x1FA = 1 at 24; fire flag obj+0x1AD at counters 30 and 46 only when obj+0xA0 == 0 (0x62DAC); when obj+0x1DB == 0: during counters 28-32 / 43-48 writes obj+0x1B4 = 0x4A4C0 + 20·c / 0x4A404 + 20·c (0x62DC4-0x62E40), and every frame +0x1B8 = 0.9, +0x1BC = 16, +0x1BE = 0x1210/0x1238, +0x1C0 = yaw + obj+0x34 (0x62E44-0x62E84; measured every frame from f2200, m6apharmdv_sb1/2). Action ends when the counter reaches the animation length (0x62D44). Viper2..Fei-Yen and Balbas have 0 here |
| +0x3F0..+0x420 | weapon request codes (+0x180) | 0x63C00 ×4, 0x63D50 ×2, 0, 0, 0x63EC0, 0x63E10, 0x63FA0 ×2, 0x642F0 | | not read; +0x408/+0x40C = 0 (Temjin also 0) |
| +0x424 / +0x428 / +0x42C | action 14 R / L / C | 0x63380 / 0x631B0 / 0x63550 | | not read |
| +0x430 | action 27 / 30 | **0** | 0x4CC80 | Apharmd has none (the +0x180 = 15 path in robot_input needs machine 0 or 1 anyway) |
| +0x434 / +0x438 | called from 0x33440 (0x34860, 0x34EDC) | 0x6DD60 / 0x6DFC0 | 0x693A0 / 0x69670 | different code (not read) |
| +0x43C / +0x440 | +0x440 called by action 41 (0x3311C) | 0x44160 / 0x442B0 | 0x430B0 / 0x432A0 | not read |
| +0x444 | gauges (0x33440 at 0x35970) | **0x61E00** | 0x4B050 | see below |

**0x61E00 (gauges) vs Temjin 0x4B050**: same heat/ready/gauge code except (a) the order: heat −1, then **+cost when the
fire flag is 1, then clamp to max** (0x61E14-0x61EF4); Temjin clamps before adding; (b) extra code at 0x62150-0x62210:
obj+0x1FA and obj+0x1F8 (s16) each count +1 per frame while 1..47 and obj+0x1DB, obj+0x1DC ≤ 0xF9, and become −1
when above 48. Their writers are 0x62C70, 0x62E90 and other Apharmd routines (0x63820, 0x64314.., 0x649AC.., 0x64F78..,
0x651C4); what reads them is **unknown**.

### Spawn routines (tables 0xBD8A0 / 0xBD990 / 0xBDA80, entry 6; case order: default, action 31 with obj+0x188 = 0,
action 31 other, action 31 obj+0x188 = 1, action 24, action 14)

| channel | slots (base, count) | routines → kind, flags, init | measured |
|---|---|---|---|
| L | 0-1 (obj+0x200, 2) | 0xB28A0 → 0x8B 0x4008 0x9F280; 0xB2910 → 0x8C 0x4008 0x9F4B0; 0xB2980 → 0x8D **8** 0x9F4B0; 0xB29E0 → 0x8E 0x4008 0x9F4B0; 0xB2A50 → 0x8F 0x4008 0x9F6E0; 0xB2AC0 → 0x90 0x4028 0x9F280 (all g3 = 3) | default: slot 1, kind 0x8B |
| R | **2-29** (obj+0x240, 28) | 0xB2B30 → 0x91 8 0x9EA80; 0xB2B90 → 0x92 8 0x9EC80, then pitch slot+6 capped at 0x800 (signed; set to 0x800 when above, 0xB2BF0-0xB2C08); **0xB2C10 → three 0x93** (only when 0xBFD50 counts ≤ 25 used slots), same spawn point (cmd 56 table 0x56244E), headings h, h+0x800, h−0x800 (when obj+0xA0 ≠ 0: pitch/heading from cmd 37 toward the opponent, pitch replaced by kind +0x2C unless 0x8000, flags 0x2000; else pitch = kind +0x2E, heading = yaw + obj+0x34, flags 0; only the first of the three gets |8, 0xB2DCC vs 0xB2E78/0xB2F14; the 2nd/3rd free-slot results are not checked for −1), speed from kind +0x00, aux +0x28 = cmd 31; 0xB2F90 → 0x94 8 0x9EC80; 0xB2FF0 → 0x95 8 0x9EE80; 0xB3050 → 0x96 8 0x9F080 (g3 = 2) | default: slot 29, kind 0x91 |
| C | **30-31** (obj+0x5C0, 2: slot base + 0x3C0) | 0xB30B0 → 0x97 0x2008 0x9EA80 with g3 = 2 and slot+0xA = 0x800 when obj+0x17A == 30, else g3 = 3 and slot+0xA = 0xF800, pitch capped at 0x800 (0xB3144-0xB315C); 0xB3170 / 0xB31E0 / 0xB3250 → 0x98 / 0x99 / 0x9A 0x2008 0x9EC80; **0xB32C0 → two 0x9B** (only when both slots are free), 0x9EE80 with g3 = 2 and 3, slot+0xA = 0x4000; 0xB3390 → 0x9C 0x2008 0x9EA80 | kind 0x97, twice per action (slot 31 both times in sb/sbf of the first check; slot 31 then 30 in m6apharmdv_sbf1/3) |

Kind tables (ROM 0x13B3F8 + k·0x30 motion, 0x13A728 + k·0x10 damage, handlers 0xBDB70 + k·8):

| kind | move / second | speed | +0x04 | +0x08 | turn +0xC/+0xE | vy0 | dvy | life | +0x20 | r +0x24 / +0x28 | damage base / per dist / min / max |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0x8B | 0x9FCA0 / 0xA0090 | 4.5 | | | | 0.5 | −0.07 | 120 | | 5 / 0 | 100 / 0 / 0 / 999 |
| 0x8C | 0x9FCA0 / 0xA0090 | 5 | | | | 0 | −0.07 | 120 | | 5 / 0 | 150 / 0 / 0 / 999 |
| 0x8D | **0xB15E0** / 0xB1740 | 5.5 | | | | 0.5 | −0.07 | 120 | | 5 / 30 | 100 / 0 / 0 / 999 |
| 0x8E | 0x9FCA0 / 0xA0090 | 5.5 | | | | 0.5 | −0.06 | 120 | | 5 / 0 | 80 / 0 / 0 / 999 |
| 0x8F | 0x9FCA0 / 0xA0090 | 4 | | | | −1 | −0.07 | 120 | | 5 / 0 | 100 / 0 / 0 / 999 |
| 0x90 | 0x9FE20 / 0xA03A0 | 3 | | | | 2.06 | −0.08 | 90 | (word 0x428C0000; reader not checked) | 5 / 0 | 180 / 0 / 0 / 999 |
| 0x91 | **0xA47B0** / 0xB1A40 | 5.3 | 7.2 | 64 | 64 / 112 | | | 110 | 7.5 | 5 / 10 | 132.5 / −0.5 / 40 / 115 |
| 0x92 | 0xA47B0 / 0xB1D30 | 9 | 16 | 54 | 200 / 72 | | | 150 | 7.5 | 5 / 10 | 155 / −0.6 / 50 / 120 |
| 0x93 | 0xA47B0 / 0xB1A40 | 3.8 | 7.2 | 64 | 32 / 112 | | | 72 | 7.5 | 5 / 10 | 132.5 / −0.6 / 45 / 80 |
| 0x94 | 0xA47B0 / 0xB1A40 | 5 | 7.5 | 64 | 64 / 112 | | | 110 | 7.5 | 5 / 10 | 132.5 / −0.5 / 40 / 80 |
| 0x95 | 0xA47B0 / 0xB1A40 | 5 | 7.5 | 64 | 64 / 112 | | | 72 | 7.5 | 5 / 10 | 132.5 / −0.5 / 40 / 80 |
| 0x96 | 0xA47B0 / 0xB1A40 | 10 | 5 | 32 | 768 / 88 | | | 20 | 5.0 | 5 / 10 | 132.5 / −0.5 / 85 / 85 |
| 0x97 | 0x9F910 / 0xB21C0 | 5 | 10 | 32 | 240 / 224 | | | 64 | | 9.9 / 0 | 20 / 0 / 0 / 999 |
| 0x98 | 0x9F910 / 0xB2490 | 9 | 6 | 20 | 96 / 64 | | | 64 | | 9.9 / 0 | 20 / 0 / 0 / 999 |
| 0x99 | 0x9F910 / 0xB21C0 | 9 | 6.5 | 32 | 208 / 0 | | | 80 | | 9.9 / 0 | 20 / 0 / 0 / 999 |
| 0x9A | 0x9F910 / 0xB21C0 | 6 | 3 | 32 | 224 / 256 | | | 64 | | 9.9 / 0 | 20 / 0 / 0 / 999 |
| 0x9B | 0x9F910 / 0xB21C0 | 6.5 | 2.5 | 32 | 208 / 128 | | | 64 | | 9.9 / 0 | 20 / 0 / 0 / 999 |
| 0x9C | 0x9F910 / 0xB21C0 | 10 | 2 | 20 | 224 / 0 | | | 64 | | 9.9 / 0 | 20 / 0 / 0 / 999 |

(+0x08 read as an integer: 0x9F910/0xA47B0 compare it with the age as a word. +0x20 shown for the kinds whose move
handler reads it as a float.) Pitch fields +0x2C/+0x2E: 0x8000/0xEAEE (0x8B), 0x8000/0xE800 (0x95, 0x9B), 0x600/0x600
(0x96), else 0x8000/0.

**0xA47B0** (move handler of the R kinds 0x91-0x96; also kinds 67-72, 85, 86, 89, 90, 96, 157-162, 180, 187-192 in
0xBDB70): like 0x9F910 (homing turn with kind +0xC/+0xE, cmd 69 velocity, floor query 0x6FA10, speed curve cmd 63
while age ≤ +0x08), but in flight it **ends the projectile when the distance (cmd 31) to the opponent's +0x14/+0x18/+0x1C
point is below kind +0x20** (7.5 for 0x91-0x95), when flag bits 9-11 are set, or at age ≥ lifetime (0xA4860-0xA48B8);
the floor/height branch also ends it instead of setting bit 8 (0xA4A70-0xA4AD4, |3 if floor − y > 2.0 else |2). Ending
= flags (& 0xF0FF) | 0x8000 and age = 31; in the end state age −1 per frame and the slot is freed at 0 (0xA4B78). A
negative age counts up without moving (0xA47D0). Measured (sr1/sr2): floor branch at age 36, flags 0xA002, freed 32 frames later.

**0xB15E0** (kind 0x8D only): flag bits 9-11 → end (flags | 0x8010, age 31); else y += aux vy, floor query at x+vx,
z+vz; floor above y → end; else move, vy += aux+0x24, age +1. End state: bit 11 at age 8, freed at 0. Not measured.

**0xBFD50** (g0 base, g1 n): returns the number of slots among the n whose kind byte is non-zero (0xBFD50-0xBFDA4).

## 4. What Apharmd does differently from Temjin (shown above)

- Different per-machine routines for every pointer in +0x3A8..+0x444 (table above); +0x430 is 0.
- Gauge routine adds the shot cost before clamping, and keeps the extra counters obj+0x1F8/+0x1FA.
- Left stand shot fires at counter 25 (Temjin 26).
- Right weapon: 28 slots (2-29) instead of 4, a different move handler (0xA47B0, proximity end at 7.5), heat 75
  per shot of 250.
- Centre weapon: 2 slots (30-31); action 1 and action 4 each fire it twice (counters 30 and 46); close range 140.
- Both shots at the fight-start distance (≈ 112) gave action 4, not action 1 (measured sb1/sb2). The close-C ready bit needs distance ≤ +0x5B8 = 140 and the angle within +0x5C0 = 0x5200 (0x62070-0x620AC); at distance 119.56 in m6apharmdv_sbf2 the bit was clear and action 1 followed, so the distance alone does not decide it.
- Command ramp and turn: different hold-counter rates (+0x4A8..+0x504) and turn rates +0x51C/+0x520 (measured).
- Forward dash 4.2 (Temjin 3.2); jump vy 1.6 (apex 41.87).

## 5. Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x61E00 | apharmd_weapon_gauges | param+0x444 of id 6: heat / ready / gauge of R, L, C, plus counters obj+0x1F8/+0x1FA | code; runs sl/sr/sbf |
| 0x62220 | apharmd_rshot_stand | param+0x3A8: right-shot stand routine, fire flag obj+0x1AB | code; runs sr1/sr2 |
| 0x626E0 | apharmd_lshot_stand | param+0x3B0: left-shot stand routine, fire flag at counter 25, ends after 41 | code; runs sl1/sl2 |
| 0x62E90 | apharmd_act1_cshot | param+0x3C8: action 1 routine, fire flag obj+0x1AD at counters 30 and 46 | code; runs sbf1/sbf3 |
| 0x62C70 | apharmd_act4_close_c | param+0x3EC: action 4 routine (C fire at 30/46 when obj+0xA0 == 0, writes obj+0x1B4..+0x1C0) | code; runs sb1/sb2 |
| 0xB28A0 | apharmd_spawn_l | kind 0x8B in slots 0-1, flags 0x4008, 0x9F280 | code; runs sl1/sl2 |
| 0xB2B30 | apharmd_spawn_r | kind 0x91 in slots 2-29, flags 8, 0x9EA80 | code; runs sr1/sr2 |
| 0xB30B0 | apharmd_spawn_c | kind 0x97 in slots 30-31, flags 0x2008, 0x9EA80 | code; runs sb1/sbf1 |
| 0xBFD50 | proj_count_used | number of used slots among n | code |
| 0xA47B0 | proj_move_steer_prox | homing projectile move with proximity end (distance to the opponent < kind +0x20) | code; runs sr1/sr2 |

## 6. Open questions

- Walk per-frame step at full command: the command (obj+0xF8/+0xF4) was still rising (≤ 0.88) when a 60-frame hold
  ended, so the steady-state step (speed × 1.2 at the counter clamp 0x600) was **not measured**.
- Right projectile homing missed the moving CPU in sr1/sr2; proximity end (7.5) and hit damage of kind 0x91 **not
  measured**. Kinds 0x8C-0x90, 0x92-0x96, 0x98-0x9C (dash, air, action-14 shots) **not measured**.
- Centre kind 0x97 in action 1 ended after 2 frames on the floor test where the robot stood (x ≈ 102); its free-flight
  lifetime is **not measured**.
- What the action-4 hit (damage 450, +0x4C = 16, by 0xDFCB0) depends on, and the tables at 0x4A404 / 0x4A4C0: **not
  decoded**. Purpose of obj+0x1F8 / obj+0x1FA: **unknown**.
- Routines +0x3AC, +0x3B4..+0x3C4, +0x3CC..+0x3E8, +0x3F0..+0x42C, +0x434..+0x440, kind handlers 0xB1740, 0xB1A40,
  0xB1D30, 0xB21C0, 0xB2490: **not read**. Params +0x5C4..+0x5CC, +0x628: meaning **unknown**.
- Runs wb2, db1-3 (distance only), dr2 and sbf2 showed CPU divergence; the cause (two-board linked runs) is **unknown**.
