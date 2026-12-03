# Later stages, last stage, ending and ranking (1-player)

Verified by an independent check: 64 claims re-checked (code of states 11 (last-stage branch), 17, 18, 22, 23, 24,
28, 29, 31, 32, 33, 34, 0xE60E0, 0xE43F0, 0xE8630 end, 0xF5D08, 0x2330/0x2440, the char tables and filter list;
runs stgv1 = stgv2 = stgF3 byte-identical; stgvD1 = stgvD2 for the DEATH-MATCH run; stgvE1/E2 for stgE1);
changed: W line count 115,410 -> 115,400; state 8 length 141 -> 136-141; the f13478 hit and the action values
f13533/f13829 are not in fight 1; "/10 rule fits", "camera", "fraction as in the fight", "display glyphs" ->
**unknown**; "both turbo buttons" -> either turbo button; state 34 copro operand is (c & 0x1F) << 11; stgD1's later
flow not reproduced; names gs34_last_win_scene and gs32_last_ko_scene rejected.

Every fact gives its source: a code address or a measured run. Not established = **unknown**. This section continues
docs/sections/stages.md (stage table, round end, states 11-16, 21, 25-27) and uses its variable names.

## How the late stages were reached

### Settings loaded through backup RAM

The backup files were built by work/scratch/stg/mkbackup.py (a copy of work/scratch/stages/mkbackup.py). It starts
from work/runs/stagesf1_backup.bin, changes setting bytes, recomputes the settings checksum (u16 at 0x1D00014 over
the 34 bytes 0x1D00016.., routine 0x3120 with table 0x2F20) and mirrors 0x1D00000..+0x20C to 0x1D0020C (as 0x2330
does). The boot check 0x2440 (0x2584-0x25C0) compares the stored checksum with 0x3120 over 0x1D00016..; on a mismatch
it copies the mirror back (0x25C4) or, when both copies fail, re-initialises (0x2634-0x266C).

| file | 0x1D00016 / 17 / 18 / 19 (play time stage 1-5 / penalty / 6-8 / last) | 0x1D00020 decision | 0x1D00021 difficulty | 0x1D00023 continue | 0x1D00026 ranking |
|---|---|---|---|---|---|
| bkA.bin | 0 / 0 / 0 / 0 (5 s each, table 0x2250[0] = 5) | 1 ON | 3 EASY | 0 ON | 1 ON |
| bkD.bin | 0 / 0 / 0 / 0xFF (last stage DEATH-MATCH) | 1 | 3 | 0 | 1 |
| bkE.bin | 0xFF / 0 / 0 / 0 (stages 1-5 DEATH-MATCH) | 1 | 3 | 0 | 1 |

Accepted (run stgF3): the checksum written by mkbackup for bkA is 0x77AA, and the game's own recomputation
(0x22F0, store at 0x2318) wrote the same 0x77AA (f302, f364, then every frame). The settings bytes were unchanged
in the backup the run saved at exit, and every fight in the run lasted 240 frames from state 10 to state 11
(e.g. f2074-2314), which is 5 s x 48 frames. With the default settings a 1P fight lasts 4320 frames (stages.md).

### Inputs

Scripts: work/scratch/stg/gen.py, gen6.py (generators, documented in their headers), runner run.sh (fresh copy of
the backup per run, M2_BACKUP, tools/run2.sh), final.sh (the measurement run). Pattern from f1800: coin 7 frames
every 600, start 7 frames every 50 (at +20), right shot 5 frames every 20 (at +10). gen6 adds, at given fight start
frames t, random lever / turbo / shot chunks (15-40 frames each, from a seeded python RNG) in [t-10, t+250).
With the plain pattern the player (TEMJIN: the start at f1700 confirms cursor 0) won stages 0-3 on time-over
decisions and then lost stage 4 (VR.BAL-BAS-BOW) every time (run stgA1: the same 700-frame continue loop to
f40000; stgA2 repeated it to f8000 with the same flow). Searches stgX11-14 (random chunks at the stage 4 fights)
and stgY21-24 (at the stage 8 fights) found inputs that won. The measurement run uses seed 12 for the ten fight
windows from f5153 (period 700) and seed 21 for 20 windows from f12651 (period 700):

    python work/scratch/stg/gen6.py 1800 15300 12:5153:700:10 21:12651:700:20

