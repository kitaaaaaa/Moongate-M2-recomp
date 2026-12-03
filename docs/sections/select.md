# Machine select (game states 3 and 4) and the stage-1 opponent (states 5-8)

Verified by an independent check: 62 claims re-checked against the code (pseudoc/xref of 0xCF2A0, 0xCF520, 0xCE1E0,
0x195D0, 0x19740, 0x1B890, 0xBE1D8, 0x18FE0, 0x70678, 0xF5C98, ROM tables) and re-measured in runs selectv1..selectv7
(same inputs as select1..select7; every frame number and value below reproduced). Changed: 0x504CC0 index (was
wrong: it is record word 1, not the stage), the state 6 versus-path conditions, "seconds" for the select timer,
"one per player slot" and "drawing" (not shown by code), the +0x50 == 224 writes, the list of 0x503A80 writers, the
select_setup purpose ("allocates"), and the name select_input (rejected; the function does more than input).

Sources: code listings in work/scratch/select/ (pseudoc of 0xCF2A0, 0xCF520, 0xCE1E0, 0xCE120, 0x707C0, 0x19570,
0x195D0, 0x19740, 0x19C30) and runs select1..select7 (tools/run2.sh; board 0 coin 1600, start 1700).

## Select block

Blocks of **0x54 bytes at 0x51C5B0 + n·0x54**; n = 0x51C850, the value returned by 0x70678 in state 3 (0xCF2E8;
0x70678 returns the next word of a list at 0x51C860.., counter 0x51C880). What n stands for (player slot or other) is
**unknown**. n was 0 in every
run (select1, f1627; selectv1-6, f1627). Initialised in state 3 by copying 0x54 bytes from ROM 0xC9E50 (0xCF30C-0xCF380).

| offset | address (n=0) | meaning | source |
|---|---|---|---|
| +0x04 | 0x51C5B4 | frame counter, +1 per frame in state 4 (starts 0) | 0xCF6DC; select1 (1 at f1628, 0x49 at f1700) |
| +0x0C | 0x51C5BC | phase: 0 choosing, 1 confirmed | 0xCE224, 0xCE590 |
| +0x10 | 0x51C5C0 | direction of the last cursor move: 0 left, 1 right (picks the -1.0 / +1.0 slide at 0xCE374 / 0xCE3D4) | 0xCE2B0, 0xCE310 |
| +0x24, +0x38 | 0x51C5D4, 0x51C5E8 | floats changed by ±1.0 per frame while a move runs (purpose **unknown**) | 0xCE3B8, 0xCE418 |
| +0x48 | 0x51C5F8 | **cursor**, 0..7; +2 after confirm | 0xCE2A8, 0xCE324, 0xCE584 |
| +0x4C | 0x51C5FC | move cooldown: 20 after a move, -1 per frame; 0x80 after confirm | 0xCE2A0, 0xCE318, 0xCE460, 0xCE570 |
| +0x50 | 0x51C600 | phase 0: timer, `(0x4EB - counter)/60 - 1` (60-frame units left); phase 1: frames since confirm | 0xCE260, 0xCEB58 |

## Timer

- Phase 0, every frame: `+0x50 = (0x4EB - counter) / 60 - 1` (0xCE24C-0xCE260; divisor 31+29 = 60, `divi`).
  0x4EB = 1259, so the value is 19 at counter 0 and 18 from counter 60 (select1: 0x13 from f1628, 0x12 from f1688):
  **unit 60 frames, start value 19**.
- It goes negative at counter 1200; that frame confirms the current cursor (below). Measured: select5 (no confirm
  input) confirmed at **f2828** = 1628 + 1200.
- While +0x50 >= 0, 0xCE6F4 calls 0x1EB10(+0x50) (after 0x1CA28(30, 2)); what 0x1EB10 does is **unknown**.

## Cursor movement (phase 0, 0xCE268-0xCE334)

| input (0x50249C, held) | bits | condition | effect |
|---|---|---|---|
| left (either lever) | mask 0x808000 = bit 15 (IN1 bit 7) or bit 23 (IN2 bit 7) | +0x4C == 0 and cursor > 0 | cursor -1, +0x10 = 0, +0x4C = 20 |
| right (either lever) | mask 0x404000 = bit 14 (IN1 bit 6) or bit 22 (IN2 bit 6) | +0x4C == 0 and cursor <= 6, tested only when no left move happened this frame | cursor +1, +0x10 = 1, +0x4C = 20 |

- Left is tested first; after a left move 0xCE2B8 jumps past the right test. Up/down bits are not read.
- Each move sends sound 0x1100 (0xCE32C).
- No wrap: cursor stays in 0..7. Holding repeats every 20 frames. Measured: select2 (IN1 right held 1640-1699)
  cursor 1/2/3 at f1640/1660/1680; select3 (IN2 right held 1690-1900) 1..7 at f1690..1810, no move after 7;
  select4 (IN1 left 1800-1830 from cursor 4) 3, 2 at f1800/1820.

