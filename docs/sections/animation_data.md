Verified by an independent check: 64 claims re-checked (ROM layout/model2.c lines, data.bin rebuild + chk.py, record
format and both draw functions 0x8E970/0x8EBF0 and their calls in 0x33440, handlers 0/15/16/17/22/23/24/25/31/32/33/34/21/36
slot offsets and counting rules, slot table regenerated (table.py, table2.py, pred.py, shotrec.py identical), negative-P
and N=6 records, Temjin shot routines 0x4B3B0/0x4B7F0/0x4C230 and tables, Apharmd/Raiden/Belgdor checks, machine-section
cross-refs spot-checked, all measured Temjin rows re-run as animv1a/b, animv2a/b, animv3a/b); changed: model2.c line
numbers (669/670 → 672/673), 0x51AB0C part counts (Viper2 15/16, id9 15/16/17), the obj+0x78 sub-block (a pointer,
same for both calls; the "+0x174" offset was wrong), draw conditions g5/g6, dash phase-3 → action 35 and +0x174 resets,
action 21 parity (incremented value even), action 32 / landing drawn-index details, action 27 → unknown, right-shot
+0x17C = 2, action-1 fire-flag condition, added verifier runs; name anim_draw_parts_root ("root") marked unsupported.

# Animation data (records in the 0x2xxxxxx data ROM) and the move durations they set

Section of the VO decompilation notes (key `anim`). Same rules as docs/notes.md: every fact has a code address or a
measured run; anything not established is **unknown**. Scripts and outputs: work/scratch/anim/ (mkdata.py builds the
data-region image, table.py / pred.py / shotrec.py produce the tables below, seq.py / seq2.py summarise the runs).

## Sources

| run | script (tools/run2.sh, Temjin vs the stage-1 CPU) | logging | result |
|---|---|---|---|
| anim1, anim2 | work/scratch/anim/run.sh: `2450-2500:in1=df,in2=df` (walk fwd), `2600-2605:in1=dd,in2=dd` (dash fwd), `2800-2802:in1=7f,in2=bf` (jump) | `M2_RW=2000000-3000000`, `M2_WW=51ab08-51ab14` + obj +0x172/+0x17A/+0x17E, f2440-2950 | identical up to f2688; the forward dash was cut by action 32 at f2689 (anim1) / f2691 (anim2) **(runs disagreed on that frame)**; everything else agrees |
| anim3, anim4 | work/scratch/anim/run2.sh: `2450-2455:in1=ed,in2=ed` (dash back), `2650-2651:in1=fe,in2=fe` (both shots), `2800-2801:in1=fe`, `2950-2951:in2=fe` | same, obj +0x170..+0x17F, f2440-3050 | identical (seq2.py output diff empty); the two late single shots did not fire (no +0x170 change), not used |
| anim5, anim6 | work/scratch/anim/run3.sh: `2450-2455:in1=fe` (left shot), `2600-2605:in2=fe` (right shot) | same, f2440-2800 | identical |

The per-frame values quoted below are the player's (first robot processed in the frame): the 0x51AB08..0x51AB12 writes
made before the first read by 0x8E988 of that frame (seq.py), and the obj fields at the end of the frame.

## Where 0x2xxxxxx comes from

- mbuild/src/board/model2.c `load_roms` (line 45, commented "MAME ROM_START( vonu )"): `m2.data` = 32 MB
  (line 50); `load32_word(m2.data + 0, "mpr-18648.11", "mpr-18649.12", 0x400000)` (line 51) and
  `load32_word(m2.data + 0x800000, "mpr-18650.9", "mpr-18651.10", 0x400000)` (line 52). `load32_word` (lines 34-43)
  interleaves 16-bit halves: 32-bit word k = bytes 2k..2k+1 of the first file, then bytes 2k..2k+1 of the second.
  m2.data + 0x1000000.. stays zero.
- `map_direct(0x2000000, 0x2000000, m2.data, 0x2000000, 0)` (line 669): CPU address 0x2000000 + o reads m2.data[o]
  (read-only). Line 670 also maps 0x6000000.. to m2.data + 0x1000000 (the zero half).
- So a record address A in 0x2000000..0x27FFFFF lives in mpr-18648.11 / mpr-18649.12 (word (A − 0x2000000)/4,
  low half / high half), 0x2800000..0x2FFFFFF in mpr-18650.9 / mpr-18651.10.
- main.c has no dump of this region (M2_DUMP / M2_DUMPAT write work RAM, tile, char and palette only, lines 53-110),
  so work/scratch/anim/mkdata.py rebuilds it with the same interleave from J:\gunblade-tps\roms\vonu into
  work/scratch/anim/data.bin (0x2000000..0x2FFFFFF). Check: the same interleave of epr-18828b.15/16 reproduces
  work/prog.bin 0..0xFFFFF exactly; and every read of 0x2000000..0x2FFFFFF logged in anim1 (440,458 reads) and anim2
  (440,081) equals data.bin at that address (work/scratch/anim/chk.py, 0 mismatches).
- The parameter blocks' pointers +0x70..+0x3A4 (all ten machines) reference 1,010 distinct records between
  0x2003140 and 0x2AAB958. The pointer table does not stop at +0x330: +0x334..+0x3A4 are pointers of the same kind
  (readers below); +0x3A8 is the first code pointer (right-shot routine).

## Record format

Read by 0x8E970 (g0 = record, g4 = frame) and 0x8EBF0 (same), and by every action handler for the length:

| offset | type | meaning | code |
|---|---|---|---|
| +0 | u32 | pointer to the frame data | 0x8E9A4 / 0x8EC24 |
| +4 | s16 | **N = number of frames**. The drawn frame index is clamped: if index ≥ N it becomes N − 1 (no clamp for negative indexes) | 0x8E988-0x8E998 / 0x8EC08-0x8EC18 |
| +6 | s16 | **P = parts per frame** (signed). The loop runs \|P\| parts (0x8E9C4-0x8E9DC, 0x8EC44-0x8EC5C; \|P\| also stored at g2+0x250 / g2+0x24C); the row address is data + P·index·12 with P signed (0x8E99C-0x8E9C8), so a negative P walks the data backwards | |

