Verified by an independent check: 112 claims re-checked (runs m5feiyenv_sela/selb, walka/walkb/walkc,
jumpa/jumpb, dashfa/dashfb, dashba/dashbb, dashsa/dashsb, dashra/dashrb, dashla/dashlb, dashrela/dashrelb/dashrelc,
turna/turnb, shla/shlb, shra/shrb, shca/shcb/shcc/shcd, shrha/shrhb; code re-read with pseudoc.py, params.py and
ROM reads; scratch work/scratch/m5feiyenv/); changed: dash heat sequence (peaks at 160, order −1 / clamp / +40),
projectile speed formulas (age − 1; 12.5 from age 49, 7.5 from age 65), air speed below distance 70 (not measured →
unknown), turn-rate frame range, held right shot (action 9 at f2182 and action 2 at f2198 now measured in two
agreeing runs), 0xB0CC0 (calls 0xB0F00 instead of the kind-117 spawn, not before it), 0x6BAB0/0x6C000 fields written
each frame, "8/9" machine tests (not found), walk-start length source (anim record from param +0x7C), open questions.

# Machine 5 (VR.FEI-YEN): parameters, per-machine routines, measured movement and shots

Sources: code (tools/pseudoc.py listings in work/scratch/m5feiyen/: f_*.txt, s_*.txt, c_*.txt, gauge.txt), ROM tables
(params.py, kinds.txt) and runs `m5feiyen_*` (tools/run2.sh). Every measured value below was measured in two runs
with the same script; where the two disagreed a third run was made and the majority is given. Scripts:
work/scratch/m5feiyen/script_<tag>.txt (after the select part), parsers lastw.py / slots.py / cmpx.py there.

**Agreement rule used:** the robot's own fields (position, action, speeds, timers, heat, slots) were compared. The
distance obj+0x7C also depends on the CPU opponent; in several run pairs only that column differed, which is noted.

## 1. Selecting Fei-Yen

Select part of every script: `1690-1712:in2=bf;1740-1742:in2=fe;1760-1762:in2=fe` (right held: cursor 0→1 at f1690,
1→2 at f1710; the start press at f1700 is ignored because the move cooldown runs; right shot at f1740 confirms; right
shot at f1760 leaves the select).

| event | frame | writer | runs |
|---|---|---|---|
| 0x503A98 = 5 | 1740 | 0xCE4FC | m5feiyen_sel1, m5feiyen_sel2 |
| state 4 → 5 | 1760 | 0xCE754 | sel1, sel2 |
| state 10 (fight) | 2024 | 0x1A304 | sel1, sel2, walka, walkb |
| 0x503A98 = 5, 0x503A9C = 0, obj+0x64 = 5, obj+0x6C = 0x118F0 | final dumps | | every m5feiyen run below |

Inputs in the fight start at f2100 (76 frames after state 10); at f2095 the player stood at (0, 0, −60), yaw 0,
distance 120.0 (all runs).

## 2. Parameters (block 0x118F0) and per-machine code

### Code pointers

