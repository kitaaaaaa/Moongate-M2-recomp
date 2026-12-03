# Copro (SHARC TGP) command use by the main program

Verified by an independent check: 141 claims re-checked against copro.dis / pseudoc / xref, the geom1 log and new
runs geomv1 (obj+0x14 writers, f2699-2701) and geomv2 (0x802008 reads vs 0x3A arguments, f2700-2701) (work/scratch/geomv/).
The parser's totals (780,859 commands, 169,362 with outputs, 0 MISMATCH lines) were recounted from its output files;
an independent re-run of the parser did not finish and is not counted. Changed: upload word layout, push at depth >= 7, command count (42),
0x8E030 callers, 0x3A-result use in 0x8E030, look-at address, 0x12 camera args, dump-frame comparisons, frame ranges
(now first-last FIFO access in the geom1 log), 0x2B5A0 constants/stores, 0x9EA80 group commands, 0x3A-less
functions; interpretations ("view depth", "pitch/yaw", "world", "parts", board setup, "every 0x3A") reduced to what
the code/run shows. Rejected name: submit_part_list.

Section of the VO decompilation notes (key `geom`). Same rules as docs/notes.md: every fact has a code address or a
measured run; **unknown** where not established. SHARC addresses are PM/DM word addresses in work/copro.dis.

## Sources and method

- Run **geom1**: `M2_WW=884000-884004 M2_RW=884000-884004 tools/run2.sh geom1 3200 "2450-2600:in1=df,in2=df;2700-2710:in1=fd,in2=fd;2800-2810:in1=fe,in2=fe"`
  (attract, coin 1600, start 1700, fight from 2398). Board 0 log: 4,255,237 FIFO writes, 458,931 FIFO reads.
- Run **geom2**: same script, `M2_DUMPAT=2700` (work RAM snapshot used for the camera check; it holds the values from before frame 2700's
  writes, see geomv1 under Robot parts).
- Runs **geomv1** (`M2_WW=503ae4-503aef,5040e4-5040ef M2_DBGF=2699-2701`) and **geomv2** (`M2_WW=884000-884003,
  801008-80100b M2_RW=802008-80200b M2_DBGF=2700-2701`), same script (verifier).
- work/scratch/geom/parse.py / parse2.py: feed the logged FIFO writes through tools/sharcsim.py running the VO copro
  program (ROM 0x16B58C, 3679 words, see Upload) with the copro data ROM work/copro_data.bin. A word written while
  the SHARC waits in its main loop (0x20126..0x2012B) is a command; the following words up to the next return to the
  loop are its arguments. Each command's simulated outputs are compared with the values the i960 read.
  Coverage: every word from the upload to frame 1670 (state carried), plus windows started at a frame's first
  command 8 with the persistent state re-sent (commands 0x44 and 0x40, below): frames 1400-1404, 1650-1653,
  1700-1703, 1800-1803, 2000-2003, 2134-2140, 2200-2203, 2278-2281, 2290-2293, 2350-2353, 2396-2420, 2500-2503,
  2700-2715, 2800-2812, 2900-2903, 3100-3104.
  **780,859 commands parsed, 169,362 of them with outputs; simulated outputs equal the logged reads for all of them
  (0 mismatches).** Results: work/scratch/geom/agg.txt (per function / per command), geom1_cmds_snap.txt, win_*.txt.
- Frames 1671-2277 and 2421-3200 outside the windows were not parsed; commands used only there are **unknown**.
- Static: 16,129 instructions reference 0x884000 (13,630 stores, 2,495 loads) in 491 functions (tools/xref.py,
  work/scratch/geom/xref_884000.txt); only 89 of them ran in geom1. The others' commands are **not measured**.

## Protocol

- **Upload** (0x28EF0, run once at frame 13-14): writes 0x980000, 0x980020 and 0x8C0000.. (0x28F78-0x28FE8; what
  these registers do is **unknown**), then writes 0x2B1E u16 words from ROM 0x16B58C to 0x884000 (loop
  0x28FEC-0x29004), then the word 8 (0x29014). The **first** 0x2B1D words form the 3679 48-bit SHARC program words
  of work/copro.dis (sharcdis.load(prog.bin, 0x16B58C, 3679) starts at word 0: PM 0x20005 = JUMP 0x20080 = words
  15-17 = 0x80, 0x402, 0x63E, as logged at f13; PM 0x20E5E = RTS = words 0x2B1A-0x2B1C); the last (0x2B1E-th) word
  is 0. geom1 log: 11038 writes from 0x29000, then "copro: boot after 11038 program words", then 8 from 0x29014.
