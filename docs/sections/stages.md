# Stage flow, round end, continue (1-player)

Verified by an independent check: about 140 claims re-checked against the code (pseudoc/xref of every cited
address) and the run logs/dumps, plus run stagesv1 (f6700 dump). Changed: M1 stage 0/1 results were swapped; the
state 20 skip rule and object copy-back, the state 30 exit rule and the last-stage copro timing were restated from the
code; obj+0x1D8 "maximum", 0x5024F4 "link RAM" and the 0x31C0 "game end" wording made **unknown** / exact; missing
readers/resets added. Note: run stagesV1 was overwritten by the verifier's run stagesv1 (file names are
case-insensitive); the V-run facts below rest on stagesV2..V8.

Every fact gives its source: a code address or a measured run (tools/run2.sh name, frame). Not established =
**unknown**. Runs used (all coin 1600, start 1700, two boards):

| run | settings / input | what it showed |
|---|---|---|
| stagesf1 | default backup, no input, M2_WW 0x503A00-0x503AC4 | idle loss on time, continue not taken, game over |
| stagesc1 | as f1 + coin 7100, start 7200 | continue taken |
| stagesB, stagesC | right shot every 20 frames / both shots every 70 frames (from 2400) | win on time by health ratio |
| stagesLB, stagesLE | right shot every 20 / every 10 frames, whole run | stage 0 and 1 won, stage 2 lost, replay states after KO |
| stagesM1 | backup with 5 s rounds (0x1D00016..19 = 0) and MATCH COUNT 1P = 1 (0x1D0001B = 1), right shot every 20 | rounds loop, a draw, 3-round match |
| stagesT1, stagesU*, stagesV* | 5 s rounds, various shot patterns, continue at 4460/4470 | the run never got past stage 2: T1/V* lost the stage-2 match (0x503A68 at 4450); U* lost the stage-2 round (f4179) and end at f4400, before the match decision |
| stagesS1, stagesS2 | M2_CALLS around 2277 / 2397 | sound codes at stage start |

Modified backups were made with work/scratch/stages/mkbackup.py: it recomputes the settings checksum the way the ROM
does (u16 at 0x1D00014 over 0x1D00016..+34 bytes, routine 0x3120 with table 0x2F20; the recomputed value equals the
stored 0xA002 of run stagesf1) and copies 0x1D00000..+0x20C to 0x1D0020C as 0x2330 does. The game accepted them
(5 s rounds measured in stagesT1: state 10 from f2397 to f2637 = 240 frames).

## Game variables (work RAM)

