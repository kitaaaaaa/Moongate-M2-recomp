# Projectile blocking, lock-on and turning (for the bot)

From workflow wf_1e6558bb-764 (2026-12-03): for each topic one agent read the code and made the runs, and a second
agent checked every claim again (code re-read, runs repeated as vpa1-vpa4, vpbD3300, vpbS1, vps1-vps3). Claims the
checker corrected are given here in their corrected form; the two it refuted are given only as corrected. Scratch:
work/scratch/bottgt/ (block/, aim/, steer/). Runs: work/runs/pb*, pa1-pa4, ps1-ps3, psrd, pssight (and the v* reruns).

## Projectile against projectile, 0xBE510 (1P) / 0xBE9E0 (versus)

- 0xBEE20 always ends by calling 0xBE510(player obj) when 0x503A7C == 0 (1P), else 0xBE9E0 (0xBF894-0xBF8B8; the
  early exits at 0xBF3B8 / 0xBF3DC jump there too). It runs before the move loops, so a mark is acted on by the
  slot's move handler the same frame. 0xBE9E0 (versus) was only skimmed: it marks only the board's own slots, using
  M[own<<8|other]; not measured.
- 0xBE510 tests each live player slot A against each live opponent slot B. Skipped: kind 0, flags & 0xF00, or bit 15
  of the age word +4 (A checked once per outer loop, B per pair, so one A can mark several B in a frame).
- **No strength field.** The outcome comes from a 256×256 byte matrix at RAM **0x566BA0**, copied at boot from ROM
  0x12A728 (0x4000 words, 0xBE27C-0xBE2B0; the RAM copy equals the ROM). M[X<<8|Y], X the shot affected:
  - bit 0: X is destroyed when it meets Y with both in flight (flag bit 9, 0xC5D60(X, 6));
  - bit 1: X in flight is destroyed by meeting Y in its end state (flag bit 15) (flag bit 11, 0xC5D60(X, 6));
  - both in end state: no test. Each side is decided separately (both, one or neither die).
  Only bits 0 and 1 are read (xref: reads at 0xBE5F4, 0xBE600, 0xBEABC only).
- Flight against flight is a sphere test (copro cmds 0x48 / 0x49): distance < kindA+0x24 + kindB+0x24 (kind table
  0x562CB0 = ROM 0x13B3F8, 0x30 per kind). Radii: 5.0 for Temjin kinds 1-12, 9.9 for 13-18, 5.0 for every Viper2
  (19-36) and Dorkas (79-102) kind. (weapons.md listed +0x24 as an unknown cmd-71 argument.)
- End-state tests: A in flight, B in end state with neither bit 14 nor bit 12: cmd 0x49 with B's position and
  kindB+0x28. When A is the end-state slot (plain case 0xBE898-0xBE8D4) the 0x49 arguments are A's own position and
  kindA+0x28, so the test does not measure the distance to B; what S holds then is **unknown**. Bit 12 / bit 14 shapes
  use cmds 0x4A-0x4D (age table 0x2BE7490), not decoded. Temjin L (flags 0x4008 / 0x4028, bit 14): its explosion's
  size against projectiles is **unknown**.
- What a mark does: 0x9F910 (Temjin 7-18, Viper2 25-36, Dorkas 87/88) and 0xA1F10 (Viper2 19-24, which also calls a
  routine with (obj+0x200, 7)) free the slot on any of bits 8-11. 0x9FCA0 (Temjin 1-5) does not free in flight on
  bits 9-11: it clears 0xF00 and sets 0x8010, so the shot enters its end state (0x9FCF0-0x9FD14); Temjin kind 6
  (0x9FE20) not checked. 0xAAC30 (Dorkas L 79-84) sets slot+1 and age = −1 and returns to Dorkas (freed at age 64,
  65 frames, 0xAAFEC-0xAB008). 0xA47B0 (Dorkas R 85/86/89/90 and 96) takes its end branch 0xA4890.
- Matrix, Temjin (player) against the stage 1-3 machines (ROM 0x12A728; kinds 1-6 L, 7-12 R, 13-18 C):

| | Temjin L 1-6 | Temjin R 7-12 | Temjin C 13-18 |
|---|---|---|---|
| destroyed by | nothing (columns 1-102) | enemy Temjin C in flight; Dorkas L 79-84 in flight; Temjin L / Dorkas C 91-102 end state | enemy Temjin R or C in flight; Temjin L / Dorkas C end state |
| destroys in flight | — | enemy Temjin C (a trade) | enemy Temjin R, C (trades); every Viper2 kind 19-36; Dorkas L 79-84 and R 85-90 (C survives) |
| no effect with | | Temjin R, Viper2, Dorkas R 85-90, Dorkas C in flight | Dorkas C 91-102 in flight |

  Viper2 19-36 and Dorkas L/R flying into a Temjin L end state are destroyed (bit 1, radius unknown). Dorkas C 91-102
  is never destroyed by anything of Temjin's. Viper2 / Dorkas kind ranges are from machine_1.md / machine_4.md
  (Viper2 24 and 31 are not in its spawn tables). Columns 204-255 of the L rows are 0xFF; whether kinds ≥ 204 exist
  is unknown.
