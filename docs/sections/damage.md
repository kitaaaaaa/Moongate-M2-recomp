## Damage, hits and hit reactions

Verified by an independent check: about 110 claims re-checked against the code (pseudoc/xref) and the logs of
damage1-5/damage10, plus re-runs damagev0/v5/v6/v7. Changed: the hit-ignore timer values (it is 1 at the end of the hit
frame, not 2), +0x46 (set to -1 on every applied hit), +0x1DA (the decrement is not player-only), the result sounds
(4 codes, conditional), 0xD30F0 also sets S = 115, the step order of +0x190 = 2, the "actions 2..13 never entered"
claim (action 4 was entered in damage3 f2580), the "time-up" label, "radius", "shown", "param+0x34" and the action-18
name rewritten as **unknown** / plain code facts. Re-runs of the damage5 set-up with the current build did not reproduce
its frames (damagev6 KO at f14214; damagev7 no KO by f14214), so damage5 frame numbers are from its log only.

Runs (all from tools/run2.sh, no player input unless said):
- **damage1 / damage2**: idle player, writes logged on the health and hit fields, frames 2390-6800.
- **damage3**: player presses both shot buttons for 5 frames every 40 frames (f2420-6700). Logged on the CPU object.
- **damage5**: idle player, death-match. Backup RAM came from damage2_backup.bin with 0x1D00016 = 0xFF and the
  checksum 0x1D00014 recomputed (work/scratch/damage/cksum.py, a copy of 0x3120 over the 34 bytes from 0x1D00016,
  stored by 0x2440 / 0x22F0). It was passed with M2_BACKUP. The fight ran until the player was KO'd (f15078).
- **damage4**: like damage5 but with the checksum left unchanged; the setting was not used and the fight ended on time at f6717.
- **damage10**: reads of 0x565300-0x565C47 at f4578-4579.

### Fields