- **SHARC start-up** (0x20080-0x20124): handler table DM 0x30000 (78 entries, 0x20097-0x200E6), constant tables
  DM 0x30300.., 0x3030C.., 0x30141-0x30147, 0x30160-0x30166; matrix stack depth DM 0x30100 = 0, top pointer
  DM 0x30101 = 0x30200; then it discards FIFO words until one with low byte 8 (0x2011E-0x20123), calls 0x201BF and
  enters the main loop.
- **Main loop** (0x20125-0x2012E): `cmd = FIFO; call DM[0x30000 + cmd]`. The command word is used unmasked
  (0x2012B-0x2012E). The measured command words are plain numbers 0x05..0x49.
- Input FIFO = SHARC DM 0x400000 (I0), output FIFO = DM 0xC00000 (I1); the i960 writes the command and its arguments
  to 0x884000 and reads the results from 0x884000 (e.g. 0x242A0-0x242B8).
- **Matrix stack**: 12 words at the top pointer: M0..M8 = three rows (row0 = M0..M2, row1 = M3..M5, row2 = M6..M8),
  M9..M11 = translation T. Depth limit 7: at depth >= 7 push skips the copy and the top move (`IF GE RTS (DB)`
  0x20170), but its two delay-slot instructions 0x20171-0x20172 still run, so the depth count DM 0x30100 is still
  incremented.
- **Angles**: 16-bit, the low 16 bits of the word sign-extended, × 0x38C9116D (= π/32768) (e.g. 0x202F6-0x202FD).
  Angle results are FIX(radians × 0x4622F83D (= 32768/π)) (0x20216-0x20219).
- **Packed floats** (cmds 0x2E, 0x2F, 0x38, 0x42): the low 16 bits are sign:1, exponent:5 (bias 15), mantissa:10,
  converted with the masks DM 0x30141-0x30145 (0x2066F-0x20678). Measured: 0x2FF9, 0x494D, 0xB20C → (0.12457,
  10.60156, −0.18896) (sim: 8, 0x10, 0x2F, then 0x20), equal to that formula.
- **Per frame**: 0x19090 (mode4_game) writes 8 (reset stack, 0x190A0) and 0x10 (identity, 0x190B0) once per frame
  in geom1 frames 1626-2137 and 2278-3199 (1434 each; none in 2138-2277); 0x2CA60 does the same at 0x2CA6C/0x2CA78
  once per frame in frames 937-1606 (670 each).

## Commands used (all 42 command numbers measured)

Handler = DM[0x30000 + cmd]. Args in FIFO order. "rows" = rows of the top matrix; T = translation M9..M11.