Cursor → machine id, table **0xC9EB0** (8 words) and its inverse id → cursor **0xC9ED0**:

| cursor | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| id (0xC9EB0) | 0 TEMJIN | 4 DORKAS | 5 FEI-YEN | 2 BELGDOR | 1 VIPER2 | 7 BAL-BAS-BOW | 6 APHARMD | 3 RAIDEN |

Measured: cursor 3 → id 2 (select2), 7 → 3 (select3), 2 → 5 (select4), 1 → 4 (select5), 0 → 0 (select1).
The on-screen layout (rows / columns, where each machine is drawn) was **not viewed** (headless runs).

## Initial cursor (state 3, 0xCF3F8-0xCF458)

`cursor = 0xC9ED0[0x577170]` if 0x577170 >= 0, else `0xC9ED0[0]` (= 0). 0x577170 = last confirmed machine id
(written at 0xCE538); set to -1 by state 26 (0x1B890, 0x1B8CC) and by 0xBE1D8 (0xBE2C4). Measured select7: -1 at
f1627, so the cursor started at 0.

## Confirm (phase 0, 0xCE468-0xCE664)

- Conditions: (a new press in 0x5024A4 & **0x10110** = bit 4 IN0 start, bit 8 left shot, bit 16 right shot, **or**
  timer +0x50 < 0) **and** +0x4C == 0 (no move running) **and** counter +0x4 > 31.
  - select6: left shot at f1640 (counter 12) ignored; the start press at f1700 confirmed.
  - select3: the start press at f1700 was ignored because a move started at f1690 (cooldown); the left shot at f1950
    confirmed. select4: right shot at f1900 confirmed.
  - The start press that run2.sh always gives at f1700 confirms cursor 0 → TEMJIN when nothing else is pressed:
    this is why the earlier "506 frames with no input" (run idA) ended at f2133 (73 frames choosing + 432 waiting).
- Effects: sound 0x1111; `id = 0xC9EB0[cursor]` → **0x503A98** and u16 0x5032FC; if id != 0x577170 then
  0x503A64 = 0x503A68 = 0; 0x577170 = id; sound 0x19360[id] (0x1331, 0x1332, 0x132C, 0x1330, 0x132D, 0x132E,
  0x132A, 0x132B, 0x132F, 0x1333 for ids 0-9); +0x4C = 0x80, +0x50 = 0, cursor += 2, phase = 1.
- **Default when time runs out**: the machine under the cursor at that frame (same code path; select5: cursor 1 →
  id 4 at f2828).
- 0xCF594-0xCF6B0 (in state 4 after 0xCE1E0) repeats a left-shot confirm test (+0x4C == 0, +0xC == 0, new bit 8,
  counter > 31) without setting 0x503A98; 0xCE1E0 runs first with the same conditions and sets phase 1, so no case
  was found where this block acts.

## Phase 1 (after confirm, 0xCE6FC-0xCE7D0)

- +0x50 counts frames from 0 (0xCEB58). State 4 → 5 (0xCE754) when: a new press of 0x10110, or +0x50 > 0x1AF
  (431), or 0x503A7C != 0, or s16 0x5024F4 == 33. Measured: select1 confirm f1700 → state 5 at f2133 (432 frames);
  select6 right shot at f1750 → state 5 at f1750.
- At +0x50 == 48 calls 0x236B8; at +0x50 == 224 writes +0x24/+0x30/+0x34/+0x38 floats and +0x44 = 0 (0xCE9B8-0xCEA50)
  and, if 0x503A98 == 5, 0x577590 = 50 (0xCEA60; selectv4: id 5, written f2125 = confirm f1900 + 225); meaning of
  0x577590 **unknown**.
- On leaving with 0x503A7C != 0: 0x503A84 = 0x19340[rand & 7] (0x19340 = 0..7, rand = 0xF5C98), u16 0x5032F4 = 36,
  0x5032F8 = 0x503A84. With 0x503A7C == 0: u16 0x5032F4 = 36 and 0x503A7C = 1 if s16 0x5024F4 == 33, else
  0x5032F4 = 37. With 0x503A7C != 0 state 7 takes its time and match count from the VERSUS settings 0x1D0001A / 0x1D0001F
  (0x197D8, 0x19844), hence "versus path" below; what 0x5024F4 and 0x5032F4 mean is **unknown**.

## Stage-1 opponent (1P path, 0x503A7C == 0)

