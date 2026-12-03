# After a KO: replay record and states 21, 19, 20 (1-player)

From workflow wf_b54b3ba9-3ab (2026-12-03): one agent read the code and made the runs, and a second agent checked
every claim again (code re-read, runs repeated as vko1/vko3/vko4). Claims the checker corrected are given in their
corrected form. Runs (headless, two linked boards, tools/run2.sh):

- **ko1**: CPU health poked to 20 (`M2_POKE="2420:5042a0=00140014"`), right shot every 20 frames from f2420; the CPU
  is KO'd at f2451 (player wins).
- **ko3**: player health poked to 20 (`M2_POKE="2420:503ca0=00140014"`), no input; the player is KO'd at f4612
  (player loses).
- Logged with M2_WW on 0x503A00, 0x503A10, 0x503AB0, 0x51C97C-0x51C9D4, 0x51D5E0-0x51D5EC, health, 0x5032F4.
  Scripts and listings are in work/scratch/ko/.

Nothing here was viewed on a screen. That states 19/20 are a replay rests on the code and on the measured
re-simulation of recorded data (below).

## Recording during the fight (state 10)

- 0x1ADEC calls **0x88B90(robot 0, robot 1)** every fight frame (its only caller). 0x51C9B0 counts fight frames: it is
  cleared, and 0x8DDA0 called, when 0x503A14 == 0 (0x88BA8), otherwise +1 per frame (0x88BC4; ko1: 0x34 at f2450,
  0x35 at f2451, 0x38 at f2454).
- When 0x51C9B0 % 4 == 0: the whole object (0x600 bytes) of each robot is copied to 0x51D5F0 / 0x5289F0 +
  ((n % 120) >> 2)·0x600 (30 entries each), and 0x565320 → 0x560DF0, 0x5658A0 → 0x561370 (0x580 bytes each,
  0x88C30-0x88C5C; mem_copy 0xF6980 takes g0 = destination, g1 = source). What these two blocks hold is **unknown**.
- On the other 3 of every 4 frames the 0x400-byte slot records (obj+0x200) go to 0x533DF0 / 0x54A5F0 + idx·0x400
  (90 entries, 0x88CA0-0x88CE0).
- Every frame obj+0x108 (u16, stick codes) goes to 0x5618F0 / 0x561E90 + (n % 120)·12 (0x88C80, 0x88C94).
- Together this is a 120-frame history.
- **Hit source latch, 0x894B0** (called from 0x1ACE4 in state 10): only when 0x503A00 == 10 and the player's obj+0x30
  == 0 (0x894B8-0x894C0), it stores the player's obj+0x48 to 0x51C98C and the opponent's to 0x51C990, each only when
  non-zero, then calls 0x86E18(0x51C98C, player +0x1D6). ko1 f2452: 0x51C990 = 0x507; ko3 f4612: 0x51C98C = 0x101.

## State 11: result copy and counted result

- 0x1B064-0x1B06C passes 0x503AB0 to 0x8DCE8, which stores it at **0x51C9D0** (0x8DCF0) before the round is counted:
  0 = player won, 1 = player lost (ko1 f2455 = 0, ko3 f4614 = 1).
- Then 0x503AB0 is rewritten: a win (0) becomes **3** (0x1B100, wins 0x503A6C += 1), a loss (1 or 5) becomes **4**
  (0x1B1A8, losses 0x503A70 += 1, call 0x20650), a draw (2) stays 2. So damagev6's value 4 is a counted loss. No
  absolute load of 0x503AB0 after 0x1B070 was found by xref; a reader through a base register was not checked.

## State 21, 0x876C0 (90 frames)

- It stores the next state in 0x51C9A4 and a timer in 0x51C9AC (0x87998 / 0x879A0). After a KO (either robot's
  +0x1D2 == 0) with REPLAY AND POSING 0x503AA4 = 1 or 3 they are 19 and 0xB4 (0x87884/0x8788C → 0x878D4); with 0 they
  are 12 and 1; with 2, 12 and 0xB4.
- 0x5032F4 = 0x60, or 0x62 when losses 0x503A70 > match count 0x503A78 (0x879CC; ko3 wrote 0x62). It also clears
  0x51D5E0 and 0x51C9C0.
- It leaves after its 90-frame timer, or earlier on a start press once the timer is ≤ 0x57 (0x87938-0x87948).
  Measured: ko1 state 21 at f2455, 19 at f2545; ko3 21 at f4614, 19 at f4704.

## State 19, 0x879F0 (1 frame): replay set-up

- Saves both robot objects to 0x51C9E0 / 0x51CFE0 (0x879F0-0x87A1C).
- Playback end 0x51D5E8 = 0x51C9B0 % 120; start 0x51D5E4 = the oldest stored full snapshot,
  ((n % 120) >> 2)·4 + 4 wrapped by 0x78; if 0x51C9B0 ≤ 0x77 the start is 0 and the end is 0x51C9B0 (0x87A20-0x87A9C).
  ko1 f2546: start 0, end 0x38; ko3 f4705: start 0x38, end 0x37.