| address | meaning | source |
|---|---|---|
| 0x503A80 | **stage index** 0..9 (1P). Reset to 0 in mode 3 (0x1902C). +1 when a match is won (0x1B784). Not changed by a continue | runs LB (0 → 1 f6988 → 2 f8388), stagesc1 (stays 0 across the continue) |
| 0x503A9C | opponent machine id = word 0 of the stage record (0x19A40, again 0x19D94) | runs LB/LE: 0, 1, 4 for stages 0, 1, 2 |
| 0x503A18 | round length in seconds from the settings (0xF423F when the setting is 0xFF = DEATH-MATCH) | 0x19740; f1: 0x5A |
| 0x503A14 | **round timer**: frames since the fight began. −1 in state 8 (0x1A02C), +1 every fight frame (0x1A440) | f1: 0 at f2398 .. 0x10DF at f6717 |
| 0x503A20 | second fight frame counter, +1 per frame, held at 0xF00 (0x1A44C-0x1A460); use **unknown** | f1 |
| 0x503A1C | 1P play clock: frames of fighting, +1 per fight frame (0x1A724), reset only in mode 3 (0x19054); not reset by a continue | stagesc1: 0x10E1 at f9101 after the continue |
| 0x504C90 | 0x503A1C at the start of the current round (0x19C28) | code |
| 0x503A30 + i·4 | for stage i: 0x503A1C − 0x504C90 at the round end (0x1AF5C), i.e. frames of the last round of stage i | f1: 0x10E0 at f6718 |
| 0x503A8C | rounds started in this game (1P): +1 in every state 8 (0x19F4C), reset in mode 3 | LB: 1, 2, 3 |
| 0x503A78 | MATCH COUNT setting of this stage (0x199F8); a match ends when wins or losses exceed it | 0x1B53C-0x1B558 |
| 0x503A6C / 0x503A70 | round wins / round losses in this match (cleared in state 7, 0x19754-0x19764) | M1 |
| 0x503A74 | rounds played in this match (+1 at 0x1B230) | M1: 1, 2, 3 |
| 0x503AB0 | round result (table below); 0xFF in states 7 and 8 | 0x197B0, 0x19B48 |
| 0x503A64 | matches won in this game (+1 at 0x1B75C); the ranking's first key | LB: 1 (f6988), 2 (f8388) |
| 0x503A68 | matches lost in this game, kept across continues (+1 at 0x1B580); the ranking's second key | V runs: 1, then 2 after the continue |
| 0x503A90 | rounds won on time (1P, +1 at 0x1AAD4); reader **unknown** (only the reset 0x1904C and this write found) | code |
| 0x503AC0 | +1 when a match is lost at stage index 5 with continue ON (0x1B658); read by robot_init 0x282F0 (health of machine 8, see notes.md), also read at 0x34040 (in 0x33440) and 0x6F288 (in 0x6F260), uses **unknown** | code (xref) |
| 0x503AA0 / AA4 / AA8 | copies of backup 0x1D00020 WINNING BY DECISION / 0x1D00025 REPLAY AND POSING / 0x1D00024 VERSUS ALWAYS FINISH, written every frame of states 7..10 (0x191E0-0x19214; from link RAM 0x502A3C/41/40 in a linked versus game) | f1: 1 / 3 / 0 |
| 0x503A10 | per-state frame timer (counts down in 9, 12, 14, 16, 18, 21; up in 27) | runs |
| 0x503A7C | 0 = 1P game, non-zero = versus (0x196FC writes 0 in state 6 for 1P) | f1 |

## Stage table 0x193B0 (10 records of 32 bytes, index = 0x503A80)

State 7 (0x19870-0x19A40) copies record `0x193B0 + stage·32` to 0x504CA0..0x504CBF. Word 0 → opponent id 0x503A9C;
word 1 → index into the sound table 0x194F0 (8-byte pairs): `0x504CC0 = 0x194F0[w1·8]` is sent by state 9 when the
fight starts (0x1A36C), `0x194F4[w1·8]` is sent at the end of state 8 when the match count is 0 (0x1A098; otherwise
`0x19390[round]` = 0x1300, 0x1301, 0x1302, ... is sent, 0x1A080). Words 2-4 go to robot_init for the player
(g7, g8, g9) and words 5-7 for the opponent (0x19DB4-0x19E20); their meaning is **unknown**.

| stage | opponent (word 0) | name (notes.md) | w1 | fight-start sound | words 2..7 | settings used |
|---|---|---|---|---|---|---|
| 0 | 0 | VR.TEMJIN | 7 | 0x1008 (measured stagesS2 f2397, 0x1A384) | 0, −60.0, 0, 0, 60.0, 0x7FFF | PLAY TIME 1P 0x1D00016, MATCH COUNT 0x1D0001B |
| 1 | 1 | VR.VIPER2 | 0 | 0x100A | same | same |
| 2 | 4 | VR.DORKAS | 2 | 0x1009 | same | same |
| 3 | 2 | VR.BELGDOR | 3 | 0x1001 | 0, −30.0, 0, 0, 30.0, 0x7FFF | same |
| 4 | 7 | VR.BAL-BAS-BOW | 4 | 0x1016 | 0, −40.0, 0, 0, 40.0, 0x7FFF | same |
| 5 | 8 | **unknown** (id 8) | 9 | 0x1004 | 0, −100.0, 0, 0, 0, 0x7FFF | (PENALTY) 0x1D00017, 0x1D0001C |
| 6 | 6 | VR.APHARMD | 5 | 0x1017 | 0, −50.0, 0, 0, 50.0, 0x7FFF | (STAGE 6~8) 0x1D00018, 0x1D0001D |
| 7 | 5 | VR.FEI-YEN | 6 | 0x1019 | 0, −60.0, 0, 0, 60.0, 0x7FFF | same |
| 8 | 3 | VR.RAIDEN | 1 | 0x1006 | 50.0, −50.0, 0, 50.0, 50.0, 0x7FFF | same |
| 9 | 9 | **unknown** (id 9) | 8 | 0x1018 | 0, −60.0, 0, 0, 60.0, 0x7FFF | (LAST STG) 0x1D00019, match count 0x1D0001E |

