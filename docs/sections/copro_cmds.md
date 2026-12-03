Verified by an independent check: 64 claims re-checked (handler code in copro.dis for 0x05/06/08/0A/14/1D/20/25/26/27/
2A/2E/3A/3F/40/41/44/45/46/47, sin/cos/atan2 routines and their DM constants 0x200E7-0x2010F; i960 users 0x9F910,
0xBEE20, 0x771C0 by pseudoc; model.py re-run on cop1, cop2 and on new runs copv1, copv2 (same script; FIFO traffic
identical to cop1) and copvg1, copvg2 (geom1's script; FIFO traffic identical to geom1); simtest/simtest2/edge
re-run; two of the sensitivity mutations re-done; volume table in all four work dumps); changed: first cop1/cop2
difference is log line 62 (not 61); cop2-only values (0x0A (-2.42188,-0) -> 0x7FFE, 0x25/0x45 at f2680, the 3,235
NaN count) marked "(runs disagreed)"; geom1-only values now confirmed by copvg1/copvg2; the explanation of
0x1D(0x7FFF) = 0.0 rewritten as **unknown**; 3.05e-5 is relative; 4,228 skipped 0x41 in the geom1 replay added;
FIX rounding toward -inf now also shown by data. Scripts and model_*.txt / counts.txt reproduced unchanged.

# Copro (SHARC) command semantics

Section of the VO decompilation notes (key `cop`). Same rules as docs/notes.md: every fact cites a SHARC address
(PM word address in work/copro.dis), an i960 address, or a measured run. **unknown** where not established.
docs/sections/geom.md has the protocol (upload, FIFO 0x884000, main loop) and how the i960 uses the commands. This
section derives each handler's formula from the SHARC code and checks the formulas against the program and against
logged FIFO traffic.

## Sources and method

- **Handler code.** The handler table is written by the start-up code at PM 0x20099-0x200E6 (78 entries, cmd n ->
  the value stored at DM 0x30000 + n). Each handler was read instruction by instruction in work/copro.dis
  (`python work/scratch/cop/h.py <cmd>` prints a handler).
- **Formula model.** work/scratch/cop/model.py implements the formulas below in float64 (only the angle constants
  and the single-precision angle product are taken from the SHARC code, see Conventions). It splits a run log's
  FIFO writes into commands (fixed argument counts read from the handlers) and compares every result word with the
  logged i960 read.
- **Runs** (tools/run2.sh, the measurement build's copro is the recompiled SHARC program, log line "copro: boot after
  11038 program words (recompiled copro)". So "measured" here means the output of that recompiled program, not
  hardware):
  - **cop1**, **cop2**: `M2_WW=884000-884004 M2_RW=884000-884004 M2_DBGF=2270-2760 tools/run2.sh copN 2760
    "2450-2455:in1=fe;2550-2555:in2=fe;2650-2655:in1=fe,in2=fe"` (the left / right / both shot inputs of the weapons
    runs, weapons.md). The two logs are not identical. They first differ at f2277 (log line 62, the first argument of the cmd 0x23 sent at 0xDF550), as the notes' remark on
    linked runs expects. Formula checks were run on each log separately.
  - **geom1** (geom.md's run, frames 0-3200), replayed from the first 0x2CA6C command 8 (f937) to the end.
- **Random-input test against the SHARC program.** work/scratch/cop/simtest.py and simtest2.py run
  tools/sharcsim.py (the reference interpreter of the copro program, ROM 0x16B58C, 3679 words). They load a random
  top matrix with cmd 0x07 (handler 0x20199, loads 12 words), send the command with random arguments, and compare
  the **whole** 12-word top matrix (DM at DM[0x30101]) and the FIFO outputs with the model. Commands that only change
  the matrix are checked this way, because the logs show only their indirect effect (through 0x1A/0x20/0x38/0x3A/
  0x43 outputs). Results: 200 cases for each of 30 commands with 0 differences. Another 300 cases each for
  0x26/0x27, 0x46/0x47, 0x48/0x49, 0x40/0x41, push/pop/reset sequences (56 of them reached depth >= 7) and the 13
  words 0x3A writes, also with 0 differences.
- **Sensitivity.** To check that the comparisons can fail, I put deliberate errors into the model. Against the
  cop1 log: sign of 0x14, 0x15, 0x23 and 0x45, 0x3F argument order, 0x13 scaling by the wrong index, 0x2A removed.
  Each one gave differences. Against the geom1 log: 0x27 radius test removed (differences); the 0x49 radius term
  removed (2 differences only). The logs could **not** catch an error in the 0x2E rotation order or angles, the 0x30
  rotation sign, the 0x36 scale or a swap of the 0x47 limits Q3/Q4. In those chains only M11 is read back, and the
  logged targets had equal or symmetric values. The SHARC program test caught all of them: 0x2E order 40/40, 0x30
  sign 40/40, 0x36 40/40, 0x3A returning M10 40/40, 0x47 Q3/Q4 swap 18/300, 0x49 without r 38/300.
- **Edge cases** through sharcsim: work/scratch/cop/edge.py.

### Log check totals (results compared / equal; tolerances below)

| run | commands parsed | commands whose results were compared | differences |
|---|---|---|---|
| cop1 (f2276-2760) | 454,423 | 104,668 commands with results | 0 |
| cop2 (f2276-2760) | 454,041 | 104,701 | 0 |
| geom1 (f937-3200) | 1,839,449 | 402,953 | 0 |

Tolerance: float results agree to 2e-5 relative or 1e-4 absolute. For 0x1D/0x1E the allowed absolute difference is
1e-6·|s|: near sin = 0 the SHARC result differs from float64, e.g. 0x1D(0x7FFF, 1500) read 0.0 where float64 gives
−0.00013 (cop1, copv1, copv2 f2397 pc 0x76F60; sharcsim also gives 0.0). Why it is exactly 0 is **unknown**: a
round-to-nearest float32 reduction with the code's π split (0x40491000 + 0xB715777A) leaves r = 8.7e-8, not 0;
the effect of MODE1 TRUNC on the multiplies was not traced. For 0x1A/0x20/0x38/0x3A/0x43 it is 1e-6 × the summed magnitude
of the terms: there are float32 cancellations, e.g. geom1 f1330 0x1A read 0.29351 against 0.29371 from terms of about
520. Angle results agree within ±1. Commands with NaN/inf float arguments were skipped (482 0x0A in each cop run,
771 in geom1). In the geom1 replay 4,228 0x41 commands were also skipped (their 0x40 window was sent before the
replay start); they are not in the 402,953. Those arguments come from a NaN returned for a zero distance (below). Exact counts per command:
work/scratch/cop/model_cop1.txt, model_cop2.txt, model_geom1.txt, counts.txt.

## Conventions (from the SHARC code)

- **Matrix**: the top of the matrix stack is 12 words M0..M11 at DM[DM 0x30101]. Points are row vectors:
  `world = x·row0 + y·row1 + z·row2 + T` with row0 = M0..M2, row1 = M3..M5, row2 = M6..M8, T = M9..M11 (cmd 0x1A
  0x203A2-0x203AF). The rotation commands pre-multiply (they combine rows), so the newest rotation acts first on the
  local point.
- **Angles**: the low 16 bits of the word, sign-extended (LSHIFT 16 / ASHIFT −16, e.g. 0x202F8-0x202F9), FLOAT,
  times **0x38C9116D** (0x202FB) in single precision. That constant is 9.5876727e-5. Exact π/32768 is
  9.5873799e-5, so the constant is larger by 3.05e-5 relative (2.93e-9 absolute). The other direction: radians × **0x4622F83D** = 10430.0596
  (0x20216; exact 32768/π = 10430.378), then FIX, which rounds toward −∞ (MODE1 = 0x18000 at 0x20080, TRUNC set). Data: in copv1, 5,946 of the 5,947 negative
  0x0A results equal floor(atan2·K'), 1 equals truncation toward 0 (work/scratch/copv/fixtest.py). Both
  constants correspond to a half-turn of 3.141689 rad, not π. Consequences, checked through sharcsim (edge.py) and in
  the logs:
  - 0x0A/0x25 give 0x3FFF for +π/2, 0xFFFFC000 for −π/2, **0x7FFE** for π, 0x1FFF for π/4 (sharcsim, edge.py).
    0x0A at 0x36960 with (−2.42188, −0.0) read 0x7FFE in cop2 (f2480-, 15 commands) only; cop1, copv1 and copv2 did
    not send this input **(runs disagreed)**, so this is a single-run value (sharcsim gives 0x7FFE for (−1, −0.0)). 0x0A(0, −0.83125) -> 0xFFFFC000 is in geom.md (geom1 f2700).
  - sin(angle 0x8000) = +9.593e-5, not 0 (measured 0x38C92EEE, cmd 0x1B at 0xDF394, cop1/cop2 f2277).
- **sin / cos** (PM 0x20DC4 sin, 0x20DBE cos = sin(|x| + π/2), constant 0x3FC90FDB at 0x20DC0; the cos entry takes
  N = FIX((|x| + π/2)/π) and reduces |x| by (N − 0.5)·π, 0.5 from DM 0x30161 via R12 at 0x20DBF): range reduction by
  a multiple N of π (1/π at DM 0x3030C; π split into 0x40491000 + 0xB715777A, DM 0x3030D/0x3030E), the sign flipped
  for odd N (0x20DCC-0x20DCD), then an odd polynomial with the seven coefficients DM 0x30310-0x30316. A reduced
  |r| below 2^−20 (DM 0x3030F) is returned as r. The model uses math.sin/cos, and all results above agree.
- **atan2(y, x)** (PM 0x20D68, F0 = y, F1 = x): uses the constants 2−√3 (0x3E8930A3, DM 0x30300), √3 (0x3FDDB3D7),
  2^−12, four polynomial coefficients (0xBF3853AE, 0xBFB854A8, 0x4098123C, 0x408A3F7E, DM 0x30303-0x30306) and the
  offsets 0, π/6, π/2, π/3, π (DM 0x30307-0x3030B), set at 0x200E7-0x200F3. If x = 0 it returns 0 when y = 0, else ±π/2 (0x20D6A, 0x20DBB-0x20DBD, 0x20DB8). Signed zeros count as +0
  (PASS/COMP): atan2(−0, −1) = +π. The model is math.atan2 with these two exceptions, and all logged results agree.
- **sqrt / distance**: RSQRTS seed + 3 Newton steps with 3.0 and 0.5 (DM 0x30160/0x30161, or DM 0x3015F/0x3015E
  after cmd 0x44 in 0x47/0x49), then x·(1/√x). **For x = 0 this gives 0·inf = NaN, read as 0xFFFFFFFF.** Measured:
  0x1F(0,0,0,0,−60,−60) -> 0xFFFFFFFF at 0xDE4CC, cop1 and cop2 f2278. The same frame passed that NaN to 0x0A at
  0xDE524 and read 0x7FFE (both runs). 0x1F returned 0xFFFFFFFF 3,164 times in cop1 (same in copv1, copv2) and 3,235 times in cop2 (runs disagreed); each
  of those had a zero distance (the model check above). Also 0x3E with a
  zero distance -> 0xFFFFFFFF, and 0x25(0,0,0) -> (0x7FFE, 0) (sharcsim, edge.py).
- **Packed float** (args of 0x2E, 0x2F, 0x38; code 0x2066F-0x20678 and copies): low 16 bits = s:1 e:5 m:10, value =
  (−1)^s · 2^(e−15) · (1 + m/1024). **e = 0 is not zero**: 0x0000 -> 2^−15 = 3.05e-5, 0x8000 -> −3.05e-5. 0x7C00 ->
  65536, 0x7FFF -> 131008 (no inf/NaN). Checked through sharcsim (edge.py) and in all 0x38/0x2F results above.
- **Reciprocal** (0x3F, 0x35): RECIPS seed + 3 Newton steps with 2.0 (DM 0x30162).

## Command table (the 42 numbers geom.md lists as used)

"args" are FIFO words in the order the i960 writes them. f = float, a = angle (low 16 bits), p = packed float, i =
32-bit integer. "results" are the words the i960 reads, in order. Check column: L = matched in the logs (cop1, cop2,
geom1), S = matched the SHARC program on random inputs (simtest), M = only through the matrix (outputs of later
commands in the logs) plus S.

| cmd | handler | args | results | formula | check |
|---|---|---|---|---|---|
| 0x05 | 0x2016D | — | — | push: depth += 1; if depth was < 7: copy top to the next slot, top += 12 words | M,S |
| 0x06 | 0x2018F | — | — | pop: if depth != 0: depth −= 1, top −= 12 words | M,S |
| 0x08 | 0x201BF | — | — | depth = 0, top = DM 0x30200 (the slot keeps its old contents) | M,S |
| 0x0A | 0x20211 | f a, f b | 1 angle | FIX(atan2(b, a)·10430.06) | L,S |
| 0x10 | 0x2028E | — | — | rows = identity, T = 0 | M,S |
| 0x12 | 0x202C5 | f x, y, z | — | T += x·row0 + y·row1 + z·row2 | M,S |
| 0x13 | 0x202DC | f sx, sy, sz | — | row0 ×= sx, row1 ×= sy, row2 ×= sz | M,S |
| 0x14 | 0x202F6 | a | — | row1' = c·row1 − s·row2, row2' = s·row1 + c·row2 (local X rotation; p -> (x, c·y + s·z, −s·y + c·z)) | M,S |
| 0x15 | 0x20312 | a | — | row0' = c·row0 + s·row2, row2' = c·row2 − s·row0 (local Y; (1,0,0) -> (c, 0, s)) | M,S |
| 0x16 | 0x2032E | a | — | row0' = c·row0 − s·row1, row1' = s·row0 + c·row1 (local Z; (1,0,0) -> (c, −s, 0)) | M,S |
| 0x1A | 0x2039B | f x, y, z | 3 f | x·row0 + y·row1 + z·row2 + T (point to world) | L,S |
| 0x1B | 0x203B6 | a | 1 f | sin a | L,S |
| 0x1C | 0x203C2 | a | 1 f | cos a | L,S |
| 0x1D | 0x203CE | a, f s | 1 f | s·sin a | L,S |
| 0x1E | 0x203DC | a, f s | 1 f | s·cos a | L,S |
| 0x1F | 0x203EA | f a1..a6 | 1 f | √((a1−a2)² + (a3−a4)² + (a5−a6)²); NaN if 0 | L,S |
| 0x20 | 0x2040A | — | 3 f | T = (M9, M10, M11) | L,S |
| 0x23 | 0x2046B | f x, y, z | — | h = √(x²+z²), L = √(x²+y²+z²); 0x14 form with c = h/L, s = −y/L, then 0x15 form with c = z/h, s = x/h. The direction (x,y,z) then maps to (0, 0, L) before the old matrix: "look along (x,y,z)" | M,S |
| 0x25 | 0x2050A | f x, y, z | 2 angles | FIX(atan2(y, √(x²+z²))·K'), FIX(atan2(−x, z)·K') = pitch, heading of the vector | L,S |
| 0x26 | 0x20532 | f P0..P4 | — | DM 0x3013C..0x30140 = P0..P4 | (via 0x27) |
| 0x27 | 0x20543 | f x, y, z | 3 words | dx = P0 − x, dz = P2 − z, d = √(dx²+dz²); d > P3 (or d = 0, NaN) -> (0, 0, 0); else (f dx/d, f dz/d, int 1). y, P1, P4 unused | L,S |
| 0x2A | 0x205DA | f s | — | all 9 rotation words ×= s (T unchanged) | M,S |
| 0x2B | 0x205F0 | — | 1 int | the constant 1 | L |
| 0x2E | 0x20661 | p x, y, z, a4, a5, a6 | — | as 0x2F, then 0x16 form with angle (s8)(a6 & 0xFF)·256, then 0x15 form with (s8)a5·256, then 0x14 form with (s8)a4·256 | M,S |
| 0x2F | 0x206E1 | p x, y, z | — | T += x·row0 + y·row1 + z·row2 (0x12 with packed floats) | M,S |
| 0x30 | 0x20711 | f x, y, z, a, f s | — | T += x·row0 + y·row1 + z·row2; then rows = s·[(c, −s', 0), (s', c, 0), (0, 0, 1)] (identity, 0x16 form, scale) | M,S |
| 0x35 | 0x208F2 | f a1..a6 | 1 f | (a1·a2 + a3·a4 + a5) / a6 | L,S |
| 0x36 | 0x20909 | f x, y, z, s | — | T += x·row0 + y·row1 + z·row2; rows = s·identity | M,S |
| 0x37 | 0x20940 | f x, y, z | — | rows = identity, T = (x, y, z) | M,S |
| 0x38 | 0x20956 | p x, y, z | 3 f | x·row0 + y·row1 + z·row2 + T (0x1A with packed floats; matrix unchanged) | L,S |
| 0x3A | 0x209AC | i addr | 1 f | writes 0x05800B0B, M0..M11 to SHARC 0x1400000 + (addr >> 2) .. +12; returns M11 | L,S |
| 0x3E | 0x20AC1 | f a1, a2, a3, a4 | 1 f | √((a1−a2)² + (a3−a4)²); NaN if 0 | L,S |
| 0x3F | 0x20ADD | i a, i b, f c, f d | 1 f | float(a)/float(b)·c + d | L,S |
| 0x40 | 0x20AF2 | i n | — | DM 0x30148 = 0x1C00000 + (n << 16) | (via 0x41) |
| 0x41 | 0x20AF9 | i a | 1 int | (word at DM[0x30148] + (a >> 2) >> 8·(a & 3)) & 0xFF = byte a of the 64K-word data-ROM window | L,S |
| 0x43 | 0x20B89 | f x, y, z | 3 f | x·row0 + y·row1 + z·row2 (no T) | L,S |
| 0x44 | 0x20BA1 | — | — | DM 0x3015C..0x3015F = 2.0, 1/3, 0.5, 3.0 (0x47 and 0x49 use 0x3015E/F) | |
| 0x45 | 0x20BAB | a A, a B, f s | 3 f | (s·sin A, s·cos A·cos B, −s·cos A·sin B) | L,S |
| 0x46 | 0x20BCE | f Q0..Q6 | — | DM 0x30150..0x30156 = Q0, Q1, Q2, Q3, **−Q4**, Q5, Q6 | (via 0x47) |
| 0x47 | 0x20BE5 | f x, z, r, y | 1 int | d = √((x−Q0)² + (z−Q2)²); **0** if d < r + Q5 and −Q4 ≤ Q1 − y ≤ Q3, else **1**. Q6 unused | L,S |
| 0x48 | 0x20C0E | f S0..S4 | — | DM 0x30157..0x3015B = S0..S4 | (via 0x49) |
| 0x49 | 0x20C1F | f x, y, z, r | 1 int | **0** if √((x−S0)² + (y−S1)² + (z−S2)²) < S3 + r, else **1**. S4 unused | L (geom1, copvg1, copvg2: 286 each), S |

K' = 10430.06 (0x4622F83D). c, s = cos, sin of the angle argument. In 0x30, s' is the sine and s the scale.

These formulas agree with geom.md's table. This section adds the exact angle constants, the signed-zero and x = 0
behaviour of atan2, the NaN from a zero distance, the packed-float e = 0 case, the unused P1/P4/Q6/S4, and the
0x27 result types.

## Notes on the commands the robot / weapon code uses

### 0x20: read the translation

Returns M9, M10, M11 and changes nothing (0x2040B-0x20414). 0x33440 builds a chain from identity (0x35474) and reads T
with 0x20. Those are the obj+0x14/+0x20/+0x158/+0x164 points (geom.md). Measured cop1 and cop2 f2278 at 0x355AC:
(0.12457, 11.1719, −60.189).

### 0x25 (37): pitch and heading of a vector

R1 = x, R0 = y, R2 = z (0x2050A-0x2050F). It computes h = √(x²+z²) by RSQRTS (0x20516-0x20524), then returns pitch =
atan2(y, h) and heading = atan2(−x, z), both as angles (0x20522-0x20531). The heading uses the same convention as
the forward vector (−sin h, cos h) in notes.md: a vector (−sin H, 0, cos H) gives back H.
Use in proj_move_steer 0x9F910 (0x9F940-0x9F9A0): args = target obj +0x14/+0x18/+0x1C minus projectile +0x10/+0x14/
+0x18 (target = *(g0 + 0x74), the opponent object). Pitch goes to fp+0x40 and heading to fp+0x42. The projectile's
+0x6 (pitch) and +0x8 (heading) then step toward them by at most kind +0x0E / +0x0C (0x562CBE / 0x562CBC + kind·0x30).
Measured cop1 f2680 0x9F96C: (266.921, −4.06108, 156.666) -> (0xFFFFFF77, 0xFFFFD5A0). Same in copv1 and copv2. cop2 f2680:
(−4.5154, −6.54545, −235.5) -> (0xFFFFFEDE, 0x7F37) **(runs disagreed)**: single-run value; it also matches the
formula.

### 0x45 (69): velocity from pitch, heading, speed

0x20BAB-0x20BCD: sin/cos of A (R13 = sin A, R14 = cos A), then of B. Results in order: s·sin A, s·cos A·cos B,
−s·cos A·sin B. In 0x9F910 (0x9FA7C-0x9FB9C) the args are projectile +0x6, +0x8, aux +0x14 (speed). The results go
to fp+0x48, fp+0x4C, fp+0x44 and are added to the position as x += 3rd, y += 1st, z += 2nd (0x9FB78-0x9FB9C). So
the result is (dy, dz, dx) for pitch A and heading B, the same direction convention as 0x25.
Measured cop1 f2680: (0xFF77, 0xFF10, 5.0) -> (−0.0656737, 4.99825, 0.115032). Same in copv1 and copv2. cop2 f2680
(runs disagreed, single run): (0xFF20, 0x00F0, 5.0) -> (−0.107374, 4.99752, −0.115015).

### 0x3F (63): linear ramp

0x20ADD-0x20AF1: FLOAT of the first two words (integers), a/b by RECIPS, then ·c + d. In 0x9F910 (0x9FBE0-0x9FC4C)
the args are projectile age +0x4 (s16), kind +0x08 (int), kind +0x04, kind +0x00. The result goes to aux +0x14, the
speed. This is done only while age <= kind +0x08 (0x9FBC4), so the speed goes linearly from kind +0x00 to +0x00 + +0x04
over +0x08 frames. Measured cop1 and cop2 f2681: (1, 0x26, 7.0, 5.0) -> 5.18421 = 1/38·7 + 5.

### 0x38 (56): packed point through the current matrix

Same arithmetic as 0x1A with the three packed arguments (0x20956-0x20988); it outputs and does not change the matrix.
Measured cop1 and cop2 f2477 at 0x9F298 (proj_init_heading): (0xC618, 0x4D76, 0x438D) = (−6.094, 21.84, 3.776)
-> (−2.20267, 22.6783, −55.4798). These are the spawn coordinates the 0x47 test then used (below). What the current matrix
is at those call sites (the 0x562430 table filled by 0x8E970/0x8EBF0, weapons.md) is **not traced** here.

### 0x3E (62): horizontal distance

√((a1−a2)² + (a3−a4)²) (0x20AC1-0x20ADC); NaN for a zero distance. In geom.md's users (0x74200..0x84F60) the order is
(x1, x2, z1, z2). Measured cop1 and cop2 f2397 at 0x771D0: (0, 0, 60, −60) -> 120.0.

### 0x46 / 0x47 (70 / 71): cylinder hit test

0x46 stores seven words and negates the fifth (0x20BDD: `F4 = −F4` in parallel with the store of R0; R4 is stored
at 0x20BE1 after the negation). 0x47 reads DM 0x30150 + 0, 2, 5, 1, 3, 4 and the constants 0x3015E/0x3015F (written
by 0x44). It compares d < r + Q5 (r = third argument) and Q1 − y within [−Q4, Q3] (0x20C00-0x20C05) and returns int 0 inside, 1 outside.
Q6 is never read.
Use in 0xBEE20 (0xBEF3C-0xBF080): 0x46 args = target obj +0x14, +0x18, +0x1C, then volume +0x4 × k, +0x8, +0x0,
+0xC from the 16-byte entry 0x565E30 + machine id·16 (k = 1.0, or 0.5 when the target's action obj+0x172 is 14,
0xBEF48-0xBEF60). 0x47 args = projectile slot +0x10 (x), +0x18 (z), kind +0x24, slot +0x14 (y). So the hit volume
is a vertical cylinder around the target point (obj+0x14..) with radius vol+0 + kind+0x24, from vol+4·k below the
point to vol+8 above it. Result 0 continues to the hit path at 0xBF08C. A non-zero result branches to 0xBF398 (0xBF088). The volume table (RAM, the same in cop1 and cop2
f2760 dumps): id 0 (2.1, 5, 6.4, 2.1), 1 (2.3, 4.4, 12.6, 2.3), 2 (3.5, 4.9, 7.3, 3.4), 3 (3.9, 4.7, 7, 3.9),
4 (4.6, 7, 7.3, 4.4), 5 (1.4, 4.8, 13.8, 1.4), 6 (2.1, 5.7, 6.5, 2.1), 7 (3.5, 6.3, 13.8, 3), 8 (5.4, 8.28, 11.52,
5.4), 9 (20, 8, 8, 10). Who fills it is **not traced**.
Measured cop1 and cop2 f2398 at 0xBEF70: 0x46 (−0.124573, 10.8125, 60.189, 5, 6.4, 2.1, 2.1) = Temjin (id 0) entry.
cop1 and cop2 f2478 at 0xBF044: 0x47 (−2.20267, −55.4798, 5, 22.6783) -> 1 (d = 115.7). A result of 0 was logged only
with geom1's script (geom1, copvg1, copvg2): f1440 at 0xBF528, (187.986, −160.58, 5, 31.8358) -> 0.

### 0x3A: matrix submission

0x209AC-0x209CF: I7 = (addr >> 2) + 0x1400000 (logical shift). It writes the header 0x05800B0B and then M0..M11
(13 words). The last store is in the RTS delay slot (0x209CF). The FIFO result is M11 (0x209CE). The address is the
i960's 0x802008 value (geom.md). The header's meaning and what the board does with the block are **unknown**.

### 0x2F / 0x2E: packed translation (+ byte angles)

0x2F is 0x12 with packed floats. 0x2E is the same translation, then three rotations whose angles are the low byte of
args 6, 5, 4, sign-extended and × 256 (LSHIFT 24 / ASHIFT −16, 0x20695-0x20696), applied in the order 0x16 form
(arg 6), 0x15 form (arg 5), 0x14 form (arg 4). The local point is therefore rotated about X first, then Y, then Z.
Measured use: 0x8EF40 (geom.md, frames 1700-2133). Example geom1 f1700 0x8EFD8: (0xB470, 0x4A60, 0xB953, 0x0D, 0x2F,
0xF2). The rotation order and sign are established by the SHARC program test (simtest, 200 cases). In the logs a
0x2E chain ends in 0x3A, whose result M11 does not show the rotation alone.

### 0x14 / 0x15 / 0x16, 0x12, 0x2A, 0x10, 0x05, 0x06

Formulas in the table (handlers 0x202F6, 0x20312, 0x2032E; c and s from 0x20DBE/0x20DC4, with R0 = sin and R1 = cos
after the two calls, 0x202FC-0x20301). 0x2A scales the nine rotation words, not T (0x205DD-0x205EF). In 0x33440 it is
sent with 1.0 (geom.md). Push at depth >= 7 increments the depth without moving the top (`IF GE RTS (DB)` at 0x20170,
delay slots 0x20171-0x20172). A pop after such an overflow then moves the top below the slot that was pushed, and 8
pops from depth 8 would move it under DM 0x30200. In all three logs the depth never went above 3, so this does not
happen in the measured frames.

## Commands in the table but not in geom.md's used list

0x00-0x04, 0x07, 0x09, 0x0B-0x0F, 0x11, 0x17-0x19, 0x21, 0x22, 0x24, 0x28, 0x29, 0x2C, 0x2D, 0x31-0x34, 0x39, 0x3B-0x3D,
0x42, 0x4A-0x4D (handler addresses: `python work/scratch/cop/h.py tab`). Not decoded here. 0x07 (load the 12 top
words from the FIFO, 0x20199-0x201BE) was used only as a test tool.

## Names (SHARC routines, PM addresses; not i960 functions)

| address | name | source |
|---|---|---|
| 0x20D68 | sharc_atan2 (F0 = y, F1 = x -> F0 radians) | 0x20D68-0x20DBD, all 0x0A/0x25 results |
| 0x20DC4 | sharc_sin (F0 radians) | 0x20DC4-0x20DDF, 0x1B/0x1D results |
| 0x20DBE | sharc_cos = sin(\|x\| + π/2) | 0x20DBE-0x20DC3, 0x1C/0x1E results |

No new i960 function names: the i960 users are named in geom.md / weapons.md (proj_move_steer 0x9F910 etc.).

## Open questions

- The meaning of the 0x3A header 0x05800B0B and of the 0x1400000 buffer on the board.
- Whether the real hardware SHARC gives bit-identical results. All "measured" values come from the measurement
  build's recompiled copro.
- Commands 0x00-0x04, 0x07, 0x09, ... (the list above): whether any i960 code sends them in frames not logged
  (geom.md: 402 FIFO-using functions did not run in geom1).
- Who fills the hit-volume table 0x565E30, and what the unused fourth word (vol +0xC, sent as Q6) is for.
- What the current matrix is when 0x9EA80/0x9F280 send 0x38 (the spawn-point matrix).
- Why the action-14 target halves the lower extent of the cylinder (k = 0.5) is not established. Only the code is
  known.