- State 7 (0x19870-0x19A40): record **0x193B0 + 0x503A80·32** (32 bytes) → 0x504CA0..0x504CBF; opponent
  **0x503A9C = s16 of word 0**; 0x504CC0 = word at **0x194F0 + word1·8** (word 1 of the record, r5 at 0x1989C; versus path: 0x194F0 +
  0x503A84·8 at 0x197E0). Measured selectv1/2/5: stage 0, word 1 = 7 → 0x504CC0 = 0x1008 (= 0x194F0[14]). Meaning
  **unknown**. State 8 stores the
  same word again (0x19D94).
- 0x503A80 is set to 0 at 0x1902C (mode 3) before the game and is the 1P stage index: state 7 picks the round time
  from backup 0x1D00016 when it is <= 4, 0x1D00017 when 5, 0x1D00018 when <= 8, else 0x1D00019 (the "STAGE 1~5 /
  PENALTY / STAGE 6~8 / LAST STG" settings), and the match count from 0x1D0001B..0x1D0001E the same way.
  0x503A18 = 0x2250[setting] seconds, or 0xF423F when the setting is 0xFF (DEATH-MATCH).
- Stage table, word 0 (opponent id) and word 1 (another index; state 3 uses `0xCA500[word1] & 15` → 0x577134,
  meaning **unknown**):

| 0x503A80 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|---|
| opponent id | 0 | 1 | 4 | 2 | 7 | 8 | 6 | 5 | 3 | 9 |
| word 1 | 7 | 0 | 2 | 3 | 4 | 9 | 5 | 6 | 1 | 8 |

- **Stage 1 opponent = id 0 (TEMJIN) whatever the player chose**: measured 0x503A9C = 0 with player ids 2, 3, 5, 4
  (select2/3/4/5, f2136..f3264). Whether stages 2-10 follow this table in play (and when 0x503A80 increases) was
  **not measured** (0x503A80 is written in state 12 at 0x1B784/0x1B790/0x1B7EC, and also at 0x2E8DC (attract state 5), 0xE516C
  (state 22 handler 0xE4E90), 0xE66B4 (0xE6320), 0xE6958 (0xE66D0); none traced).
- State 6 (0x195D0) sets 0x503A7C itself from s16 0x5024F4: == 36 → 0x503A7C = 1, 0x503A9C = s16 0x5024FC,
  0x503A84 = s16 0x5024F8 (0x19660-0x1969C); == 32 → 0x503A7C = 1, 0x503A9C = s16 0x5024FC only (0x196BC-0x196E8);
  == 33 → stays in state 6 (0x195E0-0x19650); else 0x503A7C = 0 (0x196FC). In all selectv runs 0x503A7C was set
  to 0 at 0x196FC. Source of 0x5024F4/F8/FC **unknown**.

## Machine ids 8 and 9

- The select code can only produce ids 0-7: the cursor is limited to 0..7 (0xCE294, 0xCE304) and 0xC9EB0 has 8
  entries. No other write to 0x503A98 is in states 3-8 (xref: other writers are 0x2E8EC and 0xD1450..0xD26E0,
  attract code).
- Ids 8 and 9 are reached as 1P **opponents**: stage index 5 → id 8, stage index 9 → id 9 (table above). Index 5 is
  the stage whose time comes from the (PENALTY) setting, index 9 the (LAST STG) setting.
- Which name belongs to id 8 / 9 is still **unknown** (the select code does not print names; sound codes 0x132F /
  0x1333 do not name them).

## Functions

| address | name | purpose | source |
|---|---|---|---|
| 0xCF2A0 | select_setup | game state 3: takes block index n from 0x70678, copies the block from 0xC9E50, cursor from 0x577170, sounds 0x100C/0x130A, state +1 | code 0xCF2A0-0xCF510; select1 |
| 0xCF520 | select_frame | game state 4: per frame calls 0xCE1E0, 0xCE120, 0xCED30 and counts +0x4 | code; select1 |
| 0xCE1E0 | select_update | cursor move, timer, confirm (sets 0x503A98), phase 1 wait, state 4 → 5, slide floats and copro FIFO writes (0xCE8AC, 0xCEAD0, 0xCEB94-0xCEC9C) | code; select1-6, selectv1-6 |
| 0x19740 | gs7_stage_setup | game state 7: stage record 0x193B0[0x503A80] → 0x504CA0, opponent 0x503A9C, round time 0x503A18 | code 0x19740-0x19A54; select2-5 |
| 0xF5C98 | rng_next | advances the 31-bit value at 0x5785D0 (multiply by 0x5D588B65) and returns it | code 0xF5C98-0xF5CD0 |

## Open

- The screen layout of the 8 machines; what 0xCE120 / 0xCED30 / 0x1EB10 do.
- Meaning of 0x5024F4, 0x5024F8, 0x5024FC, 0x5032F4 and where they are written.
- Whether ids 8/9 can be selected by any other route (none found in states 3-8).