- **Camera mode 0x51C97C** from the KO victim's latched hit source: 0x51C98C if 0x51C9D0 == 1, 0x51C990 if 0. Value
  10 gives mode 8 or 9. Otherwise the low byte b is rounded to b − ((b − 1) % 6) and dispatched through the switches
  0x87B64 / 0x88058 (b ≤ 0xAF), giving modes 4, 5, 6, 7, 10, 11, 14, 15; some cases compare a float read back from
  copro cmd 31 (sent with both robots' obj+8 / +0x10) with 100.0 and 300.0. Unmatched cases and other results get
  rng (0xF5C98) & 1 (0x88518). If either robot's machine id (0x503B34 / 0x504134) is > 7 the mode is forced to 1
  (0x88528-0x88550). Measured: ko1 victim source 0x507 → mode 0 (0x88520); ko3 0x101 → mode 14 (0x88494).
- Loads the start snapshot into both robots (0x88558-0x885AC), calls 0x88FB0, sets 0x503A60 = 1, 0x51C988 = −1
  (replay running), state 20 (0x885F4), and advances 0x51D5E4 by 1.

## State 20, 0x886F0: playback, then hold

- Each frame while 0x51C988 < 0 it advances 0x51D5E4 (wrapping above 0x77 to 0) and calls 0x89250, which dispatches
  0x51C97C through switch 0x892C0 to the view routines 0x8B4C0, 0x89800, 0x8A760, 0x8C250, 0x8CC00, 0x8D6B0 (each on
  robot 0 or 1), then writes 0x51C94C..0x51C954 to the camera eye 0x504B98/9C/A0 and sends copro cmds 18/20/21.
- It then runs the normal robot frame (hit test 0xBEE20, projectiles, the obj+4 handlers at 0x88814 / 0x88858,
  0xDFCB0). Between snapshots it restores the recorded slot records (0x888B8-0x888E8); on every 4th index it
  overwrites both robot objects from the full snapshot (0x88994-0x88A10, the copy back 0x560DF0 → 0x565320 and
  0x561370 → 0x5658A0 at 0x889E4-0x88A10).
- **The "KO code ran again" in damage5 is this re-simulation:** in ko1 the KO hit at f2451 (0x34470 CPU +0x1D0 = −120,
  then 0x34570 = 0) was at record index 0x35, and the same two writes happened again at f2598 with 0x51D5E4 = 0x35.
- Reaching 0x51D5E8 with 0x51C988 == −1 sets 0x51C988 = 0 (0x88A38; ko1 f2601). Then 0x51C988 counts up and each
  robot's +0x1D0 is restored from the state-19 copy (0x88924-0x8893C, 0x51CBB0 / 0x51D1B0). When 0x51C988 > 60, or on
  a new start press (0x5024A4 bit 4) while it is ≤ 60, the KO'd side's +0x1D2 is cleared (0x88A80-0x88A98); if the
  replay was still running the saved objects are copied back and both +0x17A zeroed (0x88AA0-0x88ADC). Then state 12
  (0x88AF4), 0x503A10 = 1 (REPLAY setting 0/1) or 0xB4 (0x88B34-0x88B50), and 0x5032F4 = 0x61, or 0x63 if losses >
  match count. In versus a start press also counts when 0x5024F4 is 0x61 / 0x63 (0x88A5C-0x88A7C). 0x89800 can also
  set 0x51C988 = 61 (0x89874), which ends the hold at once.
- **Length:** replay frames + 61, the replay frames starting on the frame after state 19. ko1: state 20 set at f2546,
  runs f2547-2662 = 116 frames (55 replay + 61). ko3: f4706-4884 = 179 frames (118 replay + 61; a full ring gives 118,
  because state 19 starts one snapshot past the current index and pre-advances it). stagesLB measured 178.
- **0x51D5E0 check (0x88700-0x88754)**, every state-20 frame: state 19 clears 0x51D5E0 (0x88610); the view routines
  0x89800 (0x89838, when 0x51D5E4 == 0x51C9B8) and 0x8C250 (0x8C2CC) can set it to 1. When it is 1 and 0x88648
  returns 1 (new start press, or in versus 0x5024F4 = 0x61 / 0x63), 0x8DD38 sets 0x51D5E0 = 2, 0x503A10 = 1 and
  0x51C9C0 = 1; otherwise it polls with frame_end for up to 5 more iterations. The state is not changed here. Not
  measured (0x51D5E0 stayed 0 in ko1/ko3); the effect of 0x51D5E0 = 2 / 0x51C9C0 = 1 is **unknown**.

## Unknown

- What the replay and each camera mode look like; what the view routines compute (0x51C984 / 0x51C99C / 0x51C9B4 are
  their counters, not analysed).
- The meaning of the copro cmd 31 float compared with 100.0 / 300.0 (probably the robots' distance: **not
  established**).
- 0x88FB0, 0x2A0C0, 0x2A1E0, 0x2B5A0 (called by 0x89250 with 0xD000), and why 0x503C7A is cleared each replay frame.
- The use of 0x51C9C0, 0x51C9A0 / 0x51C994.