- Settings by stage index (0x198C0-0x199F0): 0..4 → 0x1D00016/0x1D0001B, 5 → 0x1D00017/0x1D0001C, 6..8 →
  0x1D00018/0x1D0001D, 9 → 0x1D00019/0x1D0001E. 0x1D0001E is not on the game assignments screen (no reference in
  0xF1B50). Versus uses 0x1D0001A/0x1D0001F and record 0x503A84 (0x197BC-0x19864).
- Measured opponents: stages 0, 1, 2 only (runs LB/LE). Stages 3-9 are from the table, **not measured**.
- Stage 5 is entered only through the average-round-time test below; otherwise stage 4 → stage 6.

## Round timer and round end (state 10, 0x1A3B0, 1P path)

- Seconds left `r5 = 0x503A18 − (0x503A14/48 + 1)`, fraction `r6 = (47 − 0x503A14 % 48)·99/48` (0x1A534-0x1A56C),
  drawn by 0x1E760. DEATH-MATCH (0x503A18 > 0xF423E): r5 = r6 = 99 and no time-over (0x1A4F4, 0x1A6D8).
- Sound 0x1148 once per second while r5 ≤ 9 (0x1A580-0x1A59C).
- Time-over when r5 == 0 and r6 == 0 (0x1A9F8): measured f6717 with 0x503A14 = 0x10DF (4320 frames = 90 × 48).
- Health: obj+0x1D2 (0x503CA2 player, 0x5042A2 opponent) = current health; obj+0x1D8 (0x503CA8 / 0x5042A8) is the
  divisor (set at init, notes.md; 1000 for both in run stagesv1 f6700; that it is a maximum is **unknown**). The
  decision compares obj+0x1D2 / obj+0x1D8 of the two robots as floats (0x1AA50-0x1AA8C).

| case (1P) | result 0x503AB0 | 0x5032F4 | source | measured |
|---|---|---|---|---|
| time-over, decision OFF (0x503AA0 == 0) | 5 (calls 0x20020, sound 0x1012) | 0x43 | 0x1AA24 | no |
| time-over, player ratio < opponent ratio | 1 lose | 0x41 | 0x1AA90 | f1 f6717 (439/1000 vs 1000/1000) |
| time-over, player ratio > opponent ratio | 0 win, 0x503A90 += 1 | 0x40 | 0x1AAB4 | stagesB/C, LB f6717 |
| time-over, equal ratios | 2 draw | 0x42 | 0x1AAE0 | M1 f3269 |
| player health 0 (checked first) | 1 lose | 0x41 | 0x1AAFC | LB f9367 |
| opponent health 0 | 0 win | 0x40 | 0x1AB2C-0x1AB4C | LB f7938 |

The state then goes 10 → 11 the same frame. Result sounds (0x1AB9C-0x1AC8C; not sent at stage index 9 in 1P):
0 → 0x1314, 1 → 0x1315, 2 → 0x1313, 5 → 0x1312.

## State 11, 0x1AEF0: count the round

- Result 0 → wins 0x503A6C += 1, result = 3. Result 1 or 5 → losses 0x503A70 += 1, result = 4, calls 0x20650.
  Result 2 → both += 1 (result stays 2). Rounds 0x503A74 += 1. (0x1B078-0x1B230; measured f1, LB, M1.)
- On a 1P win the opponent object's action obj+0x172 is set: 6 if its machine (0x504134) is 9, else 41
  (0x1B0A0-0x1B0EC); on a loss (1 or 5) the same for the player's object (0x1B154-0x1B1B8); a draw sets neither.
  What these actions show is **unknown**.
- Next state: 1P with wins > 0x503A78 and stage index > 8 → 31 if the opponent's health is 0, else 33; before that
  0x31C0 (bookkeeping), 0x503A64 += 1 and backup `0x1D000AC + machine·16` += 1 (0x1B260-0x1B32C). Otherwise 21
  (0x1B32C). 0x503A10 = 90 (0x1B368). Measured: 21 every time (f1 f6718, LB, M1).