- Measured (pbD3300, reproduced exactly by pbD3300b and vpbD3300): player C kind 13 in slot 6 (0x503D90) spawned
  f3329; CPU Temjin R kind 7 in slot 5 (0x504370) spawned f3356 (flags 0x2008). f3357: 0xBE6AC wrote the player slot
  0x2200 and 0xBE9AC the CPU slot 0x2208; 0xBE3C4 rewrote the player slot (0x2200) and 0xBE4B8 the CPU slot
  (0x2200); 0x9F930 freed both. Distance 8.46 < 9.9 + 5.0. The same frame filled pool entries at 0x576C50 (kind 7,
  type 0x29), 0x576C7C (kind 13) and 0x576CA8 (kind 7) (type 0x28, by 0xC5D60) and 0x576CD4 (type 0x26); the pool's
  purpose is **unknown**.
- C heat (pbS1, vpbS1): a C fire adds the cost 180 to obj+0x1EE (f3249: 130 → 310 at 0x4B144); C is ready again only
  at heat ≤ 360 − 180 = 180, about 130 frames later (presses at heat 233 / 219 did not fire). Ready bit 0 of obj+0x1DF.
- Only Temjin C against CPU Temjin R was measured; the other pairs rest on code and the table.

## Lock-on obj+0xA0, 0x24590 (player) / 0x24280 (CPU)

- 0x24590 writes obj+0xA0 every frame (1 at 0x247C8, 0 at 0x2487C or 0x246D0). It is called with g0 = 0x503AD0
  right after the robot handler from 8 sites (0x1AD20, 0x87774, 0x88820, 0xD189C, 0xD1DB4, 0xD2358, 0xD2D7C,
  0xE5A38); which one runs in the fight was not logged. CPU: 0x24280 from 0x27FF4, 0x280A8, 0x772E0.
- Rule: d = (s16)(obj+0x84 − camera yaw 0x504BAA); v = cmd10(distance obj+0x7C, own y − opponent y) − 0x504BA8.
  **Set** (from 0) when |d| ≤ 0x1FF and v ≥ −0xCFF; **kept** while |d| ≤ 0x17FF and v ≥ −0xEFF; else cleared.
  Also cleared in actions 22-25 when the raw angle > 0x1B80 (0x245F0-0x24620, not exercised). No distance limit, no
  visibility test. 0x504BA8 was 0x600 in every standing frame (written by 0xDE974, stepping ±0x600 toward 0x504BAE),
  so standing: set needs the raw angle ≥ −0x6FF (opponent at most ~9.8° above), keep ≥ −0x8FF (~12.6°).
- The camera yaw 0x504BAA chases obj+0x184 (0x338D0-0x33924) and equalled it in every standing frame logged. After a
  jump turn the camera lags, so the lock comes when the camera catches up (ps3 f2723).
- Measured (pa1-pa3, reruns identical): every set/clear frame matches the rule (pa1 kept d = 6024, cleared 6186; pa3
  stayed 0 from d = 7791 down to 775, set at 413; cleared at −6630; pa2 cleared at 6387).
- CPU rule 0x24280: its own yaw obj+0x184 instead of the camera word, the raw angle with set ≥ −0xBFF and keep
  ≥ −0xDFF, the action clear for 23-24; the same yaw windows.
- Standing with no turn input, neither yaw nor camera turns toward the opponent (pa2: yaw 0 while the angle went
  0x1C1 → 0x18F3, lock lost f2500). An auto-turn path exists in code (0x3392C-0x3398C, ±0x200 per frame) but was not
  taken in these runs.
- **The lock is sampled at the spawn**, not the press: Temjin right shot (kind 7, slot 5) spawned 11 frames after the
  start of a 3-frame press (pa1-pa4). Other weapons' delays were not measured.
- Locked at the spawn (0x9EA80, Temjin kinds 7/13/18): heading and pitch from cmd 37 toward opponent
  +0x14/+0x18/+0x1C, flag bit 13 (homing) set, whatever the yaw (pa4: yaw 32° off, d = 5851, heading still toward
  the opponent). Homing always steers at the owner's opponent (obj+0x74), never at a projectile; the turn limit per
  frame is kind+0x0C / +0x0E (kind 7: +0x38 per frame; the first step snaps to the target when within it, 0x9FA0C),
  and it continues after the lock drops, until age ≥ kind+0x1C (0x9FC84).
- Unlocked at the spawn: heading = yaw obj+0x184, pitch = kind+0x2E (0 for kind 7), no bit 13; a straight path that
  speeds up (pa1: first step 4.0, then growing; x/z ratio fixed).