Frame `index` = data + P·index·12; part j of that frame = 12 bytes at +12·j:

| part offset | type | use (0x8E970 loop 0x8EA38-0x8EB78, per drawn part) |
|---|---|---|
| +0 | s16 angle | copro cmd 0x14 (rotation, docs/sections/geom.md) |
| +2 | s16 angle | cmd 0x15 |
| +4 | s16 angle | cmd 0x16 |
| +6, +8, +10 | 3 packed floats (u16, low 16 bits) | cmd 0x2F (translate by the packed floats, geom.md "Packed floats") |

Command order per part: 0x05 (push), 0x2F, 0x16, 0x15, 0x14, 0x3A (matrix upload, address from 0x802008), writes to
0x804000-0x80400C, 0x06 (pop) (0x8EA38-0x8EB78). What the parts are (body parts or not) is **unknown** (geom.md has
the same reservation for 0x8E030).

Layout in the ROM (work/scratch/anim/table.py check): 1,001 of the 1,010 records sit directly after their data
(record address = data + N·P·12). The 8 slot records with negative P (slots +0xA0/+0xA4 and +0xB0/+0xB4 of every machine except Fei-Yen and
Bal-Bas-Bow) point at the **last row of another record's
data with the same \|P\|**, i.e. they play that record backwards. One record (+0x2DC of Belgdor, Raiden, Dorkas, id8:
0x258EC0C) has N = 6 although 12 frames of data precede it.

### Two records per pose: slot pairs and 0x51AB08 / 0x51AB0C

The parameter block holds the records in pairs: the **even** slot (+0x70, +0x78, ...) and the **odd** slot
(+0x74, +0x7C, ...). The action handlers store the odd record in **0x51AB08** (frame index 0x51AB10) and the even
record in **0x51AB0C** (frame index 0x51AB12) (e.g. 0x30674-0x306B8). 0x33440 then draws both:

| global | drawn by | part list | parts (P) per machine | code |
|---|---|---|---|---|
| 0x51AB08 / index 0x51AB10 | 0x8E970 | g1 = *(obj+0x70 + 0x10) (obj+0x70 = param block, + 0x38 for colour side 1, notes.md) | 8 (Bal-Bas-Bow 9) | 0x34A40-0x34AE8 |
| 0x51AB0C / index 0x51AB12 | 0x8EBF0 | g1 = *(obj+0x70 + 0x8) | Temjin 15, Viper2 16, Belgdor/Raiden 17, Dorkas 17 or 13 depending on the record, Fei-Yen 14, Apharmd 15, Bal-Bas-Bow 12, id8 17, id9 15/16 | 0x34BC0-0x34C68 |

Differences of 0x8EBF0: before the loop it sends part 0 **inverted** (cmd 0x14, 0x15, 0x16 with the negated angles,
then 0x2F with the sign bits flipped, xor 0x8000; 0x8EC64-0x8ED08), copies part 0 to 0x562480 (0x8ED1C-0x8ED34)
and draws parts 1..|P|−1 only. Both functions copy each part's 12 bytes to the object's sub-block g2 = obj+0x78
(+0 / +0x174 + 12·j), and a part whose list entry has word 0 = 0 and word 1 ≤ 5 is copied to **0x562430 + 12·word1**
instead (0x8EB94-0x8EBB8, 0x8EEE4-0x8EF08), the table that weapons.md uses for spawn points. List entry: 8 bytes
{word0, word1}; word1 = −1 → not drawn (only copied); otherwise word1 + 16·(s16 at obj+0xDA+2j resp. obj+0xB6+2j)
is a 16-byte model entry whose +0x0, +0x4 (or +0x8 when obj+0x1AA ≠ 0) and +0xC go to 0x804000/4/8; +0xC = 0 → not
drawn (0x8EA18-0x8EB78). Which of the two sets is upper or lower body is **unknown**.

**Every action handler takes the length from the odd record (0x51AB08)** (e.g. 0x30694, 0x309C4, 0x31594, 0x30B2C).
In most pairs both records have the same N; where they differ the table below shows "even/odd".

## How the handlers count (code)

obj+0x17A is the frame counter of the generic actions; per-machine shot routines use obj+0x178. "Handler frames" =
frames on which the handler runs; durations below count frames whose **end-of-frame** action is the action, as the
sections measured them.