## State 21, 0x876C0: after the round (replay choice)

- First frame (0x503A10 == 90): copies both robot objects (0x600 bytes) to 0x51C9E0 / 0x51CFE0 (0x8770C) and picks the
  next state and its timer from the REPLAY AND POSING copy 0x503AA4 (0x87820-0x878E0):

  | | 0 NONE | 1 REPLAY ONLY | 2 POSING ONLY | other (3) |
  |---|---|---|---|---|
  | a robot's health is 0 (and versus, or stage ≤ 8) | 12, timer 1 | 19, timer 0xB4 | 12, timer 0xB4 | 19, timer 0xB4 |
  | no KO, or 1P stage > 8 | 12, timer 1 | 12, timer 1 | 12, timer 0xB4 | 12, timer 0xB4 |

- Counts 0x503A10 down; at 0, or on a new start press once it is ≤ 0x57, sets the chosen state (0x87998).
  Measured: 90 frames, then 12 after time-overs (f1 f6808) and 19 after KOs (LB f8029, f9458).
- States 19 (0x879F0, 1 frame → 20 at 0x885F4) and 20 (0x886F0, 178 frames in LB f8030-8208). State 20 ends when
  0x51C988 > 60 or, while it is ≤ 60, on a new start press (0x88A40-0x88A58); 0x51C988's meaning is **unknown**. It
  then sets 12 with timer 1 (setting 0 or 1) or 0xB4 (0x88AEC-0x88B50) and copies the saved objects back only when
  0x51C988 < 0 (0x88AA0-0x88AD8). That 19/20 is a replay of the stored objects is shown by the code and a measured re-simulation (docs/sections/replay.md), but **not viewed**.

## State 12, 0x1B380: match decision

Runs the robots for 0x503A10 frames (start skips once ≤ 0xAF, 0x1B4C8), then (0x1B52C-0x1B86C):

| condition | action | measured |
|---|---|---|
| wins ≤ N and losses ≤ N (N = 0x503A78) | state 8: next round | M1 f2908, f4310, f5714 |
| losses > N (also when wins > N at the same time) | match lost: 0x31C0, 0x503A68 += 1, backup `0x1D000B0 + opponent·16` += 1 (versus: +0xAC); CONTINUE OFF (0x1D00023 != 0) → state 15; ON → 0x2A818(0), state 13, and 0x503AC0 += 1 if stage index == 5 | f1 f6988 (13), LB f9816 |
| wins > N, losses ≤ N, 1P | match won: 0x503A64 += 1, backup `0x1D000AC + player·16` += 1, stage += 1, then: | LB f6988, f8388 |
| … new stage ≤ 9, not 5 or 6 | state 7 (next stage) | LB |
| … new stage 5, `0x503A1C / 0x503A8C > 0x690` | stage stays 5, state 27, sets bit 0 of the u16 at 0x10000000 | no |
| … new stage 5, average ≤ 0x690 | stage = 6, state 28 | no |
| … new stage 6 | state 28 | no |
| … new stage > 9 | stage = 0, 0x31C0, state 17 | no |

- So a match needs N+1 round wins. The test menu prints the setting + 1 ("%2d TIMES", 0xF1D4C) and the editor keeps it
  0..4 (`remi 5`, 0xF2374): 1..5 wins. M1 (N = 1): stage 0 won after win (f2637) + draw (f3269) (2 wins vs 1 loss),
  stage 1 won 2-0 (f4039, f4671), stage 2 lost W-L-L (f5443, f6075, f6707).
- 0x690 = 1680 frames = 35 game seconds; 0x503A1C / 0x503A8C is the play clock divided by the rounds started.
- State 27 (0x1B9D0) counts 0x503A10 up; sound 0x1342 and 0x20480(1) every 64 frames, 0x20480(0) at +32; at 280 frames
  clears bit 0 of 0x10000000 and goes to state 7 (stage 5). What 0x10000000 is: **unknown**.
