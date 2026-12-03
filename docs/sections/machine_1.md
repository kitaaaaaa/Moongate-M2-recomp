# Machine id 1 (VR.VIPER2) as the player

Verified by an independent check: 140 claims re-checked (runs m1viper2v_nA, _nB, _nC with n.sh; m1viper2v_dA, _dB, _dC,
_dD with d.sh; scripts copied to work/scratch/m1viper2v/, own analysis an.py/sg.py/sl.py there; code via pseudoc/xref/
params.py); changed: dash heat sequence during the 6-frame press (peaks at 180, not 120), frames-in-the-air wording
(y > 0 only to f2658), nB forward-walk scaling threshold (distance < 70, not 100), the list of obj+0x1C4 writers,
the phase-length source in 0x52D10, extra +0x548 readers, intermediate select states 6/7, run-agreement note.
All proposed function names were kept.

Sources: code (tools/pseudoc.py listings in work/scratch/m1viper2/) and runs made with tools/run2.sh. Scripts are
work/scratch/m1viper2/n.sh (runs m1viper2_nA, _nB, _nC) and d.sh (runs m1viper2_dA, _dB). Analysis helpers are
seg.py, slots.py and tl.py in the same folder. Anything not established is **unknown**.

**Run agreement.** nA and nC are identical from f1700 to f4200, with no differing write in the logged ranges. nB
follows them until f2181, when the CPU opponent's position starts to differ (distance obj+0x7C). After that, values
that depend on the opponent (distance scaling, turn-rate choice, projectile end points) differ in nB. Those values
are marked "(runs disagreed: ...)", and the nA = nC majority is reported. Values that do not depend on the opponent
agreed in all three runs. dA and dB agree with each other.

**Verifier runs.** m1viper2v_nA, _nB and _nC write exactly the same log lines as m1viper2_nA and _nC from f1700 to
f4200 (so the nA = nC values are confirmed by 5 of 6 runs; m1viper2_nB is the divergent one). m1viper2v_dB, _dC and
_dD are identical to m1viper2_dA and _dB from f1700; m1viper2v_dA (first started of its batch) diverged at f2151
(position writes) and is not used. All values below marked nA/nC or dA/dB were re-measured in the verifier runs.

## Selection

Script (in addition to the coin at 1600 and start at 1700 that run2.sh adds): `1690-1755:in2=bf` (cursor 0→4 at
f1690/1710/1730/1750), `1775-1777:in2=fe` (confirm), `1800-1802:in2=fe` (leave select).
- **0x503A98 = 1 written at f1775 by 0xCE4FC** in runs m1viper2_sel1, nA, nB, nC, dA and dB.
- The state goes 4 → 5 at f1800, then 6 (f1801), 7 (f1802), 8 (f1803), 9 (f1944) and 10 (fight) at **f2064** in every
  run (0x1A304 writes 10).
- Opponent 0x503A9C = 0, written at 0x19A40 (f1803) and 0x19D94 (f1944).
- Start health obj+0x1D0 = 520 in nA/nB/nC, which is param +0x44C.

## Measured values vs parameters (block 0xA4C0 = 0x19270[1])