| action (handler) | records | counting rule (code) | resulting length (N = odd record) |
|---|---|---|---|
| 0 stand (0x301B0, branch 0x304D4) | +0x70/+0x74 | if +0x17A ≥ N then +0x17A = 0; draw +0x17A; +0x17A += 1 unless obj+0x1DB or +0x1DC > 0xF9 (0x30504-0x30554) | loops with period N (anim1: index 63 at f2580, 0 at f2581) |
| 0 stand, branch on obj+0x10E ≠ 0 or obj+0x194 ≠ 0 (0x3027C-0x304C0) | +0x98/+0x9C, +0xA0/+0xA4, +0xA8/+0xAC, +0xB0/+0xB4 | index from the counter obj+0x194 (kept in −15..15, stepped according to the sign of obj+0x10E; meaning of +0x10E **unknown**) instead of +0x17A | no time limit |
| 15 walk start (0x30650) | +0x78/+0x7C + 8·obj+0x188 | if +0x17A < N − 1: draw +0x17A, +1; else action 16, +0x17A = 0, draw N − 1 (0x306B4-0x306F8) | **N − 1** frames |
| 16 walk (0x30750, branch 0x30898) | +0xB8/+0xBC + 8·obj+0x188 | if +0x17A < N: draw, +1; else +0x17A = 0, draw 0 (0x308E8-0x30924) | loop period **N + 1** (index 0 drawn twice: anim1 f2498/f2499) |
| 17 walk stop (0x30980) | +0xD8/+0xDC + 8·obj+0x188 | as 15; at the end action 0, +0x170 = 1, +0x194 = +0x178 = +0x17A = 0 (0x309E4-0x30A28) | **N − 1** |
| 22 jump crouch (0x30A60) | +0x308/+0x30C | draw +0x17A, +1; when +0x17A ≥ N: action 23 (0x30B2C-0x30B58) | **N − 1** |
| 23 rise (0x30BB0) | +0x310/+0x314 | index min(+0x17A, N − 1), +0x17A += 1; no end from the animation (0x30BF4-0x30C2C) | set by the jump physics |
| 24 fall (0x30CF0) | +0x318/+0x31C (when no air shot +0x17E 1..3 runs param+0x3D8/+0x3DC/+0x3E0) | as 23 (0x30D94-0x30DD8) | set by the landing |
| 25 landing (0x30E60) | +0x320/+0x324 when obj+0x17E = 0, else +0x328/+0x32C | draw +0x17A (held at N − 1) while +0x17A < N + 3; at +0x17A ≥ N + 3: action 0 (or 11 if a +0x13B input applies) (0x30EE4-0x30F84) | **N + 3** |
| 31 dash (0x31290, branch 0x31418) | phase obj+0x17E: 0 → +0xF8/+0xFC, 1..3 → +0x100/+0x104, 4 → +0x108/+0x10C, each + 0x20·obj+0x176 | draw +0x17A, +1; when the drawn index ≥ N − 1 (0x31594-0x315B4): phase ≤ 2 → next phase, +0x17A = 0 (or action 35 if +0x174 = 16); phase 3 → action 33 if the stick heading still matches +0x188 (0x315F0-0x31694), else phase 4; phase 4 → action 0 (0x316C4-0x316EC) | released: **N₀ + 3·N₁ + N₄ − 1**; lever held: 31 for **N₀ + 3·N₁ − 1**, then 33 |
| 32 dash end (0x31850) | +0x108/+0x10C + 0x20·obj+0x176 | as 15, end → action 0 (0x318B4-0x318FC) | measured **N** (entered after the handler, by 0x36E34) |
| 33 dash → walk (0x31970) | +0x178/+0x17C + 24·obj+0x176 | as 15, but at the end only obj+0x174 = 1 (0x31A1C-0x31A44); the switch to 16 is made the next frame by 0x37E10 (0x37B44, machine_7.md) | **N + 1** |
| 34 dash start (0x31A70) | +0x180/+0x184 + 24·obj+0x176 | as 15, end → action 31 with phase +0x17E = **1** (phase 0 skipped) (0x31B84-0x31BBC) | **N − 1** |
| 35 dash jump (0x31C20) | +0x188/+0x18C + 24·obj+0x176 | reads N at 0x31CE0/0x31D10 | not decoded |
| 9 (0x2F910) | +0x1D8/+0x1DC + 40·obj+0x174, or +0x1E0/+0x1E4 + 40·obj+0x174 + 8·obj+0x176 (0x2FA3C-0x2FAD0) | reads N at 0x2FAF4 | not decoded |
| 11 (0x2FC40) | +0x350/+0x354, +0x358/+0x35C, +0x360/+0x364 | | not decoded |
| 18 (0x32540) | +0x278/+0x27C (obj+0x17E = 0) or +0x280/+0x284, + 0x20·(obj+0x176 & 3) | end when +0x17A ≥ N (0x32630-0x3264C) | not resolved (see table) |
| 19, 20 (0x326E0, 0x32950) | +0x288/+0x28C (obj+0x174 = 0) or +0x290/+0x294, + 0x20·(obj+0x176 & 3) | 19: N compared at 0x328C0; 20: also param+0x644 (moves.md) | not resolved |
| 21 (0x32D50) | +0x2F8/+0x2FC + 8·(obj+0x176 & 1) | +0x17A += 1, and +1 more on frames where the stick code changed (+0x106 ≠ +0x108) when +0x17A is odd (0x32D98-0x32DE8); end when +0x17A ≥ N (0x32E14) → 0 or 11 | ≤ N |
| 26 (0x32F60) | +0x340/+0x344, +0x348/+0x34C | | not decoded |
| 28 (0x31090), 29 (0x311C0) | +0x318/+0x31C; 28 also +0x320/+0x324 | | |
| 36 (0x31E40) | +0x368/+0x36C + 32·obj+0x17E + 8·obj+0x176 (0x31E54-0x31E9C) | | |
| 37 (0x32010) | +0x330/+0x334 + 8·obj+0x176 | reads N at 0x3203C/0x32078 | |
| 1, 2-8, 10, 12-14 | per-machine routines (param +0x3C8, +0x3E4.. ), records from tables or immediates | see Shots | |

Per-machine routines read the same slots: +0x318/+0x31C (air-shot routines 0x4E170, 0x51B80, ... list in
work/scratch/anim/slotscan.py output), +0xBC (walk-shot routines 0x52F90, 0x534B0, 0x5A870, 0x62460, ...),
+0xF8/+0xFC (0x52070, 0x59AE0, ...).

### Measured (Temjin, anim1 = anim2 unless noted, anim3 = anim4)