- States 28 (0xD44A0; one branch copies 40 bytes from 0x503A30 to 0x50331C, 0xD4524-0xD4574) → 29 (0xD45A0) → 30
  (0xD45D0) → 7 when r4 > 0x3F2 (r4 **unknown**) or a shot / start is held (pressed bits 0x50249D/0x50249E bit 0,
  0x50249C bit 4; 0xD4764-0xD47A0). Screen content **unknown**.

## Continue: states 13, 14

- State 13, 0x96540 (1 frame): 0x503A10 = 900, 0x577590 = 18 (15 for player machine 5), sound 0x1000 (0x101C for
  machine 5), state 14 (0x967F8).
- State 14, 0x9A8A0: per player machine a scene routine (switch 0x9A8D8), then (0x9BA28-0x9BC20):
  - 0x503A10 −1 per frame; the digit drawn is `0x503A10 / 90` (0x1F990 with '0'+n): a 10-count of 90 frames each;
    sound 0x1100 at the start of each count.
  - A new shot press (0x5024A5 or 0x5024A6 bit 0) ends the current count: timer → `(timer/90)·90 − 1` when
    90 ≤ timer ≤ 719, → 0 when timer ≤ 89 (measured LB: state 14 lasted 323 frames with shots pressed).
  - A coin (0x5023F2 != 0) resets the timer to 900.
  - 0x3B10 returns 1 → continue: backup 0x1D00050 += 1, state 0 (then 3, 4 machine select, 5..10 as at the first
    start). Measured stagesc1: start at f7200 → credits 0x1D00038 1 → 0, 0x1D00050 = 1, state 0, 3 (f7201), 4,
    7 (f8838), fight f9100 at the same stage index 0 with the same opponent; 0x503A1C kept.
  - Timer 0 → state 15 (f1 f7889).
- 0x3B10: if `credits 0x1D00038 ≥ 0x1D0002E + 1` or 0x1D00034 != 0, and start is newly pressed: subtracts
  0x1D0002E + 1 from 0x1D00038 unless 0x1D00034 != 0, sends 0x111C through 0x2B190, returns 1; else 0.

## Game over: states 15, 25, 26, 16 (measured f1 f7889-8222, LB f10140-10473)

| state | handler | does | frames |
|---|---|---|---|
| 15 | 0x1B870 | 0x2A818(0), clears 0x5024C6, state 25 | 1 |
| 25 | 0xE5360 | ranking check (below) → 23 if the score enters the table, else 26 | 1 |
| 26 | 0x1B890 | 0x1C578, 0x1CC58(0), sound 0x100D, 0x503A10 = 330, state 16, 0x577170 = −1 | 1 |
| 16 | 0x1B8E0 | 0x1FF00(timer & 32) each frame; at timer 0 or a new start press: sound 2, mode 1, state 0 (attract) | 330 |