| field | size | meaning | source |
|---|---|---|---|
| obj+0x1D0 | s16 | health. Reduced by the damage at 0x34470. Set to 0 at a KO (0x34570) | code; damage1 |
| obj+0x1D2 | s16 | read by the round-result code (0x1A8F0, 0x1AAFC, 0x1AA50); whether it is what is displayed is **unknown**. 0x248F8 moves it toward +0x1D0 by at most +0x1D4 per frame (a fall is held at 0 per frame while 0x503A60 == 0) | 0x248F8; damage1 (falls 10/frame after each hit) |
| obj+0x1D4 | s16 | step for +0x1D2 = +0x1D0/100 (10 for Temjin) | 0x28350 |
| obj+0x1D8 | s16 | start (max) health, stored together with +0x1D0: param[0x44C + r6·4] when 0x503AC0 == 0, ×2/5 when 1, else 600 (1000 Temjin in damage2) | 0x282F0-0x28330; damage2 dump |
| obj+0x1D6 | s16 | damage applied this frame. 0 every frame (0x33F04); the hit's damage on a hit frame (0x3410C) | damage2: 0x63, 0x94, 0x94, 0xA6 |
| obj+0x1DA | u8 | set to 0xFF when this robot is the player (+0x30 == 0) and the opponent's +0x1D6 != 0; otherwise (any robot) −1 per frame down to 0 | 0x33EC0-0x33EF0 |
| obj+0x48 | s16 | hit source: (slot index << 8) \| slot type byte (path 0xBEE20); 10 on path 0xDFCB0 | 0xBF5D8, 0xE29FC; damage2: 0x507, 0x508 |
| obj+0x4A | s16 | incoming hit damage before scaling, cleared after use (0x343B4) or discarded (0x3451C) | 0xBF5B8; damage2 |
| obj+0x4C | s16 | hit kind: 1 from the slot hit test 0xBEE20 / 0xBED20 / 0xBEDA0, 16 from 0xDFCB0 | 0xBF5DC, 0xE29E8 |
| obj+0x50 | s16 | hit angle (from the slot record +8, atan2 via copro cmd 10 in 0xBED20, or the attacker's +0x1C0 in 0xDFCB0) | 0xBF5C4, 0xBED74, 0xE29B4 |
| obj+0x4E | s16 | accumulated small-hit damage. Adds the damage (0x341B4), falls 1 per frame (0x34548), reset to 0 by reactions | damage2: 0x63 → 0 in 99 frames |
| obj+0x190 | s16 | hit-ignore timer. While != 0 the hit block is skipped and +0x4A is cleared; −1 per frame while != 0 at 0x34530 | code; damage2 |
| obj+0x192 | s16 | damage absorber (name from the code's effect only): if > damage, it is reduced by the damage and the damage becomes 0; otherwise it is set to 0 and the full damage is applied | 0x340DC-0x34108 |
| obj+0x176 | s16 | hit side 0..3 = 0x182C8(+0x50 − (+0x34 + +0x184)). Action 18 selects its animation with it | 0x34198, 0x32554 |
| obj+0x17E | s16 | reaction variant (action 18: 0 or 1; action 19: copy of +0x4C) | 0x342DC/0x342FC, 0x3435C |
| obj+0x174 | s16 | action 19: 1 when the damage > 500 | 0x34354 |
| obj+0x150 | f32 | vertical velocity (y += vy each frame; "obj+0x150" below). Set on a reaction: 0.8 (action 19), 0.9 (action 19 with +0x174), 0.5 (action 26) | 0x34278, 0x3439C, 0x342B4 |
| obj+0x19A | s16 | 0 when a hit takes health from ≥ max/3 to below it, 1 from ≥ max/5 to below it (only when *(obj+0x70)+0x34 > 0). Action 18 and action 41 set random values. For the player 0x27970 copies it to 0x5033D2 and then sets it to −1 every frame (0x27C10, 0x27C18). Meaning **unknown** | 0x343C0-0x34464, 0x32620, 0x33164 |
| obj+0x02 | s16 | 0 while fighting; 2 at a KO (0x3456C); 3 when +0x18C == 0x4B (0x33EAC) | damage5: 2 at f15078, 3 at f15153 |

### Hit source: 0xBEE20 (slot hit test)

- Each robot has 32 slot records of 0x20 bytes at obj+0x200. Record byte 0 is a type and +2 holds flags. 0xBEE20(g0 =
  robot) tests the robot's own slots against the opponent (r6 = obj+0x74), and when 0x503A7C == 0 it also tests the
  opponent's slots against itself (0xBF3B0). Each loop is skipped when the target's obj+2 != 0 (0xBEF38, 0xBF3DC). The
  test uses copro cmds 0x46/0x47/31/10/30/29.
- Damage for type t comes from the RAM table **0x565ED0 + t·16 = {base f32, slope f32, min s32, max s32}**, copied
  from ROM 0x13A728 by 0xBE1D8:
  `+0x4A = clamp((int)(base + slope · v), min, max)`. v is a float per slot at 0x565348 + slot·0x2C (own slots) or
  0x5658C8 + slot·0x2C (opponent's slots). The code that writes v was **not found**: the write log did not catch it.
  Measured at damage10 f4579: v = 318.58 for slot 5, type 7 → 175 − 0.25·318.58 = 95.35 → 95 = +0x4A (damage2 f4579).
- The hit sets bit 10 of the slot's flag word (0xBF5EC). Slots with any of flag bits 8-11 set, or record +4 bit 15
  set, are skipped.
- When the target's action is 14, word +4 of the 16-byte record 0x565E30 + machine·16 (sent with copro cmd 0x46) is
  multiplied by 0.5 instead of 1.0 (0xBEF50, 0xBF3C0). What the value measures is **unknown**.

| type | base | slope | min | max | ROM 0x13A728 + t·16 |
|---|---|---|---|---|---|
| 1 / 2 / 3 / 4 / 5 / 6 | 100 / 150 / 75 / 75 / 100 / 180 | 0 | 0 | 999 | |
| 7, 11 | 175 | −0.25 | 80 | 140 | |
| 8 | 320 | −1.2 | 100 | 260 | |
| 9 | 150 | −0.3 | 60 | 90 | |
| 10 | 125 | −0.25 | 50 | 100 | |
| 12 | 150 | −0.3 | 60 | 120 | |
| 13..18 | 20 | 0 | 0 | 999 | |
| 19 / 20 / 21 / 22 / 23 | 150 / 40 / 100 / 120 / 120 | 0 | 0 | 999 | |

Which weapon each type is: see "Hit source obj+0x48" in weapons.md (type = slot << 8 | projectile kind; 0x507 / 0x508 are slot 5, kind 7 standing R and kind 8 forward-dash R). In damage2 the CPU (Temjin) hit the player with types 7 and 8 from slot 5.
In damage3 the player's hits on the CPU had +0x4A = 0x14 (20) each time.

Other writers of +0x4A: 0xBED20 (base only, `(int)table.base`, +0x4C = 1) and 0xBEDA0 (similar, not fully read). In
0xDFCB0 (0xE2954-0xE29E8) the value comes from the attacker's parameter block: +0x5C4 / +0x5C8 / +0x5CC chosen
by a selector 0/1/2 at r7+4, and 3 → 0.8 × +0x5CC. This path sets +0x4C = 16, +0x48 = 10 and +0x3E..+0x46. Temjin's
values are 250 / 380 / 350. No 0xDFCB0 hit happened in the runs.

### Applying a hit: 0x33440 (0x33EB0-0x34588), once per frame per robot

Runs only when obj+0x30 != 3 and obj+2 == 0. On a frame with +0x190 == 0 and +0x4A != 0:

1. **Scaling by fight time.** t = 0x503A20 is the fight frame counter: 1 at f2398, +1 per frame (0x1A450), held at
   0xF00 (0x1A460, from f6238 in damage2). S = 0x503AB4. 0x19B40 sets S to 100 / 105 / 110 when 0x503A74 is
   0 / 1 / other, 0x18674 sets it to 100 and 0xD3124 (in 0xD30F0) to 115. S was 100 in damage2.
   - t ≤ 1439: d = base·S/100
   - t ≤ 2879: d = base·S·(100 + (t − 1440)/144)/10000
   - t > 2879: d = base·S·110/10000
2. **Action modifiers.** When +0x4C == 16 and the action is 11: d = d·param[0x63C]/100. When +0x4C != 16 and the
   action is 14: d = d·param[0x640]/100. Temjin's values are 10 and 80.
3. **Machine 8** (obj+0x64 == 8) only, by 0x503AC0: 1 → ×115/100, 2 → ×130/100, > 2 → ×150/100 (0x34038-0x340BC).
4. **Cap.** d is limited to 0x503AB8, which is 600 (0x18680, 0x19BA4, 0xD3130).
5. **Absorber** obj+0x192 (see table). Then +0x1D6 = d (0x3410C). **+0x190 = 2** is written earlier, right after step 1
   (0x33FD0); some reactions below overwrite it.
6. **Reaction** (params read from 0x51AB14). Temjin's values: 0x648 = 150, 0x64C = 180, 0x650 = 260, 0x654 = 260,
   0x664 = 24, 0x668 = 32, 0x66C = 16.

| condition (first match) | result | source |
|---|---|---|
| (+0x4C == 16 and action 11) or (+0x4C != 16 and action 14) | no action change; +0x3C = +0x50; +0x190 = param[0x66C] | 0x34130 |
| d < param[0x648] and +0x4C == 16 | action 18, +0x17E = 0, +0x4E = +0x4C = 0 | 0x3416C |
| d < param[0x648] | +0x4E += d. If +0x4E ≥ param[0x654]: action 19 (+0x150 = 0.8). Otherwise in actions 0/15/16/17: +0x3C = +0x50 only; in actions 23/24/28: +0x190 = param[0x668] | 0x341AC-0x3427C |
| d ≥ param[0x648], action 23/24/28 | action 26, +0x150 = 0.5 | 0x34298 |
| d < param[0x64C] | action 18, +0x17E = 0 | 0x342D0 |
| d < param[0x650] | action 18, +0x17E = 1 | 0x342EC |
| otherwise | action 19, +0x174 = (d > 500), +0x150 = 0.9 or 0.8 | 0x3432C |

7. **Health.** +0x1D0 −= d (0x34470). For the player (+0x30 == 0), d > +0x1D8 / 4 also sends sound_cmd 0x1311
   (0x34498). When 0x503A7C != 0 and +0x46 bit 15 is clear and obj+2 != 1, it calls 0x3F900 with +0x3E..+0x46
   (purpose **unknown**). +0x46 = −1 is then set on every applied hit (0x34514; damage2 at each hit frame).
8. Every frame: +0x190 −1 if != 0, +0x4E −1 if > 0. **KO:** when +0x1D0 ≤ 0 and obj+2 is neither 2 nor 3, it sets
   obj+2 = 2, +0x1D0 = 0, **action 41**, +0x170 = +0x17A = +0x18C = 0 (0x34554-0x34584).

### Measured hits on the idle player (damage1/damage2; damage5 with death-match had different hit frames)

| frame | type (+0x48) | +0x4A | t | scaled d | health after | reaction |
|---|---|---|---|---|---|---|
| 4579 | 0x507 | 95 | 2182 | 95·105/100 = 99 | 901 | none (+0x4E = 99) |
| 5464 | 0x507 | 135 | 3067 | 135·1.10 = 148 | 753 | none (+0x4E = 148) |
| 5509 | 0x507 | 135 | 3112 | 148 | 605 | none (+0x4E = 103 + 148 = 251 < 260) |
| 5910 | 0x508 | 151 | 3513 | 166 | 439 | 166 ≥ 150 → **action 18** (+0x17E = 0) for 11 frames, f5910-5921 |
| 5917 | 0x508 | 165 | – | – | – | discarded: +0x190 != 0 during action 18 |

- In damage3 the CPU took 20 / 21 / 22 per hit as t passed the time bands: f4169 20, f4689 21, f5409 22. This
  matches the formula.
- **Hit-ignore timer, measured (damage2):** on the hit frame 0x33FD0 writes 2 and 0x34530 then writes 1; it is 0 on the
  next frame (f4579/f4580). During action 18 0x326D4 writes 2 every
  frame. When action 18 ends, 0x32688 sets param[0x664] = 24 (f5921), which runs down to 0 at f5945.
- Action 18 (0x32540) takes its animation from param[0x278 / 0x27C + (+0x176 & 3)·32], or 0x280 / 0x284 when +0x17E
  != 0. It ends when +0x17A ≥ (halfword +4 of the record at 0x51AB08) − 1; +0x17A advances only while +0x1DB and +0x1DC ≤ 0xF9 (0x326A4-0x326CC). It then sets action 0, +0x170 = 1 and
  +0x190 = param[0x664].
- Actions 19, 20, 21 and 26 were never entered from a hit in these runs. 19 → 20 → 21 → 0 was seen from player input
  (run act2), so what 19 does as a hit reaction is **not measured**. Action 4 was entered by the player in damage3
  (f2580, 0x38B14); actions 11 and 14 were not entered in these runs. Their link to damage is only the action-11 and
  action-14 rules above.

### KO and the end of the round (damage5, and code in 0x1A3B0)

- f15078: hit 140 at 135 health → +0x1D0 = −5 (0x34470), then 0 with obj+2 = 2 and action 41 (0x3456C-0x34578).
- +0x1D2 was not logged in damage5 (by 0x248F8 with +0x1D4 = 10 it reaches 0 from 135 in 14 frames). On f15092 the fight state 10 handler moved to state 11
  (0x1AB58). The KO checks (0x1AAFC / 0x1A8F0) test the **player's +0x1D2 first**: if it is 0, then 0x503AB0 = 1 and
  0x5032F4 = 0x41. Otherwise, if the CPU's +0x1D2 (0x5042A2) is 0, then 0x503AB0 = 0 and 0x5032F4 = 0x40.
- Path 0x1A9E4 (taken when 0x503A7C == 0, as in all these runs): when 0x503A18 ≤ 0xF423E and r5 == r6 == 0 (r5/r6 =
  0x63 at 0x1A6D8; their meaning is **unknown**) the state advances at once and the result compares +0x1D2/+0x1D8 of
  both robots; otherwise it runs the KO checks at 0x1AAFC. Whether this is the time-up path is **unknown**. Player lower → 0x503AB0 = 1 /
  0x41. Player higher → 0 / 0x40 and 0x503A90 += 1. Equal → 2 / 0x42. With 0x503AA0 == 0: 0x503AB0 = 5 / 0x43 and
  sound 0x1012. The meaning of the 0x503AB0 / 0x5032F4 values beyond these branches is **unknown**.
- f15093: state 11 (0x1AEF0) wrote action 41 again (0x1B1B8), as it also does at time-up (damage1 f6718). f15153:
  obj+2 = 3 (0x33EAC, +0x18C == 0x4B, 75 frames after the KO).
- After the KO the states were 21 (f15093), 19 (f15183, set by 0x87998), 20 (f15184, 0x885F4) and 12 (f15362,
  0x88AF4). During state 20, 0xF69C0 copied blocks back into the player object, and the KO code ran again at f15287.
  After the time-up in damage1 the order was 21 → 12 instead. States 19/20 are the KO replay (docs/sections/replay.md).
- 0x1AB60 sends sound_cmd 0x1110 when (0x5024E8 & 0x3F) == 0 and 0 < player +0x1D0 < +0x1D8/8. 0x1AB9C then sends
  by 0x503AB0: 5 → 0x1312, 1 → 0x1315, 0 → 0x1314, 2 → 0x1313 (0x1ABD4, 0x1AC08, 0x1AC3C, 0x1AC84), each only when
  0x503A7C != 0 or 0x503A80 != 9. damagev6: state 11 (0x1B1A8) then set 0x503AB0 = 4, a counted loss (replay.md).
- Action 41 (0x33110) calls the per-machine callback param[0x440]. When (0x5024E8 & 7) == 0 (every 8 frames in damage4
  f6726-6982) it sets +0x19A = (0xF5C98() & 0xFF) mod *(obj+0x70)+0x34 (0xF5C98 is a 31-bit multiplier generator). It zeroes +0x1C4.

### Functions

| address | name | purpose | source |
|---|---|---|---|
| 0x248F8 | (unnamed) | move +0x1D2 toward +0x1D0 by at most +0x1D4 per frame; a fall is 0 while 0x503A60 == 0. "health_bar_step" rejected: display not established | code; damage2 |
| 0x182C8 | angle_quadrant | 16-bit angle → 0..3 (0x6000..0xA000 → 0, 0xA001..0xDFFF → 2, 0x2001..0x5FFF → 3, else 1) | code |
| 0xBEE20 | slot_hit_test | test the robots' slot records (obj+0x200, 32 × 0x20) against the other robot and write hit fields +0x48/+0x4A/+0x4C/+0x50 | code; damage2 |
| 0xBED20 | slot_hit_set | write the hit fields from a slot (damage = (int)table base, angle via copro cmd 10, +0x4C = 1), set slot flag bit 10 | code |
| 0xBE1D8 | copy_hit_tables | copy ROM 0x13A728 → 0x565ED0 (damage table), 0x13DA68 → 0x565E30, 0x13B3F8 → 0x562CB0, 0x12A728 → 0x566BA0 | code |
| 0x32540 | act18 | action 18 handler; the hit code enters it for d < param[0x650] (see table), but it was also seen without a hit (funcs table, run tour188), so "hit_stagger" is not supported. At its end: action 0, +0x190 = param[0x664] | code; damage2 |

### Open

- Who writes the per-slot value v (0x5658C8 + slot·0x2C) and what it measures. 0x503A74 (it selects S = 100/105/110).
- Action 19 as a hit reaction, actions 20/21/26 after hits, actions 2..14, the +0x4C = 16 path (0xDFCB0) and
  +0x192 (absorber) writers 0x542B0 / 0x5B3B0. None were exercised.
- (+0x150 is now in "obj+0x150" below; +0x19A, the 0x3F900 request fields and states 19/20 are now in link.md and replay.md.)

## obj+0x150: vertical velocity (workflow wf_5be4770f-5e4, runs fh*, checked)

- obj+0x150 is the robot's vertical velocity, units per frame: the motion routines do y (obj+0xC) += vy each frame
  (act23 0x30C94, act24 0x30E04, act29 0x31270, act35 0x31D8C / 0x31E28, act37 0x32170, pre19 0x378A8, pre26
  0x37934, pre28 0x379C4, Temjin +0x430 0x4CCE8 / 0x4CE20, and the 24 air-shot routines +0x3D8..+0x3E0 of all
  machines, e.g. 0x4E170, 0x4E350, 0x4E4B0, 0x51B80 ... 0x68C70; Belgdor's entry is 0x59560). In 0x4E4B0 only the
  gravity step depends on +0x178 > 21; y += vy runs every frame.
- **Writers:** init 0x283DC = 0; act22 0x30BA0 = param+0x614 (every frame of 22); act35 0x31E1C = +0x614 while the
  counter ≤ 7; act37 0x320D4 = +0x614 at counter 0; robot_input 0x385F8 = −param+0x618 (inward levers in 23/35/37 →
  action 29); hit code 0x34278 = 0.8, 0x342B4 = 0.5, 0x3439C = 0.9, 0x343AC = 0.8; robot_move 0x36BF0 / 0x36E7C /
  0x36F24 = 0, and 0x36FE8 = 0 (floor more than 5.0 below y, action not 19/22-29/35/37 → action 28); landing = 0 at
  pre24 0x37808, pre26 0x37970, pre28 0x379FC, pre29 0x37A38; link copy 0x27E44.
- **Gravity:** pre23 0x37778, pre35 0x37C24, pre37 0x37CF4: vy −= +0x62C, no cap; at vy ≤ 0 → action 24 (27 when
  +0x180 == 15). act24 0x30DFC and the air-shot routines: −= +0x62C, cap −+0x61C. pre19 0x378A0, pre28 0x379BC:
  −= +0x634, cap −+0x624. pre26 0x3792C: −= +0x630, cap −+0x620. act29 0x31268: += +0x638 while vy > −+0x628 (Temjin
  starts at −3.8 < −1.2, so it stays −3.8). Temjin: 0x614 1.8, 0x618 3.8, 0x61C 1.8, 0x620 1.8, 0x624 1.8, 0x628 1.2,
  0x62C 0.03, 0x630 0.05, 0x634 0.05, 0x638 0.08 (tools/params.py).
- **Measured (Temjin):** jump fhjmp2: vy = 1.8 at f2450, 23 at f2453, −0.03 per frame, apex f2513, 24 at f2515, cap
  −1.80 at f2573, landing 25 at f2574 (vy = 0). Action 26 (fhjmp2 = fhjmp3): 0.5 at f4974, −0.05 per frame, apex y
  55.05 at f4983-4984, vy −1.85 from about f5021, landing f5032. Action 19 (fhk50a = fhk50b): 0.8 at f6107, apex 6.00
  at f6122, floor at f6138; pre19 does not clear vy on the floor, so it stays −1.85 through action 20 to f6200. The 0.9
  branch was reached only with a poke (fhk200pb, `5435:503B18=02580000`, d = 660 > 500).
- **Temjin action 27, 0x4CC80** (param+0x430): counter 0 vy = −4.0 (0x4CCC8); counters 0..24 y += vy then vy += 0.17
  (0x4CD18); 25..40 no change; > 40 vy −= 0.005 then y += vy (0x4CE18); on the floor 0 (0x4CFE4). Measured fhj15a =
  fhj15b (`2450-2453:in1=7f,in2=bf;2480-2482:in1=de,in2=de`): 27 at f2515, y held 4.07 over f2539-2555, 28 at f2579
  (vy = 0 at 0x36E7C), landing f2598.
- **Exceptions (code only):** Viper2 0x542B0 (+0x430) uses it first as a target height (floor + 2.0 at 0x5430C; y
  moves toward it by at most 4.0·(48 − c)²/2304 for counters 0..47), 0 at counter 64, then vy −= 0.03. Machine 9 uses
  it as a downward speed (y −= v; 0x3F210 sets 0 at 0x3F30C then +0.05 per frame; 0x3F4EC = 1.0; handlers 0x392F0,
  0x39520).
- **Other readers:** 0x24280 / 0x24590 (every frame) predict the opponent's point: obj+0x88..+0x90 = opponent
  +0x14 / +0x18 / +0x1C, and obj+0x98 = opp+0x18 + opp vy · t² with t = obj+0x7C / 6.0 (0x24444-0x2448C, 0x24764-
  0x247AC). Measured: the stale −1.85 after action 19 gave the CPU's obj+0x98 = −9148.96 (fhk50a dump). What reads the
  predicted point is **unknown**. The link copies 0x27B48 and 0x2865C store it to 0x5033A8; a third copy at 0x276C8
  sits in a routine 0x27590 that nothing calls (whether it runs is **unknown**). The copro routines of param+0x434 /
  +0x438 (0x69A88, 0x6A6B0, 0x6B0CC, 0x6B8E4, 0x6C3CC, 0x6DB94, 0x6E7EC, 0x6EDA8) test vy > −5.0 in action 23 as one
  of the conditions that advance a counter +0x1A2 (alternating 17/18 once reached; output gated on > 16; in action
  31 when +0x17E != 4); what that output is, is **unknown**.