| move | records (0x51AB08 / 0x51AB0C) | N | measured | rule |
|---|---|---|---|---|
| stand | 0x21A09D8 / 0x20E4668 | 64 | index 0..63 then 0 (f2517-2581) | period N ✓ |
| walk start fwd | 0x2167AB0 / 0x2079C7C (+0x7C/+0x78) | 16 | action 15 f2450-2464 (15 frames), index 0..14, f2465 draws 15 and sets 16 | N − 1 ✓ |
| walk fwd | 0x21AADC8 / 0x20F7968 (+0xBC/+0xB8) | 32 | index 0..31 f2466-2497, 0 at f2498 and f2499 | N + 1 ✓ |
| walk stop fwd | 0x21BB840 / 0x2119950 (+0xDC/+0xD8) | 16 | action 17 f2501-2515 (15), 0 at f2516 | N − 1 ✓ |
| dash back (anim3) | phase 0 0x213F5B0 / 0x202E088 (+0x11C/+0x118), 1-3 0x21393B8 / 0x2022940 (+0x124/+0x120), 4 0x2141320 / 0x2031790 (+0x12C/+0x128) | 10, 22, 24 | action 31 f2450-2548 = **99**; +0x17E = 1 at f2459, 2 at f2481, 3 at f2503, 4 at f2525; action 0 at f2549 (index 23) | 10 + 66 + 24 − 1 = 99 ✓ |
| dash fwd (anim1/2) | +0xFC, +0x104, +0x10C | 10, 22, 24 | same phase frames (1 at f2609, 2 at f2631, 3 at f2653, 4 at f2675); cut by action 32 at f2689 (anim1) / f2691 (anim2) (runs disagreed) | |
| action 32 | 0x2141C28 / 0x2032878 (+0x10C/+0x108) | 24 | f2689-2712 (anim1), f2691-2714 (anim2): 24 frames, index 0..23, then 0 | N |
| jump crouch | 0x2170238 / 0x2089AD8 (+0x30C/+0x308) | 4 | action 22 f2800-2802 (3) | N − 1 ✓ |
| rise | 0x2170540 / 0x208A080 (+0x314/+0x310) | 8 | action 23 f2803-2864, index 0..7 then held at 7 | clamp |
| fall | 0x2171158 / 0x208B718 (+0x31C/+0x318) | 8 | action 24 f2865-2923 | clamp |
| landing | 0x2171760 / 0x208C260 (+0x324/+0x320) | 16 | action 25 f2924-2942 (**19**): index 0..15, then 15 three more frames; 0 at f2943 | N + 3 ✓ |

## Frame counts of all slots, per machine

N of the odd slot (the one the code compares); "a/b" = even N / odd N where they differ; "r" = negative P (played
backwards). From work/scratch/anim/table.py (parameter blocks 0x19270[id], records in data.bin).