Ranking check 0xE5360: skipped (→ 26) when 0x503A04 == 2 or RANKING MODE 0x1D00026 == 0. The table at 0x578460 has 10
entries of 12 bytes: 3 bytes **unknown** ("MSB" in every default entry), byte 3 machine id, +4 matches won, +8
matches lost (default 10 × {"MSB", 0, 5, 0} in run f1's dump). The game's 0x503A64 / 0x503A68 enter at the first entry
with fewer wins, or equal wins and losses ≤ the entry's (0xE5440-0xE5458); lower entries move down. On entry: round
time 0x503A18 = 30, both robots re-initialised, sound 0x100C, state 23 (0xE5720). Measured only the "no entry" path
(2 wins in LB did not pass the default 5).

## Last stage and states 17, 18, 22, 31-34 (measured since: stages_late.md, "KO win at the last stage")

- Stage index 9 in 1P: the round-end result sounds are not sent (0x1ABC8); in the last 9 seconds sound 0x1340 every
  64/32/16/8 frames (r5 ≤ 9 / ≤ 5 / ≤ 2 / ≤ 0, 0x1A5B8-0x1A684), and r7 = 1 on part of each period (t&63 ≤ 15,
  t&31 ≤ 15, t&15 ≤ 7, odd t), which makes 0x1ADF0 write a command block to the copro FIFO 0x884000.
- Match won at stage 9 → state 31 (0xD6AF0) → 32 (0xDCEF0) → 22 (0xE4E90, ranking check like 25, → 23 or 26) if the
  last round was a KO; → 33 (0xDD030) → 34 (0xDD310) → 15 otherwise.
- 17 (0x1B940): sound 0x1013, 0x1FED0, timer 300, state 18. 18 (0x1B980): counts down, start skips, then state 22.
  18 sends 0x1317 only when the timer is 480, which a start from 300 does not reach.
- What any of these show on screen is **unknown** (headless runs).

## Other links found

- Mode 3 (0x18FE0) resets 0x503A84, 0x503A80, 0x503A88, 0x504C98, 0x503A8C, 0x503A90, 0x503A1C, 0x504C90, 0x503AC0.
- Mode 4 (0x190CC-0x19134): in 1P, when 0x5024F4 == 33 and the state is 8..12 or 27, the game turns into
  versus (0x503A7C = 1, state 5, sounds 0x111B and 2; also clears bit 0 of 0x10000000 and calls 0x2B480(1)).
  What 0x5024F4 holds is **unknown**. Not measured.
- Backup per machine (16 bytes from 0x1D000A4 + id·16): +0 += 1 for the player's machine each round (0x19FE4);
  +4 += 1 for the CPU opponent's machine each 1P round (0x19FFC); +8 += 1 for the player's machine on a match win
  (0x1B768); +0xC += 1 for the opponent's machine on a 1P match loss (0x1B5C8). Labels (CPU / SEL# / WIN%) not tied.
- 0x31C0, called on every lost match (0x1B55C, before the CONTINUE test, so also when a continue follows) and on a
  1P win of the last stage (0x1B28C, 0x1B798): NUMBER OF GAMES 0x1D0004C += 1, GAME PLAY TIME 0x1D00058 += t, LONGEST / SHORTEST,
  histogram 0x1D00064.., with t = 0x5039FC·10/0x234 (measured f1 f6988: games 1, time 95).

## Functions named

| address | name | purpose | source |
|---|---|---|---|
| 0x18FE0 | mode3_new_game | resets stage, play clock and game counters, mode += 1 | 0x18FE0-0x19078 |
| 0x19740 | gs7_stage_setup | round time, match count and opponent from the stage record | 0x19740-0x19A54 |
| 0x1AEF0 | gs11_count_round | adds the round result to wins/losses, picks 21/31/33 | 0x1B078-0x1B330 |
| 0x1B380 | gs12_match_decide | next round / next stage / penalty / continue / game over | 0x1B52C-0x1B86C |
| 0x876C0 | gs21_after_round | saves both robot objects, picks 19 or 12 by the replay setting | 0x8770C-0x87998 |
| 0x96540 | gs13_continue_init | continue timer 900, sound, state 14 | 0x9664C, 0x967F8 |
| 0x9A8A0 | gs14_continue | 10-count, shot skips, coin resets, credit + start → state 0 | 0x9BA28-0x9BC20 |
| 0x1B870 | gs15_game_over | → state 25 | 0x1B884 |
| 0xE5360 | gs25_ranking_check | inserts the game into the 10-entry table at 0x578460 | 0xE5440-0xE5528 |
| 0x1B890 | gs26_game_over_init | sound 0x100D, timer 330, state 16 | 0x1B8A4-0x1B8C0 |
| 0x1B8E0 | gs16_game_over_wait | 330 frames or start → attract | 0x1B918-0x1B92C |
| 0x1B9D0 | gs27_penalty_wait | 280 frames before stage index 5 | 0x1B9D0-0x1BA54 |
| 0x3B10 | credit_start | start with enough credits: take them, return 1 | 0x3B10-0x3B9C |
| 0x31C0 | **unknown** (proposed bk_game_end rejected: also runs on a match loss followed by a continue) | bookkeeping counters on match loss / last-stage win | 0x31C0-0x341C, callers 0x1B28C, 0x1B55C, 0x1B798 |
| 0x2330 | backup_mirror | copies backup 0x1D00000..+0x20C to 0x1D0020C | 0x2330 |
| 0x3120 | backup_checksum | 16-bit checksum (table 0x2F20) of g2 bytes from g0, step g1 | 0x3120; recomputed = stored in f1 |