| quantity | value | parameter (offset, value) | source |
|---|---|---|---|
| walk start fwd: speed scalar obj+0x1C4 / action 15 length | 2.5 / 11 frames | +0x534 = 2.5 ✓ | nA, nB, nC f2420-2430 |
| walk fwd: obj+0x1C4 | 2.3 | +0x540 = 2.3 ✓ | nA, nC (f2431-2479; distance 139.6-211.9); nB the same until the distance fell below 70 at f2457 (runs disagreed: nB 2.30 → 1.92, scaled by distance) |
| walk start back / walk back | 2.6 / 2.5 | +0x538 = 2.6 ✓ / +0x544 = 2.5 ✓ | nA, nB, nC f2120-2179 |
| walk start side / walk side (left and right) | 3.0 / 2.6 | +0x530 = 3.0 ✓ / +0x53C = 2.6 ✓ | nA, nB, nC f2220-2379 |
| obj+0x188 while walking | 0 fwd, 1 back, 2 left, 3 right | — | nA, nB, nC |
| per-frame horizontal displacement while walking | = obj+0x1C4 × stick command (\|obj+0xF8\| or \|obj+0xF4\|), checked frame by frame. Back 2.064→2.156, side 2.112→2.250, fwd 1.899→2.062 (nA/nC). First frame of action 16: 2.145 back, 2.250 side, 2.062 fwd | the commands ramp with the hold counters (+0x4A8.. = 88/104/80) | nA, nB, nC; fwd nB disagreed (1.16-2.06, distance < 70) |
| walk stop (action 17) | 11 frames, then 0 | — | nA, nB, nC |
| jump crouch (action 22) | 3 frames (f2520-2522) | — | nA, nB, nC |
| jump initial vy (obj+0x150) | 2.05 | +0x614 = 2.05 ✓ | nA, nB, nC f2520 |
| gravity | −0.03 per frame (2.05, 2.02, 1.99, ...) | +0x62C = 0.03 ✓ | nA, nB, nC |
| apex (obj+0xC) | 69.02 at f2591 (levers held to f2619) | — | nA, nB, nC |
| rise / fall / landing | action 23 70 frames, action 24 67 frames, action 25 15 frames | — | nA, nB, nC |
| frames in the air | y != 0 from f2524 to f2659 (136 frames): y > 0 to f2658 (1.35), y = −0.68 at f2659 (still action 24), set to the floor (0) at f2660 with action 25 | — | nA, nB, nC |
| speed scalar in actions 23/24 | 3.55 (no lever, so no horizontal movement) | +0x54C = 3.55 ✓ | nA, nC (nB: scaled by distance) |
| dash fwd / back / right / left: speed | 3.0 per frame, constant, not scaled by distance (exception: dA/dB right dash f2550 had steps 2.79-3.03 at distance 8.9, near the opponent) | +0x570 = +0x574 = +0x56C = 3.0 ✓ (all equal, so the +0x176 column is not separated) | fwd/back/right: nA, nB, nC; left: dA, dB |
| dash duration (lever and turbo released) | action 31 for 99 frames, then action 0 (no action 32/34) | — | nA, nB, nC (f2780, f2930, f3230), dA, dB (f2120 left, f2550 right) |
| dash with lever held | action 31 for 75 frames → action 33 for 25 frames (obj+0x1C4 2.3) → action 16 | 33 uses +0x540 = 2.3 ✓ | dA, dB f2300-2400 |
| obj+0x188 in a dash | 0 fwd, 1 back, 2 left, 3 right | — | nA, nB, nC, dA, dB |
| dash heat obj+0x1F0 | Each frame of 0x25C50: −1 while > 0 (0x26F78), then clamp to +0x610 (0x26F9C), then +60 on each frame of the press (0x27578). A 1-frame press gives 60. The 6-frame press in n.sh (f2780-2785) gave end-of-frame values 60, 119, 178, 180, 180, 180 (the clamp to 120 runs before the add), then 120 at f2786, then −1 per frame | +0x60C = 60 ✓, +0x610 = 120 ✓ | dA, dB (f2120, f2300, f2550); nA, nB, nC f2780-2786 |
| stick turn (L back + R fwd), obj+0x10A = yaw change per frame | ramps 1, 5, 11, ... with the hold counters. Then trunc(g13 × param): ≈181-186 with +0x510 = 384, 233-245 with +0x514 = 480 (obj+0xA0 = 1), 655-661 with +0x50C = 1280 | +0x50C/+0x510/+0x514 (below) | nA, nC (runs disagreed: nB 605-628 and 188-198, because the opponent's angle selected the parameters in the other order) |
| left shot (stand) | 7 projectiles of **kind 19**, one every 6 frames (f3489, 3495, ..., 3525; press f3480), slots 6, 5, 4, 3, 2, 1, 0 (in nA/nC slot 5, freed at f3524, took the 7th). Headings yaw+0x1800, +0x1000, +0x800, 0, −0x800, −0x1000, −0x1800 (yaw 0xF2CF in nA). Spawn y 10.77-11.12 | kind 19 speed 7.5 | nA, nB, nC |
| kind 19 flight | 7.5 per frame, constant. Spawn flags 0x2008 (homing bit 13), then 0x2000. Ended by the floor test (flags 0x2103, bits 0-1 = 3) at ages 10-93 (nA/nC); no age limit seen | kind +0x00 = 7.5 ✓, +0x1C = 180 (only clears homing, 0xA21F0) | nA, nC (runs disagreed on the end frames: nB ages 25-124) |
| left heat obj+0x1EA | 340 at f3489 (first shot only), −1 per frame; L ready obj+0x1DD = 0 | +0x5D4 = 340 ✓, max +0x5E0 = 340 | nA, nB, nC |
| left shot state | obj+0x170 = 3 at f3482 (0x38A5C), fire flag obj+0x1AC = 1 at f3489 (0x5329C), = 2 at f3495..f3525 (0x53314), action 0 / obj+0x170 = 1 at f3533 (0x5342C/0x53434) | — | nA, nB, nC |
| right shot (stand) | 1 projectile of **kind 25** in slot 16 at f3711 (press f3700). Spawn y 13.70, flags 8 → 0 | — | nA, nB, nC |
| kind 25 flight | speed 6.0, 6.0, then +0.125 per frame to 12.0 at age 49, then constant 12.0. Ended by the floor test (flags 0x103) at age 78 (f3791) | kind +0x00 = 6, +0x04 = 6, +0x08 = 48 ✓ (6 + 6 over 48 frames) | nA, nC (runs disagreed: nB ended at age 29, f3742) |
| right heat obj+0x1EC | +20 at f3711 (0x52A18); R ready stays 1 | +0x5D0 = 20 ✓ (max 200) | nA, nB, nC |
| right shot state | obj+0x170 = 2 at f3702 (0x388A0). Phase obj+0x17C: 0 → 1 f3710 → (fire f3711, 0x52DD4) → 2 f3719 → 3 f3772 → 0 and obj+0x170 = 1 at f3781 (0x52F60/0x52F68). The action stays 0 | — | nA, nB, nC |
| both shots (stand) | action 1 for 75 frames (f3900-3974). 1 projectile of **kind 36** in slot 16 at f3911 (0x53B30 sets obj+0x1AD). Spawn y 13.55, flags 0x2008 → 0x2000 | — | nA, nB, nC |
| kind 36 flight | speed 4.0, 4.0, then +0.125 per frame (12.5 on the 70th step). Ended by the floor test (0x2103) at age 88 (f4001) | kind +0x00 = 4, +0x04 = 16, +0x08 = 128 ✓ (rate 16/128) | nA, nC (runs disagreed: nB age 77) |
| both-shot heat obj+0x1EE | 280 at f3911 (0x52A48); C ready obj+0x1DF = 0 | +0x5D8 = 280 ✓, max +0x5E4 = 280 | nA, nB, nC |

How hits on the opponent were taken by these projectiles was **not logged** (the opponent object was not in the
write ranges).

## Parameter block values read by the movement and weapon code (python tools/params.py work/prog.bin 3a0 690)

| offset | Viper2 | (Temjin) | reader |
|---|---|---|---|
| +0x44C (health, index r6 = 0) | 520 | 1000 | 0x28320 |
| +0x4A8.. hold increase per direction | 88, 104, 80, 88, 88, 88, 80, 104 | 100, 96, 80, 52, ... | 0x25C50 |
| +0x50C/+0x510/+0x514/+0x518/+0x51C/+0x520 turn rates | 1280/384/480/2560/256/256 | 1280/400/496/2560/416/464 | 0x26B34-0x26D20 |
| +0x524/+0x528/+0x52C sub-state yaw steps | 0xB00/0x800/0xA00 | 0xA00/0xA00/0x800 | 0x33440 |
| +0x530/+0x534/+0x538 walk start side/fwd/back | 3.0/2.5/2.6 | 2.3/3.1/3.0 | 0x30650 |
| +0x53C/+0x540/+0x544 walk side/fwd/back | 2.6/2.3/2.5 | 1.78/2.9/1.7 | 0x30750 |
| +0x548/+0x54C/+0x550 | 3.8/3.55/2.3 | 1.6/1.95/1.6 | 23/24 (+0x54C at 0x30CB4/0x30E28; +0x548 also read at 0x30CD4/0x30E48), 35/37 (+0x548..+0x550) |
| +0x554..+0x568 walk while shooting | 2.3, 2, 2.3, 2.25, 2, 2.25 | | 0x30750 |
| +0x56C..+0x598 dash speeds | 3, 3, 3, 2.5, 2.25, 3, 2.35, 2.15, 3, 2, 1.95, 3 | +0x570 = 3.2 | 0x31704 |
| +0x59C/+0x5A0/+0x5A4 | 3.4/5.2/2.0 | 2.9/4.8/3.45 | 38/39, 40 (moves.md) |
| +0x5B0/+0x5B4/+0x5B8 close range R/L/C | 45/45/30 | 55/15/100 | 0x529B0 |
| +0x5BC/+0x5BE/+0x5C0 close angle R/L/C (s16) | 0x2800/0x2800/0x2000 | | 0x529B0 |
| +0x5D0/+0x5D4/+0x5D8 heat per shot R/L/C | 20/340/280 | 10/300/180 | 0x529B0 |
| +0x5DC/+0x5E0/+0x5E4 heat max R/L/C | 200/340/280 | 300/580/360 | 0x529B0 |
| +0x5E8..+0x608 post-dash lock by direction | 24,16,16,28,24,20,28,24,24 | | 0x312E0 |
| +0x60C/+0x610 dash heat / max | 60/120 | 30/120 | 0x25C50 |
| +0x614/+0x618/+0x61C..+0x624/+0x628 | 2.05/4.4/2.05/1.45 | 1.8/3.8/1.8/1.2 | 0x30A60, 0x311C0, 0x30CF0 |
| +0x62C/+0x630/+0x634/+0x638 | 0.03/0.02/0.05/0.03 | 0.03/0.05/0.05/0.08 | 0x30CF0 ff |
| +0x63C/+0x640 (damage scaling) | 15/80 | 10/80 | 0x33F18 |
| +0x644/+0x648/+0x64C/+0x650/+0x654 | 96/85/115/150/150 | 64/150/180/260/260 | 0x32950, 0x34170-0x34330 |
| +0x658/+0x65C/+0x660/+0x664/+0x668 | 5/5/80/16/32 | 15/5/70/24/32 | 0x30A60, 0x31A70, 0x32688 |
| +0x670/+0x674/+0x678 | 1.2/1.8/2.4 | 1.2/1.6/2.4 | 0x3681C, 19 |
| +0x488/+0x48C R fire sound | 0x120A/0x1232 | 0x1200/0x1228 | 0x359C4 |

Only the rows in the measured table were checked in runs. The other rows are read from the block only.

## Per-machine code pointers (block +0x3A8..+0x444)

| offset | Viper2 | caller / use | read? |
|---|---|---|---|
| +0x3A8 / +0x3AC | 0x52D10 / 0x52F90 | R shot, stand / walk (obj+0x170 = 2) | 0x52D10 read |
| +0x3B0 / +0x3B4 | 0x53280 / 0x534B0 | L shot, stand / walk (obj+0x170 = 3) | 0x53280 read |
| +0x3B8 / +0x3BC | 0x538D0 / 0x53960 | obj+0x170 = 5 | not read |
| +0x3C0 / +0x3C4 | 0x53730 / 0x537D0 | obj+0x170 = 4 (set by 0x52EAC when obj+0x180 = 5) | not read |
| +0x3C8 | 0x53A60 | action 1 (both shots) | partly read: sets obj+0x1AD at counter 0 of phase 1 |
| +0x3CC/+0x3D0/+0x3D4 | 0x55CF0/0x56180/0x55F30 | dash shots R/L/C (action 31) | not read |
| +0x3D8/+0x3DC/+0x3E0 | 0x55B80/0x55A30/0x54D90 | **unknown** | not read |
| +0x3E4/+0x3E8 | 0x54930/0x54650 | close-range R/L (actions 2/3) | not read |
| +0x3EC | **0** | no close-range C: the C close bit is never set (0x52C54), so both shots always give action 1 | code |
| +0x3F0/+0x3F4/+0x3F8/+0x3FC | **1, 1, 0, 0** (not code addresses) | tested for non-zero in 0x37E10 (moves.md) | code |
| +0x400..+0x41C | 0x54C10, 0x54CD0, 0x55220, 0x55020, 0x550D0, 0x54F70, 0x55390, 0x55690 | obj+0x180 weapon requests (moves.md) | not read |
| +0x420 | 0 | | |
| +0x424/+0x428/+0x42C | 0x53EB0/0x53C80/0x54100 | action 14 R/L/C | not read |
| +0x430 | 0x542B0 | action 27 path (machines 0 and 1 only, 0x384C8); moves.md cites 0x54578 (sub-state 13) inside it | not read |
| +0x434 / +0x438 | 0x6A890 / 0x6AB60 | called from 0x33440 at 0x34868 / 0x34EF0 | not read |
| +0x43C / +0x440 | 0x43620 / 0x43D00 | +0x440 called by action 41 (moves.md) | not read |
| +0x444 | 0x529B0 | weapon gauges (below) | read |

### Gauge routine 0x529B0 (differs from Temjin's 0x4B050)

1. Each heat is reduced by 1 while above 0 (0x529B0-0x52A00).
2. **Then** the cost is added when the fire flag == 1 (0x52A04-0x52A48).
3. **Then** the heat is clamped to its max (0x52A4C-0x52A9C). Temjin's 0x4B050 clamps before adding (0x4B0AC-0x4B0FC, then 0x4B100-0x4B144).
   With L cost = L max = 340 and C cost = C max = 280, those two channels are ready (bit 0) again only when their
   heat reaches 0.
4. Ready bit 0 = heat ≤ max − cost for each channel (0x52AA0-0x52B20).
5. **New in Viper2:** 0xBFD50(obj+0x200, 7) counts the occupied slots 0-6. If any is in use, **obj+0x1DD (L ready)
   = 0** (0x52B24-0x52B34). Measured: written by 0x52B34 from f3490 (nA, nB, nC).
6. Close bit 1 is set when −9.0 < obj+0x80 < 9.0, distance obj+0x7C ≤ +0x5B0/+0x5B4/+0x5B8,
   |obj+0x84 − yaw| ≤ s16 +0x5BC/+0x5BE/+0x5C0, and the pointer +0x3E4/+0x3E8/+0x3EC is non-zero
   (0x52B38-0x52C68).
7. Gauge % = (max − heat)·100/max (0x52C6C-0x52D04).

### Left shot stand routine 0x53280 (burst)

- Counter obj+0x178 runs +1 per frame. Animations: 0x47E90 up to counter 7, 0x47E98 up to 43, 0x47EA0 after.
- **Counter 7:** if L ready bit 0 is set, fire flag obj+0x1AC = 1, sound 0x1208 (0x1230 when obj+0x68 != 0) and
  obj+0x1A6 = 1. Otherwise obj+0x1A6 = 0 (0x53290-0x532D8).
- **Counters 13, 19, 25, 31, 37, 43** ((c − 13) % 6 == 0 and c − 13 ≤ 30) with obj+0x1A6 != 0: fire flag = 2 plus
  the same sound (0x532DC-0x5333C).
- Flag 2 is not cleared by 0x33440's ready test, which clears only flag == 1 (0x35944). It does not add heat either,
  because 0x529B0 adds only for == 1. 0x33440 calls fire_weapon_l for any non-zero flag (0x359F8).
- **After counter 51:** action 0, obj+0x170 = 1, obj+0x194 = 0, counter 0 (0x5342C-0x53454).
- At counter 44: action 9 if obj+0x180 == 13, or obj+0x170 = 5 if obj+0x180 == 6 (0x53458-0x534A0).

### Right shot stand routine 0x52D10

Phases obj+0x17C. Each phase ends when the counter obj+0x178 reaches the u16 at +4 of the record pointed to by the
second word of the 8-byte entry 0x47E30/38/40/48 (0x52D48-0x52D7C, 0x52DD8-0x52DF8, 0x52EBC-0x52EF0, 0x52F04-0x52F38).
- Phase 0: the raise.
- Phase 1: sets fire flag obj+0x1AB = 1 at counter 0 (0x52DD4). At its end:
  - right latch obj+0x138 set and R ready bit 1 → action 9 with obj+0x174 = 0;
  - right latch set and R ready == 1 → phase 1 again (a repeat shot while held, **not measured**: the press was 6 frames);
  - left latch set and L ready bit 1 → action 9 with obj+0x174 = 1;
  - otherwise phase 2, and obj+0x170 = 4 if obj+0x180 == 5.
- Phase 3 ends with obj+0x170 = 1 (0x52F68).
- Measured phase lengths (nA, nB, nC): 8, 9, 53 and 9 frames.

## Spawn routines (tables 0xBD8A0 / 0xBD990 / 0xBDA80, entry 1 = +24)

Case order (weapons.md): default, action 31 with obj+0x188 == 0, action 31 other, action 31 with obj+0x188 == 1,
action 24, action 14.

| channel | routine | kind | slots (base, count) | init | other |
|---|---|---|---|---|---|
| L default | 0xA29F0 | 19 | obj+0x200, 7 → slots 0-6 | 0xA1D70(g3 = 2) | returns at once if obj+0x1B0 != 0. Heading = yaw + 0x1800 − n·0x800, n = (counter − 7)/6; the reverse sign when action 16 and obj+0x188 != 3 (0xA2A64-0xA2A98); action 10 uses obj+0x17A (0xA2AB8). Measured fan above |
| L 31/dir0 | 0xA2AF0 | 20 | 0-6 | 0xA1D70 | |
| L 31/other | 0xA2BA0 | 21 | 0-6 | 0xA1D70 | |
| L 31/dir1 | 0xA2C90 | 22 | 0-6 | own code | needs 0xBFD50(.., 7) == 0 first; sets obj+0x1B0 = 1 (0xA2CB4), flags 0x2008 |
| L action 24 | 0xA3000 | 23 | 0-6 | own code | sets obj+0x1B0 (0xA3028) |
| L action 14 | 0xA3330 | 19 | 0-6 | 0xA1D70 | |
| R default | 0xA33D0 | 25 | obj+0x2E0, 10 → slots 7-16 | proj_init_aimed 0x9EA80(g3 = 2) | flags 8 |
| R 31/dir0 | 0xA3430 | 26 | 7-16 | 0x9EC80 | flags 8 |
| R 31/other | 0xA3490 | 27 (three spawns) | 7-16 | own code | |
| R 31/dir1 | 0xA3820 | 28 | 7-16 | 0x9EC80 | flags 8 |
| R action 24 | 0xA3880 | 29 (three spawns) | 7-16 | own code | |
| R action 14 | 0xA3C10 | 30 | 7-16 | 0x9EA80 | flags 8 |
| C default | 0xA3C70 | 36 | 7-16 (shared with R) | 0x9EA80(g3 = 4) | flags 0x2008 |
| C 31/dir0, other, dir1 | 0xA3CE0, 0xA3D50, 0xA3DC0 | 32, 33, 34 | 7-16 | 0x9EC80 | flags 0x2008 |
| C action 24 | 0xA3E30 | 35 | 7-16 | 0x9EE80 | flags 0x2008 |
| C action 14 | 0xA3EA0 | 36 | 7-16 | 0x9EA80 | flags 0x2008 |

**0xA1D70** (the L init routine):
- spawn point from copro cmd 56 with the 3 u16 at 0x562436 + g3·12, copied to slot +0x10 and aux +0;
- flags 0x2008, age 0;
- pitch slot +6 from cmd 10 of (cmd 62 result, opponent y − spawn y). Cmd 62 is not decoded;
- aux +0x28 from cmd 31 (same argument order as 0x9F280);
- aux +0x14 = kind speed. The heading is written by the caller.

**Kind handler table 0xBDB70:**
- kinds 19-24 → move 0xA1F10, second handler 0xA2220;
- kinds 25-30 → 0x9F910, 0xA2500;
- kinds 31-36 → 0x9F910, 0xA2720.

**0xA1F10 (move, kinds 19-24):**
- Flags 8-11 free the slot. When 0xBFD50(obj+0x200, 7) == 0, obj+0x1B0 is set to 0.
- With bit 13, heading and pitch turn toward the opponent (cmd 37), limited to kind +0x0C/+0x0E per frame.
- Velocity comes from cmd 69 (pitch, heading, aux +0x14).
- The floor test (0x6FA10) works like 0x9F910's and also ends the slot above y = 1000.0. Otherwise it moves.
- Bit 13 is cleared at age ≥ kind +0x1C, and age += 1. There is no age-based removal.
- In the end state (age bit 15) it only adds 1 to the age.

**Kinds 19-36 (ROM 0x13B3F8 + kind·0x30; damage 0x13A728 + kind·16):**

| kind | speed / +4 / +8 | turn h/p | life | pitch +0x2C/+0x2E | damage base / dist / min / max |
|---|---|---|---|---|---|
| 19 | 7.5 / 0 / 0 | 120/72 | 180 | 0x8000/0 | 150 / 0 / 0 / 999 |
| 20 | 7 / 0 / 0 | 120/192 | 150 | 0x8000/0 | 40 / 0 / 0 / 999 |
| 21 | 8.5 / 0 / 0 | 144/176 | 150 | 0x8000/0 | 100 / 0 / 0 / 999 |
| 22 | 4 / 8 / 128 | 114/68 | 150 | 0x8000/0 | 120 / 0 / 0 / 999 |
| 23 | 5.5 / 6.5 / 64 | 96/128 | 210 | 0x8000/0xE800 | 120 / 0 / 0 / 999 |
| 25 | 6 / 6 / 48 | 48/64 | 150 | 0x8000/0 | 57.5 / −0.05 / 35 / 55 |
| 26 | 4.5 / 7.5 / 32 | 48/48 | 150 | 0x8000/0 | 67.5 / −0.05 / 45 / 65 |
| 27 | 6 / 6 / 72 | 48/48 | 150 | 0x8000/0 | 52.5 / −0.05 / 30 / 45 |
| 28 | 6 / 6 / 72 | 48/48 | 150 | 0x8000/0 | 32.5 / −0.05 / 5 / 30 |
| 29 | 9 / 3 / 72 | 48/48 | 150 | 0x8000/0xE800 | 52.5 / −0.05 / 35 / 45 |
| 30 | 8 / 4 / 32 | 160/48 | 150 | 0x8000/0 | 42.5 / −0.05 / 15 / 40 |
| 32 | 4 / 16 / 128 | 256/312 | 180 | 0/0 | 250 / 0 / 0 / 999 |
| 33 | 4 / 16 / 128 | 128/312 | 180 | 0x1800/0x1800 | 180 / 0 / 0 / 999 |
| 34 | 4 / 16 / 128 | 117/312 | 180 | 0x1800/0x1800 | 150 / 0 / 0 / 999 |
| 35 | 4 / 16 / 128 | 224/336 | 180 | 0xE800/0xE800 | 225 / 0 / 0 / 999 |
| 36 | 4 / 16 / 128 | 288/312 | 180 | 0x1800/0x1800 | 250 / 0 / 0 / 999 |

Kinds 24 and 31 are not in Viper2's three tables. Which machine uses them was **not checked**.

## Differences from Temjin's code path (shown above)

- Gauge routine: cost is added before the clamp, and the L channel is not ready while any of slots 0-6 is in use
  (0x52B24).
- Left shot: a burst of up to 7 kind-19 rounds, one every 6 frames, fanned ±0x1800 around the yaw (Temjin: one kind-1
  round). Only the first costs heat (flag 1); the rest use flag 2.
- Slots: L uses 0-6. R and C share slots 7-16 (Temjin: L 0-1, R 2-5, C 6).
- Both shots: action 1 lasts 75 frames (Temjin 60, notes.md). There is no close-range C weapon (+0x3EC = 0), so
  action 4 cannot happen.
- Kinds 19-24 use their own move handler 0xA1F10.
- Movement uses the common action-table handlers (0x33190 in notes.md): the logged writes of obj+0x1C4 after f2064
  come from 0x30734 (0x30650), 0x30968 (0x30750), 0x30A4C (0x30980), 0x30BA4 (0x30A60), 0x30CB8 (0x30BB0), 0x30E2C
  (0x30CF0), 0x30FF8 (0x30E60), 0x316E4/0x31814/0x31830/0x31844 (0x31290), 0x319F0 (0x31970) and 0x34714/0x36708
  (0x33440) (m1viper2v_nA, _dB). No per-machine movement code was seen; only the parameter values differ.

## Functions named from the code

| address | name | evidence |
|---|---|---|
| 0x529B0 | viper2_weapon_gauges | param +0x444 of block 1; heat/ready/gauge for the 3 channels (code above) |
| 0x53280 | viper2_lshot_stand | param +0x3B0; fire flag 1 at counter 7, 2 at 13..43; run nA |
| 0x52D10 | viper2_rshot_stand | param +0x3A8; fire flag at phase 1 counter 0; run nA |
| 0xA29F0 | viper2_spawn_l | 0xBD8A0[1] default: kind 19, slots 0-6, fanned heading; run nA |
| 0xA33D0 | viper2_spawn_r | 0xBD990[1] default: kind 25, slots 7-16, 0x9EA80; run nA |
| 0xA3C70 | viper2_spawn_c | 0xBDA80[1] default: kind 36, slots 7-16, 0x9EA80; run nA |
| 0xA1D70 | proj_init_l_v2 | spawn point/pitch/speed init used by Viper2's L kinds 19-21 |
| 0xA1F10 | proj_move_kind19_24 | move handler of kinds 19-24 (0xBDB70) |
| 0xBFD50 | proj_count_used | returns how many of n slots (kind byte != 0) are in use |

## Open questions

- Walking displacement depends on the stick hold counters and on the distance to the opponent. A steady-state walk
  speed with the counters at the 0x600 clamp was not reached in the 60-frame holds.
- Why actions 15 and 17 last 11 frames (notes.md gives 15 for Temjin) is **not traced** (animation length is the
  likely source, but it was not read).
- The repeat right shot while held (phase 1 loop of 0x52D10) and the walking shot routines (+0x3AC, +0x3B4) were not
  measured.
- Dash shots, close-range weapons, action-14 shots, jump shots (kinds 20-23, 26-30, 32-35) were not measured.
- Per-machine routines +0x3B8..+0x3C4, +0x3CC..+0x3E0, +0x400..+0x41C, +0x424..+0x43C: not read.
- Hits of these projectiles on the opponent were not logged.
- Copro cmd 62 (in 0xA1D70) is not decoded.