**Reproducibility.** stgF3 and stgF4 (final.sh, run one after the other) have byte-identical write logs (115,400
W lines). The verifier's runs stgv1 and stgv2 (work/scratch/stgv/final.sh: the same script, backup bkA and watch
list) gave the same 115,400 W lines, the same six work RAM dumps and the same saved backup as stgF3. stgF1 and stgF2 (an earlier field list, same script) have identical write logs, identical work RAM dumps at
f13230, 14189, 14191, 14790, 15129, 15170 and identical saved backups. The flow up to stage 8 was also identical
in stgX12 and stgC8. One parallel run did diverge: stgT1 (started together with three other runs) left select
phase 1 only at f2133, while stgT1b (same script, run alone) left it at f1810. All frames below are from stgF3 =
stgF4 unless another run is named.

Note on the tool: M2_WW keeps only the first 16 ranges (dbg_parse, mbuild/src/cpu/i960_rt.c, `n < 16`); stgF1/F2
asked for more, so their later ranges were not logged. stgF3/F4 use 16 ranges.

## Per-stage record (run stgF3)

State changes: 7 (stage set-up) -> 8 (136-141 frames, 136 at stage 9) -> 9 (120) -> 10 (fight, 240) -> 11 -> 21 (5-52
frames, shortened by the pattern's start presses) -> 12 (50) -> next. A lost match goes 12 -> 13 -> 14 -> (start)
0 -> 3 -> 4 -> 5..7 (the continue, stages.md). Results: 0 win, 1 lose (stages.md; pc 0x1AAC8 = time-over win,
0x1AA94 = time-over loss). Health = last value written at 0x34470 (+0x1D0) in the fight, "-" = not hit.

| stage 0x503A80 | opponent 0x503A9C | fight frames (state 10 -> 11) | result | player / CPU health at the end |
|---|---|---|---|---|
| 0 | 0 TEMJIN | 2074-2314 | 0 | 730 / 720 |
| 1 | 1 VIPER2 | 2629-2869 | 0 | - / 380 |
| 2 | 4 DORKAS | 3231-3471 | 0 | 1002 / 1160 |
| 3 | 2 BELGDOR | 3831-4071 | 0 | 670 / 300 |
| 4 | 7 BAL-BAS-BOW | 4431-4671, 5153-5393, 5853-6093 | 1, 1, 1 | 554 / -, 556 / -, 553 / - |
| 4 | 7 | 6553-6793 | 0 | - / 488 |
| (5 skipped) | | | | |
| 6 | 6 APHARMD | 7272-7512, 7953-8193, 8653-8893, 9353-9593 | 1, 1, 1, 0 | last: 843 / 960 |
| 7 | 5 FEI-YEN | 9932-10172, 10654-10894, 11354-11594 | 1, 1, 0 | last: 724 / 550 |
| 8 | 3 RAIDEN | 11929-12169, 12651-12891 | 1, 0 | last: - / 1260 |
| 9 | **9** | 13227-13467 | 1 | 904 / 1569 (of 1600; id 9's health is written at 0x3EB38, not 0x34470) |
| 9 | 9 | 13949-14189 | 0 | 1000 (not hit) / 1592 (of 1600; 0x3EB38) |

- So the stage table 0x193B0 (stages.md) holds in play for stages 3, 4, 6, 7, 8, 9: opponents 2, 7, 6, 5, 3, 9
  (0x503A9C written at 0x19A40 in state 7 and again at 0x19D94 in state 8).
- Stage 4 -> 6 (stage 5 skipped), f6870, state 12: 0x1B784 wrote 5, then 0x1B7EC wrote 6 and 0x1B838 state 28.
  The play clock 0x503A1C was 0x780 (1920 frames, last write f6793 at 0x1A724) and rounds started 0x503A8C = 8
  (last +1 at f6433, 0x19F4C), so 1920 / 8 = 240 <= 0x690 (stages.md rule) -> no penalty stage.
- States 28 -> 29 -> 30 -> 7 measured: 28 at f6870 (1 frame), 29 at f6871, 30 at f7010 (written by 0xD45C0 after
  the single call 0x28E00(1) in 0xD45A0; why the state change came 139 frames later is **unknown**), 7 at f7011
  (0xD47A0; a right shot was held at f7010-7014, one of 0xD45D0's exit conditions, stages.md).
- State 28 (0xD44A0, 1P path): sound 2, 0xD4268, copies the 40 bytes of per-stage round times 0x503A30.. to
  0x50331C, the play clock to 0x503344 and 0x577294 to 0x50334C, 0x5032F4 = 0x70, 0x503318 = 0x89456712, 0x1C578,
  state + 1 (0xD4524-0xD4594).
- Match wins 0x503A64 reached 8 at f12970 (+1 per stage won, 0x1B75C) and 9 at f14190 (0x1B2B8); matches lost
  0x503A68 = 10 (one per continue, 0x1B580).

## Stage index 9: opponent id 9 (Z-GRADT per the user)

Measured (stgF3 dumps, identical in stgF1/F2):

| field | f13230 (fight frame 3) | f14189 (last fight frame) | source |
|---|---|---|---|
| CPU obj 0x5040D0 handler +4 | 0x280B0 | 0x280B0 | robot_init 0x28200-0x28214 picks 0x280B0 for machine 9 (machine_8_9.md) |
| +0x64 machine / +0x30 control kind | 9 / 1 | 9 / 1 | |
| +0x1D0 / +0x1D2 / +0x1D8 health | 1600 / 1600 / 1600 | 1592 / 1592 / 1600 | param[0x44C + 0*4] of block 9 = 1600 for player TEMJIN (machine_8_9.md); written f13107 at 0x28330 |
| +0x1D4 gauge step | 16 | 16 | = 1600/100 (0x28350) |
| position (x, y, z) | (0.0, 70.69, 451.22) | (-0.74, 26.17, 91.53) | 0x3F210 entry sequence (machine_8_9.md: y 70 falls, z -> 100) |
| 0x51AB20 (0x3F210 counter) | 122 | -1 | |
| 0x503AC0 | 0 | 0 | stage 5 never played |

- Hits on id 9 are applied by its own code at 0x3EA90 (+0x1D6 = damage) and 0x3EB38 (+0x1D0 -= damage):
  f13280 8, f13401 14, f13455 9 (fight 1), f14001 8 (fight 2). A further 0x3EB38 write at f13478 (9, giving 1560)
  came after fight 1 had ended (state 11 at f13467) and 0x877FC rewrote +0x1D0 = 1569 in the same frame. The
  player took 249, 98, 99 per hit in the first stage-4 fight (0x34470, f4461-4485). Whether the small values on id 9
  come from the /10 rule of 0x3E360 (machine_8_9.md) is **unknown** (the branch was not logged).
- Id 9's action word +0x172 (0x504242): 1 (f13372, 0x3F508) and 2 (f13411, 0x38FC0) in fight 1; after it 3 (f13533,
  0x3F65C, in state 12) and 0 (f13829, robot_init 0x28184 and 0x3E2D4 for the next fight). These index its own
  action table (0x3E150, machine_8_9.md), meaning **unknown**.
- The last-stage match was won on a time-over decision: player 1000/1000 against 1592/1600 (0x1AAC8, f14189).
- Run stgD1 (bkD: last stage DEATH-MATCH, same script as stgF3 extended to f50000): stage 9 from f12970 as in
  stgF3. The fight 13227-14045 ended with the player's health 0 (result 1 written at 0x1AB14, 818 frames). This
  part was reproduced by the verifier's runs stgvD1 and stgvD2 (work/scratch/stgv/dm.sh with
  `gen6.py 1800 50000 12:5153:700:10 21:12651:700:20` and bkD). After f14045 the runs disagree: stgD1 lost every
  later stage-9 fight (0x1AB14) with id 9 taking only single hits of 8-14 per fight (0x3EB38, 1592..1523), while
  stgvD1 and stgvD2 (identical to each other) from the third stage-9 fight (robot_init f15762) had player health
  1300 and id 9 health 1000 (0x28330; the player's machine after the continue was not logged) and id 9 went down to
  160. Which flow the documented script gives is therefore **unknown** (runs disagreed; whether stgD1 used exactly
  this script is not recorded). In all three runs no KO of id 9 was reached up to f50000 (every stage-9 result was
  1 at 0x1AB14).
- Id 8 (stage index 5) was **not reached** in the measured runs (see Penalty stage below).

## Win of the last stage: state 11 -> 33 -> 34 -> 15 -> 25 -> 23 -> 24 -> 26 -> 16 (measured)

| frame | pc | event |
|---|---|---|
| 14189 | 0x1AA18 / 0x1AAC8 | state 11, result 0 (time-over win), 0x503A90 = 9 |
| 14190 | 0x1B0C4 | opponent action 0x504242 = 6 (id 9 gets action 6 on a 1P win, stages.md) |
| 14190 | 0x1B284, 0x31C0 | 0x5032F4 = 20; bookkeeping: NUMBER OF GAMES 0x1D0004C = 12, GAME PLAY TIME 0x1D00058 = 0x130 |
| 14190 | 0x1B2B8, 0x1B2C4 | 0x503A64 = 9; backup 0x1D000AC (machine 0, +8 counter of stages.md) = 9 |
| 14190 | 0x1B330 | state 33 (opponent +0x1D2 = 1592, not 0: 0x1B310-0x1B328) |
| 14191 | 0xDD144 | state 34; 0x5032F4 = 0xA0, player +0x30 (0x503B00) = 6, 0x503A60 = 1 |
| 14191-14788 | 0xDD310 | 597 frames (counter 0x577564 0 -> 0x254) |
| 14788 | 0xDD74C | state 15, 0x5032F4 = 0xA1 |
| 14789 | 0x1B884 | state 25 |
| 14790 | 0xE56E0 | ranking entry -> state 23 (below) |
| 15129 | 0xE9C18 | state 24 |
| 15170 | 0xE6948 / 0xE6958 | state 26, stage index 0x503A80 = 0 |
| 15171 | 0x1B8C0 | state 16 |
| 15220 | 0x1B92C | state 0 (attract), left again by the pattern's next coin/start |

### State 11 for stage index 9 (0x1B238-0x1B330)

In 1P (the test at 0x1B25C), when wins 0x503A6C > match count 0x503A78 and stage index > 8: 0x5032F4 = 20, 0x31C0,
0x503A64 += 1, backup `0x1D000AC + player machine*16` += 1, 0x2330, then three bytes to io4_queue_put 0x183F8
(0x97, 31, 0x3F when 0x503A04 == 0, else 0x9F, 0x5F, 0x7F), then state 31 if the opponent's +0x1D2 (s16 0x5042A2)
is 0, else 33. Otherwise state 21. The test reads only the wins: a draw adds 1 to both wins and losses
(stages.md), so with match count 0 a draw at stage 9 would also go to 31/33 (code only, **not measured**).
State 12's "new stage > 9 -> state 17" branch (stages.md) is therefore not reached in 1P from a stage-9 win, because
state 11 never sends that win to 21/12 (code reading; 17 and 18 were **not reached** in any run).

### State 33, 0xDD030 (1 frame: set at f14190, its handler ran in f14191 - writes at 0xDD034..0xDD144 in f14191)

0x5032F4 = 0xA0, 0x1C578, player +0x30 (0x503B00) = 6, player health +0x1D0 = +0x1D8, 0x503A60 = 1, 0x504B94 = 0,
0x2B3B0(0x60), 0x577564 = 0, 0xDF270, then one call each of 0xC9B40, 0x9BF38, 0xC9B90, 0x9C6D0, both robots'
handlers (+4) with the projectile routines, 0x9BF50, 0x42B50, 0xC6160 (what these show is **unknown**), clears
0x503CAA / 0x5042AA, state + 1.

### State 34, 0xDD310 (597 frames)

Counter c = 0x577564, +1 per frame (0xDD924).
- c = 10: sound 0x1021. c = 60: sounds 0x1157, 0x115A, 0x1155, 3.
- c <= 0x1FF: 0xDD1F0, 0x504CCC += 1 with 0x2A868(0x504CCC/5, 1) every 4th frame; the player's action is cleared
  (+0x172, +0x17A = 0, only when +0x172 != 0) and +0x1C4/+0x1C8/+0x1CC = 0; from c > 48 copro cmds 29 and 30 are
  sent with (c & 0x1F) << 11 (u16 load, shlo 11, and 0xF800) and (c-48)*0.2, and their two results are written to
  0x804000/0x804004 after 0x909 to 0x800090; then the same calls as state 33 run (0xDD87C-0xDD914).
- c = 0x200: 0x577560 = 6.25, 0x1C578. 0x201: 0x1CC58(0x7FFF). 0x203: 0x2A818(0). 0x204..0x21C: 0x1CC58(0) and a
  copro FIFO block (cmds 16, 18, 19, 58) from 0x577560 (at 0x20E sounds 2 and 0x1366). Up to 0x249 and 0x253 two
  more such blocks (the 0x24A..0x253 one only on odd c, 0xDD650). c > 0x253: 0x5032F4 = 0xA1, state 15.
- The player's +0x30 (control kind) was 6 at f14790 (written by state 33); the player's action was 24 / 28 in the
  dumps f14191 / f14790. What is shown is **unknown** (headless runs).

### States 31, 32 (code only, **not reached**: they need a KO of id 9)

- 31, 0xD6AF0 (1 frame): 0x5032F4 = 0x90, player +0x30 = 5, 0x503A60 = 1, player health = +0x1D8, clears
  0x5772C0/C4/C8/D4/D8, 0x2B3B0(0x60), 0xD58C0, one frame of both robots, 0x577590 = 0x80, state + 1.
- 32, 0xDCEF0: sub-phase 0x5772D4: 0 -> 0xD8210 (with 0x504CCC counting down while 0x5772D8 > 0), 1 -> 0xD9F80,
  2 -> 0xDC730, other -> 0x5032F4 = 0x91, 0x2A818(0), 0x577590 = 0x81, **state 22**. While the sub-phase is > 1 a
  held shot (0x50249D / 0x50249E bit 0) or start (0x50249C bit 4) adds 1 to it. What moves the sub-phase 0 -> 1 -> 2
  is inside the three sub-routines (**not read**).

### States 17, 18 (code only, **not reached**)

17 (0x1B940): 0x1C578, 0x1CC58(0), sound 0x1013, 0x1FED0, 0x503A10 = 300, state 18. 18 (0x1B980): sound 0x1317
when 0x503A10 == 480 (not reachable from 300); a new start press or the timer reaching 0 -> state 22.

### State 22, 0xE4E90: last-stage ranking check (code only, **not reached**)

Skipped (-> 26) when 0x503A04 == 2 or RANKING MODE 0x1D00026 == 0. Otherwise 0x5032F4 = 19, default name = three
times the character at index len-3 of the code table 0xE4DD0 ("A-Z0-9" then "|~{"), and two tables are tried:
- **time table 0x578410**, 10 entries of 8 bytes {3 name bytes, machine, u32 time}: the play clock 0x503A1C enters
  at the first entry whose time is larger or -1 (0xE4F6C-0xE5014); 0x5783C8 = 1, entry 0x5783B8; lower entries move
  down; the entry gets machine 0x503A98 and time 0x503A1C.
- **wins table 0x578460** (as state 25, stages.md): 0x5783C8 += 2, entry 0x5783BC.
- On an entry: 0x5770F0 = 8, stage index 0x503A80 = **11**, 0x503A98 = **8**, 0x503A9C = **9**, 0x503A18 = 30,
  robot_init for both objects with control kind 1 (machines 8 and 9, robot_init g8 = -80.0 / +80.0), 0x503A60 = 1,
  timers and 0x5783C0..0x5783E0 cleared, 0x503A7C = 0, sound 0x100C, state 23. No entry -> 26.

## Ranking entry (measured): states 25 -> 23 -> 24

### State 25, 0xE5360 at f14790 (game: 9 match wins, 10 match losses)

- Name buffer 0x5784E8..EA = 0x7C 0x7C 0x7C ("|||", the character at index len-3 of 0xE4DD0).
- 0x5783C8 = 2 (wins table only), 0x5783BC = 0: 9 wins beat the first default entry {"MSB", machine 0, 5, 0}.
  Entries 0..8 moved down one place (writes 0xE54C4-0xE54F4 from 0x5784CC down to 0x57846C), then entry 0 got
  machine 0 (0x578463), wins 9 (0x578464), losses 10 (0x578468).
- 0x503A18 = 30, robot_init of both objects with control kind 1: player object machine 0 (TEMJIN) with handler
  0x28000 (dump f15129), opponent machine 9 with 0x280B0; health 1000 / 1600. 0x503A60 = 1, 0x503A7C = 0, state 23.
  (State 25 keeps the game's own machines; state 22 uses 8 and 9.)

### State 23, 0xE5720: name entry (f14790-15129, 339 frames)

- Both robots run every frame as CPU players (calls at 0xE59A4-0xE5AD0); both health values are set to +0x1D8
  every frame (0xE587C-0xE58B0).
- Timer: 0x503A14 += 1 per frame while the letter position 0x5783C4 <= 3; seconds left = 0x503A18 - (0x503A14/48 + 1),
  passed to 0x1E8E0 after 0x1CA28(28, 4) (a second value (47 - t%48)*99/48 is computed, its use for drawing is
  **unknown**); sound 0x110F each second when <= 9. While 0x50249C == 0xFF000000 for
  more than 0xB4 frames (counter 0x5783E0, reset otherwise) the timer advances 4 extra per frame (0xE57B0-0xE57F8).
- Holding either turbo button (0x50249C & 0x20200 != 0, 0xE5720-0xE5744) plays sound 0x1111 and selects the
  character table pair 0xE4E30/0xE4E60 instead of 0xE4DD0/0xE4E00 (in this ROM the pairs hold the same bytes;
  0xE4E00/0xE4E60 have ".<>" where 0xE4DD0/0xE4E30 have "|~{" as the last three characters; what the second table of
  each pair is used for is **unknown**).
- Lever right (0x404000) / left (0x808000) move the character cursor 0x5783C0 (repeat via 0x5783CC/0x5783D0); a new
  shot press (0x5024A4 & 0x10100) enters the character: index len-1 ends the entry, index len-2 deletes (position
  - 1), any other is stored at 0x5784E8 + position and the position + 1; after the third character the position
  becomes 5.
- Time-out (seconds 0): the remaining letters are filled, position 4, 0x503A10 = 60, 0x503AB0 = 5.
- When done, 0xE8630 counts 0x503A10 down; at 0 it calls 0xE60E0 and 0xE43F0 and sets state + 1 (0xE9C18).
- Measured: letters '6' at f14977, f15010, f15030 (0x5784E8..EA = 0x36, written at 0xE5D48), position 3 -> 5
  (f15030, 0xE5DA8), 5 -> 3 (f15066, 0xE5F3C), 3 -> 4 (f15070, 0xE5CD8: the end character entered) with
  0x503A10 = 60 (0xE5CE4), state 24 at f15129. Earlier shot presses at f14834, 14844, 14869 hit the delete
  character with position 0 (0xE5D1C wrote -1, 0xE5D28 reset it to 0).

### 0xE60E0 (name filter and store) and 0xE43F0 (save)

- 0xE60E0 compares the 3-letter name with 28 three-byte strings at 0xE6080 (case variants of "SEX" and "XXX", and
  strings made of 'X'/'x' and '|'). On a match the second letter is replaced by a random character (rng_next modulo
  len-3; index 23 'X' -> 24, index 4 'E' -> 5). Then the name goes into the time-table entry (0x5783C8 = 1 or 3)
  and/or the wins-table entry (2 or 3). Measured f15129: 0x578460..62 = "666".
- 0xE43F0 copies the time table 0x578410 (0x50 bytes) to backup **0x1D00144** and the wins table 0x578460 (0x78
  bytes) to backup **0x1D00194**, then 0x2330 (mirror). Measured f15129: 0x1D00194 = "666", 0, 9, 10, then the old
  entries {"MSB", 0, 5, 0}; 0x1D00144.. = ten {"MSB", 0, 0x464D0} (the time table's contents; 0x464D0 frames).

### State 24, 0xE6290 (f15129-15170)

By 0x5783C8: 1 or 3 -> 0xE6320 (time table screen; for 3 it then sets 4, and 4 sets 2 and clears the timer), 2 ->
0xE66D0 (wins table screen). Each draws its table (put_string 0x1D110 etc.; sound 3 on the first frame) and counts
0x503A10 up; at > 0xBF (192 frames) or a new start press -> 0x504D2C..32 = 0x8000, state 26, stage index 0
(0xE66B4 / 0xE6958). Measured: 41 frames, ended by the pattern's start press at f15170.

## Penalty stage (stage index 5, id 8)

Not reached in the measured runs. The rule (stages.md, state 12): entered only when the stage-4 match is won with
`0x503A1C / 0x503A8C > 0x690` (average fight frames per round started > 1680 = 35 s). With 5 s rounds the average is
at most 240 (stgF3: 1920/8). State 27 (0x1B9D0, 280 frames) comes before it, and a lost stage-5 match with continue
ON adds 1 to 0x503AC0 (0x1B658), which changes id 8's health and damage (machine_8_9.md: 3000, 1200, 600; damage
x115, 130, 150 %). Attempts: stgG1-G4 (bkC: 40 s rounds for stages 1-5, random input everywhere) were too slow to
finish: mbuild/src/script.c re-parses the whole M2_SCRIPT with sscanf every frame, so a ~150 KB script makes a run
take hours. stgE1 (bkE: stages 1-5 DEATH-MATCH, the plain pattern with a shot every 40 and a start every 100,
reproduced by the verifier's stgvE1 and stgvE2 with `gen.py 1800 60000 shotp=40 startp=100`): stage 0 won by KO of the CPU at f5555 after 3481 fight frames (result 0 at 0x1AB4C); see the end of
this section for how far it got.

## Functions named

| address | name | purpose | source |
|---|---|---|---|
| 0xDD030 | gs33_last_win_init | last stage won without KO: player control kind 6, health refilled, state 34 | code; stgF3 f14190 |
| 0xDD310 | gs34_last_win_scene (name rejected by the verifier: what is shown is **unknown**) | 597-frame sequence (counter 0x577564, sounds 0x1021, 0x1157.., 0x1366), then state 15 | code; stgF3 f14191-14788 |
| 0xD6AF0 | gs31_last_ko_init | last stage won by KO: player control kind 5, health refilled, state 32 | code |
| 0xDCEF0 | gs32_last_ko_scene (name rejected by the verifier: what is shown is **unknown**, sub-routines not read) | sub-phases 0xD8210 / 0xD9F80 / 0xDC730, then state 22 | code |
| 0xE4E90 | gs22_last_ranking_check | time table 0x578410 and wins table 0x578460; on entry a CPU fight of ids 8 vs 9 at stage 11, state 23 | code |
| 0xE5720 | gs23_name_entry | 3-letter name entry with a 30 s timer over a CPU-vs-CPU fight | code; stgF3 f14790-15129 |
| 0xE6290 | gs24_ranking_show | shows the time and/or wins table, 192 frames or start -> state 26 | code; stgF3 f15129-15170 |
| 0xE60E0 | rank_store_name | name filter (0xE6080 list) and store into the table entries | code; stgF3 f15129 |
| 0xE43F0 | rank_save_backup | ranking tables -> backup 0x1D00144 / 0x1D00194, mirror | code; stgF3 f15129 |
| 0xF5D08 | str_len | length of a zero-terminated string (bal, result in g0) | code 0xF5D08-0xF5D30 |
| 0x1B940 | gs17_init | sound 0x1013, timer 300, state 18 (not reached) | code |
| 0x1B980 | gs18_wait | timer or start -> state 22 (not reached) | code |

## Open questions

- Stage index 5 (id 8), state 27 and 0x503AC0 in play; id 8's measured health.
- A KO of id 9 (states 31, 32, 22, the 0x578410 time table and the ids 8-vs-9 fight of state 22).
- What 0x28E00(1) does (state 29 lasted 139 frames), and what states 33/34 show.
- The meaning of 0x5032F4 values 0x70, 0x90, 0x91, 0xA0, 0xA1, 19, 20 and of the io4_queue_put bytes.
- Whether a draw at stage 9 really ends the game as a win (the code says yes for match count 0).

## stgE1 result (penalty-path attempt)

stgE1, stgvE1 and stgvE2 agree (same fights, frames and results), f1800-60000, death-match rounds (state 10 -> 11 frames; result written at 0x1AB4C = CPU health 0,
0x1AB14 = player health 0):

| stage | fight | frames | result |
|---|---|---|---|
| 0 | 2074-5555 | 3481 | 0 (KO of the CPU) |
| 1 | 6079-8381 | 2302 | 1 (player KO), continue |
| 1 | 9071-39817 | 30746 | 0 |
| 2 | 40281-53536 | 13255 | 1, continue |
| 2 | 54273- | still fighting at f60000 | |

The average fight length was far above 0x690, but the run ended at stage 2, so the stage-4 decision was not
reached. Death-match fights are long, so this route needs runs much longer than 60000 frames.

## KO win at the last stage, and states 17 / 18 (workflow wf_5be4770f-5e4, runs lsK1/lsK2/lsS1/lsS2, checked)

Set-up: the stgF3 inputs reach the stage-9 fight against id 9 (state 10 at f13227). **The KO is forced by a poke**:
`13240:5042a0=00010001` (opponent +0x1D0 = +0x1D2 = 1). The re-runs vlsK1/vlsK2/vlsS1/vlsS2 gave byte-identical write
logs.

- f13280: the player's hit makes +0x1D0 = −7 (0x3EB38); id 9's own routine 0x3EB44-0x3EB9C sets +0x1D0 = 0, +2 = 2,
  action +0x172 = 6 (0x3EB70) and sounds 0x1157 / 0x115A / 0x1155; 0x248F8 brings +0x1D2 to 0 at f13281.
- f13282: 0x1AB2C-0x1AB58 sees +0x1D2 == 0: 0x5032F4 = 0x40, 0x503AB0 = 0, state 11. f13283: result 3 (0x1B100),
  0x5032F4 = 0x14 (0x1B284), 0x503A64 = 9 (0x1B2B8), and since s16 0x5042A2 == 0 (0x1B310-0x1B320) state **31**
  (0x1B330).
- **State 31 (0xD6AF0), 1 frame, f13284:** 0x5032F4 = 0x90, player +0x30 = 5 (0xD6B04), 0x503A60 = 1, 0x5772C0 / D8 /
  D4 / C8 / C4 = 0, 0x577590 = 0x80 (0xD6C1C), state 32 (0xD6C30).
- **State 32 (0xDCEF0), 7990 frames without input (lsK2):** sub-phase 0x5772D4 = 0 (0xD8210) f13284-15148, ends at
  0xD8444 when counter 0x5772D8 > 0x38A; sub-phase 1 (0xD9F80) f15148-15780, ends at 0xDA514 (> 0x276); sub-phase 2
  (0xDC730) f15780-21273, ends at 0xDCE6C (> 0x1573); f21274 0x5032F4 = 0x91 (0xDCFB4), 0x577590 = 0x81, state 22
  (0xDCFD4). In sub-phase 2 a shot or start skips ahead (lsK1: right shot at f15790 → 0xDD018 sub-phase 3, state 22 at
  f15791).
- In sub-phase 0 the player robot is scripted: control kind 5 makes 0x25C50 call 0xD6698 (0x25CF4-0x25CFC), which
  steps 0x5772C0 each frame; in 0x23B..0x29D it sets player health 0x503CA0 = 1 (0xD6864, from f13855); at 0x29E
  0x5772D8 = 1 (0xD6968, f13954), held until 0x5772C4 (counting from f13993, 0xD98DC) passes 0xFA, then 0x5772D8 = 2
  and 0x5772C0 = 0x2A0 (0xD9A9C / 0xD9AA8, f14243).
- **State 22 (0xE4E90)** at f15792 (lsK1) / f21275 (lsK2): 0x5032F4 = 0x13; time-table entry 0 = time 0x1027 (4135),
  machine 0 (the 9 default entries {MSB, 0x464D0} move down); wins-table entry 0 = wins 9, losses 9, machine 0. Then
  stage index 0x503A80 = 11, 0x503A98 = 8, 0x503A9C = 9, robot_init of both objects with health +0x1D0 = **10000**
  (0x2710, 0x28330) and +0x1D2 = 0; player control kind 1 (the opponent's not logged); 0x503A60 = 1; state 23 the same
  frame (0xE532C).
- **States 23 → 24 → 26 → 16** (lsK2, no input): 23 f21275-21805 (time-out at f21746, 0x5783C4 = 4, name '|||'
  stored), 24 f21805-22192 (time-table screen, then wins screen from f21999), 26 at f22192, 16 at f22193 (timer
  0x14A), state 0 at f22523. Backup: 0x1D00144 = '|||', time 0x1027; 0x1D00194 = '|||', machine 0, 9, 9. lsK1 entered
  'AAA' with the pattern's shots.
- **State 17** has one constant writer, 0x1B7AC in gs12 0x1B380 (among absolute stores that xref finds): 1P, a match
  win (0x1B52C-0x1B558) and stage index + 1 > 9 (0x1B774-0x1B78C); then stage 0 (0x1B790), 0x31C0, 0x5032F4 = 19,
  state 17. In normal play state 11 (0x1B260-0x1B27C) sends every stage-9 win to 31 / 33 first, so 17 is not reached
  without a poke. **Measured with a poke** (`12940:503a80=00000009` during the stage-8 match, lsS2): state 12 at f13162
  → stage 10 then 0, 0x5032F4 = 0x13, state 17; 17 ran 1 frame (0x503A10 = 0x12C, 0x1B968), 18 from f13163 counted
  down to 0 and set state 22 at f13463 (300 frames); then 23, 24 at f13994, 26 at f14381, 16 at f14382. In lsS1 a start
  press ended 18 after 49 frames.
- **Unknown:** what 31 / 32 / the 0xD6698 script show; whether id 9 can be KO'd without a poke; the sounds of 17 and 32
  (not logged); 0x5032F4 values 0x90 / 0x91 / 0x13 and 0x577590; why lsK2 went from attract to state 3 at f22556 with no
  input.