| slot (even/odd) | reader | 0 TEMJIN | 1 VIPER2 | 2 BELGDOR | 3 RAIDEN | 4 DORKAS | 5 FEI-YEN | 6 APHARMD | 7 BAL-BAS-BOW | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| +0x70/+0x74 | act 0 stand | 64 | 64 | 64 | 64 | 60 | 64 | 64 | 65 | 64 | 2 |
| +0x78/+0x7C | act 15 walk start, fwd | 16 | 12 | 16 | 16 | 16 | 12 | 16 | 32 | 16 | 12 |
| +0x80/+0x84 | act 15 walk start, back | 16 | 12 | 16 | 16 | 16 | 12 | 16 | 32 | 16 | 12 |
| +0x88/+0x8C | act 15 walk start, left | 16 | 12 | 16 | 16 | 16 | 12 | 16 | 32 | 16 | 12 |
| +0x90/+0x94 | act 15 walk start, right | 16 | 12 | 16 | 16 | 16 | 12 | 16 | 32 | 16 | 12 |
| +0x98/+0x9C | act 0, +0x194 branch (0x303C0) | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 |
| +0xA0/+0xA4 | act 0, +0x194 branch (0x30410) | 16 r | 16 r | 16 r | 16 r | 16 r | 16 | 16 r | 16 | 16 r | 16 r |
| +0xA8/+0xAC | act 0, +0x194 branch (0x30300/0x3039C) | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 |
| +0xB0/+0xB4 | act 0, +0x194 branch (0x30478) | 16 r | 16 r | 16 r | 16 r | 16 r | 16 | 16 r | 17 | 16 r | 16 r |
| +0xB8/+0xBC | act 16 walk, fwd | 32 | 32 | 64 | 64 | 64 | 24 | 32 | 65 | 64 | 32 |
| +0xC0/+0xC4 | act 16 walk, back | 32 | 32 | 64 | 64 | 64 | 24 | 32 | 65 | 64 | 32 |
| +0xC8/+0xCC | act 16 walk, left | 32 | 32 | 64 | 64 | 64 | 24 | 32 | 65 | 64 | 32 |
| +0xD0/+0xD4 | act 16 walk, right | 32 | 32 | 64 | 64 | 64 | 24 | 32 | 65 | 64 | 32 |
| +0xD8/+0xDC | act 17 walk stop, fwd | 16 | 12 | 17 | 17 | 17 | 12 | 16 | 33 | 17 | 12 |
| +0xE0/+0xE4 | act 17 walk stop, back | 16 | 12 | 16 | 16 | 16 | 12 | 16 | 33 | 16 | 12 |
| +0xE8/+0xEC | act 17 walk stop, left | 16 | 12 | 17 | 17 | 17 | 12 | 16 | 33 | 17 | 12 |
| +0xF0/+0xF4 | act 17 walk stop, right | 16 | 12 | 17 | 17 | 17 | 12 | 16 | 33 | 17 | 12 |
| +0xF8/+0xFC | act 31 +0x176=0: phase 0 | 10 | 10 | 14 | 14 | 14 | 10 | 10 | 26 | 14 | 10 |
| +0x100/+0x104 | act 31 +0x176=0: phases 1-3 | 22 | 22 | 8 | 8 | 8 | 22 | 22 | 5 | 8 | 22 |
| +0x108/+0x10C | act 31 +0x176=0: phase 4 / act 32 | 24 | 24 | 30/31 | 30/31 | 30/31 | 24 | 24 | 31 | 30/31 | 24 |
| +0x110/+0x114 | act 31 +0x176=0: no reader found | 12 | 12 | 13 | 13 | 13 | 12 | 13/12 | 12 | 13 | 12 |
| +0x118/+0x11C | act 31 +0x176=1: phase 0 | 10 | 10 | 14 | 14 | 14 | 10 | 10 | 26 | 14 | 10 |
| +0x120/+0x124 | act 31 +0x176=1: phases 1-3 | 22 | 22 | 8 | 8 | 8 | 22 | 22 | 5 | 8 | 22 |
| +0x128/+0x12C | act 31 +0x176=1: phase 4 / act 32 | 24 | 24 | 30 | 30 | 30 | 24 | 24 | 31 | 30 | 24 |
| +0x130/+0x134 | act 31 +0x176=1: no reader found | 12 | 12 | 13 | 13 | 13 | 12 | 12 | 12 | 13 | 12 |
| +0x138/+0x13C | act 31 +0x176=2: phase 0 | 10 | 10 | 14 | 14 | 14 | 10 | 10 | 26 | 14 | 10 |
| +0x140/+0x144 | act 31 +0x176=2: phases 1-3 | 22 | 22 | 8 | 8 | 8 | 22 | 22 | 5 | 8 | 22 |
| +0x148/+0x14C | act 31 +0x176=2: phase 4 / act 32 | 24 | 24 | 30 | 30 | 30 | 24 | 24 | 31 | 30 | 24 |
| +0x150/+0x154 | act 31 +0x176=2: no reader found | 12 | 12 | 13 | 13 | 13 | 12 | 12 | 12 | 13 | 12 |
| +0x158/+0x15C | act 31 +0x176=3: phase 0 | 10 | 10 | 14 | 14 | 14 | 10 | 10 | 26 | 14 | 10 |
| +0x160/+0x164 | act 31 +0x176=3: phases 1-3 | 22 | 22 | 8 | 8 | 8 | 22 | 22 | 5 | 8 | 22 |
| +0x168/+0x16C | act 31 +0x176=3: phase 4 / act 32 | 24 | 24 | 30 | 30 | 30 | 24 | 24 | 31 | 30 | 24 |
| +0x170/+0x174 | act 31 +0x176=3: no reader found | 12 | 12 | 13 | 13 | 13 | 12 | 12 | 12 | 13 | 12 |
| +0x178/+0x17C | +0x176=0: act 33 | 24 | 24 | 13/33 | 13/33 | 13/33 | 24 | 24 | 12 | 13/33 | 24 |
| +0x180/+0x184 | +0x176=0: act 34 | 24 | 24 | 12 | 12 | 12 | 24 | 24 | 12 | 12 | 24 |
| +0x188/+0x18C | +0x176=0: act 35 | 16 | 16 | 17 | 17 | 17 | 16 | 16 | 17 | 17 | 16 |
| +0x190/+0x194 | +0x176=1: act 33 | 24 | 24 | 13 | 13 | 13 | 24 | 24 | 12 | 13 | 24 |
| +0x198/+0x19C | +0x176=1: act 34 | 24 | 24 | 12 | 12 | 12 | 24 | 24 | 12 | 12 | 24 |
| +0x1A0/+0x1A4 | +0x176=1: act 35 | 16 | 16 | 17 | 17 | 17 | 16 | 16 | 17 | 17 | 16 |
| +0x1A8/+0x1AC | +0x176=2: act 33 | 24 | 24 | 13 | 13 | 13 | 24 | 24 | 12 | 13 | 24 |
| +0x1B0/+0x1B4 | +0x176=2: act 34 | 24 | 24 | 12 | 12 | 12 | 24 | 24 | 12 | 12 | 24 |
| +0x1B8/+0x1BC | +0x176=2: act 35 | 16 | 16 | 17 | 17 | 17 | 16 | 16 | 17 | 17 | 16 |
| +0x1C0/+0x1C4 | +0x176=3: act 33 | 24 | 24 | 13 | 13 | 13 | 24 | 24 | 12 | 13 | 24 |
| +0x1C8/+0x1CC | +0x176=3: act 34 | 24 | 24 | 12 | 12 | 12 | 24 | 24 | 12 | 12 | 24 |
| +0x1D0/+0x1D4 | +0x176=3: act 35 | 16 | 16 | 17 | 17 | 17 | 16 | 16 | 17 | 17 | 16 |
| +0x1D8/+0x1DC | act 9, +0x174=0, base | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x1E0/+0x1E4 | act 9, +0x174=0, +0x176=0 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x1E8/+0x1EC | act 9, +0x174=0, +0x176=1 | 16 | 12 | 17 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x1F0/+0x1F4 | act 9, +0x174=0, +0x176=2 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x1F8/+0x1FC | act 9, +0x174=0, +0x176=3 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x200/+0x204 | act 9, +0x174=1, base | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x208/+0x20C | act 9, +0x174=1, +0x176=0 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x210/+0x214 | act 9, +0x174=1, +0x176=1 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x218/+0x21C | act 9, +0x174=1, +0x176=2 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x220/+0x224 | act 9, +0x174=1, +0x176=3 | 16 | 12 | 16 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x228/+0x22C | act 9, +0x174=2, base | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x230/+0x234 | act 9, +0x174=2, +0x176=0 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x238/+0x23C | act 9, +0x174=2, +0x176=1 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x240/+0x244 | act 9, +0x174=2, +0x176=2 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x248/+0x24C | act 9, +0x174=2, +0x176=3 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x250/+0x254 | act 9, +0x174=3, base | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x258/+0x25C | act 9, +0x174=3, +0x176=0 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x260/+0x264 | act 9, +0x174=3, +0x176=1 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x268/+0x26C | act 9, +0x174=3, +0x176=2 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x270/+0x274 | act 9, +0x174=3, +0x176=3 | 16 | 12 | 12 | 12 | 16 | 16 | 16 | 12 | 12 | 16 |
| +0x278/+0x27C | +0x176&3=0: act 18 (+0x17E=0) | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 13 | 12 | 12 |
| +0x280/+0x284 | +0x176&3=0: act 18 (+0x17E≠0) | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 5 | 24 | 24 |
| +0x288/+0x28C | +0x176&3=0: act 19/20 (+0x174=0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 31 | 70 | 70 |
| +0x290/+0x294 | +0x176&3=0: act 19/20 (+0x174≠0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 31 | 70 | 70 |
| +0x298/+0x29C | +0x176&3=1: act 18 (+0x17E=0) | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 13 | 12 | 12 |
| +0x2A0/+0x2A4 | +0x176&3=1: act 18 (+0x17E≠0) | 24 | 24 | 24 | 24 | 24 | 24/26 | 24 | 25 | 24 | 24 |
| +0x2A8/+0x2AC | +0x176&3=1: act 19/20 (+0x174=0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 71 | 70 | 70 |
| +0x2B0/+0x2B4 | +0x176&3=1: act 19/20 (+0x174≠0) | 70 | 70 | 85 | 85 | 85 | 70 | 70 | 71 | 85 | 70 |
| +0x2B8/+0x2BC | +0x176&3=2: act 18 (+0x17E=0) | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 13 | 12 | 12 |
| +0x2C0/+0x2C4 | +0x176&3=2: act 18 (+0x17E≠0) | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 25 | 24 | 24 |
| +0x2C8/+0x2CC | +0x176&3=2: act 19/20 (+0x174=0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 71 | 70 | 70 |
| +0x2D0/+0x2D4 | +0x176&3=2: act 19/20 (+0x174≠0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 71 | 70 | 70 |
| +0x2D8/+0x2DC | +0x176&3=3: act 18 (+0x17E=0) | 12 | 12 | 12/6 | 12/6 | 12/6 | 12 | 12 | 13 | 12/6 | 12 |
| +0x2E0/+0x2E4 | +0x176&3=3: act 18 (+0x17E≠0) | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 25 | 24 | 24 |
| +0x2E8/+0x2EC | +0x176&3=3: act 19/20 (+0x174=0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 71 | 70 | 70 |
| +0x2F0/+0x2F4 | +0x176&3=3: act 19/20 (+0x174≠0) | 70 | 70 | 70 | 70 | 70 | 70 | 70 | 71 | 70 | 70 |
| +0x2F8/+0x2FC | act 21, +0x176&1=0 | 30 | 30 | 60 | 60 | 60 | 30 | 30 | 31 | 60 | 30 |
| +0x300/+0x304 | act 21, +0x176&1=1 | 30 | 30 | 60 | 60 | 60 | 30 | 30 | 31 | 60 | 30 |
| +0x308/+0x30C | act 22 crouch | 4 | 4 | 4 | 4 | 4 | 5/4 | 4 | 6 | 4 | 4 |
| +0x310/+0x314 | act 23 rise | 8 | 8 | 8 | 8 | 8 | 2 | 8 | 9 | 8 | 8 |
| +0x318/+0x31C | act 24 fall (also 28, 29) | 8 | 8 | 4 | 4 | 4 | 2 | 8 | 9 | 4 | 8 |
| +0x320/+0x324 | act 25 landing (+0x17E=0), act 28 | 16 | 12 | 16 | 16 | 16 | 16 | 16 | 6 | 16 | 16 |
| +0x328/+0x32C | act 25 landing (+0x17E≠0) | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 24 |
| +0x330/+0x334 | act 37, +0x176=0 | 16 | 16 | 16 | 16 | 16 | 15 | 16 | 17 | 16 | 16 |
| +0x338/+0x33C | act 37, +0x176=1 | 16 | 16 | 16 | 16 | 16 | 15 | 16 | 17 | 16 | 16 |
| +0x340/+0x344 | act 26 | 20 | 20 | 41 | 41 | 41 | 20 | 20 | 21 | 41 | 41 |
| +0x348/+0x34C | act 26 | 40 | 40 | 41 | 41 | 41 | 40 | 40 | 41 | 41 | 41 |
| +0x350/+0x354 | act 11 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 |
| +0x358/+0x35C | act 11 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 |
| +0x360/+0x364 | act 11 | 8 | 8 | 8 | 8 | 8 | 16/8 | 8 | 8 | 8 | 8 |
| +0x368/+0x36C | act 36, +0x17E=0, +0x176=0 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x370/+0x374 | act 36, +0x17E=0, +0x176=1 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x378/+0x37C | act 36, +0x17E=0, +0x176=2 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x380/+0x384 | act 36, +0x17E=0, +0x176=3 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x388/+0x38C | act 36, +0x17E=1, +0x176=0 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x390/+0x394 | act 36, +0x17E=1, +0x176=1 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x398/+0x39C | act 36, +0x17E=1, +0x176=2 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |
| +0x3A0/+0x3A4 | act 36, +0x17E=1, +0x176=3 | 16 | 16 | 45 | 45 | 45 | 22 | 16 | 45 | 45 | 45 |

"no reader found" = no load of that slot found by work/scratch/anim/slotscan.py (straight-line scan for loads from a
register last loaded from 0x51AB14 or obj+0x6C); a reader through another path is not excluded.

## Durations from the records compared with the machine sections

Predicted with the rules above from the odd-slot N (work/scratch/anim/pred.py); directions in +0x188 / +0x176 order
fwd, back, left, right. "✓" = equals the value measured in the cited section.

| machine | walk start N−1 | walk stop N−1 | crouch N−1 | landing N+3 | dash released N₀+3N₁+N₄−1 | lever held: 31 / 33 | measured (section) |
|---|---|---|---|---|---|---|---|
| 0 Temjin | 15 ✓ | 15 ✓ | 3 ✓ | 19 ✓ | 99 ✓ (back, anim3) | 75 / 25 | anim1-4; moves.md: 75 / 25 ✓ (movesdha/b) |
| 1 Viper2 | 11 ✓ | 11 ✓ | 3 ✓ | 15 ✓ | 99 ✓ | 75 ✓ / 25 ✓ | machine_1.md lines 39, 45, 46, 50, 54, 55 |
| 2 Belgdor | 15 ✓ | 16 / 15 / 16 / 16 ✓ | 3 ✓ | 19 ✓ | 68 / 67 / 67 / 67 ✓ | 37 / 34 fwd, 14 others | machine_2.md lines 40-60 (walk stop 16 fwd/left/right, 15 back; dash 68 fwd, 67 others) |
| 3 Raiden | 15 ✓ | 16 / 15 / 16 / 16 ✓ | 3 ✓ | 19 ✓ | 68 / 67 / 67 / 67 ✓ | 37 / 34, 14 | machine_3.md lines 164-185; action 32 after the up-left wall hit lasted 31 = N of +0x10C ✓ |
| 4 Dorkas | 15 ✓ | 15 (back) ✓ | 3 ✓ | 19 ✓ | 68 / 67 / 67 / 67 ✓; phases 13, 8, 8, 8, 31 fwd / 30 ✓ | 37 / 34, 14 | machine_4.md lines 48-66 |
| 5 Fei-Yen | 11 ✓ | 11 ✓ | 3 ✓ | 19 ✓ | 99 ✓; phases 9, 22, 22, 22, 24 ✓ | 75 ✓ / 25 ✓ | machine_5.md lines 151-169 |
| 6 Apharmd | 15 ✓ | 15 ✓ | 3 ✓ | 19 ✓ | 99 ✓ (back, left, right); phases 9, 22×3 ✓ | 75 / 25 | machine_6.md lines 46-65 (forward dash ended by action 32 at 90 frames) |
| 7 Bal-Bas-Bow | 31 ✓ | 32 ✓ | 5 ✓ | 9 ✓ | 71 ✓; phases 25, 5, 5, 5, 31 ✓ | 40 ✓ / 13 ✓ | machine_7.md lines 39-60 |
| 8 / 9 | 15 / 11 | 16,15,16,16 / 11 | 3 / 3 | 19 / 19 | 68,67,67,67 / 99 | | not selectable, not measured |

So the per-machine differences the sections left open (walk start 15 vs 11, walk stop 16 vs 15 by direction, dash
99 vs 67/68 vs 71, forward dash one frame longer for Belgdor/Raiden/Dorkas, Bal-Bas-Bow's 5-frame crouch and
9-frame landing, the 25- vs 13-frame action 33) are all the record lengths N of the slots above.

Phase 0 of the dash shows as N₀ − 1 frames in the end-of-frame counts (Fei-Yen/Apharmd "9", Dorkas "13",
Bal-Bas-Bow "25") because the frame that enters action 31 already runs phase 0 index 0 and the last index of each
phase is drawn on the frame that switches to the next phase (anim3: +0x17E = 1 is written on the frame that draws
phase-0 index 9).

Jump rise/fall (23/24) and action 27 lengths are not animation lengths: 23/24 hold the last frame (clamp) and end by
the vertical motion (notes.md "Jump"; moves.md).

Other measured lengths next to the records (relation not derived from code here, so only listed):

| action | measured (Temjin unless noted) | slot N |
|---|---|---|
| 11 | 24 frames (moves.md, one run) | +0x354, +0x35C, +0x364: 8, 8, 8 |
| 18 | 11 frames (moves.md, damage.md) | +0x27C: 12 (+0x17E = 0) |
| 19 | 71 frames (moves.md) | +0x28C / +0x294: 70 |
| 20 | 64 frames, = param+0x644 (moves.md) | +0x28C / +0x294: 70 |
| 21 | 30 frames (moves.md) | +0x2FC: 30; rule ≤ N (stick changes shorten it) |
| 34 | about 23 frames (CPU, notes.md) | +0x184: 24 (rule N − 1 = 23) |
| 36 | 16 frames, then 31 from phase 1 (moves.md) | +0x36C: 16 |

## Shots (per-machine routines)

The stand shot routines (param +0x3A8 right, +0x3B0 left, +0x3C8 action 1) set 0x51AB08/0x51AB0C themselves from pair
tables in prog.bin (8 bytes: even record → 0x51AB0C, odd → 0x51AB08, loaded with `ldl`) or from immediates. Some
end their phases on the record length, others on constants in the code.

**Temjin (code + runs anim3-6):**

| routine | records (table: even / odd, N) | rule (code) | measured |
|---|---|---|---|
| right shot stand 0x4B3B0 (+0x3A8) | phase obj+0x17C 0: [0x47560] 0x20D4FD0 / 0x2198618, N 8; 1: [0x47568] N 44; 3: [0x47570] N 8, P −15/−8 (starts at the last row of phase 0's records 0x20D4FD0 / 0x2198618: phase 0 played backwards) | counter obj+0x178: if < N draw it and +1, else next phase with 0x178 = 0 and N − 1 drawn (0x4B3E4-0x4B444, 0x4B474-0x4B528, 0x4B530-0x4B5B4) → each phase **N + 1** frames; fire flag 0x1AB at phase-1 counter 0 (0x4B46C); at the end of phase 1: action 9 if obj+0x180 = 13 (0x4B4B8-0x4B4D4), else phase 1 again when +0x141 ≠ 0 and +0x1DE = 1 (0x4B4DC-0x4B500), else phase 3 (+0x170 = 4 if obj+0x180 = 5, 0x4B508-0x4B524); end of phase 3: +0x170 = 1 (0x4B594). +0x17C = 2 also runs the phase-3 code (0x4B3DC-0x4B3E0); at the end of phase 0 the drawn N − 1 is taken from the even record (0x4B41C; both N 8 here) | anim5 = anim6: +0x170 = 2 from f2602; phase 0 drawn f2602-2610 (indexes 0..7, then 7 again; 0x17C = 1 written at f2610), phase 1 f2611-2655 (0x17C = 3 at f2655), phase 3 f2656-2664 (+0x170 = 1 at f2664): 9 / 45 / 9 handler frames = N + 1 each ✓ |
| left shot stand 0x4B7F0 (+0x3B0) | [0x47600] N 20, [0x47608] N 10, [0x47610] N 12 | **constants**: counter ≤ 19 → first pair, index = counter; ≤ 29 → second, counter − 20; ≤ 41 → third, counter − 30; then +0x170 = 1 (0x4B804-0x4B918). The record lengths are not read; the constants equal them | anim5 = anim6: records change at f2472 (20 frames) and f2482 (10), +0x170 = 1 at f2494 (12); 42 frames ✓ (weapons.md) |
| action 1 (both shots) 0x4C230 (+0x3C8) | [0x476A0] N 10, [0x476A8] even N 32 / odd N **16** (P −8), [0x476B0] N 18 | **constants** on obj+0x17A: ≤ 9 → first pair, ≤ 41 → second (index − 10), ≤ 59 → third (index − 42), > 59 → action 0 (0x4C234-0x4C3E8); +0x17A advances only while obj+0x1DB and +0x1DC ≤ 0xF9 (0x4C278-0x4C2A0 etc.); fire flag 0x1AD at +0x17A = 30 when bit 1 of obj+0x1DF is clear (0x4C434-0x4C448) | anim3 = anim4: action 1 f2650-2709 = 60 frames; record changes at f2660 and f2692 ✓. In the middle phase the odd record (N 16) is drawn with indexes up to 31, so 0x8E970 holds its index 15 for the last 16 frames (clamp 0x8E994) |

**Other machines (static, work/scratch/anim/shotrec.py; "+4 read" = the routine reads a record length):**

| machine | right stand (+0x3A8) | left stand (+0x3B0) | action 1 (+0x3C8) |
|---|---|---|---|
| 1 Viper2 | 0x52D10, +4 read: [0x47E30] 8, [0x47E38] 8, [0x47E40] 52, [0x47E48] 8 r | 0x53280, no +4 read: [0x47E90] 8, [0x47E98] 36, [0x47EA0] 8 | 0x53A60, no +4 read: 0x22749D8 (12), 0x22770E8 (52), 0x22749E0 (12 r) |
| 2 Belgdor | 0x568C0, +4 read: [0x48210] 9, [0x48218] 15, [0x48220] 9 | 0x56D00, +4 read: 0x2572744 / 0x2572744 + 0x9F5A0 = 0x2611CE4, N 40 | 0x57270, +4 read: 0x2563700 (8), 0x2564A28 (24), 0x2566A30 (8), 0x2567098 (8) |
| 3 Raiden | 0x4F010, +4 read: [0x479D0] 13, [0x479D8] 33, [0x479E0] 13 | 0x4F450, +4 read: 0x2572744 / 0x2611CE4, N 40 | 0x4F950, no +4 read in the scan: same four records as Belgdor |
| 4 Dorkas | 0x5E360, +4 read: [0x48E70] 9, [0x48E78] 29, [0x48E80] 9 r | 0x5E8C0, no +4 read: [0x48EF0] 8, [0x48EF8] 9, [0x48F00] 13, [0x48F08] 25 | 0x5EF90, no +4 read: 0x27136F0 (8), 0x2713DB4 (11), 0x27136F8 (8 r) |
| 5 Fei-Yen | 0x5A5D0, +4 read: [0x48A50] 8, [0x48A58] 8, [0x48A60] 52, [0x48A68] 8 r | 0x5AB70, +4 read: [0x48AB0] 8, [0x48AB8] 36, [0x48AC0] 8 r | 0x5B3B0, +4 read: 0x27AF74C (70), 0x27FEE2C (8), 0x27B0474 (20), 0x28022B4 (80), 0x27B182C (30), 0x28027FC (8) |
| 6 Apharmd | 0x62220, +4 read: [0x48670] 8, [0x48678] 52, [0x48680] 8 r | 0x626E0, no +4 read: the same three records as Temjin's left shot (20, 10, 12) | 0x62E90, +4 read: 0x2338078 / 0x2338078 + 0xB3E98 = 0x23EBF10, N 68 |
| 7 Bal-Bas-Bow | 0x65500, +4 read: [0x49320] 8, [0x49328] 9, [0x49330] 9 | 0x65970, +4 read: [0x493A0] 12, [0x493A8] 33, [0x493B0] 13 | 0x660F0, +4 read (table 0x49480, machine_7.md) |

Checks against the sections where the routine ends on the record length:
- Raiden left shot (0x4F450): ends at the length of 0x2611CE4 (machine_3.md line 153); N = 40; measured +0x170 = 3
  at f2202 → action 0 / +0x170 = 1 at f2242, "40 frames" (machine_3.md line 188) ✓.
- Apharmd action 1 (0x62E90): ends when obj+0x17A ≥ N of 0x51AB08 = 0x23EBF10 (0x62FF4-0x63014), N = 68; measured
  action 1 f2290-2357, 68 frames (machine_6.md line 81) ✓.
- Belgdor right shot (0x568C0): +0x170 = 2 at f2122, phase 1 at f2132 (machine_2.md line 76) = 10 frames = N + 1 of
  [0x48210] (N 9), the same count as Temjin's 0x4B3B0. 0x568C0 itself was not re-read here.
- The phase-by-phase rules of the other routines were not read; their measured lengths in the sections are not
  matched here.

## Names (code-established)

| address | name | purpose |
|---|---|---|
| 0x8E970 | anim_draw_parts | draws the part chain of anim record g0 at frame g4 (clamped to N − 1) with part list g1, 12-byte rows (3 angles + packed translation), copies rows to g2 / 0x562430 joints; used for 0x51AB08/0x51AB10 |
| 0x8EBF0 | anim_draw_parts_root (**"root" not shown by code**; verifier: unsupported name) | same for 0x51AB0C/0x51AB12, part 0 applied inverted and copied to 0x562480 |
| 0x4B3B0 | temjin_rshot_stand | Temjin param+0x3A8: right shot standing, 3 phases (+0x17C 0/1/3), each N + 1 frames of tables 0x47560/68/70 |
| 0x4C230 | temjin_act1 | Temjin param+0x3C8: action 1 (both shots), constant phases 10/32/18 frames, fire flag 0x1AD at 30 (if obj+0x1DF bit 1 clear) |

## Open questions

- Which of the two record sets (0x51AB08 with list param+0x10, 0x51AB0C with list param+0x8) is which part of the
  robot; what the 0x562430 joint slots 0..5 and the inverted part 0 of 0x8EBF0 represent.
- Counting rules of actions 9, 11, 18, 19, 20, 26, 35, 36, 37 (records read, lengths not derived); why action 18
  measured 11 with N = 12 and action 19 71 with N = 70.
- Slots +0x110/+0x114 (and the same in the other dash directions): no reader found.
- The phase rules of the other machines' shot routines (only Temjin's three and the Raiden/Apharmd/Belgdor checks
  above were done).
- Why the even and odd records of action 1's middle phase (Temjin [0x476A8]) differ in N (32 / 16) and why the
  0x258EC0C record (+0x2DC) has N = 6 with 12 rows of data.