| cmd | handler | args | result / effect | measured check |
|---|---|---|---|---|
| 0x05 | 0x2016D | — | push: depth+1, copy top 12 words to the next slot, top += 12 (at depth >= 7 only depth+1) | |
| 0x06 | 0x2018F | — | pop: if depth != 0: depth−1, top −= 12 | |
| 0x08 | 0x201BF | — | depth = 0, top = 0x30200 | |
| 0x0A (10) | 0x20211 | a, b | FIX(atan2(b, a)·32768/π) (routine 0x20D68) | (0, −0.83125) → 0xFFFFC000 (geom1 f2700, 0x26E40) |
| 0x10 | 0x2028E | — | top = identity, T = 0 | |
| 0x12 | 0x202C5 | x, y, z | T += x·row0 + y·row1 + z·row2 (translate in the matrix's own axes) | |
| 0x13 | 0x202DC | sx, sy, sz | row0 ×= sx, row1 ×= sy, row2 ×= sz | |
| 0x14 | 0x202F6 | angle | row1' = c·row1 − s·row2, row2' = s·row1 + c·row2 (c, s of angle; sin 0x20DC4, cos 0x20DBE) | sim, angle 0x4000: point (0,1,0) → (0, 0, −1) |
| 0x15 | 0x20312 | angle | row0' = c·row0 + s·row2, row2' = c·row2 − s·row0 | sim, 0x4000: (1,0,0) → (0, 0, 1) |
| 0x16 | 0x2032E | angle | row0' = c·row0 − s·row1, row1' = s·row0 + c·row1 | sim, 0x4000: (1,0,0) → (0, −1, 0) |
| 0x1A | 0x2039B | x, y, z | 3 words: T + x·row0 + y·row1 + z·row2 (point through the top matrix) | |
| 0x1B | 0x203B6 | angle | sin(angle) | 0x8000 → 0x38C92EEE (f936, 0xDF394) |
| 0x1C | 0x203C2 | angle | cos(angle) | 0x8000 → −1.0 (f936, 0xDF3FC) |
| 0x1D (29) | 0x203CE | angle, s | s·sin(angle) | (0x600, 26.0) → 3.8151 (f936, 0xDF438) |
| 0x1E (30) | 0x203DC | angle, s | s·cos(angle) | (0x600, 26.0) → 25.7186 (f936, 0xDF354) |
| 0x1F (31) | 0x203EA | x1, x2, y1, y2, z1, z2 | sqrt((x1−x2)² + (y1−y2)² + (z1−z2)²) (RSQRTS + 3 Newton steps) | (0,0,0,0,−80,80) → 160.0 (f936, 0x2E674) |
| 0x20 | 0x2040A | — | 3 words: T | |
| 0x23 | 0x2046B | x, y, z | with h = √(x²+z²), L = √(x²+y²+z²): rotate rows 1/2 as cmd 0x14 with c = h/L, s = −y/L, then rows 0/2 as cmd 0x15 with c = z/h, s = x/h | camera, below |
| 0x25 | 0x2050A | x, y, z | 2 angles: atan2(y, √(x²+z²)), atan2(−x, z) | (212.23, 6.17, −201.90) → 0xDB, 0xFFFFA105 (f1400, 0x9F96C) |
| 0x26 | 0x20532 | P0..P4 | stored in DM 0x3013C-0x30140 | |
| 0x27 | 0x20543 | x, y, z | dx = P0 − x, dz = P2 − z, d = √(dx²+dz²); d > P3 → (0, 0, 0); else (dx/d, dz/d, 1). y unused | |
| 0x2A | 0x205DA | s | rows ×= s (all 9) | |
| 0x2B | 0x205F0 | — | 1 word: the constant 1 | |
| 0x2E | 0x20661 | 3 packed, 3 angle bytes | cmd 0x12 with the packed floats, then cmd 0x16, 0x15, 0x14 forms with angles (byte << 8) of args 6, 5, 4 | |
| 0x2F | 0x206E1 | 3 packed | cmd 0x12 with packed floats | |
| 0x30 | 0x20711 | x, y, z, angle, s | cmd 0x12 (x,y,z); rows = identity; cmd 0x16 form with angle; rows ×= s | |
| 0x35 | 0x208F2 | a, x, c, z, d, e | (a·x + c·z + d) / e | (−649.95, 27.99, 203.48, −90.80, 24510.0, −1469.80) → 8.27117 (f937, 0x6F9C8) |
| 0x36 | 0x20909 | x, y, z, s | cmd 0x12 (x,y,z); rows = s·identity | |
| 0x37 | 0x20940 | x, y, z | rows = identity, T = (x, y, z) | |
| 0x38 | 0x20956 | 3 packed | 3 words: packed point through the top matrix (as 0x1A) | |
| 0x3A | 0x209AC | addr | writes 0x05800B0B then the 12 matrix words to SHARC 0x1400000 + addr/4 (13 words = 0x34 bytes); returns M11 (T z) | |
| 0x3E | 0x20AC1 | x1, x2, z1, z2 | √((x1−x2)² + (z1−z2)²) | (−37.40, 217.12, 37.23, −210.60) → 355.25 (f1400, 0x771D0) |
| 0x3F | 0x20ADD | int a, int b, c, d | a/b·c + d (a, b converted from integers) | (7, 48, 3.5, 9.0) → 9.5104 (f1400, 0x9FBE4) |
| 0x40 | 0x20AF2 | n | DM 0x30148 = 0x1C00000 + (n << 16) (window into the copro data ROM, sim mapping 0x1C00000) | |
| 0x41 | 0x20AF9 | a | byte a of that window: (word[a/4] >> 8·(a&3)) & 0xFF | n = 5, a = 0x1B100 → 0x19 = copro_data.bin byte (f936, 0x702A0) |
| 0x43 | 0x20B89 | x, y, z | 3 words: x·row0 + y·row1 + z·row2 (no T) | |
| 0x44 | 0x20BA1 | — | DM 0x3015C-0x3015F = 2.0, 1/3, 0.5, 3.0 (0.5 and 3.0 are the Newton constants of cmds 0x47/0x49) | sent once, f301 (0xBE2B8) |
| 0x45 | 0x20BAB | a, b, s | (s·sin a, s·cos a·cos b, −s·cos a·sin b) | (0xDB, 0xA105, 9.4375) → (0.1981, −6.5033, 6.8362) (f1400, 0x9FA80) |
| 0x46 | 0x20BCE | Q0..Q6 | DM 0x30150.. = Q0, Q1, Q2, Q3, −Q4, Q5, Q6 (0x20BDD negates the fifth) | |
| 0x47 | 0x20BE5 | x, z, r, y | d = √((x−Q0)² + (z−Q2)²); 0 if d < r + Q5 and −Q4 ≤ Q1 − y ≤ Q3, else 1 | |
| 0x48 | 0x20C0E | S0..S4 | DM 0x30157-0x3015B | |
| 0x49 | 0x20C1F | x, y, z, r | 0 if √((x−S0)² + (y−S1)² + (z−S2)²) < S3 + r, else 1 | |

Commands present in the SHARC table but not seen in the parsed frames: 0x00-0x04, 0x07, 0x09, 0x0B-0x0F, 0x11,
0x17-0x19, 0x21, 0x22, 0x24, 0x28, 0x29, 0x2C, 0x2D, 0x31-0x34, 0x39, 0x3B, 0x3C, 0x3D, 0x42, 0x4A-0x4D (handler
addresses in 0x20099-0x200E6). Their use by the i960 is **unknown**.

## How the i960 uses them

### Matrix submission (the 0x3A pattern)

- The 0x3A argument is the word read from **0x802008** and right after the 0x3A the code stores that value + 0x34 to
  **0x801008** (code: 0x8E168-0x8E180, 0x8F034-0x8F04C). Measured (geomv2, f2700-2701): all 201 0x3A arguments equal
  the preceding 0x802008 read; 201 of the 203 0x801008 writes equal that read + 0x34. 0x34 bytes = the 13 words
  the SHARC writes (0x209B3-0x209CF); whether every 0x3A user does this outside those frames is **not checked**.
  239 functions read 0x802008 (591 instructions, tools/xref.py). The 0x3A result (M11) is read; in 0x8E030 it is not
  used (g4 loaded at 0x8E188, next written at 0x8E0A8 of the following entry).
- Then the code writes 0x800010 (0x101 in 0x8E030) and three or four words to 0x804000..0x80400C (0x8E194-0x8E1C8;
  the three words come from the caller's 12-byte part entry, +0xC = 0), then pops (6). What these addresses are on
  the board is **unknown** from this work.
- The 0x3A addresses alternate between two areas 0x10000 apart, frame by frame (0xC86B8: 0x5FC at f2700/2702,
  0x105FC at f2701/2703). About 100 matrices are submitted per fight frame (99/102/99 in f2700-2702).
- Measured: the first 0x3A at 0x34DB8 in f2700 returned M11 = 77.27; eye z (183.42) and obj0+0x10 (260.58) differ
  by 77.16. Whether M11 is a view depth is **unknown** (not traced).

### Camera (view matrix)

| function | frames | sequence (measured) |
|---|---|---|
| 0xDE1A0 camera_update (fight) | 2278-3199 | 0x16 (s16 0x504BAC) → **0x23 (0x504BC0.. − eye)** → **0x12 (−eye x, s32 0x504BA4 − eye y, −eye z)** at 0xDED2C/0xDED6C/0xDEDA8 (r7 = 0x504B90, eye = r7+8); plus 0x1A/0x1B/0x1C/0x1D/0x1E/0x1F/0x0A (agg.txt) |
| 0xCBA10 | 1628-2133 (before the fight, state 10 at 2398) | 0x1B/0x1C, 0x10, 0x13 (0.85, 0.85, 1.0), 0x23, 0x12, then 0x0A/0x1F (win_1700, f1700) |
| 0x2CA60 | 937-1606 | 0x08, 0x10, 0x1D/0x1E (angle, 30.0), 0x0A, then **0x14 (s16 0x51AAD4 = the 0x0A result of 0x2E240), 0x15 (−s16 0x51AAD0), 0x12** (0x2E28C, 0x2E2A4, 0x2E518) |
| 0xDF2B0, 0x2E5D0 | 0xDF2B0: 936 and 2277; 0x2E5D0: 936 | same kinds of sequence once per frame |

Check (geom1 f2700 log, geom2 dump M2_DUMPAT=2700): eye 0x504B98 = (0.0074, 29.4453, 183.4241); 0x504BC0 (the
point 0xDE1A0 reads, r7+0x30) = (0, 18.0, 260.5798) (0x504BB4 holds the same value); 0x504BA4 = 0. 0x23 args =
(−0.0074, −11.4453, 77.1557) = 0x504BC0.. − eye; 0x12 args = (−0.0074, −29.4453, −183.4241) = −eye (since 0x504BA4
= 0). Note: the M2_DUMPAT=2700 dump holds the values from before frame 2700's writes (geomv1: obj+0x14.. in the dump
equal the f2699 writes).

### Robot parts (0x33440 and the part-list functions)

- **0x8E030** (one call site: 0x3521C in 0x33440; the other "callers" in funcs_raw.tsv, 0x335D0/0x33750/0x337F0/
  0x33A70/0x33C00, are overlapping entries inside 0x33440's body): g0 → {+0 table pointer, +4 s16 count, +6 s16 n},
  g2 = row index (if g2 >= count then g2 = count−1, 0x8E03C); row g2 = table + g2·n·12 (0x8E044-0x8E074); loop
  count |n| (0x8E07C-0x8E080); g1 → list of 12-byte entries (an entry is skipped when its word 0 is 0, 0x8E0AC).
  Whether the entries are body parts is **unknown** ("part" below = one entry). Row entry (12 bytes):
  +0 s16 → cmd 0x14, +2 → 0x15, +4 → 0x16, +6/+8/+10 packed → 0x2F. What the rows are (the notes' animation
  pointers or not) is **not yet traced**.
  Per part: 05, 0x2F, 0x16, 0x15, 0x14, 0x3A, writes to 0x804000.. , 06 (0x8E0B0-0x8E1D0).
  0x8E200, 0x8E970, 0x8EBF0 send the same commands (counts in agg.txt); 0x8EF40 uses 0x2E instead (frames
  1700-2133). Their differences are **not yet read**.
- **0x33440** itself (per robot per frame): 0x1F (horizontal distance, obj+0x7C) and 0x0A (angle, obj+0x84) as in
  notes.md; then 05, 0x12 (obj+0x8, +0xC, +0x10), 0x2A (1.0), 0x15 (yaw) and part chains (0x2F/0x16/0x15/0x14) with
  0x3A (0x34DB8, 0x353F8). After 0x10 (identity, 0x35474) it rebuilds the same chains without the camera and reads
  **T with 0x20**, stored in the object: 0x355AC → obj+0x14..+0x1C, 0x357E8 → obj+0x158..+0x160,
  0x358E4 → obj+0x164..+0x16C, 0x35AC0 → obj+0x20..+0x28, and obj+0x54 = (obj+0x24) − (obj+0xC) + 3.0 (0x35AF0-
  0x35B1C). Measured f2700 (geom1), second robot processed: 0x20 at 0x355AC → (99.75, 12.875, 87.997); obj1+0x8/+0x10
  in the geom2 dump (f2699 values) = (99.04, 87.68). geomv1 (f2699-2701): 0x355C0/0x355CC/0x355DC are the only
  writers of obj0/obj1 +0x14..+0x1C. So obj+0x14 (the "position" of notes.md) and obj+0x20 (the "second point") are
  copro 0x20 results of matrices built after the identity at 0x35474; what they represent is **unknown**.
- The 0x2F of the player's chain at f2700 (0x35524-0x35534) was (0x2FF9, 0x494D, 0xB20C) = (0.1246, 10.60, −0.189);
  the f2700 0x20 at 0x355AC returned (0.1246, 10.6016, 260.39). The geom2 dump (f2699 values) has obj0+0x14 =
  (0.1246, 10.5625, 260.39) and obj0+0x8.. = (0, −0, 260.58).

### Floor (stage height map)

- **0x70538 (g0 = n)**: entry n of the 24-byte table 0x6F790: +0x14 → cmd 0x40 (0x70560/0x70578), +0 →
  0x51BB24, +4 → 0x51BB28, +0xC → 0x51BB20. Measured: 0x40 arg 5 at f935, arg 8 at f2276 (table: n = 3 → 5,
  n = 7 → 8). What n selects is **unknown** here.
- **0x70230 floor_height(x, z)**: cx = (int)(x + 512.0) >> 1, cz = (int)(z + 512.0) >> 1 (the constant is the double
  0x40800000_00000000 = 512.0 added with addrl at 0x70244; corrected 2026-12-03, was "4.0"); if either is outside 0..511
  returns 99999.0 (0x47C34F80); else 0x41 with (cz << 9) + cx → byte p; record R = *(0x51BB24) + 20·p; returns cmd
  0x35 (R+4, x, R+0xC, z, R+0x10, −R+8) = −(R4·x + R12·z + R16)/R8 (0x7028C-0x70314). So each 2×2 cell has a plane
  index byte in the copro data ROM, and the plane equation R4·x + R8·y + R12·z + R16 = 0 is solved for y.
- **0x6F910**: same, and also returns the record's s16 at +0 and +2 through g2, g3 (0x6F9B4, 0x6F9C0); their
  meaning **unknown**. 0x6FA10 and 0x70320 floor_query use the same 0x41/0x35 pair (agg.txt).

### Proximity / collision tests

| function | commands | what the code does (source) |
|---|---|---|
| 0x33440 robot_move | 0x1F, 0x0A | distance / angle to the opponent (notes.md) |
| 0x25C50 robot_controls_player | 0x1F, 0x0A | stick heading (notes.md); 0x1F with one non-zero pair is used as \|a\| (f2700, 0x26940: (−0.83,0,0,0,0,0) → 0.83) |
| 0xDF5D0 robot_clear_vel | 0x26, 0x27 | (only when obj0+0x30 == 4 or obj1+0x30 == 1, 0xDF5E8-0xDF5FC; other path 0xDFAC8 **not yet read**) if obj1 machine id (0x504134) is 9 / 8: 0x26 = (obj1 +0x8, +0xC, +0x10, 70.0 / 30.0, 0), 0x27 = obj0 +0x8..+0x10; if the returned flag is set, obj0 vx/vz (0x503C98/0x503C9C) = −2·(dx/d), −2·(dz/d), i.e. 2.0 away from obj1 (0xDF62C-0xDF808). If obj0's id (0x503B34) is 9 the roles of the objects in 0x26/0x27 are swapped (0xDF808-, rest **not yet read**). Measured radius 10.4 at f1400 (a branch **not yet read**) |
| 0xBEE20 | 0x46, 0x47, 0x1F | loops over 16-byte entries at 0x565E30 / 0x562CB0 / 0x565ED0; cylinder test 0x47 and distance 0x1F; on success calls 0xBED20 (0xBF394). What the entries are is **unknown** |
| 0xBE510 | 0x48, 0x49 | sphere test (sets S with 0x48, tests with 0x49); called by 0xBEE20 |
| 0x71CB0 | 0x1F, 0x0A, 0x1A, 0x37, 0x3A | robot-to-robot distance and angle, transforms the points (0, 30, 0), (−30, −30, 0), (30, −30, 0), (0, 28, 0), (−28, −28, 0), (28, −28, 0) with 0x1A (0x722A8-0x7244C, f2700), submits with 0x3A; purpose **unknown** |

### Other measured users (purpose of the function **unknown** unless noted)

| function | commands (count in parsed frames) | frames |
|---|---|---|
| 0x24280 (called by 0x28000 CPU handler, 0x27FE0, 0x771C0) | 0x0A (obj+0x7C, obj+0xC − opp+0xC); 0x1D/0x1E (obj+0x184, 160.0) → obj+0x88.. = (obj+0x8 − 160·sin, obj+0xC + 8.0, obj+0x10 + 160·cos) (0x24304-0x243B0, 0x244B0-0x24544) | 937-1606, 2278-3199 |
| 0x24590 | 0x0A, 0x1D, 0x1E (160.0) | 2398-3199 |
| 0x24970 | 05/06, 0x10, 0x12, 0x13, 0x1F, 0x3A; matrices built from identity, not the camera: 0x12 (−0.053, 0.28, 1.0), 0x13 (0.00167, 0.00167, 1), 0x13 (116, 9, 1) etc. (f2700) | 2278-3199 |
| 0x2B5A0 (g0, g1) | 05, 0x10, 0x14 g0, 0x15 g1, 0x1A (−0.707, −0.707, 0.707) (0xBF34FDF4/0x3F34FDF4, 0x2B600-0x2B618), 06; writes 0xA0A to 0x8000A0, then results 1-2 to 0x804000/0x804004 (stl 0x2B668) and result 3 to 0x804000 (st 0x2B66C) | 936-1606, 2277-3199 |
| 0xC69A0 | 0x1B, 0x1C, 0x43 | 937-1606, 2278-3199 |
| 0x76DE0, 0x771C0, 0x77730, 0x780A0, 0x784E0, 0x78D50, 0x79A00, 0x7E8F0, 0x7EFC0, 0x7F640, 0x80100, 0x80B70, 0x81400, 0x84F60, 0x74200 | 0x0A, 0x1D, 0x1E, 0x3E (no matrix commands) | see agg.txt |
| 0x9F910 | 0x25, 0x3F, 0x45 | 1007-2859 (with gaps) |
| 0x9EA80 / 0x9EC80 / 0x9F280 | 0x1F, 0x25, 0x38 / 0x1F, 0x38 / 0x1D, 0x1E, 0x1F, 0x38 (parsed frames) | 1218-2829 / 1006-1589 / 1115 |
| 0xC6160 | 0x2B only (parsed frames) | 1007-2893 (with gaps) |
| 0x1F080, 0x417F0, 0x41A40, 0x69670, 0x6C000, 0x9BF50, 0x9C6D0, 0x9CC80, 0x9DD00, 0xA0090, 0xA06B0, 0xAF8F0, 0xB0130, 0xC0760, 0xC33B0, 0xC34B0, 0xC3B00, 0xC3E20, 0xC3F20, 0xC4370, 0xC4590, 0xC4C40, 0xC5570, 0xC7AE0, 0xC7C80, 0xC8660, 0xC8BA0, 0xCA780, 0xCBCB0, 0xCC270, 0xCCEE0, 0xCD0A0, 0xCD260, 0xCD8D0, 0xCE1E0 | matrix commands (05/06/10/12/13/14/15/16/2A/2F/30/36/37, some also 0x1A/0x1B/0x1C/0x1D/0x1E/0x20) ending in 0x3A, except 0xCC270, 0xCCEE0, 0xCD0A0, 0xCD260, which sent no 0x3A in the parsed frames | see agg.txt |
| 0x18600 main | 0x08 once (f364, 0x186E0) | |
| 0xBE1D8 | 0x44 once (f301, 0xBE2B8) | |

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x28EF0 | copro_upload | writes 0x980000/0x8C0000.. (meaning **unknown**), the SHARC program (ROM 0x16B58C, 0x2B1E u16) to the FIFO, then 8 | 0x28F78-0x29014; geom1 f13-14 |
| 0x70538 | floor_map_select | n → cmd 0x40 data-ROM window and plane table 0x51BB24/28/20 from table 0x6F790 | 0x70538-0x70588 |
| 0x6F910 | floor_height_rec | floor_height plus the plane record's two s16 (+0, +2) to *g2, *g3 | 0x6F96C-0x6FA04 |

## Open questions

- What the board does with the 0x3A matrix block (SHARC 0x1400000 + addr/4, header 0x05800B0B) and with the i960
  writes to 0x800010, 0x804000..0x80400C, 0x8000A0 and the pointers 0x802008/0x801008.
- Commands of the 402 FIFO-using functions that did not run in geom1, and of the frames not parsed.
- What the 0x20 results stored at obj+0x14, +0x20, +0x158, +0x164 represent.
- Meaning of the floor table index n (0x70538) and of the plane record's +0/+2 halfwords.
- What the entries at 0x565E30 / 0x562CB0 tested by 0xBEE20 are, and what 0xBED20 does on a hit.
- Purpose of 0x24280/0x24590 (points 160 units along the yaw), 0x24970 (identity-based matrices), 0x2B5A0 (rotated
  fixed vector to 0x804000), and the 0x0A/0x1D/0x1E/0x3E users 0x74200..0x84F60.