- So a shot can be aimed by yaw (for example at a projectile) only when obj+0xA0 = 0 at the spawn frame.
- Lock sight, 0x71CB0 (state 10 only): 0x51C920 counts locked frames (0 when unlocked, 0x72BA8), sound 0x111F at
  counts 1, 9, 17; scale 0.3·n up to 19, then 6.0; drawn at the opponent position (cmd 26 + projection, culled
  ±256 / ±192). 0x51C924 changes only while locked: +1 while a close bit (obj+0x1DE/1DD/1DF bit 1) is set, else
  clamped to 30 and −1 per frame; zeroed when unlocked. Per-frame readers of obj+0xA0: 0x24590, 0x26B80, 0x724D0,
  0x726E8, 0xF69B0 (link copy) (psrd).

## Turning by stick, 0x25C50 / 0x33440 (Temjin)

- Lever nibble → direction code via tables 0x3C80 (left) / 0x3CB0 (right), 16 halfwords indexed by the pressed bits
  (bit0 down, bit1 up, bit2 right, bit3 left): 0 up, 1 up-left, 2 left, 3 down-left, 4 down, 5 down-right, 6 right,
  7 up-right, 0xFF invalid.
- Hold counters, s16 × 8 per lever: left obj+0x114, right obj+0x124. Temjin (s32 tables at 0x56E0+): A = +0x4A8
  [100,96,80,52,100,52,80,96], B = +0x4C8 [48,48,38,48,48,48,38,48], C = +0x4E8 [42,60,44,38,40,38,44,60],
  floor +0x508 = 64. Held direction: c > 0x5FF → 0x600; c > 0x400 → c + 1; else c + A[d]. Other directions while one
  is held: c − B (below 0 → 0), then − C (below 64 → 0). Nothing held: c − B (below 64 → 0).
- Y = 2(c0 − c4) + √2(c1 − c3 − c5 + c7) per lever; v = (Y_R − Y_L) / 6144, clamped to ±1; |v| ≤ 0.05 → 0; rate =
  trunc(sign(v)·v²·P) → obj+0x10A. yaw obj+0x184 += obj+0x10A the same frame, in sub-state 0 (or 1) only, and only for
  actions whose table word 0x33194 + 16·action is non-zero: 0, 15, 16, 17, 23, 24, 28, 29 (not dash 31, shots 2-13,
  crouch 22; in 23 sub-state 7 drives the yaw).
- P (Temjin): standing (cmd-31 magnitude of (strafe, forward) < 0.1), no turbo: locked 496 (+0x514), unlocked within
  ±0x17FF 400 (+0x510), outside 1280 (+0x50C). Standing with turbo, or moving without: 464 / 416 / 2560 (+0x520 /
  +0x51C / +0x518). Moving with turbo: 496 / 400 / 1280 (code only). Turbo = obj+0x142 or +0x143 non-zero, written
  after the selection, so it acts one frame late. Window = obj+0x84 − obj+0x184.
- Bytes: in1 = 0xEF, in2 = 0xDF (left lever down, right up) raises the yaw; in1 = 0xDF, in2 = 0xEF lowers it. Rising
  yaw turns the forward vector (−sin h, cos h) toward −x; which screen side that is was not established.
- Measured (ps1-ps3, reruns identical; the model work/scratch/bottgt/steer/sim.py reproduces them): ramp from rest at
  P = 1280: 5, 21, 48, 86, 135, 195, 265, 347, 439, 542, 656, then +1-2 per frame (full rate after ~436 more frames).
  Release from a ~0x455 hold coasts about 23 frames (0x17D0 of yaw from 779/frame). Brake (opposite pair, 5 frames,
  ps3): 667/frame → 14/frame; counters change 188 / 190 per frame while braking. 1-frame two-lever tap: one frame of
  trunc(0.00424·P) (2 locked, 5 outside measured), no coast; 2-frame tap at 496: 2, 8, 4, 2. A 1-frame single-lever
  tap gives no yaw (inside the dead zone) but action 15 for a frame; one lever held walks (15 → 16).
- Jump auto-turn (ps3, vps3): levers outward → action 22 for 3 frames, then 23; 0x37780 writes sub-state 7 every
  rising frame, and case 7 steps yaw toward obj+0x84 by ±0xA00 (param+0x524) per frame, then yaw = obj+0x84 while
  rising. The camera 0x504BAA held, then stepped 0xA00 per frame, arriving 10 frames after the yaw.
- Other auto-turns (code only): sub-state 12 (via 11, actions 2-13 / 38-40, only on some paths) turns the display yaw
  by ±0x800 (param+0x52C); 9/10 (dash-shot routines 0x4E6B4 / 0x4E914 / 0x4EB24) twist obj+0x34 by ±0xA00, then add
  it to the yaw; 13 (action 27) ±0xA00 (param+0x528).

## Unknown

- End-state test shapes (cmds 0x4A-0x4D) and so the Temjin L explosion's blocking size; pool 0x576C50.
- 0x504BAE (what 0x504BA8 chases), the lock's vertical limit while jumping.
- Spawn delays other than the standing Temjin R shot (11 frames); turn rates for diagonal levers, walking (16) and
  falling (24/28/29).