| offset | Fei-Yen | used by | notes |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x5A5D0 / 0x5A870 | stand / walk, +0x170 = 2 (right shot) | phase routine, below |
| +0x3B0 / +0x3B4 | 0x5AB70 / 0x5ADD0 | stand / walk, +0x170 = 3 (left shot) | below |
| +0x3C0 / +0x3C4 | 0x5B070 / 0x5B110 | +0x170 = 4 | 0x5B070: plays anim 0x48B00, then +0x170 = 3, +0x17C = 1 (continues in the left-shot routine's phase 1, 0x5B0E4) |
| +0x3B8 / +0x3BC | 0x5B210 / 0x5B2B0 | +0x170 = 5 | 0x5B210: anim 0x48B20, then +0x170 = 2, +0x17C = 1 (0x5B284) |
| +0x3C8 | 0x5B3B0 | action 1 (both shots) | below |
| +0x3CC / +0x3D0 / +0x3D4 | 0x5D2F0 / 0x5CFA0 / 0x5D620 | dash shots (action 31, +0x174 = 1/2/3) | not read |
| +0x3D8 / +0x3DC / +0x3E0 | 0x5DC20 / 0x5DDF0 / 0x5D9C0 | | not read |
| +0x3E4 / +0x3E8 / +0x3EC | 0x5BE10 / 0x5BB40 / **0** | actions 2 / 3 / 4 (close range) | +0x3EC = 0: no action 4 and close bit1 of the centre weapon is never set (0x5A270 tests the pointer like 0x4B050) |
| +0x3F0 / +0x3F4 / +0x3F8 / +0x3FC | 0x5C240 / 0x5C0E0 / 0 / 0 | +0x180 paths in 0x37E10 | not read |
| +0x400 / +0x404 | 0x5C3A0 / 0x5C460 | | not read |
| +0x408 / +0x40C / +0x410 / +0x414 | 0x5C790 / 0x5C5D0 / 0x5C680 / 0x5C520 | | not read |
| +0x418 / +0x41C / +0x420 | 0x5C8A0 / 0x5CC20 / **0** | actions 39 / 38 / 40 | +0x420 = 0: no +0x180 = 12 from action 20 |
| +0x424 / +0x428 / +0x42C | 0x5B8F0 / 0x5B6F0 / **0** | action 14 R / L / C | +0x42C = 0: inward levers + both shots give action 1 instead (0x3841C) |
| +0x430 | **0** | action 27 / 30 special | the +0x180 = 15 path needs machine 0/1 anyway |
| +0x434 / +0x438 | 0x6BAB0 / 0x6C000 | | 0x6BAB0 writes obj +0xBC/+0xC0 every frame (+0xC8 only 5 times in 481 frames); 0x6C000 writes +0xE6, +0x1A2 and +0x1F2..+0x1F6 every frame (owners.py, runs m5feiyenv_walka/walkc f2000-2480, agree); purpose not read |
| +0x43C / +0x440 | 0x443D0 / 0x44510 | | not read (+0x440 is called at KO, moves.md) |
| +0x444 | 0x5A270 | gauges | see below |

### Numbers read by the movement and weapon code

| offset | meaning (from notes.md / moves.md / weapons.md) | Fei-Yen | Temjin |
|---|---|---|---|
| +0x44C | start health (0x503AC0 == 0) | 830 | 1000 |
| +0x4A8 / +0x4B8 | stick hold counter increase, direction 0 (up) / 4 (down) | 156 / 156 | 100 / 100 |
| +0x4C8 / +0x4D8 | hold counter decay, no direction held, d0 / d4 | 36 / 36 | 48 / 48 |
| +0x50C / +0x510 / +0x514 / +0x518 / +0x51C / +0x520 | turn rates | 1280 / 400 / 496 / 2560 / 416 / 480 | 1280 / 400 / 496 / 2560 / 416 / 464 |
| +0x524 / +0x528 / +0x52C | sub-state yaw steps | 0xB00 / 0x800 / 0x800 | 0xA00 / 0xA00 / 0x800 |
| +0x530 / +0x534 / +0x538 | walk start side / fwd / back | 2.7 / 2.75 / 2.75 | 2.3 / 3.1 / 3.0 |
| +0x53C / +0x540 / +0x544 | walk side / fwd / back | 2.5 / 2.42 / 2.0 | 1.78 / 2.9 / 1.7 |
| +0x548 / +0x54C / +0x550 | air speeds (+0x54C actions 23/24) | 2.0 / 2.5 / 2.2 | 1.6 / 1.95 / 1.6 |
| +0x554..+0x568 | walk while shooting | 2.2 / 2.1 / 1.6 / 2.15 / 2.05 / 1.4 | |
| +0x56C / +0x570 / +0x574 | dash other / fwd / back (+0x176 = other/0/1) | 3.5 / 3.2 / 2.2 | 3.5 / 3.2 / 2.0 |
| +0x578..+0x598 | dash speeds with +0x174 = 1/2/3 | 3.3 3.0 2.2 / 3.15 2.8 2.2 / 3.0 2.95 2.2 | |
| +0x5B0 / +0x5B4 / +0x5B8 | close range R / L / C | 45 / 65 / 65 | 55 / 15 / 100 |
| +0x5BC / +0x5BE / +0x5C0 (s16) | close angle R / L / C | 0x4000 / 0x4000 / 0x2000 | 0x3000 / 0x3000 / 0x4000 |
| +0x5D0 / +0x5D4 / +0x5D8 | heat per shot R / L / C | 18 / 200 / 180 | 10 / 300 / 180 |
| +0x5DC / +0x5E0 / +0x5E4 | heat max R / L / C | 160 / 400 / 180 | 300 / 580 / 360 |
| +0x60C / +0x610 | dash heat add / max | 40 / 120 | 30 / 120 |
| +0x614 | jump vy | 2.3 | 1.8 |
| +0x618 | action 29 drop speed | 3.2 | 3.8 |
| +0x62C | gravity | 0.04 | 0.03 |
| +0x648 / +0x64C / +0x650 / +0x654 | hit-reaction thresholds (moves.md action 18/19) | 88 / 130 / 175 / 160 | 150 / 180 / 260 / 260 |

(`python tools/params.py work/prog.bin 3a0 680`; the s16 angles read from the ROM bytes at 0x118F0 + 0x5BC..0x5C1.)

### Fei-Yen code paths that differ from Temjin's

1. **Gauges 0x5A270** (param +0x444) is Temjin's 0x4B050 with one change: the per-shot heat is added **before**
   the clamp to max (0x5A2CC-0x5A310, clamp 0x5A314-0x5A364); 0x4B050 clamps first and adds afterwards. Everything else
   is the same instruction sequence (normalised diff, work/scratch/m5feiyen/norm.py).
2. **Right-shot stand routine 0x5A5D0** (phases +0x17C 0..3, counter +0x178, ends of phases at the animation
   lengths, anims 0x48A50/58/60/68 point into the data ROM, lengths not read): phase 1 sets the fire flag +0x1AB on its
   first frame (0x5A6A0). At the end of phase 1: right timer +0x138 ≠ 0 and 0x1DE bit1 → action 9 with +0x174 = 0
   (0x5A700); right timer ≠ 0 and 0x1DE == 1 → phase 1 again (**repeat fire while held**, 0x5A738); left timer ≠ 0 and
   0x1DD bit1 → action 9 with +0x174 = 1 (0x5A754); else phase 2, and +0x180 == 5 → +0x170 = 4 (0x5A784). End of
   phase 3 → +0x170 = 1 (0x5A840).
3. **Left-shot stand routine 0x5AB70**: phase 0 (anim 0x48AB0), phase 1 sets +0x1AC = 1 at counter 16 and sends sound
   0x121E (0x1246 for colour side 1) (0x5AC40-0x5AC78); end of phase 1: +0x180 == 13 → action 9 with +0x174 =
   +0x182 (0x5ACE0); +0x180 == 6 → +0x170 = 5 (0x5AD08); end of phase 2 → action 0, +0x170 = 1 (0x5AD78).
4. **Both-shot routine 0x5B3B0** (action 1): on its first frame, if health +0x1D0 < start health +0x1D8 / 2, it sets
   **+0x192 = 250** (damage absorber, damage.md) and +0x174 = 1 (0x5B418-0x5B424), else +0x174 = 0. Fire flag +0x1AD
   in phase 1 at counter 36 (+0x174 = 0, 0x5B598) or 19 (+0x174 = 1, 0x5B538), sounds 0x114B/0x1150 or 0x114A/0x114F,
   and 0x1149/0x114E at phase-0 counter 16. End of phase 2: +0x192 = 0, +0x17C = −1 (0x5B6AC-0x5B6B4), which makes
   0x30560 end action 1.
5. **Spawn routines choose the kind by health**: every Fei-Yen routine in 0xBD8A0/0xBD990/0xBDA80 (except 0xB0CC0)
   compares +0x1D0 with +0x1D8 / 2 (`shri 17` of the s16) and stores a second kind when health is below half
   (e.g. 0xB08B8-0xB08CC: 0x67, else 0x6D).
6. **Model translate**: 0x33440 sends copro cmd 0x12 (translate in the matrix's own axes) with (0, 0.3, 0) only when
   obj+0x64 == 5 (0x34D14-0x34D44), between the cmd 0x14/0x15/0x16 rotations and the param+0x484 test. Temjin has
   param+0x484 = 1, Fei-Yen 0 (0x34D4C skips the extra cmds 21/20 of obj+0x3A/0x38).
7. Other `obj+0x64 == 5` tests are in the CPU-AI area (0x75490, 0x769C0, 0x7AF48, 0x7B010, 0x7CB40, 0x7EFC0, 0x7F640,
   0x81D50, 0x83280, 0x839E0) and `0x503A98 == 5` tests in 0xD8210 and 0xDBB80 (plus the select 0xCEA60). Not traced.

The movement handlers (0x30650, 0x30750, 0x30A60.., 0x31290, 0x31970) and 0x37E10 have no machine-5 branch: the
machine tests there are for ids 0, 1, 3, 4 and 7 (0x37FC8, 0x38444/0x3844C, 0x384D4, 0x30F58). (An earlier "and 8/9"
was not found: no obj+0x64 / 0x503A98 compare with 8 or 9 in the 0x30xxx-0x31xxx handlers or 0x37E10.)

### Weapon spawn routines (tables 0xBD8A0 L, 0xBD990 R, 0xBDA80 C, entry 5; order: default, action 31 with +0x188 = 0, action 31 other, action 31 with +0x188 = 1, action 24, action 14)

| channel | slots (base, count to 0xBFCF0) | routines | kind (health ≥ half / below half) | flags | init (g3) |
|---|---|---|---|---|---|
| L | 0-1 (+0, 2) | 0xB0870, 0xB08F0, 0xB09A0, 0xB0A20, 0xB0AA0, 0xB0B20 | 103/109, 104/110, 105/111, 106/112, 107/113, 108/114 | 0x2008 | 0x9EA80 (2) default; 0x9EC80 (2) the three action-31 cases; 0x9EE80 action 24; 0x9F080 action 14 |
| R | 2-11 (+0x40, 10) | 0xB0BA0, 0xB0C30, 0xB0CC0, 0xB0D50, 0xB0DE0, 0xB0E70 | 115/121, 116/122, 117 (below half health 0xB0CC0 calls 0xB0F00 **instead** and returns, 0xB0CE8-0xB0CEC; 0xB0F00 not read), 118/124, 119/125, 120/126 | 0x2008 (0xB0E70: 8) | 0x9EA80 (3) default; 0x9EC80 action 31; 0x9EE80 action 24; 0x9F080 action 14 |
| C | 12-13 (+0x180, 2) | 0xB1280, 0xB1310, 0xB13A0, 0xB1430, 0xB14C0, 0xB1550 | 127/133, 128/134, 129/135, 130/136, 131/137, 132/138 | 0x2008 | 0x9EA80 (4) default and action 14; 0x9EC80 action 31; 0x9EE80 action 24 |

0xB08F0 also clamps slot +6 (pitch) to 0x800 when the init left it above 0x800 (0xB0978-0xB0990). All kinds 103-138 use move
handler 0x9F910 (table 0xBDB70); second handlers 0xAF450 (103-108), 0xAF6A0 (109-114), 0xAF8F0 (115-120), 0xAFAC0
(121, 123-126), 0xAFCC0 (122), 0xB0130 (127-132), 0xB05E0 (133-134), 0xB0360 (135-138).

Kind data (ROM 0x13B3F8 + kind·0x30 motion, 0x13A728 + kind·16 damage; full list work/scratch/m5feiyen/kinds.txt):

| kind | speed +0x00 | curve +0x04 | limit +0x08 | turn +0x0C / +0x0E | life +0x1C | pitch +0x2C | damage base / slope / min / max |
|---|---|---|---|---|---|---|---|
| 103 (L) | 9.0 | 16.0 | 54 | 0xC8 / 0x68 | 150 | 0x8000 | 100 / 0 / 0 / 999 |
| 109 (L, low health) | 9.0 | 16.0 | 54 | 0xC8 / 0x80 | 150 | 0x8000 | 150 / 0 / 0 / 999 |
| 115 (R) | 9.0 | 3.5 | 48 | 0x30 / 0x40 | 150 | 0x8000 | 47.5 / −0.05 / 30 / 45 |
| 121 (R, low health) | 10.8 | 4.2 | 48 | 0x30 / 0x40 | 150 | 0x8000 | 52.5 / −0.05 / 35 / 50 |
| 127 (C) | 4.0 | 3.5 | 64 | 0xE0 / 0x135 | 150 | 0x1800 | 160 / 0 / 0 / 999 |
| 133 (C, low health) | 4.0 | 6.0 | 80 | 0x120 / 0x180 | 150 | 0x1800 | 400 / 0 / 0 / 999 |

## 3. Measured values

Δ = per-frame change of the position obj+0x8/+0xC/+0x10. In the walk and dash the code moves by `speed (+0x1C4) ×
command (+0xF8 forward / +0xF4 strafe)` (notes.md velocity formula); in the walks the command was below 1 (it grows with
the stick hold counters and is scaled by the distance), so Δ is smaller than the parameter; in the dashes Δ equals
+0x1C4.

| quantity | value | parameter (offset, value) | source (runs / code) |
|---|---|---|---|
| walk start fwd, +0x1C4 | 2.75, action 15 for 11 frames (f2100-2110), +0x188 = 0 | +0x534 = 2.75, match | walka/walkb f2100-2110 |
| walk start back | 2.75, 11 frames (f2200-2210), +0x188 = 1 | +0x538 = 2.75, match | walka/b |
| walk start left / right | 2.7, 11 frames (f2300-2310 / f2400-2410), +0x188 = 2 / 3 | +0x530 = 2.7, match | walka/b |
| walk fwd, +0x1C4 | 2.42 while distance ≥ 70; below 70 × (d+130)/200 (e.g. 2.4001 at d = 68.35, f2125) | +0x540 = 2.42, match | walka/b f2111-2160 |
| walk back | 2.0; Δz = −2.0 × 0.6702 = −1.3404 at f2213 | +0x544 = 2.0, match | walka/b f2211-2260 |
| walk left / right | 2.5; Δx = 2.5 × 0.9039 = 2.2598 at f2413 (right) | +0x53C = 2.5, match | walka/b |
| walk stop | action 17 for 11 frames, then 0 (f2161-2171, 2261-2271, ...) | | walka/b |
| jump crouch | action 22 for 3 frames (f2100-2102) | | jumpa/jumpb |
| jump initial vy (obj+0x150) | 2.3 (f2100); first rise frame y = 2.26 | +0x614 = 2.3, match | jumpa/b |
| gravity | vy −0.04 per frame, rising and falling | +0x62C = 0.04, match | jumpa/b f2104-2218 |
| air speed +0x1C4 | 2.5 (distance stayed above 95; whether it drops below distance 70 like the walk speed is **unknown**, not measured) | +0x54C = 2.5, match | jumpa/b; m5feiyenv_jumpa/jumpb |
| apex | y 64.98 at f2160 (= Σ (2.3 − 0.04k), k = 1..57); action 23 f2103-2161, 24 f2162-2218 | | jumpa/b |
| frames in the air | y > 0 from f2104 to f2217 (114 frames); landing 25 for 19 frames (f2219-2237), then 0 | | jumpa/b |
| dash fwd | 3.2 per frame (Δz 3.2), +0x176 = 0 | +0x570 = 3.2, match | dashfb/dashfc (dashfa differed; dashfa/b agree apart from the distance column) |
| dash back | 2.2 per frame, +0x176 = 1 | +0x574 = 2.2, match | dashba/dashbb |
| dash left / right (in 7d / bd) | 3.5 per frame, +0x176 = 2 / 3 | +0x56C = 3.5, match | dashsa/dashsb (distance column differed only), dashra/dashrb |
| dash fwd-left (in 5d = up+left+turbo) | 3.2 along the 45° diagonal (Δx −2.2628, Δz +2.2627), +0x176 = 0, +0x188 = 0 | +0x570 | dashla/dashlc (dashlb differed) |
| dash phases, lever held | action 31: +0x17E 0 for 9 frames, 1, 2, 3 for 22 each (75 frames, f2100-2174), then 33 for 25 frames (+0x1C4 = walk speed of the direction: 2.42 / 2.0 / 2.5), then 16 at f2200 — same in all 4 directions | | dashf/b/s/r runs above |
| dash released after 6 frames | 31 for 99 frames (phase 4 from f2175, 24 frames), then action 0 at f2199 | | dashrela/dashrelc (dashrelb differed: the robot touched the CPU, same action frames) |
| dash heat | each frame: −1 (0x26F74), clamp to +0x610 = 120 (0x26F9C), then +40 while a turbo timer > 0xF5 in action 15/16/31 (0x27500-0x27578; f2100-2109, 10 frames). Measured obj+0x1F0: 40, 79, 118, 157, then 160 for f2104-2109 (= 120 + 40), 120 at f2110, then −1 per frame (119 at f2111). The stored value exceeds 120 while the turbo is held | +0x60C = 40, +0x610 = 120, match | m5feiyenv_dashfa/dashfb (agree); same sequence in dashb/s/r/l pairs |
| turn rate (L back + R fwd) | rate obj+0x10A = trunc(g13 × param) every frame from f2100 to the end of the log (f2229; after the release at f2201 the counters decay and the rate falls to 4 at f2229), g13 = ((2·c0R + 2·c4L)/6144)²; param +0x514 (496) while obj+0xA0 = 1, +0x50C (1280) with obj+0xA0 = 0 outside ±0x17FF, +0x510 (400) inside; yaw += rate | +0x514 = 496, +0x50C = 1280, +0x510 = 400, match | turna/turnb (agree apart from distance) |
| turn examples | 250..273 per frame (f2106-2155, lock on), 707..759 (f2156-2197), 237..238 (f2198-2200) | | turna/b |
| hold counters | +156 per frame up to 1092, then +1 per frame; release −36 per frame | +0x4A8 = +0x4B8 = 156; +0x4C8 = +0x4D8 = 36, match | turna/b |
| left shot | +0x170 = 3 at f2102 (press f2100); phase 1 at f2109; fire flag +0x1AC at f2126; kind **103** in **slot 1**, flags 0x2008; action 0 / +0x170 = 1 at f2153 (51 frames) | routine 0x5AB70 | shla/shlb |
| left projectile | speed 9.0 + (age − 1)·16/54 with the age logged in the same frame (9.0 at ages 0-1, 9.296 at age 2, 22.333 at age 46), heading turns 0xC8 per frame; ended at age 46 (f2173) with flags 0x2103 (bit 8 + floor type 3: floor more than 2.0 above, 0x9FB5C); freed f2174 | kind 103: 9.0 / 16.0 / 54 / 0xC8, match | shla/shlb |
| left heat / gauge | +0x1EA = 200 at f2126, −1 per frame; gauge +0x1E2 = 50 (= (400−200)·100/400); ready +0x1DD stayed 1 | +0x5D4 = 200, +0x5E0 = 400, match | shla/shlb |
| right shot (3-frame press) | +0x170 = 2 at f2102; phase 1 f2110-2118, fire flag +0x1AB at f2111; kind **115** in **slot 11**; phases 2 (f2119-2171) and 3 (f2172-2180); +0x170 = 1 at f2181 | routine 0x5A5D0 | shra/shrc (shrb differed after f2141 in the routine fields) |
| right projectile | speed 9.0 + (age − 1)·3.5/48 (9.073 at age 2, 12.427 at age 48, 12.5 from age 49), turn 0x30 per frame; ended age 53 at f2165, flags 0x2103 | kind 115: 9.0 / 3.5 / 48 / 0x30, match | shra/shrc (end frame also in shrb) |
| right heat / gauge | +0x1EC = 18 at f2111, gauge +0x1E4 = 88 (= (160−18)·100/160) | +0x5D0 = 18, +0x5DC = 160, match | shra/shrc |
| right shot held (f2100-2200) | repeat fire every 9 frames: +0x1AB at f2111, 2120, 2129, 2138, 2147, 2156, 2165; kind 115 in slots 11, 10, 9, 8, 7, 6, 5; heat 18 → 72 at f2165 | code 0x5A738 (phase 1 again) | shrha/shrhb up to f2172; m5feiyenv_shrha/shrhb agree to f2199: an 8th fire at f2174 (slot 11 again, heat 81); 0x1DE became 3 at f2173 (distance 42.96, below +0x5B0 = 45); at the end of that phase 1 action 9 with +0x174 = 0 at f2182 (code 0x5A700), then action 2 at f2198 |
| both shots | action 1 at f2100 (+0x13A = 0xFF the same frame); phase 1 from f2107; fire flag +0x1AD at f2144; kind **127** in **slot 13**; +0x17C = −1 and action 0 at f2195 (95 frames) | routine 0x5B3B0, health full → +0x174 = 0 | shca/shcb |
| centre projectile | speed 4.0 + (age − 1)·3.5/64 (4.055 at age 2, 7.445 at age 64, 7.5 from age 65), spawn pitch 0x1800, turn 0xE0 per frame; ended age 110 at f2255, flags 0x2103 | kind 127: 4.0 / 3.5 / 64 / 0xE0, +0x2C = 0x1800, match | shca/shcb; m5feiyenv_shcc/shcd agree (runs disagreed: m5feiyenv_shca spawned with heading 0x14E4 and ended at age 97 f2242, m5feiyenv_shcb has no 0x2103 end; majority c/d) |
| centre heat / gauge | +0x1EE = 180 at f2144 (= max), gauge +0x1E6 = 0, ready +0x1DF = 0 until heat 0 at f2324 | +0x5D8 = 180, +0x5E4 = 180, match | shca/shcb |

Spawn points (robot at (0, 0, −60), yaw 0): L (−1.008, 15.334, −54.342), R (0.853, 15.373, −52.300), C (0.412,
10.744, −51.518) (shla, shra, shca at the spawn frame). Whether any of these projectiles hit the CPU was not logged
(the CPU object was outside the write ranges).

### Compared with Temjin (notes.md / moves.md / weapons.md)

- Same code paths for walk, jump, dash and turn; all measured speeds equal the Fei-Yen parameters.
- Walk start and walk stop last 11 frames (Temjin: 15, notes.md); the end of action 15 is word +4 of the anim record
  whose pointer is read from the machine's parameter block at +0x7C + direction·8 (0x30674, compare 0x306B4); the
  record is in the data ROM and was not read, so where the 11 comes from is **unknown** beyond that.
- Dash: Fei-Yen 75 frames with the lever held, then 33 for 25 frames, and 99 frames when released — the same counts
  as Temjin's movesdha / movesdla.
- Shots: Fei-Yen's stand routines are phase routines (right shot repeats while held); Temjin's 0x4B7F0 is a single
  counter (fire at 26, end at 41). Fei-Yen's left shot is a homing kind with the 0x9F910 handler (Temjin's kind 1 uses
  0x9FCA0); right shots use 10 slots (Temjin 4), centre 2 slots (Temjin 1).

## 4. Functions named with confidence

| address | name | basis |
|---|---|---|
| 0x5A270 | feiyen_weapon_gauges | param +0x444 of machine 5; same body as temjin_weapon_gauges (add before clamp) |
| 0x5A5D0 | feiyen_rshot_stand | param +0x3A8; sets +0x1AB, repeats while held (code; runs shra/shrha) |
| 0x5AB70 | feiyen_lshot_stand | param +0x3B0; sets +0x1AC at phase-1 counter 16 (code; run shla) |
| 0x5B3B0 | feiyen_cshot_stand | param +0x3C8 (action 1); sets +0x1AD, +0x192 = 250 below half health (code; run shca) |
| 0xB0870 | feiyen_spawn_l | 0xBD8A0 entry 5 default; kind 103/109, slots 0-1 (code; run shla) |
| 0xB0BA0 | feiyen_spawn_r | 0xBD990 entry 5 default; kind 115/121, slots 2-11 (code; run shra) |
| 0xB1280 | feiyen_spawn_c | 0xBDA80 entry 5 default; kind 127/133, slots 12-13 (code; run shca) |

## Open questions

- Animation lengths (anim records in the data ROM at 0x2xxxxxx) that set the phase and action durations: not read.
- Routines not read: +0x3AC/+0x3B4 walk-shot (0x5A870, 0x5ADD0), dash shots +0x3CC..+0x3D4, +0x3D8..+0x3E0, close
  attacks 0x5BE10/0x5BB40, +0x180 routines +0x3F0..+0x41C, action-14 routines 0x5B8F0/0x5B6F0, 0x6BAB0, 0x6C000,
  0x443D0, 0x44510, 0xB0F00 (called by 0xB0CC0 instead of its own spawn below half health; what it does is **unknown**).
- Low-health kinds 109/121/133 and the +0x192 absorber were not measured (needs health below 415).
- Close-range actions 2/3 and action 9 from the stand routines: action 9 (f2182) followed by action 2 (f2198) was
  measured in two agreeing runs (m5feiyenv_shrha/shrhb); what actions 9 and 2 do for Fei-Yen (0x5BE10 etc.) was not
  read.
- What the 0x34D1C translate (0, 0.3, 0) and the machine-5 tests in the AI and 0xD8210/0xDBB80 code are for.
- Distance-dependent command factor of the walk (+0xF8/+0xF4 below 1.0) was not decoded here.
