# Arcade Virtual-On (MAME `vonu`) decompilation: running notes

Every fact gives its source: a code address (instruction) or a measured run (tools/run2.sh name, frame). Anything
not established is marked **unknown**. Earlier facts from the Gunblade TPS work are in
J:\gunblade-tps\docs\tps-mod-notes.md (boot, link board, start path, backup RAM); they are not repeated here
except where this project re-checked or extended them.

## Project layout

| path | what |
|---|---|
| tools/i960dis.py, i960discover.py, i960recomp.py, sharcdis.py, sharcsim.py | copies from J:\gunblade-tps\tools (VO entry points in i960discover.py) |
| tools/funclist.py | whole-program function list -> work/funcs_raw.tsv (callers, callees, RAM refs, strings, names from docs/names.tsv) |
| tools/xref.py | instructions whose absolute operand or branch target equals an address |
| tools/owners.py | pc -> function; summarises a W/R access log per address or per struct offset |
| tools/pseudoc.py | i960 -> pseudo-C lister (one statement per instruction, conditions folded) |
| tools/run2.sh | runs two linked headless boards (both NOLINK) from mbuild/, coin 1600 + start 1700, extra script, dump |
| mbuild/ | my copy of the VO measurement build (J:\gunblade-tps\von sources) with debug hooks, see below |
| work/ | prog.bin, build copies, generated C, run outputs (local only, never committed) |

### Measurement build hooks (mbuild/, added here; the originals in J:\gunblade-tps are untouched)

- the recompiler emits `i960_dbg_pc = <addr>` per instruction (mbuild/tools/i960recomp.py);
- `M2_WW=lo-hi,...` / `M2_RW=lo-hi,...`: every write / read in [lo,hi) logged as `W frame pc addr size value`;
- `M2_CALLS=1`: every call logged as `C frame pc target g0 g1 g2 g3`; `M2_DBGF=f0-f1` limits both to frames f0..f1;
- `M2_DUMPAT=f1,f2,...` (with `M2_DUMP=prefix`): work RAM dumps at those frames.
- Reproducibility (corrected 2026-12-02): a **single-board** run (von_boot.exe alone, no M2_LINK) is deterministic;
  four copies run at once gave byte-identical work RAM at f1600 and f2449 (runs solo1-4). The **two-board linked**
  runs of tools/run2.sh are not always reproducible. In runs det1-7 and det11-14 (same empty script) the first-started
  run of each batch differed by f1600 (robot state in the attract demo, total cycle count off by 2); the others were
  identical. The workflow agents saw the same thing. Results from a single linked run are marked as such where it
  matters (idA/idB happened to agree).
- **Cause found (2026-12-03, workflow wf_5be4770f-5e4, runs nd*, checked):** at f363 the game writes CN = 1 to
  0x1A14000 (0xC64FC) and busy-polls FG 0x1A14002 while bit 7 is set (0xC6504-0xC6518). In the build FG bit 7 =
  ~comm_zfg << 7, and comm_zfg toggles in comm_tick only once **both** processes have set link_shm->listening at their
  own CN = 1 (mbuild/src/board/model2.c). So the process that reaches f363 first in wall-clock time spins there
  (about 39200 FG reads per emulated frame) until the partner arrives. The vblank counters 0x5024E0/E4/E8 and
  0x5039F8 (frame_irq_work 0x1380) keep counting during the spin, so the game is shifted against them by whole frames
  (ndN4 at f401 = ndN1 at f400 except those counters and 0x501470/474/534/5F4/634), and code that tests 0x5024E8
  modulo 30/240/256/300/480/600 (CPU AI) runs differently. Earliest difference: f363 (RAM identical at f360).
  - Board 1 is started first, so it usually spins; with the NOLINK backup both boards are standalone and board 1's
    spin has no effect on board 0. Board 0's result depends only on whether board 0 spins: 26 of 32 runs without a
    board-0 spin had identical work RAM at f2449; the 6 with a spin all differed.
  - Every divergent run named in the sections had a board-0 spin (from the "link board N reads" lines: reads −
    (frames − 300); work/scratch/nondet/excess.txt), e.g. cc3b 12 frames, dfc 31, lf1b 40, moveswk0 85, cpuai3b 44;
    their agreeing partners had none. In stages_late.md's stgT1 / stgT1b case it is stgT1b (run alone) that spun
    (about 51 frames); stgT1 = stgT2.
  - Single-board runs never poll FG (comm_byte_read returns 0xFF with no link) and are deterministic (ndsolo1 =
    ndsolo2 at f3000 / 4500 / 6499).
  - A fix was tested only in a private copy (work/scratch/nondet/fix/model2.c, mbuild unchanged): in comm_tick, after
    setting listening, wait in wall-clock time (up to 10 s) until link_connected(). With it, linked runs were
    identical under start delays and load, and equal to the existing no-spin results.
  - **Applied to mbuild (2026-12-03, user's go-ahead):** comm_tick in mbuild/src/board/model2.c now waits up to 10 s
    of wall-clock time for the partner after setting listening (a board started alone with M2_LINK set waits 10 s once,
    then goes on). Checks with the rebuilt von_boot.exe: apfA-D (start delays 0.5 s either board, 0.2 s, none; run in
    parallel) all f2449 = da40f988 with 2150 link reads (no spin); apfL1-6 (scripted fight, delays 0.1-0.6 s, six at
    once) identical at f3000 / 4500 / 6499 (898b2166 / e1572a26 / 695ecb39). **Linked versus is still not
    frame-locked:** vsf1-3 (runvs.sh, master/slave backups, same scripts) entered versus with the slave's state frames
    identical (1 at f1926 ... 10 at f3532), but the master left the select screen at f2017 / f2015 / f2019 (when it
    sees the slave's status 0x21) and the RAM differs between the three runs.
- Speed: a two-board run to frame 2700 takes about 2 s.

## Program overview (discovery)

2,222 functions, 160,743 instructions (~627 KB) from the boot/fault/interrupt entries plus every code pointer in ROM;
130 switch tables; one bad decode (0x19A0BC, data). List: work/funcs_raw.tsv, documented in docs/functions.md.

## Main loop and modes

- 0x18600 (reached from boot): clears the state words, calls 0x185D0, 0x18870 (board setup: "MODEL2 / MODEL2 BCRX /
  MODEL2 Original" by 0x2730), 0x18920 (link role from backup 0x1D00028, link check 0xC64A0), then loops:
  `mode = 0x5039F4 & 15; call 0x18590[mode]` (0x18720). A zero entry sets mode 1. Each frame ends in 0x189C0
  (wait: 0x299F8, then input read 0x2D60).
- Mode table 0x18590: 0 0x3C40, 1 0x2C610, 2 0x18560, 3 0x18FE0, 4 0x19090, 5 0xF4B40, 6 0xF4C20, 7 0xF4970,
  8 0x18530, 15 0x18530. Mode 4 (0x19090) is the game: it dispatches the game state 0x503A00 through 0x18A10.
  0x18560 (mode 2) calls 0x1CC58, sets 0x503A00 = 0 and mode += 1. Test switch (0x5023F0 bit 2 or 0x5024B4 bit 0) ->
  mode 5 with the old mode/state saved in 0x503A08/0x503A0C (0x18764-0x187A8).
- Game state table 0x18A10 (index 0x503A00): 0 0x18B10 (wait for start), 1 0x18CB0, 2 0x18F40, 3 0xCF2A0,
  4 0xCF520, 5 0x19570, 6 0x195D0, 7 0x19740, 8 0x19B40 (robot set-up), 9 0x1A190, 10 0x1A3B0 (the fight),
  11 0x1AEF0, 12 0x1B380, 13 0x96540, 14 0x9A8A0, 15 0x1B870, 16 0x1B8E0, 17 0x1B940, 18 0x1B980, 19 0x879F0,
  20 0x886F0, 21 0x876C0, 22 0xE4E90, 23 0xE5720, 24 0xE6290, 25 0xE5360, 26 0x1B890, 27 0x1B9D0, 28 0xD44A0,
  29 0xD45A0, 30 0xD45D0, 31 0xD6AF0, 32 0xDCEF0, 33 0xDD030, 34 0xDD310.
- Measured (run idA): coin 1600, start 1700 -> 0x503A00 = 3 (1627), 4 (1628), 5..8 (2134-2137), 9 (2278),
  10 (2398, the fight).

## Inputs (0x2DA0, called each frame by 0x189C0 -> 0x2D60 when 0x5023E0 != 0)

- I/O chip 315-5649 at 0x1C00000: register n at byte (n/2)*4 + (n&1)*2 (board model). IN0 = 0x1C00002,
  IN1 = 0x1C00004, IN2 = 0x1C00006, reg 6 = 0x1C0000C, analog = 0x1C0001E.
- 0x502490..0x502497: the 8 analog channels, each averaged with the last value ((old + new) / 2).
- 0x50249C = pressed bits, active high: bits 0-7 IN0, 8-15 IN1, 16-23 IN2 (`not ((IN2<<16)|(IN1<<8)|IN0)`).
  0x5024A0 = last frame's 0x50249C, 0x5024A4 = newly pressed (pressed and not before), 0x5024A8 = released.
- reg 6 byte -> 0x502498, 0x502499, 0x50249A. IN0 bits 6-7 read again with the control mode bit set -> 0x5024AC
  (new presses 0x5024B4, releases 0x5024B8).
- VO buttons (MAME von ports, confirmed by the code below): IN1 = left stick + left shot (bit 0) + left dash/turbo
  (bit 1); IN2 = right stick + right shot + right dash; stick bits 4 down, 5 up, 6 right, 7 left. So in 0x50249C:
  bit 8 left shot, 9 left turbo, 12-15 left stick; bit 16 right shot, 17 right turbo, 20-23 right stick.

### Stick direction code (0x25D28-0x25D6C, in 0x25C50)

`left = 0x3C80[(input >> 12) & 15]`, `right = 0x3CB0[(input >> 20) & 15]` (shift counts are the words at 0x3CA0 =
12 and 0x3CD0 = 20), stored as obj+0x108 = left<<8 | right. Both tables (u16) are the same:

| stick bits (left,right,up,down) | none | down | up | right | down+right | up+right | left | down+left | up+left |
|---|---|---|---|---|---|---|---|---|---|
| index | 0 | 1 | 2 | 4 | 5 | 6 | 8 | 9 | 10 |
| code | 0xFF | 4 | 0 | 6 | 5 | 7 | 2 | 3 | 1 |

So direction codes go 0 up, 1 up-left, 2 left, 3 down-left, 4 down, 5 down-right, 6 right, 7 up-right; 0xFF =
centred or an impossible combination (3, 7, 11-15).

## Machines

- 0x503A98 = this player's machine id, 0x503A9C = the opponent's (state 8, 0x19C30 ff).
- Parameter block per machine: 0x19270[id] (ROM): 0 0x56E0, 1 0xA4C0, 2 0xCCD0, 3 0x7AF0, 4 0xEAA0, 5 0x118F0,
  6 0x137E0, 7 0x15730, 8 0x16920, 9 0x17A30.
- Names: 0xD4D70 prints `0xD4AA0 + id*15` for id 0x503A98 (0xD5180-0xD5198): 0 VR.TEMJIN, 1 VR.VIPER2,
  2 VR.BELGDOR, 3 VR.RAIDEN, 4 VR.DORKAS, 5 VR.FEI-YEN, 6 VR.APHARMD, 7 VR.BAL-BAS-BOW. Ids 8 and 9: the tables at
  0x18170 (pointers) and 0x192A0 (16-byte names, no code reference found) continue with JAGUARANDI and Z-GRADT in
  the same order. **Tied by code (docs/sections/machine_8_9.md):** every parameter block holds the machine's
  name at block + 0x6BC, read through 0x19270[id] by 15 sites in the ranking/record code (0xE47B0 etc.). Id 8 =
  JAGUARANDI and id 9 = "ZIG-RAHT" (that spelling is in the block; the 0x18160/0x192A0 tables spell it Z-GRADT).
  Which spelling appears on screen was not viewed. **From the user (2026-12-02): Z-GRADT is the name of the final
  boss.** That fits the code: id 9 is the opponent of the last stage record (stage index 9, the "LAST STG" round-time
  setting, docs/sections/select.md).

## Robot objects

Two objects of 0x600 bytes: **0x503AD0** (this board's robot) and **0x5040D0** (the opponent). Initialised by
0x28160 (g0 obj, g1 opponent obj, g2 control kind, g3 machine id, g4 index r6, g5 colour side, g6 param block,
g7 -> +0x8, g8 -> +0x10), called from state 8 (0x19B40/0x19C30/0x19D30) and others (see function list).

Per-frame order in the fight (state 10, 0x1A3B0, measured with M2_CALLS at frame 2520 and the code at
0x1ACD0-0x1ADEC): 0x9C6D0(obj0), 0x894B0(obj0), 0xDF5D0, 0xBEE20(obj0), 0xBE360(obj0), **obj0->handler (obj+4)**,
0x24590(obj0), 0xDFCB0(obj0), 0x278C8(obj1), 0xBE440(obj1), **obj1->handler**, 0xDFCB0(obj1) (if 0x503A7C == 0),
0xBF910(obj0), 0x9BF50, 0x42B50, 0xC6160, 0x70AF0(0), 0x71CB0(obj0), 0x24970, 0x88B90(obj0, obj1).

Handler (obj+4) set by 0x28160 from the control kind g2:
| g2 | handler | measured |
|---|---|---|
| 0 | 0x27970 (0x280B0 if machine 9) | this board's player (obj 0x503AD0) |
| 1 | 0x28000 (0x280B0 if machine 9), then 0x769C0 | CPU opponent (obj 0x5040D0, stage 1) |
| 3 | 0x27D40 | robot 1 in linked versus on both boards, driven from the partner's block 0x502518.. (docs/sections/link.md "Remote robot") |
| 4 | 0x27FE0 | both robots in attract state 11/12 (0x37E10, 0x33440, 0x24280; run linkk4, docs/sections/link.md) |

0x27970 (player): if 0x503A7C != 0 and obj+2 == 0 and 0x502A2A != 0, copies 0x502A20.. into obj+0x3E..+0x50
(**unknown** purpose); calls 0x37E10 (input -> controls, via 0x25C50, or 0x25BA8 when 0x503A60 == 0), then 0x33440
(movement / physics), then copies the robot state into this board's link block (0x503318 = obj+0, 0x50331A = obj+2,
0x50331C.. = obj+8..+0x1C, 0x503334 = obj+0x2C, ...) so the other cabinet can draw it.
0x28000 (CPU): 0x37E10, 0x33440, 0x24280.

### Robot object fields (established so far)

| offset | size | meaning | source |
|---|---|---|---|
| +0x00 | 2 | 0 at init | 0x2816C |
| +0x02 | 2 | 1 at init; 2 on KO (0x34554), 3 75 frames after the KO (0x33EAC, run damage5; docs/sections/damage.md); other meaning **unknown** | 0x28174 |
| +0x04 | 4 | per-frame handler | 0x28160 |
| +0x14,+0x18,+0x1C | f32 x3 | position (x, y, z): y oscillates 10.5..11.18 standing, z grows when both sticks are pushed up (run fw2) | measured |
| +0x20..+0x28 | f32 x3 | a second point, about (x-0.4, y+6, z-0.75) of the position (**unknown** what) | measured fw2 |
| +0x30 | 2 | control kind g2 of 0x28160 (0 player, 1 CPU, ...); 0x25C50 branches on it | 0x2827C, 0x25C98 |
| +0x64 | 4 | machine id | 0x2817C |
| +0x68 | 4 | colour side g5 (0/1) | 0x28180 |
| +0x6C | 4 | machine parameter block (ROM) | 0x28168 |
| +0x70 | 4 | param block, +0x38 when g5 != 0 | 0x28364/0x28388 |
| +0x74 | 4 | opponent object | 0x28178 |
| +0x78 | 4 | 0x5046D0 / 0x504930 (sub-block, **unknown**) | measured |
| +0xEC | 4 | copy of 0x50249C (pressed) each frame | 0x25C68 |
| +0xF0 | 4 | copy of 0x5024A4 (new presses) | 0x25C7C |
| +0x106 | 2 | previous +0x108 | 0x25C90 |
| +0x108 | 2 | stick codes left<<8 / right (player); other kinds set it from 0x44FC0/0x88E38/0x88E88/0x73840/0xD6698 | 0x25D6C |
| +0x114..+0x122 | 8 x s16 | left stick per-direction hold counters (see 0x25C50 notes) | 0x25F88 ff |
| +0x124..+0x132 | 8 x s16 | right stick per-direction hold counters | 0x26108 ff |
| +0x1D0,+0x1D8 | 2 | param[0x44C + r6*4] at init (x2/5 when 0x503AC0 == 1 for machine 8; 0x258 for other 0x503AC0) | 0x28320 |
| +0x1D4 | 2 | +0x1D0 / 100 | 0x28350 |
| +0x7C | f32 | horizontal distance to the opponent (copro cmd 31) | 0x33468 |
| +0x80 | f32 | own y − opponent y | 0x33440 |
| +0x84 | s16 | angle to the opponent (copro cmd 10) | 0x33440 |
| +0x86 | 2 | flag: \|+0x84 − yaw\| within ±0x9FF | 0x33440 |
| +0xA4,+0xA8 | f32 | opponent x, z | 0x33440 |
| +0x2E | s16 | displayed yaw = 2·(+0x186) + (+0x184) | 0x36500 |
| +0x136 | u8 | 8-way move class (table below) | 0x272B8 |
| +0x137 | u8 | dash latch | 0x25C50 |
| +0x138..+0x143 | u8 | button timers | 0x25C50 |
| +0xF4 | f32 | strafe command, positive = left | 0x25C50 |
| +0xF8 | f32 | forward command | 0x25C50 |
| +0xFC,+0xFE,+0x100 | s16 | smoothed commands, step 0x100 per frame toward target | 0x25C50 |
| +0x102 | s16 | stick heading (copro cmd 10, sector codes 0x2000/0x4000/0x6000) | 0x25C50 |
| +0x10A | s16 | turn rate = turn input × param (+0x50C..+0x520) | 0x26B74-0x26D20 |
| +0x154 | f32 | floor height at the new position | 0x70320 |
| +0x170 | 2 | shot state (corrected, docs/sections/weapons.md): 1 with action 0 (0x38660); 2 right shot (0x388A0), 3 left shot (0x38A5C), 2/3/6 on entering action 14 (0x38344/0x383A0/0x383FC); 4 = left shot queued behind a right shot (0x4B51C, measured sh4b), 5 = right shot queued behind a left shot (0x4B940, measured sh5a); the stand/walk handlers call the per-machine shot routine (param +0x3A8..+0x3C4) for it and use speeds +0x554..+0x568 while it is 2..5 | 0x30750, 0x37E10 |
| +0x172 | 2 | action id (table 0x33190) | measured |
| +0x174,+0x176 | 2 | in a dash: +0x174 = shot/jump request (1 R, 2 L, 3 both, 16 outward), +0x176 = direction class (0 fwd, 1 back, 2 left, 3 right); other uses elsewhere (docs/sections/moves.md "Dash selectors") | 0x31704 |
| +0x17A | 2 | animation frame counter | 0x30650 |
| +0x184 | s16 | base yaw (65536 = full turn) | 0x366B0 |
| +0x186 | s16 | twist | 0x36500 |
| +0x188 | 2 | move direction: 0 forward, 1 back, 2 left, 3 right | measured run tour188 |
| +0x1B2 | 2 | sub-state 0..13 (switch 0x33598); 9 dash attack, 10 after it, 7 briefly at jump start | measured |
| +0x1C4 | f32 | speed scalar, zeroed each frame at 0x34714, set by the action handler | 0x34714 |
| +0x1C8,+0x1CC | f32 | vx, vz; zeroed each frame by 0xDF5D0 | 0xDF5D0 |
| +0x1E0 | 2 | can-dash flag | 0x25C50 |
| +0x1E8 | 2 | dash gauge % | 0x25C50 |
| +0x1F0 | 2 | dash heat | 0x25C50 |

Global 0x51AB14 = parameter block of the object being processed (read by every action handler).

## Copro (SHARC) commands used by the robot code

Write the command to the FIFO 0x884000, then the arguments, then read the result. Decoded from the SHARC code (handler
table 0x30000, 78 entries) and checked against measured values.

| cmd | handler | args | result |
|---|---|---|---|
| 10 | 0x20211 | a, b | FIX(atan2(b, a) × 32768/π): 16-bit angle (routine 0x20D68). (0.29261, 0.29698) → 0x204D measured |
| 29 | 0x203CE | angle s16, s | sin(angle·π/32768)·s (0x20DC4) |
| 30 | 0x203DC | angle s16, s | cos(angle·π/32768)·s (0x20DBE = sin(\|x\|+π/2)) |
| 31 | 0x203EA | x1,x2,y1,y2,z1,z2 | distance, sqrt of the sum of squares (RSQRTS + Newton) |

## Controls: 0x25C50 (player, via 0x37E10)

- Per-direction hold counters obj+0x114 (left stick) and +0x124 (right stick), 8 × s16 indexed by direction code d.
  Held direction: `+= param[0x4A8 + d*4]`, +1 per frame once above 0x400, clamped to 0x600. Other directions decay by
  `param[0x4C8 + d*4]` (or `param[0x4E8 + d*4]` while some direction is held), floored at 0.
- Per stick: forward Y = 2(c0 − c4) + √2(c1 − c3 − c5 + c7) (K = 0x3FF6A09E6665983E = √2); X likewise with −K.
- Turn input = (Y_R − Y_L) / 6144, clamped ±1, dead zone 0.05, then sign·v² → g13. Turn rate obj+0x10A = g13 ×
  param chosen from +0x50C..+0x520 by turbo state, the obj+0x18C flag and the angle.
- Strafe = −(X_L + X_R)/5120 → obj+0xF4; forward = (Y_L + Y_R)/5120 → obj+0xF8. Both × 0.7 when the distance to the
  opponent (obj+0x7C) < 70, × (0.7 + (d − 70)/100) between 70 and 100.
- Buttons (masks at 0x3CA4/0x3CA8/0x3CD4/0x3CD8): 0x100 left shot, 0x200 left turbo, 0x10000 right shot, 0x20000
  right turbo.
- Move class obj+0x136 from left<<8 | right stick codes (0x272B8): 0 forward, 1 back, 2 forward-left, 3 left,
  4 back-left, 5 forward-right, 6 right, 7 back-right, 0xFF other.
- Dash heat: on a dash obj+0x1F0 += param[0x60C]; −1 per frame; clamped to param[0x610]. obj+0x1E0 = (heat ≤
  param610 − param60C); obj+0x1E8 = (param610 − heat)·100 / param610.

## Movement and physics (0x33440)

- Velocity (0x366B0): if distance < 70, speed ×= (distance + 130)/200. With h = obj+0x184:
  `vx += −(sin h·fwd + cos h·strafe)·speed`, `vz += (cos h·fwd − sin h·strafe)·speed`. Forward vector measured as
  (−sin h, cos h). Dash/special actions use obj+0x3C as the direction. Action 18 adds param+0x670, action 11 adds
  param+0x678.
- Integration (0x36B54/0x36C74/0x36CF0): x += vx, z += vz, then floor query 0x70320: floor rise > 4.0 → blocked
  (wall, slide along it with cmd 29/30 at angle ±0x4010); drop < −5.0 → falling; otherwise y = floor, except in
  actions 21..28, 37, 35, 19, 29.
- Turning measured: the obj+0x2E heading changed by up to ~0x290 per frame, then ~0xD8 per frame (Temjin, run tour).

## Action table 0x33190

16-byte entries {handler, f1, f2, f3}; handler called at 0x3473C. Inputs per run `tour` / `tour188` (tools/tour.txt,
active-low IN1/IN2: df up, ef down, 7f left, bf right, low bit 1 = turbo, low bit 0 = shot).

| action | handler | measured / code |
|---|---|---|
| 0 | 0x301B0 | stand |
| 1 | 0x30560 | centre weapon (both shots), 60 frames |
| 11 | — | adds param+0x678 to velocity (0x366B0) |
| 15 | 0x30650 | walk start, 15 frames; speed by obj+0x188: fwd +0x534, back +0x538, sideways +0x530 |
| 16 | 0x30750 | walk; speed by obj+0x188: fwd +0x540, back +0x544, sideways +0x53C (while shooting, obj+0x170 2..5: +0x554..+0x568) |
| 17 | 0x30980 | walk stop, 15 frames |
| 18 | 0x32540 | entered from the hit code of 0x33440 (0x342D4); the tour188 f3949 write was a hit, not the stick input (corrected, docs/sections/moves.md, damage.md) |
| 22 | 0x30A60 | jump crouch, 3 frames (L stick left + R stick right); reads +0x614, +0x65C, +0x660 |
| 23 | 0x30BB0 | rising; +0x54C |
| 24 | 0x30CF0 | falling; +0x54C, +0x61C, gravity +0x62C |
| 25 | 0x30E60 | landing, 19 frames |
| 31 | 0x31290 | dash (stick + turbo), ~99 frames fwd/back, 77 frames left then 32 |
| 32 | 0x31850 | dash end |
| 33 | 0x31970 | reads +0x540 |
| 34 | 0x31A70 | dash start; +0x570, +0x658, +0x660 |
| 41 | 0x33110 | entered on KO (0x34554-0x34584, run damage5 f15078) and by state 11 for the round loser (0x1B1B8); calls per-machine param[0x440] (docs/sections/damage.md) |

Other handlers are in the table at 0x33190; behaviour **unknown** until measured. Left or right shot alone did not
change the action. L stick back + R stick forward (turn) gave no action change.

Dash speed (0x31704): obj+0x1C4 = param by (obj+0x174, obj+0x176):

| +0x174 \ +0x176 | 0 | 1 | other |
|---|---|---|---|
| 1 | +0x57C | +0x580 | +0x578 |
| 2 | +0x588 | +0x58C | +0x584 |
| 3 | +0x594 | +0x598 | +0x590 |
| other | +0x570 | +0x574 | +0x56C |

Measured: forward dash 3.2 units/frame straight for ~99 frames (Temjin +0x570 = 3.2); +0x594 = 2.5 during the dash
attack.

Jump (Temjin, measured): vy = +0x614 (1.8) then −+0x62C (0.03) per frame (first logged 1.77); apex 53.1 at frame 60
while held; symmetric fall; landing snapped to the floor. Action 23 continues ~6 frames after release.

## Machine parameters (block 0x19270[id], obj+0x6C), established offsets

Values from `python tools/params.py work/prog.bin 530 680` (columns Temjin, Viper2, Belgdor, Raiden, Dorkas,
Fei-Yen, Apharmd, Balbas, id8, id9). Reader functions from run `tour` (work/runs/tour_params.txt).

| offset | meaning | Temjin | reader |
|---|---|---|---|
| +0x70..+0x330 | animation pointers (pairs into 0x2xxxxxx), per action/direction | | 0x301B0, 0x30650, ... |
| +0x424..+0x444 | per-machine code pointers (+0x434 → 0x693A0, +0x438 → 0x69670, +0x444 → 0x4B050 for Temjin) | | 0x33440 |
| +0x4A8+d·4 | hold counter increase, direction d | 0x64 | 0x25C50 |
| +0x4C8+d·4 | hold counter decay (no direction held) | 0x30 | 0x25C50 |
| +0x4E8+d·4 | hold counter decay (a direction held) | 0x2A.. | 0x25C50 |
| +0x50C..+0x520 | turn rates | 0x500, 0x190, 0x1F0, 0xA00, 0x1A0, 0x1D0 | 0x25C50 |
| +0x530/+0x534/+0x538 | walk start speed side/fwd/back | 2.3 / 3.1 / 3.0 | 0x30650 |
| +0x53C/+0x540/+0x544 | walk speed side/fwd/back | 1.78 / 2.9 / 1.7 | 0x30750 |
| +0x54C | speed in actions 23/24 (rise/fall) | 1.95 | 0x30BB0, 0x30CF0 |
| +0x554..+0x568 | walk speeds while shooting: obj+0x170 2/4 (+0x554..+0x55C) or 3/5 (+0x560..+0x568) | | 0x30750 |
| +0x56C..+0x598 | dash speeds (table above) | +0x570 = 3.2 | 0x31290 |
| +0x5B0..+0x5E4 | read by 0x4B050 (per-machine code pointer +0x444) | | **unknown** |
| +0x60C | dash heat per dash | 30 | 0x25C50 |
| +0x610 | dash heat max | 120 | 0x25C50 |
| +0x614 | jump initial vy | 1.8 | 0x30A60 |
| +0x61C | fall-phase vy reference | 1.8 | 0x30CF0 |
| +0x62C | gravity per frame | 0.03 | 0x30CF0, 0x37720 |
| +0x658/+0x65C/+0x660 | added to obj+0x4E on a dash / on a jump, cap (not frame counts; docs/sections/moves.md "Dash selectors") | 15 / 5 / 70 | 0x3717C, 0x30B90 |
| +0x670 | added speed in action 18 | 1.2 | 0x3681C |

## Sound commands (main board → sound board)

- The sound board is reached through an i8251 UART at 0x9C0000 (data +0, status/command +4; port code
  mbuild/src/board/model2.c:449). Only one instruction writes data there: 0x1720 inside 0x1380 (run snd1, frames
  0-2700). It sends one byte per call from a 64-byte ring at 0x51AA80 (read index 0x51AA70, write index 0x51AA74,
  both & 0x3F) when status bit 0 (TxRDY) is set (0x16DC-0x1720).
- 0x2B068 = free space check (g0 = bytes needed → g0 1/0); 0x2B0B8 = put one byte in the ring.
- **0x2B0F0 sound_cmd(g0 = 16-bit code)**: code 0xFF → the single byte 0xFF; otherwise the 3 bytes 0xAE, code>>8,
  code&0xFF. In mode 1 (0x5039F4 == 1) codes other than 0xFF are sent only when backup byte 0x1D00022 == 2
  (meaning of that setting **unknown**). Called from ~150 functions (work/funcs_raw.tsv callers column).
- Measured (run snd1/snd2): 0xFF at frame 301; then only 0xAE-prefixed triples with high byte 0x10, 0x11, 0x12 or
  0x13 (meaning of the high byte **unknown**). Examples with caller: 0x114B (0xC568C, f1591), 0x1150 (0x5D8A8,
  f1601), coin → 0x0002, 0x1123, 0x1147 from 0x2C310 (f1607), 0x1111 from 0x18FE8 (mode 3, f1609), 0x100C and 0x130A
  from 0xCF3BC/0xCF3C8 (state 3, f1627), start → 0x1111 and 0x1331 from 0xCE4D8/0xCE548 (f1700).
- Other queue writers: 0x2B190, 0x2B1D0, 0x2B1E0, 0x2B200, 0x2B2A0, 0x2B3B0, 0x2B440, 0x2B480 (formats **not yet
  read**); 0x2B4B0 resets the ring.

## Coin, credit, start (measured run cn1: coin held frames 1600-1606, start 1700-1706)

- 0x3540 is called from 0x1380 at 0x15C4 each frame; it reads 0x502480/0x502482 (input bytes) and keeps debounce
  counters at 0x5024C0..0x5024CE. On the coin (frame 1607) it wrote backup RAM 0x1D00040 = 1 (at 0x36DC), 0x1D00038 =
  1 (0x39BC) and 0x1D00048 = 1 (0x39D0); 0x3BA0 cleared 0x1D00038 at 0x3C14 the same frame. The bookkeeping screen labels 0x1D00040 COIN CHUTE #1
  and 0x1D00048 COIN CREDITS (see Test mode). 0x1D00038 is not labelled there.
- The same frame the attract mode code 0x2C610 set game state 0x1D, 0x2C310 (coin sound + state +1) 0x1E, then 0x2C610
  set 0; the mode went 1 → 2 (0x18560, f1608) → 3 (0x18FE0) → 4; state 3 at f1626 (0x18C84), 4 at f1627 (0xCF2D8).
- 0x1D00054 is not a coin counter: 0x1380 adds 10 to 0x5039F8 each call and when it passes 0x233 subtracts 0x234 and
  increments 0x1D00054 (0x15F8-0x1634; f1600, 1656, 1712 in run cn1), the bookkeeping TOTAL TIME in seconds (see Test mode).
- 0xF6980 copies a block into backup 0x1D0020C.. each frame (begins with the bytes "SEGA" ... ), purpose **unknown**.

## Turning (0x33440, 0x33560-0x33CB0)

- g3 = 0x504B90 for a player robot (obj+0x30 == 0), 0x504BE0 otherwise (the camera block, below); g3+0x1A follows
  the robot's yaw (written at 0x33924 every frame in run cam1).
- If the current action's table word f1 (0x33194 + action·16) is non-zero (0x33600): display yaw obj+0x2E moves
  toward yaw + obj+0x34 by at most ±0x300 per frame, then **yaw obj+0x184 += turn rate obj+0x10A** and obj+0x2E +=
  obj+0x10A (0x3365C-0x33678). This is the normal stick turn (rate from 0x25C50).
- Then a switch on sub-state obj+0x1B2 (table 0x33598, 0..13 → 0x335F4 0x335D0 0x336B8 0x33724 0x33750 0x337AC
  0x337F0 0x3384C 0x3392C 0x339FC 0x33A70 0x33AA4 0x33AD4 0x33C00). Several cases turn the yaw toward the
  opponent angle obj+0x84 with the step clamped to ±param+0x524 or ±param+0x528 (both 0xA00 for Temjin; e.g.
  0x3384C-0x338CC). Measured in run turn1: yaw stepped by exactly 0xA00 per frame (0x1166 → 0x1B66 → 0x2566 → 0x2F66,
  written at 0x338A8) and then by smaller remainders at 0x338C0. Case 1 (0x335D0) snaps yaw to obj+0x2E and clears
  obj+0x32/+0x34/+0x186/+0x188/+0x1B2. What sets each sub-state is **not yet traced**.

## Camera (block 0x504B90 for the player)

Written each frame by 0xDE1A0 (and 0xDD940 / 0xDDC10), run cam1. At the dump frame (3500):
| address | value | meaning (measured) |
|---|---|---|
| 0x504BB4/B8/BC (copied to 0x504BC0..) | (−0.144, 18.0, −319.988) | look-at point = robot (x, 18.0, z) exactly |
| 0x504B98/9C/A0 | (71.65, 29.445, −291.727) | eye: target − forward·77.2 horizontally (forward from yaw 0x4F48 = (−0.931, −0.365)), 11.4 above the look-at point |
| 0x504BCC, 0x504BD0 | 78.0 | distance setting (the measured horizontal 77.2 is near it; smoothing **not yet decoded**) |
| 0x504BD4 | 12.0 | **unknown** (close to the 11.4 height offset) |
| 0x504BAA | robot yaw | written by 0x33440 at 0x33924 |

### Action table entries (0x33190, dumped) and more measured actions (run act2)

| action | handler | f1 | f2 | f3 |
|---|---|---|---|---|
| 0 | 0x301B0 | 1 | 0 | 0 |
| 1 | 0x30560 | 0 | 0 | 0 |
| 2..13 | 0x2F080 0x2F1C0 0x2F320 0x2F490 0x2F5C0 0x2F6D0 0x2F7E0 0x2F910 0x2FBC0 0x2FC40 0x2FF90 0x2FE90 | 0 | 1 | 0 |
| 14 | 0x30090 | 0 | 0 | 0 |
| 15, 16, 17 | 0x30650, 0x30750, 0x30980 | 1 | 0 | 0 |
| 18, 19, 20, 21 | 0x32540, 0x326E0, 0x32950, 0x32D50 | 0 | 0 | 0 |
| 22, 25, 26, 27, 30 | 0x30A60, 0x30E60, 0x32F60, 0x31010, 0x31050 | 0 | 0 | 1 |
| 23, 24, 28, 29 | 0x30BB0, 0x30CF0, 0x31090, 0x311C0 | 1 | 0 | 1 |
| 31..36 | 0x31290 0x31850 0x31970 0x31A70 0x31C20 0x31E40 | 0 | 0 | 0 |
| 37 | 0x32010 | 0 | 0 | 1 |
| 38..41 | 0x321D0 0x32300 0x32420 0x33110 | 0 | 0 | 0 |

- f1 (word at 0x33194, read at 0x33600) enables the stick turn (yaw += obj+0x10A). The actions with f1 = 1 are the
  ones measured standing, walking, rising and falling.
- f3 is set exactly on the jump group 22..30 and 37. Its use in code **not yet traced**. f2 is set on 2..13, whose
  behaviour is **unknown** (no hits happened in the runs).
- Run act2 (player inputs; the CPU opponent's actions logged at 0x504242):
  - Left shot alone (f2450) or right shot alone (f2550): no action change.
  - Both shots: action 1 for 60 frames.
  - Dash + left shot (f2770): sub-state 9, then 10 when the dash ends.
  - Action 19 (sub-state 5) at f3112, then 20 at f3183, 21 at f3246, 0 at f3276. **Corrected:** the f3112 write was
    at 0x34228, the accumulated-damage knock-down in 0x33440, not the both-turbo input (f3100-3105) as first written.
    Both turbos with no lever changed no action in run movesbt (docs/sections/moves.md).
  - During a jump, sub-state obj+0x1B2 is written 7 and then 0 inside every frame of actions 23/24.
- The CPU opponent used only actions 0, 15, 16, 17, 31, 32, 33 and 34. 34 (about 23 frames) always comes before 31.
  31 ends in 32 or 0, and once in 33 (f2603).

## Game flow (run flow1: 30000 frames, coin f1600, start f1700, no other input)

**Mode 1 (attract, 0x2C610).** The attract state uses 0x503A00 too, dispatched through table **0x2C590**
(`0x503A00 & 31`, a zero entry → state 1):

| state | handler |
|---|---|
| 0 | 0x2C110 |
| 1 | 0x2C3C0 |
| 2 | 0x2C3F0 |
| 3 | 0x2C440 |
| 4 | 0x2C4A0 |
| 5 | 0x2E880 |
| 6 | 0x2E960 |
| 7 | 0x2EB00 |
| 8 | 0x2C160 |
| 9 | 0x2C270 |
| 10 | 0xD30F0 |
| 11 | 0xD31A0 |
| 12 | 0xD31F0 |
| 13 | 0xE46F0 |
| 14 | 0xE4940 |
| 29 | 0x2C310 |
| 30 | 0x2C380 |
| 31 | 0x2C570 |

- Measured order: 1 (f379), 2 (286 frames), 3, 4 (129), 5, 6 (~139), 7 (~2161), 8, 9 (~576), 10, 11, 12 (650-1050),
  13, 14 (~193), then 15 → state 1 again (f12457, 16600, 21143).
  - 0x2E960 calls the robot init 0x28160.
  - 0x2EB00 calls the same per-frame robot and camera routines as the fight (0x9CC80, 0xDF5D0, 0xBEE20, 0xBE360, ...),
    i.e. a demo fight.
  - State 12 (0xD31F0) runs a different sub-handler each pass: 0xD15A0, 0xD1A90, 0xD1FE0, 0xD2810, in that order.
  - What is on screen in each state was **not viewed** (headless runs).
- Leaving attract (0x2C628-0x2C660): state 29 (0x2C310: coin sound, state +1) is entered when 0x5023F2 != 0 (set by
  the coin routine 0x3540 at 0x3654) and state != 30, or when state is 5..28 and backup 0x1D00038 != 0.
  The game then goes to mode 2 → 3 → 4.

**Mode 4 (game), states via table 0x18A10:**

| state | entered | handler | measured |
|---|---|---|---|
| 3 | f1626 | 0xCF2A0 | 1 frame: set-up, sounds 0x100C, 0x130A |
| 4 | f1627 | 0xCF520 | 506 frames with no input, left by 0xCE754 (machine select; the robot ids are set before state 8) |
| 5, 6, 7 | f2133-2135 | 0x19570, 0x195D0, 0x19740 | 1 frame each |
| 8 | f2136 | 0x19B40 | robot set-up, 141 frames |
| 9 | f2277 | 0x1A190 | 120 frames (references the string fragment "INUE") |
| 10 | f2397 | 0x1A3B0 | the fight, 4320 frames with an idle player |
| 11 → 21 | f6717, f6718 | 0x1AEF0 → 0x876C0 | 21 set by 0x1B330 |
| 12 | f6808 | 0x1B380 | set by 0x87998 |
| 13 → 14 | f6988, f6989 | 0x96540 → 0x9A8A0 | 14 lasts 900 frames |
| 15 → 25 → 26 → 16 | f7889-7892 | 0x1B870, 0xE5360, 0x1B890, 0x1B8E0 | |
| mode 1 / state 0 | f8222 | | back to attract, set at 0x1B924 / 0x1B92C |

- With no player input the game ran one fight (state 10) and then returned to attract. That fight ended on time
  (f6717, 0x503A14 = 4320 frames, player 439/1000 vs 1000/1000, a loss); states 11-16 (round count, match
  decision, continue, game over) are in docs/sections/stages.md.
- The functions with the strings "TODAY'S  BEST  PILOTS", "99'99"99" and "WINS"/"LOSSES" are in the 0xE4xxx-0xE5xxx
  range (work/funcs_raw.tsv), the area of states 13/14 (attract) and 25.
- Health (run hp1, snapshots f2400/4000/5500/6700): **obj+0x1D0** and **obj+0x1D2** = 1000 at the start of the fight
  (+0x1D0 = param[0x44C + r6·4] stored by 0x28160 at 0x28330; +0x1D2 is set to 0 there at 0x28354 and was 1000 by f2400, by code **not yet traced**). They fell to 753 and then 439 for the idle player, while the CPU's stayed
  unchanged. The player still had 439 when state 11 began (f6717), so that fight did not end on damage. The round
  timer's RAM location was **not found**: a search of work RAM for a steadily falling int, float or byte found
  only stack slots.

## Test mode (modes 5-7) and backup RAM 0x1D00000

- Mode 5 = 0xF4B40: enters test mode (clears 0x5784F8.., draws the menu with 0xEBCA0, sends sound 0xFF, mode +1).
  Mode 6 = 0xF4C20 (menu loop, calls 0xEBCA0 too). Mode 7 = 0xF4970. The test switch handling is in Main loop above.
- Menu items (strings 0xEBB90.., handlers in table **0xF4B00-0xF4B28**, the order of the strings):

  | item | handler |
  |---|---|
  | MEMORY TEST | 0xEDE60 |
  | T.G.P. TEST | 0xEDF60 |
  | INPUT TEST | 0xEE200 |
  | OUTPUT TEST | 0xEE670 |
  | SOUND TEST | 0xF1110 |
  | C.R.T. TEST | 0xF15C0 |
  | GAME ASSIGNMENTS | 0xF28D0 (screen 0xF1B50) |
  | COIN ASSIGNMENTS | 0xF3A60 |
  | BOOKKEEPING | 0xF3FE0 |
  | BACKUP DATA CLEAR | 0xF46F0 |
  | EXIT | 0xF4890 |

**Backup RAM, from the bookkeeping screen 0xF3FE0** (the label printed with each load, 0xF4028-0xF44D0):

| address | label |
|---|---|
| 0x1D0003C | SERVICE CREDITS |
| 0x1D00040 | COIN CHUTE #1 (became 1 on the coin in run cn1, written at 0x36DC) |
| 0x1D00044 | COIN CHUTE #2 |
| 0x1D00048 | COIN CREDITS (became 1 on the coin, 0x39D0); TOTAL CREDITS = 0x48 + 0x3C |
| 0x1D0004C | NUMBER OF GAMES |
| 0x1D00054 | TOTAL TIME, in seconds: the counter in 0x1380 adds 1 per 0x234/10 calls |
| 0x1D00058 | GAME PLAY TIME |
| 0x1D0005C / 0x1D00060 | LONGEST / SHORTEST GAME TIME |
| 0x1D00064..0x1D000A0 | time histogram, 16 words: 0:00-1:29, then 30-second bins up to 8:29, then over 8:30 |
| 0x1D00000.. | character records (CPU / SEL# / WIN%), read from r6 = 0x1D00000 (layout **not yet read**) |

0x1D00038 is not on this screen. The attract code leaves attract when it is non-zero (0x2C650).

**Backup RAM, from the game assignments screen 0xF1B50** (value → label from its compares):

| address | setting | decode | value in runs |
|---|---|---|---|
| 0x1D00016 | PLAY TIME 1P (STAGE 1~5) | 0xFF = DEATH-MATCH, else seconds = table 0x2250[v] (5, 10, 15, … 100) | 0x11 = **90 s** |
| 0x1D00017 | (PENALTY) | same | 0x0B = 60 s |
| 0x1D00018 | (STAGE 6~8) | same | 0x11 = 90 s |
| 0x1D00019 | (LAST STG) | same | 0x11 = 90 s |
| 0x1D0001A | PLAY TIME VERSUS | same | 0x11 = 90 s |
| 0x1D0001B / 1C / 1D | MATCH COUNT 1P (stage 1~5) / (penalty) / (stage 6~8) | printed as a number | 0 / 0 / 0 |
| 0x1D0001F | MATCH COUNT VERSUS | printed as a number | 0 |
| 0x1D00020 | WINNING BY DECISION | 0 OFF, else ON | 1 |
| 0x1D00021 | GAME DIFFICULTY | 1 HARD, 2 VERY HARD, 3 EASY, other NORMAL | 0 |
| 0x1D00022 | ADVERTIZE SOUND | 1 SOFT, 2 LOUD, other OFF (sound_cmd sends in attract only when 2) | 2 |
| 0x1D00023 | CONTINUE | 0 ON, else OFF | 0 |
| 0x1D00024 | VERSUS ALWAYS FINISH | 0 OFF, else ON | 0 |
| 0x1D00025 | REPLAY AND POSING MODE | 0 NONE, 1 REPLAY ONLY, 2 POSING ONLY, other REPLAY&POSING | 3 |
| 0x1D00026 | RANKING MODE | 0 OFF, else ON | 1 |
| 0x1D00027 | DISPLAY BRIGHTNESS | **not decoded** | 0 |
| 0x1D00028 | NETWORK LINK ATTRIBUTE | (v & mask) 0 SLAVE, 1 MASTER, other NOLINK | 2 |

"Value in runs" is the backup file of run hp1 (`work/runs/hp1_backup.bin`). The 1P fight in run flow1/hp1 lasted
4320 frames, which is 90 × 48. The 89 → 0 count seen in stack slots fell by 1 every ~48 frames. So a game "second"
is 48 frames here, and the idle fight ended on time (the player still had 439 health).

## Link board (0xC64A0)

0xC64A0 is called from 0x18920 at boot. It prints one of "THERE IS NO COMMUNICATION BOARD!", "THIS IS MASTER SITE",
"THIS IS RELAY SITE", "THIS IS SLAVE SITE" or "THIS IS STANDALONE MACHINE", plus "Network Total Nodes", "Illegal
Nodes" and "Network Check Success". It reads 0x1A10001.., 0x1A14000.. (link board) and 0x5770B0..0x5770D8. Not yet
decoded beyond this. Each frame the player handler 0x27970 copies the robot state to the link block at 0x503318.

## All machines (parameter blocks 0x19270[id]; measured detail in docs/sections/machine_*.md)

Values are read from the ROM parameter blocks; offsets are explained in "Machine parameters" above. For ids 1-7 a
machine agent selected the machine, measured walk, walk start, jump, dash, turn and the three shots in two runs
that had to agree, and compared each value with its parameter. A separate checker re-ran them (claims re-checked /
corrected: id1 140/5, id2 96/11, id3 108/10, id4 72/9, id5 112/9, id6 62/10, id7 64/8, ids 8-9 64/10). In every
section the measured speed scalar obj+0x1C4 for walk, walk start and dash equals its parameter. The
per-frame displacement is that scalar times the stick command, and it drops below distance 70 (0x366B0). Ids 8/9 cannot be selected (cursor 0..7, select.md) and
were read from code only. The weapon names are the three 16-byte strings before the name (Fei-Yen's third begins with
byte 0x5D, shown as "]").

| id | name (+0x6BC) | weapons (+0x68C / +0x69C / +0x6AC) | health +0x44C | walk fwd/back/side | jump vy +0x614 | gravity +0x62C | dash fwd +0x570 | dash heat per dash / max | detail |
|---|---|---|---|---|---|---|---|---|---|
| 0 | TEMJIN | BEAM RIFLE / BOMB / SWORD | 1000 | 2.9 / 1.7 / 1.78 | 1.8 | 0.03 | 3.2 | 30 / 120 | this file |
| 1 | VIPER2 | VULCAN / 7W MISSILE / HOMING | 520 | 2.3 / 2.5 / 2.6 | 2.05 | 0.03 | 3.0 | 60 / 120 | [machine_1.md](sections/machine_1.md) |
| 2 | BELGDOR | GRENADE / NAPALM / MISSILE | 1000 | 2.45 / 1.85 / 2.75 | 1.6 | 0.03 | 2.7 | 60 / 120 | [machine_2.md](sections/machine_2.md) |
| 3 | RAIDEN | BAZOOKA / G BOMB / LASER | 1400 | 2.4 / 1.5 / 2.1 | 1.6 | 0.03 | 2.8 | 60 / 120 | [machine_3.md](sections/machine_3.md) |
| 4 | DORKAS | FIREBALL / HAMMER / PHALANX | 1300 | 2.8 / 1.7 / 2.15 | 1.24 | 0.02 | 2.75 | 40 / 120 | [machine_4.md](sections/machine_4.md) |
| 5 | FEI-YEN | HAND BEAM / BOWGUN / \\] BEAM | 830 | 2.42 / 2.0 / 2.5 | 2.3 | 0.04 | 3.2 | 40 / 120 | [machine_5.md](sections/machine_5.md) |
| 6 | APHARMD | SHOTGUN / BOMB / TONGFER | 1100 | 3.25 / 1.65 / 2.2 | 1.6 | 0.03 | 4.2 | 30 / 120 | [machine_6.md](sections/machine_6.md) |
| 7 | BAL-BAS-BOW | RING LASER / F MINE / HAND BIT | 600 | 1.4 / 1.75 / 1.7 | 2.7 | 0.06 | 2.3 | 120 / 120 | [machine_7.md](sections/machine_7.md) |
| 8 | JAGUARANDI | R-WEAPON / L-WEAPON / RL-WEAPON | 3000 | 2.8 / 0.7 / 1.9 | 1.24 | 0.02 | 3.5 | 160 / 160 | [machine_8_9.md](sections/machine_8_9.md) |
| 9 | ZIG-RAHT (Z-GRADT, the final boss, per the user) | R-WEAPON / L-WEAPON / RL-WEAPON | 1600 | 2.0 / 1.9 / 1.9 | 1.7 | 0.03 | 2.2 | 160 / 160 | [machine_8_9.md](sections/machine_8_9.md) |

Health for id 8 is changed by robot_init 0x282F0 when 0x503AC0 is set (notes "Robot object fields", +0x1D0 row, and
docs/sections/machine_8_9.md). The per-machine weapon routines, projectile kinds and slot ranges differ per
machine; each machine section lists them.

## Linked versus (two boards; measured runs vs2-vs5, 2026-12-02)

**What was wrong.** VO copies its 0x700-byte link block to and from the link board's shared RAM with 16-byte
`ldq` / `stq` (0xF69B0 / 0xF69C0, called from 0x14C4-0x1520). The measurement build stepped the address of multi-word
accesses only for 0x11400000-0x1140FFFF (`m2_mmio_burst` in model2.c), so all four words went to one address and the
partner block never arrived (docs/sections/link.md, runs linkvs1/linkvs2). MAME maps the link RAM
0x01a00000-0x01a03fff, mirror 0x10000, with the BURST flag (J:/Motoraid/ref/mame/model2.cpp map, line 1069). The
fix adds that range to `m2_mmio_burst` (mbuild/src/board/model2.c).

**How to run it.**
1. Backups: `python tools/mkbackup.py <backup.bin> <out> 1` (MASTER) and `... 0` (SLAVE). This sets 0x1D00028,
   rewrites the checksum at 0x1D00014 and the copy at 0x1D0020C (link.md). Files used: work/scratch/link/bk_master.bin,
   bk_slave.bin (not committed).
2. `sh tools/runvs.sh <name> <frames> "<script b0>" J:/.../bk_master.bin J:/.../bk_slave.bin "<script b1>"`; board 1
   needs its own coin and start in its script, e.g. `1600-1606:in0=fe;1700-1706:in0=ef`.
3. Run vs4 used board-1 script `1600-1606:in0=fe;1700-1706:in0=ef;1690-1735:in2=bf;1756-1758:in2=fe` (right lever
   right, then right shot on the select screen) and board-0 script `3800-3900:in1=df,in2=df` (both levers up).

**Measured (run vs2, and vs4 unless noted).**
- Both boards printed their link ids ("id 01 of 02", "id 02 of 02") and set 0x503A7C = 1 (vs2: master f1626 at
  0x18C24, slave f1768 at 0xCE7B8).
- Game state 0x503A00 on both boards went ... 8 → 9 → 10 (vs4 master f2967 / f3109 / f3229, slave f2987 / f3129 /
  f3251). Run vs3 also reached 10 on both (master f2398, slave f3660).
- At state 9, robot 1's handler 0x5040D4 = **0x27D40** (robot_handler_link, control kind 3) and robot 0's 0x503AD4 =
  0x27970 on **both** boards (vs4 master f3109, slave f3129).
- The master's player held both levers up f3800-3900. Master robot 0 z (float at 0x503AE0) went −60.0 (f3790) →
  30.36 (f3850) → 58.5 (f3900). The slave's robot 1 z (0x5040E0) went −60.0 → −4.58 → 51.6 → 56.5 (f3950). The
  slave's robot 1 follows the master's robot 0 a few frames behind. The same holds the other way: master robot 1 z
  70.0 at f3950 = slave robot 0 z 70.0.
- **Why vs5 did not enter versus (code 0x18B10, runs vs4/vs5, 2026-12-03).** Game state 0 (gs0_wait_start) reads
  the partner's status word 0x5024F4. If it is not one of the idle values (0x10, 0x12-0x14, 0x50-0x52, 0x60-0x63,
  0x70-0x71, 0x90-0x91, 0xA0-0xA1, 0xFE-0xFF by the tests at 0x18B4C-0x18BD4), the board goes to **state 1**, the
  challenge screen: 0x503A7C = 1 (versus) preset at 0x18C24, timer 0x503A10 = 0x293. Otherwise the master starts 1P
  play (state 3, status 0x23) and the slave does so only after 5 frames of waiting (0x504C98 > 4). With both
  coins on the same frame, which board sees the other "playing" first depends on link timing: in vs4 the master took
  state 1 (f1626, pc 0x18C40) and the slave state 3; in vs5 the reverse (slave state 1 at f1626). On the challenge
  screen lever right (bit 6) sets 0x503A7C = 0 (state 1 code, link.md). vs5's slave script held the right lever
  f1690-1735 for the select screen, so the slave declined versus and both boards fought the CPU. Not a build fault.
- **Repeatable versus start.** Give the slave its coin later, so the master is already playing: board-1 script
  `1900-1906:in0=fe;2000-2006:in0=ef` (no lever). Runs vs6, vs7, vs8, vs9: all four entered versus (robot 1 handler
  0x27D40 on both boards). The slave's state sequence was identical in vs6 and vs7 (1 at f1926, 2 at f2060, ... 10 at
  f3532). The master's frames shifted: it left the select screen at f2000 (vs6) / f1954 (vs7), at pc 0xCE754, because
  0xCE1E0 also ends the select screen when the partner's status is 0x21 (0xCE728-0xCE734). The two processes are not
  frame-locked, so the same slave event lands on different master frames.
- **Versus stage pick.** Leaving the select screen with 0x503A7C != 0, the master sets 0x503A84 = table 0x19340[rng_next
  & 7] (the table holds 0..7) and sends it with status 0x24 at block +0x008 (0xCE760-0xCE78C). Measured: vs8 2
  (master f3196, slave copied it at f3264), vs9 7 (f3263 / f3264).
- **Fight agreement.** Master both levers up f4300-4400: vs8 and vs9 gave the same robot-0 z (−60.0 at f4290, 58.50
  at f4400) and the slave's robot 0 z 60.0. vs6 and vs7 started from other positions (z −50.0 / −100.0 at f4290;
  cause **not established**) but moved the same distance, +100.32 by f4400, then −2.0 by f4450. In every run the
  remote robot on each board followed the other board's robot 0 (e.g. vs6 master robot 1 z 60.0 / 62.0 at f4400 /
  f4450 = slave robot 0).

## Bot (mbuild/src/bot.c, M2_BOT=1, added 2026-12-03)

User request: a bot that plays Virtual-On (Temjin) from the game's own RAM state, modelled on the Gunblade NY
autoplay (J:\gunblade-tps\src\autoplay.c: targets from the game's hit-test tables, incoming shots first). It plays
only in the fight (state 10) and on the continue screen (state 14, below); the first coin/start come from M2_SCRIPT. tools/runbot.sh <name> <frames> runs it on board 0 of
two linked boards (log <name>_bot.txt). Techniques named by the user: **jump cancel** (jump, then guard = levers
inward while rising) and **watari dash** (dash, then the opposite direction + turbo).

- Jump cancel, measured (runs jc3/jc6/jc10/jc20, jump f2450-2452): inward at f2453 (still action 22) is ignored; inward
  from f2456 / 2460 / 2470 gives action 29 the same frame, landing (25) 1 / 3 / 7 frames later, standing 0 at f2476 /
  2482 / 2496. During the rise (23) the yaw obj+0x184 equals the angle to the opponent obj+0x84 every frame (jc3).
  After the cancel the yaw stops following (jc10: 37 from f2460 while the angle went on to 2024). Run jcT1 (turned away
  first, jump at f2530, cancel at f2538): the yaw moved 26062 → 21555 → 13939 toward the opponent and stopped there,
  short of it (about −1164): cancelling too early leaves the turn unfinished, which matches the user's "a small amount
  of time must take place between the two for the robot to complete a rotation".
- Shots: a 1-frame press did not fire (bot2 f2398); 3 frames do.
- bot runs (repeatable: bot1 and bot2 logs identical up to f4000). v1 (strafe, jump-cancel to re-aim, dodge by an
  instant watari cancel when a shot was within 150): bot1 survived the stage-1 round (734/1000) but never hit; with
  3-frame shots (bot3/bot4) it won stage 1 (KO f5225, f9221) and lost the first stage-2 round (f11502, Dorkas):
  most hits landed while it stood in action 32 right after an early cancel (bot5). v2 (closest-approach prediction of
  each enemy shot, side dash off its path, dash shots, cancel only when no shot is coming): bot6 won stages 1 and 2
  (f3819, f8031, f10408) and lost at stage 3 (f12241). The user notes the CPU gets harder and more active stage by
  stage.
- Continue (user request): in state 14 the bot presses start (in0 bit 4) 3 frames every 60, and a coin (in0 bit 0) 20
  frames after a press that left the state at 14 (no credit). Run cont1 (22000 frames, M2_WW on 0x503A00 / 0x503A80 /
  0x503AB0 / 0x1D00038): loss at stage 3 f12241, state 14 at f12783, coin f12807 (0x1D00038 = 1 at 0x39BC), start
  f12844 (0x1D00038 = 0 at 0x3B78, state 0, 3, 4), stage 3 fought again and won (f17279); loss at stage 4 f20821,
  coin f21294, start f21331, state 0, 3, 4 again.
- v3 (2026-12-03), from docs/sections/aim_block.md: shoots when the lock flag obj+0xA0 is 1 (locked shots home on
  the opponent whatever the yaw); when an incoming shot is one Temjin's C destroys (matrix 0x566BA0, M[enemy<<8|13]
  bit 0) and C is ready (obj+0x1DF bit 0), it fires C (both shots) instead of dodging; when unlocked and off by more
  than 0x1FF it stick-turns toward a spring-filtered aim yaw (Gunblade's spring k 0.04, d 0.9), choosing each frame
  raise / release / lower by simulating the hold counters obj+0x114 / +0x124 forward with the measured turn model.
  Run v3a (16000 frames): stages 1 and 2 won (f5140, f10039, f13157; v2 bot6: f3819, f8031, f10408), locked on
  11173 of 11473 fight frames. M2_BOTV2=1 restores the v2 rules.
- Genes: every bot tuning value is a gene (bot.c G[]: hit_r, lookahead, jump_ad, jc_ad, jc_t, strafe_t, dash_safe,
  dash_t, shotlock, dashshot, dashlock, block, turn, spring_k, spring_d, dodge), read from M2_BOTP=<file>. For machines
  other than Temjin the turn model takes the same offsets from that machine's parameter block 0x19270[id]; that the
  turn code reads them for every machine is **not checked**, and blocking is Temjin-only (its C kind 13).
- Machine select: with M2_BOTMACH=<id> the bot moves the select cursor (block 0x51C5B0 + 0x54·n, cursor +0x48,
  cooldown +0x4C) to the id's cursor (inverse of 0xC9EB0) and confirms with the right shot (select.md). The bot acts
  only in mode 4 (0x5039F4 & 15, the game): attract uses the same 0x503A00 numbers (headless run vb1 saw state 4 at
  f908 in attract).
- Bot against bot (user suggestion): tools/runvsbot.sh <name> <frames> <id0> <id1> [genes0] [genes1] runs a linked
  versus game with a bot on each board. Run vb1 (Temjin against Viper2, 12000 frames): both boards entered versus
  (state 10 master f2434, slave f2412), Viper2 won 2 rounds to 0 (dealt 2247, taken 885); the loser's board went
  through continue (13, 14, 0, 1) and versus started again (fights at f5700 and f11378).
- Self-improvement (user request "like quake 3"): tools/evolve.py keeps a population of gene files, plays bot-vs-bot
  versus games with random machine pairs (every bot two games per generation), scores each bot as damage dealt −
  damage taken + 500 per round won − 500 per round lost, keeps the better half and fills the rest with children
  (each gene from one of two rank-picked parents, then mutated). State in work/evolve/ (pop.json, log.tsv, best.txt).
  Linked versus is not frame-locked, so a game's result varies between runs: scores are noisy.
- Evolution run 1 (5 generations × 8 bots, 12000 frames, random machine pair per game; work/evolve_run1): best
  scores 3982, 5934, 6378, 5127, 4037. The machine matchup decided most scores (for example m0 against m3: 2711 /
  −2560), and the score is zero-sum, so no trend shows. Run 2 puts both bots of a game on the same random machine.
- Challenge screen (user: the bots must press engage at "enemy is approaching"): in state 1 the bot holds the lever
  left (bit 7, 0x503A7C → 1) if versus is not chosen, then presses the right shot 3 of every 10 frames once
  0x503A10 ≤ 0x27F (link.md, 0x18CB0). Run vb2: the challenged board left state 1 after 81 / 81 / 88 frames (f1926 →
  2007, 3955 → 4036, 6394 → 6482); without it (vb1) 134 and 719 frames.
- Opponent down (user: a downed enemy cannot be hit, and standing next to it is bad because it can get up and hit
  you): while the opponent's action is 19, 20, 21 or 26 (damage_detail.md; shot presses during 20 give the wake-up
  attacks 38/39/40, weapons.md) the bot does not shoot, and walks back (both levers down) while obj+0x7C < gene
  down_dist (100). Run far1: the CPU was down at f3435-3600 at distance 108-183, the bot strafed and held fire.
- Distance (user: staying far away is bad, shots are less accurate at a distance): beyond gene far_dist (200) the bot
  walks forward (both levers up) instead of strafing. Run far1 (16000 frames, against the CPU): stages 1, 2, 3 won
  (f4868, f7560, f10375, f13113), stage 4 from f13562; v3a had reached stage 3 at f13606. Distance histogram (50-unit
  bins) moved from mostly 150-450 (dn1) to mostly 50-250.
- Evolution run 2 (6 generations × 8 bots, same machine per game; work/evolve): the same bot (index 2) ranked first in
  5 of 6 generations. Benchmark (work/scratch/bench.py, its best.txt against the default genes, machines 0/1/4/5,
  each on both boards, 12000 frames): best total +284, rounds 9 won / 11 lost, so no clear gain. Board side: the
  best genes scored better on board 1 (slave) than on board 0 for every machine (sums +4077 against −3793); the cause
  is **not established**. So evolve.py now plays each pairing twice with the boards swapped.
- Weapons (user: use every weapon to the maximum, the screen bars show each weapon's charge; guard attacks are strong
  lobbing homing shots that usually stop you, but not when done while walking; centre weapons are usually the
  strongest, right ones rapid fire or spread, left ones good homing). The bar is gauge % = (max − heat)·100 / max and
  a weapon can fire when ready bit 0 is set (heat ≤ max − cost, weapons.md). The bot, when locked and able to shoot,
  fires the ready option with the highest weight gene: w_r, w_l, w_c (plain) and w_gr, w_gl, w_gc (guard attack =
  levers inward + the shot, action 14, special_shots.md). Guard attacks only from a sideways walk (action 16 while
  strafing) and closer than gene guard_dist (200).
- Guard attack from a walk, measured (Temjin, run2.sh, M2_WW on action and x / z): forward walk then L guard (gwk) or
  R guard (gfR): action 14 f2452-2512, z 30.4 → 31.8 by f2455 and then still (stops). Sideways walk then R guard (gsR)
  or L guard (gsL): x kept moving 70.3 (f2450) → 97.8 (f2475) during action 14, then action 16 again at f2512 (no stop
  through action 0). Sideways walk then C guard (gsC): action 14 f2450-2528, x held at 68.8 at once. So "without
  stopping" holds for the R / L guard attacks from a sideways walk, which slide about 25 frames; action 14 still
  lasts 60 frames.
- C damage, measured (cdm1): a plain Temjin C hit on the CPU wrote +0x4A = 20 (0xBF0D4) and health 1000 → 980
  (0x34470); a plain L hit (cdm2) 100 (1000 → 900). With the table (kinds 13-18 base 20) Temjin's C is its weakest
  weapon in damage; its use is blocking (aim_block.md). Other machines' damage tables were not read.
- Runs (16000 frames, against the CPU): wp1 (guard attacks with the top weights, from any walk) spent 3240 of 4582
  stage-2 frames in action 14, dealt 22 there and lost stage 2 (f12158); wp2 (guard only from a sideways walk)
  won stages 1 and 2 (f4597, f5712, f9377), lost stage 3 (f11651), 18 guard attacks, dealt 3746, taken 2432 (far1:
  4359 / 1225 over its 16000 frames).
- Bravery (user: being brave is more effective than running away, and looks cooler): forward-dash attack (both levers
  up + turbo, in1 = in2 = 0xDD as in run dsfwd, then the R shot in the dash: Temjin kind 8 ×2) when locked, R ready
  and fd_min ≤ distance ≤ fd_max (genes 60 / 250, cooldown fd_cd 120; no watari cancel for it); far_dist default 150;
  the evolution score counts damage taken half (dealt − taken/2). Run brave1 (16000 frames, against the CPU):
  stage 1 won at f3282 / f4975 (wp2: f4597 / f5712), stage 2 one round lost (f7520) and won (f12185), stage 3 lost
  (f14679); dealt 4827, taken 2798. Evolution run 3 (old genes) was stopped at generation 2 (work/evolve_run3).
- Close quarters (user: within close range hold the guard, the inward lever combination; one can then slide left /
  right somehow, perhaps by holding a lever in the slide direction). Measured (run2.sh, walk forward f2400-2449,
  inward from f2450, CPU at distance 31): action 11 from f2456. Inward held (cq0): the robot stood in 11 until f2540
  (CPU moved off to about 99). Levers changed at f2500 to both right (cqR), both left (cqL), left right + right
  down-left (cqa) or left right + right up-left (cqb): action 11 ended at f2508 (action 0) and the robot walked (x
  ±1.5 per frame, or diagonally back / forward). So none of these slid while guarding; how the slide is done is
  **not established**. The bot now holds the levers inward while the R or L close bit1 is set (Temjin ranges 55 / 15;
  C's 100 is left out) and, after gene cq_hold (20) frames in action 11, presses R or L (close counter, actions 12 /
  13). Run cq1 (16000 frames, against the CPU): stages 1-4 won (f3282, f5296, f7568, f10188), lost at stage 5
  (f15220); 5 guards, 3 counters (action 12); dealt 4286, taken 2203. Evolution run 4 stopped at generation 0
  (work/evolve_run4) to restart with these genes.
- Guard slide, more inputs tried (user: try the inward diagonals). Same set-up, switch at f2500: both levers inward +
  up (cdUU 9f/5f: walked forward), inward + down (cdDD af/6f: walked back), mixed (cdUD 9f/6f, cdDU af/5f: action 0 at
  f2513, turned, x ±1.1); turbo with the levers still inward (cgT bd/7d for 6 frames: no change, action 11 to f2540);
  only the left lever inward (cgL bf/ff: walked right), only the right (cgR ff/7f: walked left), left lever up with
  the right inward (cgLu df/7f: walked diagonally). Every changed input ended action 11 at f2508. Switching at
  f2462 with the CPU at distance 23-26 (ceR both right, ceDD inward + down, ceL left lever only) ended it at f2480
  (24 frames from entry) and then walked. No input tried slid while staying in action 11; whether the game has a
  guarded slide is **not established** (no run had the opponent attacking during the guard).
- Score (user: winning by time over is less cool than a quick victory): evolve.py now gives +700 per KO win (the
  opponent's health in the bot log reaches 0) plus (3600 − frames from the round's first fight frame to the KO) / 6,
  +200 per round won on time (counted wins 0x503AB0 = 3 minus KOs), −500 per round lost, plus dealt − taken/2. On
  older runs: cq1 4 KOs (speed bonus 1462); vb1's Viper2 side 2 wins, 1 of them a KO. Run 5 continues from its
  generation 4 with this score.
- Line of sight (user: the reticle on the screen does not mean the enemy can be hit; the bots circled to keep the
  lock and shot at barriers). The lock rule has no visibility test (aim_block.md). The bot now computes the floor
  height as floor_height 0x70230 does (cell (int)(x + 512.0) >> 1, plane index byte from the copro data-ROM window
  that floor_map_select chose, plane record at *(0x51BB24) + 20·index in the data ROM). Check, run fl1 (12000
  frames, stages 1-4): the bot's value at the robot's position equalled the game's floor obj+0x154 in all 6757 fight
  frames. Line of sight = the floor along the line from robot y + los_h to opponent y + los_h, every 2 units, never
  above it (projectiles end when the floor ahead is above them, 0x6FA10); los_h = 11.5 (pbD3300: C at y 11.53 and R
  at 11.99 over floor 0). Without it the bot does not shoot (plain, guard, dash, forward-dash) and walks in instead
  of strafing. Run los1 (16000 frames, against the CPU): stages 1-5 won, all by KO, no round lost (f3282, f5776,
  f8157, f10711, f13681), stage 6 from f14128; dealt 5323, taken 2608; 740 frames locked without line of sight.
- New robot on a continue (user: when you have to continue pick a new robot). Each entry to the select state (4) after
  the first moves the bot's machine to the id after the one last confirmed (0x503A98), cycling through 0..7; the
  first pick is still M2_BOTMACH. M2_BOTKEEP=1 keeps the machine (evolve.py sets it, so both bots of a game stay on
  the same machine). Check, run nm2 (bot with all weapon weights 0, so it loses): continue state 14 at f6989, select
  at f7052, cursor moved to 4 (id 1), 0x503A98 written 0 -> 1 at f7133, fight from f7830.
- All robot pairs (user: run evolution matches for every combination of robots, not all at once). From generation 15
  each generation of evolve.py plays all 64 robot pairs (mirror matches included), 8 games (16 emulators) at a time.
  Board 0 of game (m0, m1) gets bot (m0 + m1) % 8, board 1 bot (m1 + 3·m0 + 1) % 8, through a random relabelling, so
  each bot plays 16 games: every robot once per board, against every opponent robot once per board.
- Jump shot (user: jump sometimes to fire over the top of cover at an enemy behind it; risky, but it can also avoid
  being hit). A shot pressed while rising (23) is fired at the apex (special_shots.md). Runs jh0-jh7 (M2_BOTJTEST=1:
  the bot only jumps and presses R 20 frames later, every 120 grounded frames; M2_BOTMACH = id; M2_WW on obj+0xC and
  the projectile slots): apex above the take-off floor (all at floor 0) id 0-7 = 53.10 / 69.02 / 41.87 / 41.87 /
  37.82 / 64.98 / 41.87 / 59.40; first jump R shot spawned at 62.27 / 75.71 / 47.82 / 47.14 / 39.72 / 76.35 / 50.84 /
  74.12 (spawn writers: 0x9EF00 for ids 0, 2, 3, 5, 6; 0xA3A78 id 1, 0xAD6DC id 4, 0xB7518 id 7). Take-offs from
  other floor heights were not measured. New state JSHOT: when locked, not down, no line of sight from the ground but
  one from that spawn height above the robot's floor (obj+0x154) to the opponent's shot height (los_h), the bot jumps
  (outward 3 frames) and presses the ready weapon with the highest weight while rising, at least 20 frames after the
  jump (as in spcjRa); no cancel. Genes jshot (switch), jcd 120 (frames between such jumps) and jdodge 0.3 (share of
  dodges made as a jump instead of a side dash, a fixed-seed generator keeps runs repeatable). Run jp1 (16000
  frames, against the CPU): 13 jumps (12 over cover, 1 dodge), damage dealt 1286 and taken 1206 during them (each
  jump about 209 frames); stages 1-4 won by KO, a round lost at f12021, then won at f14615. Totals dealt 4733, taken
  2478, score 8337 (los1 without jumps: 5323 / 2608, no round lost, score 9119): jumping costs about as much as it
  deals here, as the user said it is risky.
- Weapon damage per machine (user: Temjin's centre weapon is weaker, most other robots' is strong; Apharmd works like
  Temjin). With w_c 0.1 the bot never fired a plain C (the pick needs a weight above 0.1). Runs wt<id><w> (8000 frames
  against the CPU, gene files work/scratch/wt_r|l|c.txt: only that weapon, no guard / dash / forward-dash / jump shots
  or C block), opponent hp drops in the bot log:

  | id | R hits, per hit, per s | L | C |
  |---|---|---|---|
  | 0 Temjin | 11, 138, 19.8 | 6, 128, 8.4 | 24, 61, 16.9 |
  | 1 Viper2 | 30, 56, 24.8 | 7, 156, 12.9 | 3, 258, 9.2 |
  | 2 Belgdor | 11, 100, 12.0 | 4, 230, 11.5 | 10, 133, 18.0 |
  | 3 Raiden | 6, 191, 13.7 | 9, 125, 13.5 | 1, 500, 6.0 |
  | 4 Dorkas | 14, 91, 14.6 | 5, 183, 10.0 | 5, 195, 10.6 |
  | 5 Fei-Yen | 41, 34, 15.5 | 14, 118, 21.4 | 5, 167, 9.1 |
  | 6 Apharmd | 23, 67, 22.2 | 10, 105, 12.5 | 6, 255, 23.4 |
  | 7 Bal-Bas-Bow | 24, 62, 18.4 | 10, 103, 12.6 | 15, 99, 19.1 |

  Single runs with few hits (a "hit" = one frame with an hp drop), so rough. Apharmd's C measured the highest here,
  which disagrees with the user's remark (6 hits only). Temjin's C did 61 per hp drop, not the 20 of +0x4A in pbD3300
  (**unexplained**). The bot now scales the R / L / C weights by these values relative to the machine's best (WDPS,
  wweight); w_r / w_l / w_c default 1. Check (wc0/2/6/7, default genes): presses R / L / C = Temjin 46 / 0 / 0,
  Belgdor 36 / 2 / 17, Apharmd 31 / 0 / 16, Bal-Bas-Bow 17 / 0 / 5. Temjin's R is ready nearly every time, so its
  L and C stay unused.
- Bomb shell as cover (user: Temjin's and Apharmd's L is a large bomb whose shell blocks enemy shots, portable
  cover; the CPU Apharmd throws it everywhere). L kinds: Temjin 1-5, Apharmd 0x8B. In the end state the age counts
  down from 179; 0xBF1D0 reads the data-ROM float table 0x2BE7490[age] as the shell radius against robots: 15.7 at
  ages 179-171, growing to 43 at 152, 47, 58, then 73 from age 133; flag bit 11 at age 48 stops the tests. Runs bm0 /
  bm6 (L only, M2_WW on both slot arrays): every enemy shot ended by 0xBE9AC (8 against Temjin, 24 against Apharmd)
  lay within the table radius + about 5 of the bomb centre (up to 77 at radius 73, 40-45 at radius 43), ages 158 down
  to 58. The bot (Temjin / Apharmd, gene bomb) throws L first when no shell of its own is live, then walks into the
  shell (forward = toward the opponent, right = (uz, -ux)) to within cov_in (0.5) x the radius; it skips a dodge when
  it stands inside the radius the shell will have when the shot arrives and M[shot<<8 | bomb] bit 1 says the shell
  destroys it, and no forward-dash attack while a shell is live. Runs, 16000 frames against the CPU, score (evolve.py):
  Temjin 5032 with the bomb rule (cd0) / 7898 without (nc0); Apharmd 3140 (cd6) / 4639 (nc6). Shell live 1891 / 1087
  frames, the bot inside 762 / 255, a destroyable shot incoming while inside 54 / 13. Single runs; in these the rule
  lost score.
  User correction: the shell is an explosion, not a shield (do not go into it), but it is fine to throw it right in an
  enemy's face, and your own shots never hurt you. The walk-in, the dodge skip and the forward-dash block are gone. The
  bomb gene now throws L first when no own shell is live and the opponent is no farther than the flat landing distance
  + 73 (Temjin kind 1: age 30 x 3.0 = 90, weaponsW2; Apharmd 0x8B: age 35 x 4.5 = 157.5, machine_6.md sl1). Runs cx0 /
  cx6 (16000 frames, c_air off): Temjin 6748 / Apharmd 2741 against 7898 / 4639 without; in reach 4035 / 8124 frames.
  Why the score dropped is **unknown** (an earlier note here said throwing L first "costs R / C shots"; the user
  pointed out that each weapon has its own energy, and that claim was never measured). What the code shows: the
  weapons share one shot state obj+0x170, a new R / L shot starts only at state 1, the L throw holds state 3 for 42
  frames, and an R press during it is queued and fired after it (weapons.md, sh5a; L during R: sh4b). The bot presses
  only at state 1, so it never queues a shot. The bomb gene is now 0 by default (L is still thrown when the normal weapon pick chooses it); evolution may switch it on.
- Walls (user: the bots kept trying to close in on each other from both sides of thin walls and looped instead of
  going around). The close-quarters guard now needs a line of sight (close range alone went through walls). With no
  line of sight the bot tries points 20, 40 .. 200 to its right and left (right = (uz, -ux) for the direction to the
  opponent), nearest first; a point counts when the floor along the way stays below the robot's floor + los_h and it
  has a line of sight to the opponent; the bot walks sideways to that side and keeps it until the line of sight
  returns; with no such point it walks in as before (detour_side). Versus runs, 12000 frames, previous build (dto) /
  this one (dtn), frames without line of sight and the longest such streak, board 0: Temjin-Apharmd 2053 / 444,
  413 / 106; Belgdor mirror 4087 / 1682, 2642 / 192; Dorkas-Viper2 2518 / 849, 198 / 80.
- Queued shots (user: queue every weapon; the bot decides its next weapon while it is firing; each weapon has its own
  energy). M2_BOTQTEST=xy[w] (x, y in r / l / c / n; w = strafing right): press x, then y 15 frames later, 3-frame
  presses, every 200 frames; runs q<xy><id> standing and q<xy>w<id> strafing (same results), M2_WW on obj+0x170,
  +0x180 and the projectile kind bytes. The second weapon fired earlier than it would if pressed after the first
  ended: R->L and L->R on ids 0, 2, 3, 5, 6, 7 through queue codes +0x180 = 5 / 6; ids 1 and 4 fired L->R, L->C, C->R,
  C->L at once with no code; C->R / C->L also on ids 3, 5, 7; Belgdor L->L. R->R, R->C, L->C (ids 0, 2, 3, 5, 6, 7) and
  C->C did not fire. Table QOK in bot.c. The bot (gene queue): 15 frames after a plain shot, while that shot is still
  running (state 2 / 3), it presses the ready weapon with the highest weight among QOK; one queued shot only (a
  further R press while the R shot ran wiped the queued L, run qy0 f2121-2156). The first shot is now chosen by its
  weight plus the best weight that can be queued behind it. Runs, 12000 frames against the CPU, score (evolve.py),
  ids 0-7, without queue (qo) / pair choice (qp): 3451 / 4795, 2660 / 4235, 5153 / 4773, 5304 / 4903, 3691 / 3724,
  3024 / 3400, 2780 / 2892, 4282 / 2227; total 30344 / 30951 (single runs). States 4 / 5 (queued) appeared on every
  machine. Bomb with queued shots (qd0 / qd6): Temjin 7084 (4 won, none lost) against 4795 without the bomb, Apharmd
  2773 against 2892; the bomb gene is on again by default.
- Boredom (user: the AI needs a boring rating so it does not do the same thing too many times in a row; it got
  caught in jumping loops). Jump chains (jump starts less than 260 frames apart) in the qp runs reached 28 (Bal-Bas-Bow,
  mostly jump turns) and 15-16 jump shots in a row in bot-vs-bot runs (dtn22). Each move start adds 1 to its rating,
  which halves every bore_hl frames; a move whose rating is at or above bore_max is skipped (dodge: a jump when dashes
  bore it, no dodge when both do). With separate ratings for jump turn and jump shot (hl 240, max 2.5) the bot
  alternated them (chains up to 13, dtb22); one shared jump rating (hl 600, max 2) brought every longest chain to 2-4
  (bp0-7, dtc06/22/41); jumps per 12000 frames 18-21 against the CPU (19-63 before). Scores (12000 frames, ids 0-7,
  before / shared): 4795 / 4440, 4235 / 7548, 4773 / 6594, 4903 / 4594, 3724 / 3442, 3400 / 3005, 2892 / 3932,
  2227 / 2812; total 30951 / 36368 (the before runs had the bomb off; single runs).
- Retire and rejoin (user: every 10 or so rounds, random, a losing bot does not continue and the winner goes on to
  try to complete the story; the loser rejoins after a while; the game on its hardest difficulty). M2_BOTRETIRE=1:
  versus rounds = fight entries with 0x503A7C set; on the continue screen after a lost versus, once the count reaches
  a random 5-15, the bot presses nothing, then after a random 3600-10800 frames out of the game inserts a coin and
  presses start (fixed seed per board). Hardest difficulty: GAME DIFFICULTY 0x1D00021 = 2 (VERY HARD, D = 30,
  cpuai.md); tools/mkbackup.py takes it as a 4th argument and rewrites the checksum; work/scratch/link/
  bk_master_vh.bin / bk_slave_vh.bin; runvsbot.sh uses them with BKS=_vh. Run rt1 (70000 frames, Temjin vs Apharmd):
  board 1 retired at f19603, board 0 then fought the CPU alone (0x504DBC = 216 = 30 x 8 x 18/20 in its first CPU
  fight, 960, 1728), board 1 rejoined at f24756 (after 3916 frames) and the versus resumed at f26962; board 0
  retired at f53548, board 1 fought the CPU (864, 1920, 1920) and board 0 rejoined at f61682.
  Fix (user: P2 stopped playing after its break but still challenged): the coin alone puts the board back into the
  game (rt1 f24756, challenge state 1), but the bot counted itself back only after a start press 100 frames later,
  so it gave no input through that whole game (no bot log f19604-29419). Now the coin press ends the break and the
  normal challenge handling takes over. Run rt2: board 1 rejoined at f26523 and its log resumes at f26543 (fight
  f26973); board 0 rejoined at f60373, log from f60375.
  Rest (user, 2026-12-03: not enough rest before coming back; wait for game overs and continues to challenge): the
  1-3 minute wait is gone; the resting bot stays out until the partner status it receives (0x5024F4, still updated
  in attract) shows the partner's continue screen (0x14 after 0x63) or a game end (0x13, or 0x10 = attract), then
  coins in. Statuses measured in run rz1: lost CPU fight 0x41, 0x14, 0x62, 0x63 (state 0xC), 0x14 (states 0xD-0xE);
  won 0x40, 0x60, 0x61, 0x32; game ended without continue 0x14, 0x13 (state 0x1A), 0x10. Run rz2 (90000 frames,
  Temjin vs Apharmd, VERY HARD): board 1 out f20994-34521 (13527 frames), board 0 out f62301-71250 (8949; rz1 /
  rt1 took 3916). Both coins landed on the partner's continue screen; the partner continued, went to the challenge
  screen (status 0x21) and a versus followed (both 0x31, result 0x40 / 0x41).
- Learning while playing (user, 2026-12-04: the bots should learn as they play, not only in evolve.py runs; the pool
  starts from the current defaults, each gene set plays 4 fights in turn, one pool per board). Before this the watch
  windows used fixed default genes; only the boredom ratings changed during play. M2_BOTLEARN=<dir> (bot.c
  learn_tick): at each fight start (state 10) the bot reloads <dir>/genes.txt when its time stamp changed ("gen",
  "member", then the genes); after each fight it appends to <dir>/results.txt: frame, gen, member, damage dealt and
  taken (obj+0x1D0 drops over the fight frames), KO, frames to the KO, result (0x503AB0 = 3 won / 4 lost one frame
  after the fight state ends, at state 0x15: runs bx03 (versus) and lc0 (CPU)), own and opponent machine, versus.
  tools/learn.py <dir> keeps the pool (state.json): the defaults plus 7 copies mutated at 0.5 (evolve.py's start),
  each member scored by the mean of evolve.py's fight score (now evolve.fight_score) over its fights; after all 8,
  the better half stays and breeds the rest (evolve.py's rule). Only the genes in evolve.py GENES change (fd_far,
  blast, cover, the C steer genes stay at their defaults). log.tsv: "fight" and "fit" lines. watch.ps1 starts a
  learner per board (work/play/b0/learn, b1/learn) before the boards.
  - Run lrn1 (120000 frames, Temjin vs Raiden, VERY HARD, retire on): both boards finished generation 0 (38 / 39
    fights; best / mean 1366 / 776 and 1060 / 456). Against evolve.score of the same logs the totals agree except
    for 3 fights where a new round began with lower health than the last frame of the previous one: evolve.score
    counts that drop as damage, learn_tick does not.
  - Fix (review workflow wf_9a6c4d5a-1db): results.txt has CRLF line ends, and learn.py read it in text mode while
    keeping a byte offset, so a backlog was partly read twice (lrn2: frame 115559 counted twice); it now reads bytes.
- Training viewer (user, 2026-12-04: a futuristic program for the training progress, in-engine with game assets;
  cool graphs and bars more than raw numbers, but based on the real data; game font and HUD only; its own exe).
  mbuild/work/trainview.exe [--assets prefix] [--scale n] <learn dir 1> <learn dir 2> (src/trainview.c): the game's
  2D layer and flat polygons through src/video/m2video.c, with a snapshot of the game's char RAM, palette, colour
  tables and data ROM 0x2E00000-0x2FFFFFF (tools/trainview_assets.sh: linked bot fight, M2_DUMP at f2500; M2_DUMP now
  also writes xlat and data; files in work/trainview/, game data, not committed). Per board: generation (big timer
  digits), the 8 pool members as health-gauge bars (length = mean score within the pool's range, the one playing in
  the enemy-bar colour, its number blinking at the HIT!! cadence after a new fight), fights played as weapon-gauge
  pips, mean scores in the distance-readout digits (red set when negative), a bar graph of each finished generation's
  best (player colour) and mean (weapon colour) plus the live generation, and the last 3 fights (font D, damage dealt).
  Assets measured by workflow wf_2bdaf003-3a7 (work/scratch/trainview: renderer spec, font_table.txt, hud_table.md):
  - Fonts: C (yellow 8x16, table 0x2EA10D0, | 0xC000, ascii 0x20-0x5F), D0-D3 (variable width, tables 0x2EA11D0 /
    14D0 / 17D0 / 1AD0 from prog 0x1D260, entries {ptr, width}, name = cell | 0x8000). Big timer digits 3x4 tiles
    (0 = C509-C514 .. 9 = C567-C572); distance digits 1x2 (chars 0x600.. / 0x610.., | 0x8000 or | 0xC000).
  - Briefing grid: layer 3, 2x2 block B657 B300 / B65A B65B (f2200); drawn here without bit 15, since with it the
    grid lines drew over the bars. Chars and palettes of all of these were identical at f2200, 2400, 3000, 3500.
  - Gauges are polygons, not tiles (window 9, run gc f2500, th / luma now in the scratch POLYDUMP): backing th0
    0x80C0 th3 0 luma 255, 1-px outline th0 0x00C0 th3 0 luma 254, fill th0 0x00C0 luma 255 with th3 0x2240 (player
    health), 0x7040 (enemy health), 0x0040 (weapon gauges).
  - Machine names: ids 0-7 select.md, 8 JAGUARANDI / 9 Z-GRADT machine_8_9.md (table 0x192A0).
  - Ladder progress (user, 2026-12-04: a tall bar graph in the middle, best stage reached). bot.c writes <learn dir>/
    ladder.txt "best cleared": best = the highest 1P stage index 0x503A80 (0..9) seen at a fight entry, cleared =
    state 31 or 33 reached (a 1P match won at stage index 9, stages.md); read back at start, so it survives restarts
    (empty until the boards run this build). One bar per board in the 16-pixel gap between the panels (x 240-256,
    board 1 left): 10 gauge segments bottom-up, lit up to the best stage (player colour), all in the enemy colour
    once cleared. Checked with sample files (best 4 / cleared): 5 segments lit / all lit.
- C against a jumping opponent (user: a centre weapon from the ground is a good counter to a jumping opponent; gene
  c_air): C first while the opponent's action is 22 / 23 / 24 / 29. Runs ca0 / ca6 (bomb off): Temjin 5654 against
  7898 without; Apharmd identical to the run without (4639), so it did not change a decision there.
- Raiden's laser (user: Raiden's lasers need to be steered before firing; genes c_steer 1, c_tol 512, c_steer_t 60,
  c_lead 0). The C (action 1) projectiles, 8 x kind 73, take their heading from the yaw obj+0x184 at the spawn
  (0xA7EFC; the lock only sets the pitch) and do not home (kind 73 turn limits 0). The yaw does not move in action 1
  even with a stick turn held (runs rl_t0 / rl_t1: press f2300, turn held f2300-2340, yaw 0 in both), and the spawn
  is 20 frames after the press (runs rls1-3, all 55 lasers). Before: the bot pressed C whenever locked (lock kept up
  to |obj+0x84 - yaw| = 0x17FF); runs rlc1-3 (Raiden vs CPU, 20000 frames; opponent health drop within 70 frames of
  the spawn): 6 of 10 lasers within 0x200 hit, 5 of 53 outside; hits had a sideways miss of about 20 or less.
  Now Raiden stick-turns (turn_choice, standing) until the error is at most c_tol, then presses C; it gives up after
  c_steer_t frames. Runs rls1-3: 15 of 55 lasers hit (11 of 63 before), score 8425 (7434 before), damage dealt 13810
  (12713). The opponent keeps moving during the 20 frames, so 33 of the 55 still spawned more than 0x200 off. A
  lead (c_lead 1: obj+0x84 + its 4-frame rate x (20 + distance / 13)), runs rll1-3: 12 of 46 hit, score 8893 with a
  wider spread between the runs (312-4910); not established, so off. Log line: + yaw, lz (live kind 73-78 slots),
  lzh (those with flag bit 10; the floor end sets it too, so it does not mean a hit).
- Turn choice (user: the bot jump-cancelled small turns and stick-turned big ones; it should be the other way
  around). Run jt1 (Temjin, old build): jump turns started just over jump_ad (4111-4187 most often) and reached the
  lock in 10-12 frames at any angle (up to 16168); stick turns ran up to |d| 11067 (245 of 442 stick frames above
  4096), because the stick branch also took actions 15/17 where the jump branch did not; stick turns of 6162-10815
  took 30-110 frames. The stick-turn model (aim_block.md, per machine parameters) gives 25-32 frames for 4096.
  Now: stick turn only for 0x1FF < |d| <= jump_ad; Raiden's laser steering (c_steer) is dropped above jump_ad; the
  jump turn starts in actions 0 and 15-17 (user: jump cancels are allowed when walking; outward levers start the jump
  in 0, 15-17, 0x381E4, moves.md). Runs jt7 (Temjin) / jt8 (Raiden): no stick turn above 4096 (max 3972 / 2967).
  User: it did not seem able to turn while walking. Run jt9 (log field br = branch taken in IDLE, bj = jump boredom
  rating): 1070 walking frames more than 4096 off and unlocked went to the plain walk branch, all with bj >= bore_max
  (2.00-2.62), so neither the jump turn nor the stick turn ran. Now the stick turn also takes |d| > jump_ad while the
  jump is bored. Runs jt10 (Temjin) / jt11 (Raiden): such frames 1070 → 59 / 62, all now in the stick-turn branch;
  walking stick-turn frames 38 → 77 (Temjin), 10 → 102 (Raiden). Single runs; results hp 480/1000 (jt10) and 0/692
  (jt11).
  User: jump turning cannot affect boredom, it is a critical strategy. Now the jump turn neither adds to nor is
  stopped by the jump rating (jump shots and jump dodges still are), and the stick-turn fallback above jump_ad is
  removed again. Runs jt12 (Temjin) / jt13 (Raiden): no walking frames left more than 4096 off with nothing turning
  (59 / 62 in jt10 / jt11), jump turns 13 / 17, no stick turn above 4096; hp 180/602 and 1090/1000 (single runs).
  User (2026-12-04): at close range the bots jump-cancelled to line up so much they were open to attack; small turns
  and aiming belong to the stick turn (which can shoot at the same time), jump cancels to big corrections. The lock is
  kept up to an error of 0x17FF (above), but the jump turn started at jump_ad (4096) whether locked or not, and
  nothing turned while locked. Now the jump turn starts only when unlocked, and while locked the bot stick-turns
  (turn_choice at P locked) once the error is past 0x1FF, added to the walk (forward: the turning side's lever lets
  go). Runs jt0/jt1 (Temjin v Raiden), joa/jna (Fei-Yen v Viper2), job/jnb (Apharmd v Belgdor), old / new build,
  14000 frames each: jump turns 169 -> 101, started while locked 105 -> 21, damage taken in a jump turn or the 30
  frames after it 3412 -> 1625; the locked share of fight frames 83.7% -> 80.6%. In the locked turn frames the yaw
  moved toward obj+0x84 in 1384 of 1388 (jt1); the error still grew in about half of them (the opponent circling
  close). Most lock losses left happen in dashes (31) and guard attacks (14), where the stick turn does not act.
  User (2026-12-04): lead the aim before entering a dash, even if it then dashes somewhere unexpected; planned dashes
  only (forward-dash attack, close-in dash, cover detour dash), dodges go at once; the spring for all turns (the
  locked turn now steers at the spring's aim too). State LEAD: stick-turn (the spring chasing the lead) until within
  0x1FF of the lead, then dash; given up on a threat, a lost lock, the opponent down, leaving the ground actions or
  after 62 frames (twice the turn model's 31 frames for the largest lead 0x1600 at P locked). Lead = the bearing to the
  opponent from the dash's midpoint, the dash taken along the led yaw, capped at 0x1600 from obj+0x84 (the lock is
  kept to 0x17FF). The dash displacement is measured from the bot's own dashes (start of 31 to the first frame out of
  31/32/34, robot frame at the start; not when hit): runs dl*: right +295, left -260, forward 188-314; no sample yet =
  no lead. bearing() matched obj+0x84 (median error 5-39 per run). Runs dlt/dla/dlb (the same 3 pairings) against
  jt1/jna/jnb: planned locked dashes that lost the lock 53 of 95 -> 36 of 76, but those lost within 10 frames (when the
  dash shot fires) 8 -> 25. At close range a dash past the opponent swings obj+0x84 by 18000-29000, beyond the whole
  lock window, so no lead keeps it; leads waited 17-24 frames on average, 80 of 134 reached the dash.
- Out of cover (user, 2026-12-04: if your shots are blocked by an obstacle, move out of cover while firing). Runs dl*
  (3 pairings): 14304 locked frames with no line of sight, 7037 of them in a guard attack (action 14) from a stand
  behind the cover. Now, behind cover with a detour side: walk the detour, and fire the guard attack only from that
  walk (it keeps sliding out, runs gsR / gsL); with no detour side, the guard attack and dash as before. When the line
  of sight returns from a detour, the strafe continues in the detour's direction (before, it could turn back in: 26 of
  116 regained sights were lost again within 30 frames). Runs cv* (the same pairings): locked frames with no line of
  sight 14304 -> 9009 (guard attacks among them 7037 -> 3028), sight lost again within 30 frames 26/116 -> 12/104,
  damage dealt 16937 -> 16979.
- Cover (user: with an obstacle between them and the enemy, try guard + weapon and going around by dashing, jump only
  as a last resort). Locked, no line of sight, action 0/16: the ready guard attack with the highest guard weight
  (levers inward + shot, action 14), else a side dash toward detour_side, else walk the detour while the shot lock
  runs; the jump shot only after cov_n (4) such tries without the line of sight returning, or when neither is
  possible. Genes cover, cov_n. From cover, Temjin jt1 → jt7: jump shots 8 → 1, guard attacks 0 → 15, dashes 3 → 6;
  Raiden jt4 → jt8: jump shots 1 → 0, guard attacks 0 → 4, dashes 0 → 1 (single runs). Which guard shots clear a
  wall is not established (Temjin's guard L flies in an arc: vy +2.06, −0.08 per frame, special_shots.md).
- Confidence (user, 2026-12-03: the bots need to attack more confidently; of the measured options the user chose
  "close in from far away" and "shoot more often"). Run conf0 (Temjin vs Raiden, default genes, 12000 frames, the
  watch-window set-up): 54% of fight frames 300+ apart (mean distance 289) while far_dist is 150; beyond fd_max (250)
  the bot only walked in. Dodges took 28% / 37% of the two bots' fight frames, jump dodges about 200 frames each.
  - Close-in dash (gene fd_far, default on, log br 11): forward dash when locked, in sight, the opponent not down,
    standing or walking and farther than far_dist; shares the forward-dash attack's cooldown fd_cd and boredom
    rating and fires from the dash like it. Forward is along the yaw, hence the lock condition. Runs (same set-up,
    test exe von_botc.exe): cfb (fd_far 0) reproduced conf0 frame for frame; cf1 (on): 300+ apart 54% → 12.7% /
    12.4%, mean distance 289 → 167 / 165, 7-8 close-in dashes per bot, fight frames 7525 → 6754 / 6952; scores
    2551 / 1791 → 1592 / 2917 (single runs, zero-sum matchup).
  - Shooting rate: shotlock 15 / 8 / 4 (cf1 / cf8 / cf4) gave 44-53 presses per fight minute either way, so the
    bot's own wait is not the limit. Log fields rr / rl (R / L ready bit 0) and sl (shotlock) were added; run cr1
    (= cf1): of the frames where the bot was aimed, standing or walking and the shot state was 1, none (bot 0) and
    31 of 6952 (bot 1) went without a press. The rest of the fight: in a dash or jump 47% / 43%, opponent down (no
    firing by rule) 11% / 12%, no line of sight 10% / 9%, own shot or other actions (hits 19 / 20 / 21, C shot 1,
    guard attack 14) the remainder. So more shots can only come from inside dashes and jumps or from fewer of them;
    whether the game takes more than one shot per dash or jump is **not measured**. shotlock stays 15.
  - Standing jumps (user: jump less when standing still, speed is your friend). Runs (tools/run2.sh, Temjin, M2_WW
    on action and x / z): jst, outward from a stand at f2450: actions 22, 23, 24, 25, 0 at f2593, x / z unchanged the
    whole time; jwk, the same after a sideways walk: x 68.8 → 82.7 by f2480 (z −60 → −51.5), then still to the end;
    jds / jds2, outward 20 / 40 frames into a right dash: action 35 (dash jump), x moved 34 / 42 more and then
    stayed for the rest of the jump (130-150 frames); dso, the dash alone: action 31 for 91 frames, x 4 → 318. In
    cr1, jump starts from action 0 were bot 0 15 of 31 (jump turn 10, jump dodge 3, jump shot 2), bot 1 8 of 28.
    Now the jump dodge and the jump shot start only from a walk (action 16); a standing dodge is a side dash, or a
    walk off the shot's path when dashes are bored. Jump turns are unchanged (cancelled after 13-22 frames; user:
    a critical strategy). Run js1 (same set-up): standing jump dodges / shots 5 / 2 → 0 / 0, standing jump turns
    11 / 6; airborne 26.7% / 18.5% → 20.1% / 24.8% (bot 1 jump-dodged from walks 7 times); single run.
- Enemy blasts (user, 2026-12-03: the AI ignores bomb weapons, Raiden's L and the Temjin / Apharmd shells; ignore
  your own blasts, avoid the opponent's). bot.c blast_update / blast_eval, gene blast (default on). The game's
  end-state hit test is described above blast_r (weapons.md 0xBF114-0xBF200): radius by age table (flag bit 14) or
  kind +0x28, plus the target volume +0xC (Temjin 2.1, Raiden 3.9, Apharmd 2.1), tested from the target point
  obj+0x14 / +0x18 / +0x1C (body centre, about 12.3 above the feet), height test halved in action 14.
  - Measured kinds (runs bl0 / bl3 / bl6, L only): Temjin L kind 1 and Apharmd L 0x8B spawn flags 0x4008, turn
    0xC010 at the floor; Raiden L kind 61 spawns 0x8, turns 0x8010 at the floor 34 frames after the press, lasts 63
    frames, R 30. Temjin kind 6 is a bit-14 shell (0xC420). Raiden 67-71 and Apharmd 145-147 are homing shots
    (0x2000) that turn 0xA000 on reaching the robot and hit the next frame: in effect direct hits. Bit 12's shape is
    **not decoded** (skipped).
  - The bot follows in-flight shells forward to their floor, moving bursts forward with their velocity, and treats a
    blast reaching it within lookahead as a threat (dodge side away from the centre). Long moves are not started
    when a blast reaches the robot within their length: guard attack 78 frames, jump 143, forward / close-in dash 70.
  - Runs (12000 frames, both bots blast 0 = bx, both on = by; M2_WW on 0x503A00, 0x503AB0, 0x503B18): hp lost in
    bursts (bot 0 / bot 1) 0 vs 3: 2833 / 904 → 506 / 1078; 6 vs 3: 3723 / 1439 → 2850 / 729; 0 vs 6: 1033 / 1088 →
    1961 / 465. Total 11020 → 7589. Single runs; both bots change together, so wins are a zero-sum mix. Not
    checked: the dash path through a blast (only the robot's spot is tested).

## Playing the game (window build, added 2026-12-02)

The user said JAGUARANDI and Z-GRADT are reached only by a human player, so values for ids 8 and 9 need a human to
play.
- mbuild/work/von.exe (window, OpenGL, sound) now reads Virtual-On's controls (mbuild/src/platform/input_win.c; the
  Gunblade gun mapping is replaced). The layout is MAME's `von` ports: IN1 left lever, IN2 right lever; bit0 shot,
  bit1 dash, bit4 down, bit5 up, bit6 right, bit7 left; IN0 from MAME's `model2` ports.
- Keyboard: 5 coin, 1 start, F2 test, F1 service; **W A S D** left lever, **Q** left shot, **E** left turbo; **I J K
  L** right lever, **U** right shot, **O** right turbo. Xbox pad: left stick or d-pad = left lever, right stick =
  right lever, LT / LB = left shot / turbo, RT / RB = right shot / turbo (changed 2026-12-03 at the user's request; was
  LB / LT and RB / RT, then X / B for the turbos), Start = start, Back = coin. Keys count
  only while the window is in front.
- The window build now also takes M2_WW / M2_RW / M2_CALLS / M2_DBGF (dbg_init in main_win.c). The log goes to
  work/von_log.txt under the folder it is started from.
- Check (keys sent to the window, M2_WW=50249c-5024a0): pressed bits 0x50249C showed 0x1 (5), 0x10 (1), 0x4000 (D,
  IN1 bit 6), 0x400000 (L, IN2 bit 6), 0x100 (Q, IN1 bit 0), 0x20000 (O, IN2 bit 1). Each matched its key, nothing
  else changed. The upper byte read 0xFF throughout, before and after.
- These changes were first built in a copy, lbuild/ (not committed); mbuild/work was rebuilt with them on 2026-12-03.

## Music (sound board alone; measured 2026-12-03)

**How a song is started.** Main board → sound board: `0xAE 0x10 nn` (sound_cmd 0x2B0F0 with code 0x10nn; notes
"Sound commands"). Scan: the sound board alone (mbuild/work/songdump.exe, below) booted, sent 0xFF at 5 s and then
`0xAE hh nn` at 6 s, for hh 0x10-0x13 and nn 0x00-0xFF, 20 s each (work/songs/scan/scan1.txt). For hh 0x10, nn 0x00-0x22 play music; 0x23-0xFE are
silent. 0x10FF and the long sounds of hh 0x11 (0x07, 0x08, 0x2B, 0x2C, 0x54, 0x56, 0x59) never move the song pointer below, so they are
not songs. hh 0x12 and 0x13 have no sound lasting 10 s.

**Song pointer.** Sound RAM 0x3004 (u32, big-endian) points into the sound program ROM (0x600000-0x67FFFF) while a
song plays: it is set about 3.3 s after the command (sample 410807-410901 for every song, command at 264600). A looping song
jumps back to an address it already played (its loop start); a one-shot song stops moving the pointer. Found with RAM
dumps every 0.25 s (song 0x0C: the only u32 that counts up and jumps back, every 23.15 s), then watched every sample
(SD_WATCH). Song 0x19 first jumps from its intro data at 0x64D4BA back to 0x644BA8, which had not played yet; its loop
is the later jump back to 0x644BA8.

**Song per stage.** The stage table 0x193B0 (10 records of 32 bytes) holds at +4 an index into a table at **0x194F0**
(12 records of 8 bytes: u16 song code, u16 sound 0x135x). Indexes by stage: 7, 0, 2, 3, 4, 9, 5, 6, 1, 8 →
songs 0x08, 0x0A, 0x09, 0x01, 0x16, 0x04, 0x17, 0x19, 0x06, 0x18. Run sndstg2 (all stages except 5, same script and
backup as stgF3) sent exactly these at state 10 for stages 0-4 and 6-9. Records 10 and 11 hold 0x1007.

**Export** (work/songs/bgm/, not committed: audio from the ROMs). tools/rec_songs.sh records each song 600 s with the
pointer watched; tools/export_songs.py cuts:
- start = the sample the pointer is first set into the ROM;
- looping song: end = the sample of the first jump back (one full pass); a RIFF `smpl` chunk holds the loop (start =
  first sample the pointer held the jump's target, end = jump sample − 1);
- one-shot song: after the song the output settles to the constant (−2, −2); end = after the last other sample.
- 44100 Hz stereo 16-bit, exactly as this build's SCSP model writes it (no level change, no fade). Peaks are
  2408-6302 of 32767.
- Later passes of a loop differ by up to ~600 samples (14 ms) from the first (e.g. song 0x0C: 1020970, 1020946, 1021056,
  1020883), so a loop length is exact for the pass written only.
- The audio is this port's SCSP model (src/snd/scsp.c, rewritten from MAME's), not a recording of the hardware.

| code | file | kind | length s | loop s | measured use (run sndstg2) | code reference |
|---|---|---|---|---|---|---|
| 0x1000 | vo_song_00.wav | loop | 4.329 | 4.329 | state 14 (continue screen) | none found |
| 0x1001 | vo_song_01.wav | loop | 104.367 | 73.472 | fight, stage 3 | table 0x194F0, arena 3 |
| 0x1002 | vo_song_02.wav | loop | 90.777 | 90.777 | - | none found |
| 0x1003 | vo_song_03.wav | loop | 85.558 | 85.558 | - | none found |
| 0x1004 | vo_song_04.wav | loop | 106.701 | 106.701 | - | table 0x194F0, arena 9 (stage 5, JAGUARANDI) |
| 0x1005 | vo_song_05.wav | loop | 60.969 | 60.969 | - | none found |
| 0x1006 | vo_song_06.wav | loop | 107.392 | 107.392 | fight, stage 8 | table 0x194F0, arena 1 |
| 0x1007 | vo_song_07.wav | loop | 96.346 | 96.346 | - | table 0x194F0, arenas 10, 11 (stage index 11: the ids 8 vs 9 fight of state 22) |
| 0x1008 | vo_song_08.wav | loop | 81.277 | 64.178 | fight, stage 0 | table 0x194F0, arena 7 |
| 0x1009 | vo_song_09.wav | loop | 66.050 | 48.827 | fight, stage 2 | table 0x194F0, arena 2 |
| 0x100A | vo_song_0a.wav | loop | 55.852 | 55.852 | fight, stage 1 | table 0x194F0, arena 0 |
| 0x100B | vo_song_0b.wav | loop | 9.691 | 9.691 | - | constant before a call of 0x2B0F0 |
| 0x100C | vo_song_0c.wav | loop | 23.151 | 23.151 | state 4 (machine select), state 25 (ranking) | constant before a call of 0x2B0F0 |
| 0x100D | vo_song_0d.wav | once | 7.717 | - | state 26 (after the ranking) | constant before a call of 0x2B0F0 |
| 0x100E | vo_song_0e.wav | once | 7.240 | - | - | none found |
| 0x100F | vo_song_0f.wav | once | 9.671 | - | - | none found |
| 0x1010 | vo_song_10.wav | once | 6.672 | - | - | constant before a call of 0x2B0F0 |
| 0x1011 | vo_song_11.wav | once | 5.068 | - | - | constant before a call of 0x2B0F0 |
| 0x1012 | vo_song_12.wav | once | 5.903 | - | - | constant before a call of 0x2B0F0 |
| 0x1013 | vo_song_13.wav | once | 5.471 | - | state 12, match lost | constant before a call of 0x2B0F0 |
| 0x1014 | vo_song_14.wav | once | 3.256 | - | state 12, match won | constant before a call of 0x2B0F0 |
| 0x1015 | vo_song_15.wav | once | 5.039 | - | - | constant before a call of 0x2B0F0 |
| 0x1016 | vo_song_16.wav | loop | 83.426 | 80.546 | fight, stage 4 | table 0x194F0, arena 4 |
| 0x1017 | vo_song_17.wav | loop | 65.676 | 65.676 | fight, stage 6 | table 0x194F0, arena 5 |
| 0x1018 | vo_song_18.wav | loop | 64.259 | 57.834 | fight, stage 9 (Z-GRADT) | table 0x194F0, arena 8 |
| 0x1019 | vo_song_19.wav | loop | 64.852 | 59.850 | fight, stage 7 | table 0x194F0, arena 6 |
| 0x101A | vo_song_1a.wav | once | 6.034 | - | - | none found |
| 0x101B | vo_song_1b.wav | loop | 32.305 | 32.305 | attract (state 6) | none found |
| 0x101C | vo_song_1c.wav | loop | 7.133 | 7.133 | - | constant before a call of 0x2B0F0 |
| 0x101D | vo_song_1d.wav | loop | 6.698 | 6.698 | - | constant before a call of 0x2B0F0 |
| 0x101E | vo_song_1e.wav | once | 84.444 | - | - | constant before a call of 0x2B0F0 |
| 0x101F | vo_song_1f.wav | once | 90.219 | - | - | constant before a call of 0x2B0F0 |
| 0x1020 | vo_song_20.wav | loop | 14.194 | 14.194 | - | none found |
| 0x1021 | vo_song_21.wav | loop | 8.051 | 8.051 | state 34 (last stage won, ending scene) | constant before a call of 0x2B0F0 |
| 0x1022 | vo_song_22.wav | once | 90.768 | - | - | constant before a call of 0x2B0F0 |

"none found": not measured in run sndstg2, and the search found no reference (constants within 3 instructions before a call of
0x2B0F0 in work/scratch/m89/all.dis, and table 0x194F0). The search is not complete: songs 0x00 and 0x1B were measured but
are not found by it. So 0x1002, 0x1003, 0x1005, 0x100E, 0x100F, 0x101A, 0x1020 are **possibly unused**, not proven.

## Penalty WARNING screen (state 27) in this port (2026-12-03)

The user reported the screen going blank before JAGUARANDI (stage index 5). Test runs pen2 (headless) and pen3_6860 /
6880 / 6915 (window build, --shot) used the stage script of stgF3 with backup bkA and **M2_POKE "6600:503a1c=00100000"**
(play clock forced high so 0x503A1C / 0x503A8C > 0x690; not a plain game run):
- f6870: state 27 (pc 0x1B804), stage index 5 (0x1B784), u16 0x10000000 = 0x4005 (0x1B818: bit 0 set); f7151: 0x4004
  (0x1BA04), state 7. 281 frames.
- Screen in this port: f6860 the fight scene; from f6880 no polygons (log "0 polygons, 2 windows"), tile layers only:
  HUD and **WARNING!!** (0x20480(1), tile copy from 0x2FE0F54 by 0x1DC70 to tile RAM 0x1000000 + (row·64 + col)·2,
  rows 17-21, cols 4-57), cleared on alternate 32-frame halves (0x20480(0) → 0x1DED0), over the plain backdrop.
- MAME (model2.cpp render_mode_w): bit 0 = "Test Mode (Host can access memories that are always being reloaded)";
  with it set MAME draws framebuffer memory 0x11600000 / 0x11680000 (draw_framebuffer) instead of polygons. No VO
  instruction has 0x11600000 or 0x11680000 as an operand (tools/xref.py). This port does not use bit 0 for display.
  What the real board shows behind WARNING!! is **not established**.
- **Port choice (the user's, 2026-12-03): freeze the last 3D frame.** main_win.c keeps a copy of each frame's polygon list
  while bit 0 is clear and draws that copy while it is set. Check (pen4_6880 / 6915 / 7200, same poked run): f6880
  and f6915 show the fight scene from before state 27 frozen under the HUD and WARNING!!; f7200 (bit 0 clear again)
  shows the next screen (UNKNOWN silhouette, tiles only) normally. The headless build is not affected.
- M2_POKE (src/script.c): "frame:addr=hex,..." 32-bit work-RAM writes at a frame, for test runs only.

## Launch sequence ocean colour (2026-12-03)

The user reported the ocean in the launch sequence (arcade mode, after the robot is picked) having different colours
each time. The launch plays only after a single confirm press: select state 4 runs ~432 frames (hangar, then a ship
deck over the ocean, about f2180-2270) before state 5; a second shot press skips it (old test scripts and the bot did).
- Colour path (as MAME): pixel = colour table RAM 0x1810000-0x181BFFF (R rows 0-31, G 32-63, B 64-95, 256 u16 per row)
  at row (5-bit component of palette entry), entry luma. The ocean polygons use colour base 0x228 (0x77BD): rows 29/61/93.
- Row loaders: 0xE2B60 lower half, 0xE2BF0 upper half, 0xE2C80 both halves, from RGB triples through table 0x5775B0.
  0xE2F70 (called every frame, f1600-2209 measured) loads rows on request [0x577590] (jump table 0xE2FF4). The attract
  stage [0x5770F0] (RNG & 7 at 0x2E880) is written to the request by 0xC9BD0 / 0xC9CC0. Power-on (0xE2D70) and request
  0xC load rows 21/25/27/29 from 0x2FB6CD0 / 0x2FB7E10 / 0x2BFED8C / 0x2FB6FD0 (row 29: blue ocean).
- **The launch issues no colour request for the ocean**: no write to rows 29/61/93 between the coin and the stage's
  own request (f2417, 0xC9C78, run oc7). The only launch request is 50 at phase-1 frame 224 when 0x503A98 == 5
  (0xCEA60; docs/sections/select.md), which loads rows 1 and 3 only (0xE3CD0). The ocean showed the rows of the last
  attract stage: coin f1600 → request 3 at f936, row 29 from 0x2FB6490 (green); coin f9000 → orange/cyan.
- **Port change (the user's choice, 2026-12-03): the launch ocean uses the power-on colours.** board/model2.c
  launch_colours(), at each vblank: in mode 4 game state 4, on the frame the select block phase (+0x0C of
  0x51C5B0 + [0x51C850]·0x54) turns 1 (the confirm), row 29 is loaded from 0x2FB6FD0 as 0xE2C80 does (bytes through
  table 0x5775B0, entries i and i+128 of the R, G and B rows). Rows 21/25/27 (also loaded by power-on and request 0xC)
  are not touched. Check (window build, same inputs as before): ocean blue at f2210 (coin f1600) and at f9610
  (coin f9000), the two pictures identical; hangar frame f2140 pixel-identical to the old build; the stage request at
  f2417 still loads the fight's row 29.
- Horizon (user, 2026-12-04: after a continue the launch sky horizon was black; it should not be). Workflow
  wf_19a834fa-1f2 (runs h1 / t1, one board M2_LINK=hzN:0, coin f1600, start f1700, CPU win, continue coin f7000 /
  start f7050, confirm f7120): the horizon strip (6 polygons, window 3, colour base 0x186, palette 0xD6B5) uses rows
  21/53/85 and the splash (colour base 0x1F8) rows 25/57/89; the launch loads neither. They held the last request:
  attract request 3 (0x2FB6190 / 0x2FB6310, horizon dark brown 311800) or the continue screen's request 0x12 (f6990,
  0x2FB7F90 / 0x2FB8110, horizon 000000). launch_colours() now also loads row 21 from 0x2FB6CD0 and row 25 from
  0x2FB7E10 (power-on 0xE2D70 at f301; request 0xC 0xE3470 loads the same, and select state 3 stores request 0xC at
  0xCF2B4 but overwrites it at 0xCF500 before a vblank acts on it). Test build: every row used by launch polygons equal
  in both launches at six frame pairs, horizon 709aff in both. The first launch changes too (brown -> sky blue). The
  fade 0x2A960 after the launch (f2139 / f7559) now reads these rows' power-on upper halves; whether that shows is not
  measured. Row 27 (also power-on) is used by no launch polygon, not loaded.

## Relay set (MAME vonr, "Cyber Troopers Virtual-On - Relay (Japan)", MACHINE_NOT_WORKING; 2026-12-03)

The user supplied vonr.7z (23 files). Against vonu (SHA-1): only the main program epr-18671.15 / epr-18672.16 differs
(build string 96/03/25 13:02:35, vonu 96/01/16 16:14:59; 911740 of the low 1 MB bytes differ), plus epr-18022.ic2
(64 KB, not in MAME's vonr nor anywhere in ref/mame; Z80 code: f3 ed 56 c3 00 01 = DI, IM 1, JP 0100h, ~5.7 KB used,
IN/OUT ports 0x20-0x2E; which board it belongs to is **unknown**). All other ROMs are identical, including
epr-18666/18667 (upper program, with the copro program at 0x16B58C), data, polygons, textures, sound and the link
board's epr-18643a. The vonr program has no How to Play text (the vonu strings "LOCK-ON INDICATOR", "USE OBSTACLES"
.. are absent).

Build (local only, work/vonr/, git-ignored): copy of mbuild/src and tools with the program file names changed to
epr-18671/18672 and launch_colours() switched off (its RAM addresses are vonu's); i960 recompiled from the vonr
prog.bin; copro and sound objects reused from mbuild. Runs (work/vonr/runs):
- No link (no M2_LINK): boots and runs the attract (f3000: 447 polygons, Temjin on a stage).
- Linked, two vonr boards, or vonr as board 1 with a vonu board 0: stays on "THIS IS RELAY SITE / Checking Network
  Now" (f300-4500, 0 polygons).
- Code: 0xF19D0 calls 0xF19A0 (site byte 0x53070D = 3, STANDALONE) then 0xF1CF0, which sets 0x53070D = 0 (RELAY)
  unconditionally and runs the network check 0xA2800: CN 0x1A14000 = 1, wait for FG 0x1A14002 bit 7, write the site
  byte to link shared RAM 0x1A10001 (mode 0), then poll 0x1A10000 (0xA2C38) for 1 and read the node count 0x1A10003
  (0xA2C78): 2 → "Network Total Nodes: 2", "Network Check Success" (node id 0x1A10002 → 0x530701, count → 0x530700);
  other counts → "Illegal Nodes: %d". Site texts: 0 RELAY, 1 MASTER, 2 SLAVE, 3 STANDALONE, else "Illegal link_ID".
- Link model: the port follows MAME's M2COMM simulation (ref/mame/m2comm.cpp), where a network forms only when one
  board is master (FG = 1 or shared[1] = 1) and a relay "does nothing"; MAME's comment says EPR-18643(A) "seems to"
  check shared[1]. The vonr program makes every cabinet a relay with FG 0, so in this model no board starts the node
  count. The real link firmware (read statically, docs/sections/link_board.md): only a master (mode 1) starts the
  node count and relays are not counted, so a Relay cabinet needs a master and exactly one slave (normal von/vonu
  cabinets) in the ring for "Network Total Nodes: 2"; Relay cabinets alone never link. (Superseded by the network
  link below.)

- Linked (2026-12-03, network link below): with a vonu master and slave and vonr as relay the network forms (relay
  node id 1 of 2) and the Relay shows the fight live (window captures work/runs/nlrelay/c45-c80.png: both robots,
  the HUD and timer, a blinking "LIVE" caption, the KO replay).
- What the Relay program draws once linked, from the code only (workflow vonr-after-link, wf_422985bf-7b2; answer
  in work/scratch/vonr_render/answer.md): no game of its own; each frame it copies the two received blocks
  (0x1A12700 + n*0x700 → 0x5024E0 / 0x502BE0, checked with (+0x02 ^ 0xAE5E) == +0x556), rebuilds both robots from
  them (kind 3 copy 0xC3980; kind 1 0xC3CE0 fed from the slot), follows the players' states (35-state machine table
  0xF1D90), draws with a new spectator camera 0xC6FE0 (aims at the robots' midpoint, distance from their spacing,
  8 timed orbit phases) and the only new text "LIVE" (0xC04C0, drawn by 0xC04D0 while bit 5 of 0x5032F4 is set).

- Relay follows any board in a game (user, 2026-12-04: "the relay should connect to whatever board is hosting a game,
  master or slave, single player or not"; both in separate 1P games: the one that started first). Measured first
  (workflow wf_d1dbe86e-23b, runs rfA-rfD, work/scratch/relayfollow): master 1P, slave 1P, versus, continue and
  "first started" already worked; the relay failed to pick up a game already running (after the followed game ended,
  or when joining mid-game), because the attract scan 0x22A0C-0x22A30 takes a slot only on status 0x20 / 0x22 / 0x23,
  and it sometimes missed a board's one-frame 0x41 when it fell behind (the client queue dropped the oldest block),
  staying in fight state 10. PORT CHANGES (workflow wf_b3eb9bb7-df8, runs rjA-rjF, work/scratch/relayjoin; review OK):
  - vonr attract scan: i960recomp.py --vonr (build.sh vonr line only) calls vonr_relay_take(slot, status) (model2.c,
    VONR) before 0x22A14: also takes 0x32 (a board's robot set-up at each new stage, ~140 frames; state 12's watch
    path already starts state 7 on it, 0xF48E0 / 0xF4BC8). 0x30 / 0x31 not taken: run rjA (entry mid-fight) missed
    the round result and stayed in state 10 for a stage. The relay syncs on the board's 0x30 and reaches fight state
    10 about 100-260 frames into the fight.
  - Which game started first: the hub keeps a start per ring node (exchange of the first non-0x10 status after a
    0x10; NONE on 0x10; unknown until seen) and sends relays M_ORDER (type 9); the scan skips a slot whose game
    started after the other's (unknown: original order). rjE: both mid-game at join, slave 0x32 skipped, master taken.
  - Relay queue when full: drops the oldest block whose two slot statuses equal the next block's (else the oldest).
    seqcheck: every status change, every 0x41, reached the relay in rjC-rjF although blocks were dropped.
  Not measured: the followed board starting a new game at once while the earlier one is mid-game; the network forming
  mid-game (order unknown); joining a versus under way; more than one slave.

- Relay robot colours (user, 2026-12-04: "the blue temjin in stage 1 appears brown"). Measured (workflow
  wf_a91f1412-18c, runs rcA-rcC / rdA2-rdC, work/scratch/relaycol): on the relay (own_side -1) side_choice gave
  every side a peer choice, so in a watched 1P game the CPU robot got the other board's choice for its machine (rcA
  relay f18036: CPU Temjin colour 5, the master board showed 0). The relay's code 0xF33A0 puts the followed player on
  side (FG & 1) != (s8)[0x530700] - (s8)[0x530701] (FG 1 = master, player side 0; FG 0 = slave, side 1), the CPU on
  the other. vrcol.c now, on the relay in watch mode (0x501DD0 == 4, 0x50335C == 0): the player side takes that
  board's choice, the CPU side 0 (arcade). Versus, boards and the relay's attract demo unchanged. Checked: every
  watched fight, continue and versus matches the owning board (rdA2 relay f26427 CPU Temjin c0 = master f25479).
  Open: the relay's attract demo still colours its robots with the players' choices (side 0 master, side 1 slave).

- Bal-Bas-Bow colours (user, 2026-12-04: they change only partially). Measured (workflow wf_41a2fdf5-cbe, work/scratch/
  bbbcol, runs c0 / c4 / g0-g6): about 43% of its polygons use palette entry 0x17E (0xFC4E: R row 14, G row 2, B row
  31, a fixed purple), used by no other machine, written only at boot (f13 0x296CC-0x29720, f301 0x2A8F8 from
  0x2FB7090) and by no ramp loader; vrcol rewrites only its ramp rows (1/3 fight, 9/11 select), 21-34% of its
  polygons (other machines' ramps cover 46-70%; their fixed parts are mostly grey / black). The home versions do
  the same: the PS2 choice table 0x31F040 is read only at 0x14B148 in FUN_0014ac50, which substitutes only the 40
  arcade machine ramps; PS2 records hold 4 ramp ids, the PC table 2 ramps per colour; neither can address rows
  14 / 2 / 31. So no home colour exists for the purple; nothing changed.

## Network link (port change, user's choice 2026-12-03)

The user: "skip emulating the real network hardware entirely and do a modern implementation where master/relay/slave
work over lan, local tcp, or the internet". The MAME-style link simulation (shared-memory queues) is gone; the link
board's Z80 and uPD72103A are not emulated. mbuild/src/board/netlink.c is a TCP hub; model2.c fills the link board's
shared RAM the way the firmware EPR-18643A leaves it (docs/sections/link_board.md, read statically, not run):
- shared[0] = 1 when the network is up (0xFF when it goes down), [2] node id, [3] node count (relays not counted),
  [4] relays upstream. Master id 1, slaves S+1 .. 2 in ring order, count S+1.
- Each frame a player sends its 0x700-byte block (shared 0x2000) and receives 0xE00 bytes at 0x2000 + [0x14]: its
  upstream neighbour's block, then the block before that (the ring's shift register). Ring order: master, then the
  slaves in the order they became ready.
- Relays (the Relay program writes mode 0) watch: each gets the view of a relay between the last slave and the master
  (id 1; data = last slave's block, then the master's). **Port choice, not the firmware:** a relay's own block is not
  passed on, so relays never change what the players receive (on the real ring it would be; vonu reads only its
  upstream neighbour's block, link_board.md gap G8). Relays never hold the players up and may join at any time.
- Players run in lockstep: frame e waits for the data of frame e - delay (--link-delay, default 0). A player that
  leaves or goes 30 s without data takes the network down; it forms again when a master and a slave are ready.
- FG reads as before (bit 7 = ZFG inverted, flipped each vblank while the network is down, once at CN = 1 and once per
  received frame; bit 0 = the last value written). The CN = 1 flip is needed: the game spins on FG bit 7 right after
  enabling the board (0xC6504) and does not reach a vblank in that loop.
- Unchanged board facts: no board unless a link option or M2_LINK is given (CN reads bit 0 set); frame size 0x0E00
  preset at [0x12].

Use (von.exe / von_boot.exe; the Relay program is vonr.exe / vonr_boot.exe):
- `--master[=port]` hosts (default port 7300; Windows Firewall asks the first time a build listens).
- `--slave=host[:port]`, `--relay=host[:port]` (relay: vonr only; vonr refuses --master / --slave).
- `--link-delay=n` frames of input delay for players over a slow connection.
- --master / --slave set the game's role when it enables the link board (0x5770B1 = 1 / 2, 0x503A04 = 0 / 1, as
  link_setup 0x18920 does from the backup setting); the backup settings are not changed.
- M2_LINK=<name>:<n> (tools: runbot.sh, runvs.sh, the watch windows) still works: board 0 hosts on a port made from
  the name, the others connect on this computer, the role comes from the backup settings, and the boot waits up to
  10 s for the network. A Relay can join a watch pair as `M2_LINK=<name>:2` with vonr.exe.
- Checked: master + slave + relay headless (nl2-nl4 in work/runs) and windowed with bots (work/runs/nlrelay); runbot
  nl5 (both standalone boards) plays; the watch windows (botvs20) link at frame 366 on both boards. Whether linked
  runs are as reproducible as with the old 10 s connection wait is **not measured**.
- Build: build.sh compiles netlink.c, links ws2_32, and builds vonr.exe / vonr_boot.exe from VONR_ROMS (default
  work/vonr/roms) with model2.c compiled -DVONR (vonr program ROM names, launch_colours off).

## Cabinet outputs: billboard and lamps (2026-12-03)

The user asked for output displays for the 7-segment board and the scorekeeping. Sources: MAME model2.cpp (model2b
config: I/O port E → `m_billboard->write`, port F → `lamp_output_w`) and MAME segabill.cpp / 315_5338a.cpp /
segabill.lay (downloaded from github.com/mamedev/mame to work/scratch/billboard/, not committed).
- epr-18022.ic2 (in the vonr archive, not in the vonu set) is the program of the Sega VERSUS CITY BILLBOARD CONTROL BD
  837-11854: a Z80 (32 MHz / 4), 8 KB RAM at E000, a 315-5338A I/O chip at ports 20h-2Fh. Port A = DIP switches
  (MAME default 0x3F), port B = the command byte the main board writes to its I/O port E, ports C/D/E/F = the four
  digits (segments active low: digit 1, 0, 3, 2), port G = the two WINNER LEDs. IRQ0 at 32 MHz / 65536. MAME marks the
  clock and the interrupt rate as not verified.
- mbuild: src/cpu/z80.c (new Z80 interpreter; reviewed by workflow z80-core-review wf_349ce309-572, which found
  prefix cycle counts 4 too high and INI/OUTI clearing C, both fixed; an earlier decode slip, LD (nn),HL and
  LD (DE),A swapped, was found by running the firmware), src/board/billboard.c (the board), I/O port E/F hooks in
  m2io.c, run each vblank from model2.c. The firmware passes its RAM test and ROM checksum (sum 0000) and runs its
  interrupt-driven display refresh.
- `--outputs` opens a window (src/platform/outputs_win.c): player 1 digits 0,1 and WINNER LED, player 2 digits 2,3 and
  WINNER LED (MAME segabill.lay), the command byte, and port F bits (bit 0/1 coin counters as MAME; bits 2-7 shown as
  "lamp 2".."lamp 7", their use in VO **unknown**). Headless builds log each change ("outputs: frame ..."). The ROM is
  looked for in the ROM folder; for vonu give `--billboard-rom=<path to epr-18022.ic2>`. The window now shows only
  the scoreboard (user: hide the debug info); the command byte and port F lamps were removed from it.
- Measured (run work/runs/bbvs, linked bot versus, headless): at power-on the board shows a start-up pattern
  (f312-397); from the versus select (f2274) the game sends commands 1F 3F AD 90 A5 98 ...; both scores run a
  segment chase animation while waiting, then show numbers (window capture work/runs/nlrelay/o3.png: player 1
  " 1", player 2 "01"). Command bytes seen: A5 99 AD 9F 98 60 5F 7F 41 00 42 01 F0 20 1F 3F 91 97 FF F9 90 9B 93.
  What each command means is **not decoded** (the firmware dispatches on the high nibble at 0x027B).
- Port F measured: bit 0 pulses at each coin (f1608-1615); bits 0+2 = 05 at f4837-4847 (coin, then bit 2 alone).

## Systems documented in separate sections (docs/sections/)

- link_board.md: the link board firmware EPR-18643A, the uPD72103A and what is not established.

Each section was written by one agent from the code and runs, then re-checked by a second agent. The checker
rewrote unsupported claims as **unknown** and put a "Verified by an independent check" line at the top. Function
names from the sections are in docs/names.tsv, minus the names the checkers rejected (16 in the first batch, 9 in
the last; 3 copro routine names of the last batch stay in copro_cmds.md, since they are SHARC addresses).

| file | system | claims re-checked / corrected |
|---|---|---|
| [weapons.md](sections/weapons.md) | three weapon channels, heat/gauges, fire decision, 32 projectile slots per robot (obj+0x200..), kind tables, motion, hit test, damage formula | 115 / 14 |
| [damage.md](sections/damage.md) | hit application in 0x33440, damage scaling, hit reactions, knock-down, KO, end of round | 110 / 17 |
| [cpuai.md](sections/cpuai.md) | CPU opponent: AI block 0x504D60, difficulty, aggression, movement and weapon patterns | 150 / 22 |
| [select.md](sections/select.md) | machine select: timer, cursor, confirm, stage-1 opponent, ids 8/9 | 62 / 9 |
| [stages.md](sections/stages.md) | stage table 0x193B0, round timer, round end, match decision, continue, game over | 140 / 9 |
| [geom.md](sections/geom.md) | all 42 copro command numbers measured, matrix submission, camera, robot parts, floor, proximity tests | 141 / 22 |
| [link.md](sections/link.md) | link board registers, boot role/check, per-frame block exchange 0x5032F0 / 0x5024F0, status word, remote robot | 150 / 24 |
| [moves.md](sections/moves.md) | action selection in 0x37E10, triggers and durations of actions 2-41, sub-state obj+0x1B2 | 160 / 14 |
| [machine_1.md](sections/machine_1.md) .. [machine_7.md](sections/machine_7.md), [machine_8_9.md](sections/machine_8_9.md) | per-machine parameters, weapons, moves (summary in "All machines" above) | see each file |
| [stages_late.md](sections/stages_late.md) | stages 5-9, last stage, ending states 31-34, ranking and name entry | 64 |
| [copro_cmds.md](sections/copro_cmds.md) | copro command formulas from the SHARC handlers | 64 |
| [cpu_tactics.md](sections/cpu_tactics.md) | CPU tactic table 0x78AAC, choosers, reaction checks | 118 |
| [special_shots.md](sections/special_shots.md) | per-machine routine slots, request codes 1-15, Temjin's special shots | 64 |
| [damage_detail.md](sections/damage_detail.md) | hit reactions, fall pre-actions, damage pools | 62 |
| [animation_data.md](sections/animation_data.md) | animation records and move durations, draw functions 0x8E970 / 0x8EBF0 | 64 |
| [replay.md](sections/replay.md) | KO replay: 120-frame record in state 10, states 21, 19, 20, camera mode choice | 12 / 5 |
| [aim_block.md](sections/aim_block.md) | projectile-vs-projectile matrix 0x566BA0, lock-on obj+0xA0, stick turn model, jump auto-turn | wf_1e6558bb-764 |
| [docs/c/](c/) | annotated C: robot.h, controls.c, robot_move.c, actions.c (not compiled) | 160 (robot.h; others in their headers) |

The corrections the sections made to this file have been applied above. They concern obj+0x170 (shot state, not
walk variant), action 18 and the 19→20→21 sequence (hit reactions, not stick or turbo input), and run
reproducibility.

## Progress log

- 2026-12-02: first commit 8b89579 pushed to github.com/kitaaaaaa/Moongate-M2-recomp (main). Covers everything
  above. `.gitignore` keeps out work/ (ROM image, copro data, generated code, run logs and dumps) and mbuild/work/
  (builds).
- 2026-12-02: workflow wf_53b42365-1a4 started for eight systems, one agent each, each followed by an independent
  verifier that rewrites unsupported claims as unknown. The systems are weapons, damage, cpuai, select, stages,
  geom, link and moves. Output goes to docs/sections/<key>.md. Scratch is under work/scratch/<key>/ and runs are
  named <key>*. The results get merged into this file and docs/names.tsv after verification.
- 2026-12-02: workflow wf_53b42365-1a4 finished (16 agents, none failed). Its 8 sections are in docs/sections/. The
  checkers corrected 9-24 claims per section and rejected 16 names. 70 new function names were merged and 5
  existing ones replaced by the verified names (docs/names.tsv now has 145; docs/functions.md has 145 of 2,222 named).
- 2026-12-02: reproducibility tested (runs det1-7, det11-14, solo1-4). Single-board runs are deterministic. Linked
  two-board runs sometimes diverge, so the note under "Measurement build hooks" was corrected.
- 2026-12-02: the user chose to keep two-board runs. Workflow wf_4edd3565-93f started to measure the other robots:
  ids 1-7 as the player (selected with the select recipe in docs/sections/select.md), and ids 8/9 from code only
  because they cannot be selected. Each measured value must agree in two separate runs. One independent checker
  per machine. Output goes to docs/sections/machine_<id>.md and machine_8_9.md.
- 2026-12-02: workflow wf_4edd3565-93f finished (16 agents, none failed). docs/sections/machine_1..7.md and
  machine_8_9.md written and checked (8-11 corrections per section, 3 names rejected). Ids 8/9 are now tied to
  JAGUARANDI / ZIG-RAHT by the block +0x6BC name strings. The all-machines table was added above. 72 function names
  were merged, giving 217 named.
- 2026-12-02: the user confirmed Z-GRADT is the final boss. Added to the id 9 entries above.
- 2026-12-02: workflow wf_272aeab9-c60 started on the remaining open areas, one agent each plus an independent
  checker:
  - later stages, ending and ranking (stages_late.md), using the game's own backup settings loaded with M2_BACKUP;
  - copro command formulas from the SHARC handlers (copro_cmds.md);
  - CPU tactic routines (cpu_tactics.md);
  - per-machine routine slots and Temjin's special shots (special_shots.md);
  - damage details and hit reactions (damage_detail.md);
  - animation data that sets move durations (animation_data.md);
  - annotated C for the robot code (docs/c/).
  The linked versus game is left out because the measurement build's link RAM burst access does not step the
  address (docs/sections/link.md).
- 2026-12-02: the user says Z-GRADT (id 9) and JAGUARANDI (id 8) are only reached with a human player (a scripted
  player does not win its way up the CPU ladder). This agrees with machine_8_9.md: stage indexes 5 and 9 were never
  reached, so no id 8 / 9 value is measured. The build has no Virtual-On control layout for live play
  (mbuild/src/platform/input_win.c is the Gunblade NY gun mapping) and von_boot.exe runs headless.
- 2026-12-02: linked versus works in the build after the link-RAM burst fix ("Linked versus" above; runs vs2-vs5,
  vs5 did not enter versus). Virtual-On controls added to the window build so the user can play to ids 8 / 9
  ("Playing the game"). tools/runvs.sh and tools/mkbackup.py added.
- 2026-12-02: workflow wf_272aeab9-c60 finished (14 agents, each section checked by an independent agent). Its
  sections are committed as written: stages_late.md, copro_cmds.md, cpu_tactics.md, special_shots.md,
  damage_detail.md, animation_data.md, docs/c/. **Not yet merged** into names.tsv / symbols.tsv / functions.md or the
  sections index above. stages_late.md reports stage 9 (id 9, Z-GRADT) reached by a scripted player with 5 s rounds
  and WINNING BY DECISION on (runs stgF3/stgF4, identical logs). Stage 5 (id 8) and a KO of id 9 were not reached.
- 2026-12-03: all 35 songs exported (work/songs/bgm, "Music" above). The song pointer is sound RAM 0x3004, and the
  stage → song table is 0x194F0. The window build has a --mute option (sound board runs, no output) for the second
  linked window. src/songdump.c (sound board alone), with the RAM pointer and per-sample hook it needs in sndboard.c.
- 2026-12-03: the last batch's 61 accepted function names merged (names.tsv, symbols.tsv, functions.md: 2,222
  functions, 278 named); the section index above now lists all sections.
- 2026-12-03: mbuild rebuilt with all fixes (link burst, controls, --mute, songdump); a single-board run matched solo1
  byte for byte (cycles 1064770007, work RAM at f1600 and f2449). tools/runvs.sh and rec_songs.sh now use mbuild.
  Linked versus explained and made repeatable (runs vs6-vs9, "Linked versus").
- 2026-12-03: penalty WARNING screen (state 27) examined with a poked run ("Penalty WARNING screen"); M2_POKE added.
- 2026-12-03: WARNING screen now freezes the last 3D frame (user's choice).
- 2026-12-03: notes table rows brought in line with the sections (control kinds 3/4, action 41, obj+0x02, the idle
  fight's end). obj+0x170 = 4 and 5 measured (runs sh4b/sh4c/sh5a): the second shot queued behind the first (weapons.md).
- 2026-12-03: workflow wf_b54b3ba9-3ab (5 investigators, 5 independent checkers; 62 claims: 43 confirmed as
  stated, 10 confirmed with corrections, 9 refuted; all written in corrected form). New: replay.md (states 19/20 are the KO replay); weapons.md
  "Right-shot refire" and "Request codes"; moves.md "Dash selectors" (+0x658/+0x65C/+0x660 are obj+0x4E pre-loads,
  not frame counts); link.md "Hit request fields" (+0x3E..+0x46, +0x19A over the link).
- 2026-12-03: workflow wf_5be4770f-5e4 (10 agents; 53 claims: 30 confirmed as stated, 18 confirmed with corrections, 5 refuted and
  written in corrected form). The linked-run
  nondeterminism is explained ("Measurement build hooks"; a fix tested only in a scratch copy, mbuild unchanged);
  obj+0x150 = vertical velocity (damage.md); obj+0x48 = slot << 8 | kind (weapons.md "Hit source"); KO win at the
  last stage and states 17/18 measured with pokes (stages_late.md); dashes end through 32 at the arena wall
  (moves.md). machine_3.md's +0x658 row corrected.
- 2026-12-03: link-start wait applied to mbuild (repeatable linked runs). Bot added ("Bot" above): v2 clears stages
  1-2. Z-GRADT phase workflow wf_7aaa2c47-dae finished; its results are not yet written up (user: set aside).

## VR colours from the home versions (2026-12-04)

User: the home ports' custom VR colours at the machine select (up / down), the PS2 set then the PC set, duplicates
removed; the bots pick a random colour. Research workflow wf_a956c277-f0b (arcade, PC, PS2 in parallel, each report
re-checked by a second agent; scratch work/scratch/vrcol).
- Arcade: every machine colour is a 64-step RGB ramp in a colour-table row (MAME colorxlat): rows 1/3 colour side 0,
  5/7 side 1; machine m's ramps are ids m*4+s of the pointer table 0x142E94 (data ROM 0x2FB3D90 + id*0xC0 for ids
  0-31). Loaders 0xE2C80 (entries 0-63 and 128-191), 0xE2B60 (0-63), 0xE2BF0 (128-191), g0 row, g1 ramp; robot_init
  0x28160 loads side 0 / side 1 (0x28370-0x2839C); the master's player is side 0, the slave's side 1 (state 8,
  0x19C30). Up / down at the select did nothing (runs u0-u2).
- PC (V_ON.EXE): 8 colours per machine 0-7, colour table per machine via 0x6A0038, 8 pairs of ramp pointers; a colour
  is one pair (rows 1/3 or 5/7 by side); ColorSelect=On in v_on.ini; up / down step it.
- PS2 (SLPM-62767): 8 choices per machine (and Jaguarandi; Z-GRADT 2), records at 0x31F040 (4 ramp ids: slots 0-3 =
  rows 1/3/5/7), counts 0x541B08; ramp ids 0-39 the arcade's own table (bank2 = arcade program ROM bytes, datarom =
  arcade data ROM from 0x2EA0BB8), 40-43 at arcade 0x2FB7A50-0x2FB7D50. Choice 0 = the arcade colours. The PS2 swaps the
  ramp inside its loader (FUN_0014ac50).
- Port: tools/vrcolours.py reads the user's PS2 folder (SLPM_627.67, BIN.PAK) and V_ON.EXE and writes the choices
  (PS2 then PC, a choice equal in all 4 ramps to an earlier one left out: 16 per machine); M2_VRCOL=<file> turns it on
  (src/board/vrcol.c). After each loader call (hook in i960_call) whose ramp is one of a machine's own, the row is
  written again from the chosen colour (both halves as the loader wrote them). Side 0/1 choice: this cabinet's own, or
  the other player's in a versus (netlink M_COLOUR, every 60 frames), else 0 (the CPU). At the select (mode 4, state
  4, block phase 0) up / down on either lever steps the colour of the machine under the cursor and writes again the
  rows that hold that machine's ramps for this cabinet's side (tracked in the loader hook). The select moves machines
  between rows 1/3, 5/7 and 9/11 as the cursor moves, calling 0xE2B60 itself; requests 0x28-0x2F (jump table 0xE2FF4,
  handlers 0xE3A8C-0xE3C44) each load one fixed machine into one fixed pair (0x29 m0 rows 1/3, 0x2A m4 5/7, 0x2B m5
  9/11, 0x2C m2 1/3, 0x2D m1 5/7, 0x2E m7 9/11), so the first version's "request 0x28 + cursor" reloaded the wrong
  machine except for Temjin at a first select (user: the colours were not shown on the VR at the select; runs vn / vq /
  vr: a continue select with Viper II in rows 5/7 now rewrites rows 5/7, Raiden on board 1 rows 5/7).
  The Relay set: same loaders at 0xB52D0 / 0xB51B0 / 0xB5240, table 0x530920; it shows both players' choices. Bots: a random colour drawn at the select, up presses until it
  is set (M2_BOTCOL=n fixes it for tests).
- Runs vc1 (Temjin, 3 up presses): fight rows 1/3 = Temjin colour 3's ramps, rows 5/7 (CPU) the arcade's. Shots
  col0-col14 (work/runs/temjin_colours.png). PS2 Temjin colour 3 changes only the white ramp (to dark grey) and keeps
  the blue and red ones, so it only darkens the parts drawn with that ramp. PC colour 0 is the arcade's side-0 pair on
  both sides, so for a side-0 player it looks like colour 0.

## Watari dash before a dash shot (2026-12-04)

User: use the watari dash to change direction before firing in a dash (the dash path; when: at random, when the shot
won't land, when a shot is coming). Measured first (workflow wf_60dcbae8-7f5, three questions, each report re-checked
by a second agent; Temjin, open ground; runs wqK*, wqav*, wqbv*, wqcv*):
- Cancel: opposite lever + turbo during a dash with phase +0x17E > 0 and +0x174 == 0 (no dash shot yet, 0x37AB4) gives
  action 32 (0x37B00) for 23 frames (side dash; 29-30 frames seen after forward dashes in the bot runs). A 1-frame
  press is enough. A dash shot before the cancel blocks it (wqbvRP).
- In 32: no shot (no shot code; +0x170 stays 0 and every shot start needs +0x170 == 1, 0x387EC..0x38B34; a latch
  landing in 32 or on the first action-0 frame is lost) and no turn (turn gate word 0x33194 + act*16 is 0 for 31-34).
  The levers move the robot (robot_move stick path 0x366B0-0x36804, +0x3C not used): dash-class speed (3.5 side, 3.2
  forward, 2.0 back) x the stick command, which ramps 0.0625 per frame (left / right) or 0.078 (forward / back) to about
  0.81-0.86, along the fixed yaw; turbo makes no difference. Totals over 23 frames: right 48.27, left 37.94, forward
  40.74, back 45.24, none 2.90 (the cancel's own push). A lever first pressed mid-32 ramps from 0.
- Re-dash: action 32 cannot dash (no pre-handler). On the first action-0 frame (pre_act0 0x37090; latch 0x27554: turbo
  timer > 0xEE with the previous-frame sticks neutral) a stick + turbo press dashes the next frame, any of the four
  directions; turbo may be pressed up to 17 frames earlier, the stick must leave neutral that frame; one frame early
  is lost; a stick held into action 0 walks (15, 34, then 31 23 frames later). Dash shots fire normally in that dash.
- Bot (bot.c state WATARI, gene "watari" 0.25 = share of dashes that redirect at random, a chosen default): in DASH,
  phases 1-3, before any dash shot, R ready and the shot lock free: a coming shot (the threat side), not aimed, or the
  random draw starts a watari: cancel, steer toward the new dash SLIDE_N = 19 frames, neutral, then stick + turbo on
  the action-0 frame; one per dash chain; the cancelled dash gives no displacement sample. The new side
  (watari_pick): right / left / forward other than the current one whose slide end and dash midpoint (slide by the law
  above, dash from the bot's own samples) keep the opponent within the lock angle (0x17FF while locked, 0x1FF to set
  it) and in sight; a coming shot uses only the dodge side.
- Runs: wt1 (lock test 0x17FF only): 12 watari, 7 redirected dashes without the lock, none of those fired. wt2 / wt3
  (lock rule above): 10 watari, 9 of the redirected dashes locked, 4 fired a dash shot; of the others 1 had no line of
  sight, 1 lost the lock during the slide, 1 hit in the new dash, 1 hit during 32 (hp 496 -> 296), 1 KO, 1 dash ended
  by the round. Only Temjin's speeds were measured; other machines use the same code with their own params.

## Close combat and the dash C (2026-12-04)

User: bots should read the yellow close-range gauges and use those attacks, use all of them (not one weapon over and
over), circle the opponent, use the side guard attacks more, and use the dash centre weapon more. Measured first
(workflow wf_0aad7e02-e94, each report re-checked by a second agent; runs cca*, ccs*, ccd*, sv_*, dv_*):
- Yellow gauge = bit 1 of +0x1DE (R) / +0x1DD (L) / +0x1DF (C), set by range and angle per machine; C bit 1 only on
  Temjin (100) and Apharmd (140). Close attacks need shot state +0x170 == 1: R bit 1 gives action 2 (lunge, 250, 69
  frames; no lunge without the lock, 0x2F094), L bit 1 action 3, C bit 1 with both shots action 4 (350 + knockdown,
  65 frames). From the guard (action 11) R / L give action 12, then 2.
- Guard attack (action 14): a fresh inward press (timer > 0xF9) + shot, needs that weapon's bit 0; C bit 1 gives its
  melee variant. From a sideways walk action 14 slides; L's slide shot hit (av_sL), the C melee and the C close attack
  from a sideways walk missed (av_sC, av_swC); from a stand / forward walk C close hit (av_cC).
- Circling: there is no circling mechanic. A sideways walk with a stick turn on top (both levers sideways, one up, one
  down) circles; the walk follows the yaw (0x366B0), the turn is 120-150 units / frame inside +-0x17FF, 640 outside.
  A clean locked circle settles at distance 57-70 (sv_T3: 103 deg in 160 frames); closer in the lock drops. A side
  dash does not turn (actions 31 / 34 move along +0x3C).
- Dash C: the game takes C first in action 31, phases 0-3, with C bit 0 (0x31518). Temjin: kind 14 / 15 in slot 6,
  20 damage; Raiden 4 x 100; Fei-Yen 180. With Temjin's slot 6 busy the heat is spent and no shot comes out (dv_N3 /
  dv_N4). Other machines' slots: not measured. Machines with cost = max (Viper2, Raiden, Dorkas, Fei-Yen,
  Bal-Bas-Bow) get no C until heat is 0.
- Bot (bot.c): at close range (any yellow gauge), locked, shot state 1: picks among the available close attacks (C
  close, R, L, side guard attack) by weight (genes cc_c 1.0, cc_r 0.67, cc_l 0.67, cc_g 0.83, chosen defaults) with
  the existing boredom count so the same move is not repeated; no C close in the guard or while walking sideways (it
  stands for it); the side guard attack uses the ready weapon with the highest guard weight. Otherwise: shot coming,
  guard; unlocked, stand and turn until locked; else circle (sideways + stick turn). In a dash it presses C (gene
  dash_c 0.5 share of dashes, else when R is not ready) when C is usable: C bit 0 and, for Temjin, slot 6 free; the
  forward-dash and watari entries accept R ready or C usable.
- Runs (20000 frames, VERY HARD backups; base = before, ccf = this): picks / actions 2-3-4-14 / damage dealt
  - Temjin vs Raiden: base 0 picks, 1/0/0/20, 5388 and 2/0/0/23, 4512; ccf03 8 picks (C 5, R 2, guard 1), 2/1/5/12,
    6182 and 8 picks (C 3, R 4, L 1), 4/0/3/13, 4685.
  - Apharmd vs Dorkas: base 3/0/5/6, 4500 and 6/0/1/5, 3623; ccf64 52 picks (C 27, R 17, L 3, guard 5), 15/4/27/15,
    4569 and 28 picks (C 15, R 7, L 3, guard 3), 7/3/15/12, 5766.
  - Dash C presses: base 0, ccf 9-15 per bot.

## Arcade ladder cycle, name entry, guard and rapid fire (2026-12-04)

- Ladder cycle (user: both bots try to complete the 1P arcade ladder; a bot that loses cannot continue and has to
  challenge the other; the loser of that goes back to the ladder; answers: with the other board out of a game, or
  after finishing the ladder, play the ladder again; a random robot each new game). M2_BOTLADDER=1 (bot.c): on the
  continue screen (state 14) the bot presses nothing; the game ends (15, 25, 26, 16, attract); out of the game it
  coins in every 200 frames. The coin alone enters the game (cn1, rt1); state 0 goes to the challenge screen (state
  1) when the partner is available, else on alone (state 3). On the challenge screen it takes versus (left) after a
  lost CPU fight, alone (right, 0x503A7C = 0, status 0x23) after a lost versus or a finished ladder. Review
  (workflow wf_e972145a-c56): the partner statuses 0x14, 0x62, 0x63, 0x70, 0x71, 0x90, 0x91, 0xA0, 0xA1 count as
  "not available" while the partner is still in its game, so a bot that wants to challenge holds its coin while the
  partner shows one of them (run lad1 f43135: it had coined during the partner's lost round and gone on alone).
  Known: a challenge confirmed just as the partner wins the last stage waits in state 2 (no timeout, 0x18F40) until
  the partner's game ends; with CONTINUE OFF (not the linked backups' setting) a CPU loss skips state 14 and the bot
  would go on alone. Robot: each machine select after the first draws a machine 0-7 (per-board seed). Runs lad1 /
  lad3 (60000 frames, Temjin vs Raiden start, VERY HARD): CPU loss -> no continue -> coin -> challenge -> versus;
  versus loser -> coin -> challenge screen -> alone.
- Name entry (user: the bot enters initials at the score screen; the first 3 letters of the machine it played:
  TEM VIP BEL RAI DOR FEI APH BAL). State 23 (stages_late.md): the bot moves the cursor 0x5783C0 through the table
  0xE4DD0 (read from the program ROM) with one-frame lever presses every 4 frames, enters each letter with a shot
  press, then the end character (index 38). Run nam2 (stgF3's script to f14780, then the bot, M2_BOTFROM test aid):
  0x5784E8..EA = "TEM" at f15026 / 15210 / 15314, end at f15394 (timer 30 s).
- Guard (user: bots get stuck guarding; guard is ineffective against projectiles). Code: a hit in action 11 is
  cancelled only when +0x4C == 16, the close-range hit (damage.md, 0x34130); a shot's hit goes through. The close
  combat branch no longer guards on a coming shot (the C block / dodge branches take it), and in the guard the
  levers stay inward only while the guard counter is pressed. Before: run lad1 f48623-48718, act 11 with no shot
  coming for 98 frames (both bots guarding next to each other stood still); after: longest 24-30 frames (lad2/lad3).
- Rapid fire (user: hold the button for rapid fire weapons). Only the R latch re-arms while held (weapons.md
  0x27024). Runs rtf0-7 (R held 240 frames standing): Viper II, Fei-Yen and Bal-Bas-Bow fire on every 9 / 9 / 10
  frames until R's ready bit 0 clears (heat 183 / 143 / 363), 14 / 15 / 12 shots; a refilled gauge does not
  restart a held button; the others fire once. In a dash a 3-frame press already gives the full burst (rte vs rtd:
  Viper II 6 shots every 5 frames, Fei-Yen 3, Bal-Bas-Bow 4, Temjin 4, held or not). So the bot holds R after a
  ground R shot on those three while R stays ready, the opponent aimed at and the robot on the ground; released for
  L / C presses. Run rpf1 (Viper II vs CPU): ground holds of 50-120 frames.
- Test aids: M2_BOTFROM=<frame> (no bot input before it), M2_BOTRTEST=<n> (hold R n frames 60 frames into each
  fight, log heat / ready / new own shot slots), M2_BOTRTDASH=1 (a side dash first).
- Repeated R presses (user, 2026-12-04: weapons without rapid fire can be fired rapidly by pressing repeatedly). A
  press must be held about 3 frames: a 1-frame press every 2 frames gave no shot (releasing clears the latch,
  0x27108; runs rtm*_2). 3 frames on, 1 off with R ready (runs rtm*_4, standing): Temjin a shot every 45 frames,
  Belgdor 16 (36-40 once its gauge runs low), Raiden 34, Dorkas 30, Apharmd 53, each as soon as the last shot's
  animation ends. The bot's ground R shot on these machines now repeats the press (3 on, 1 off) under the same
  rule as the rapid-fire hold. Not evaluated (user: build without further testing); one Temjin vs CPU pair
  (msa0 / msb0, 12000 frames) had 43 / 91 ground R presses and 1583 / 902 damage dealt, a single noisy run.
- Fei-Yen's C (user: it needs to be aimed before shooting): not changed. Kind 127 is slow (4.0) with turn limits
  0xE0 / 0x135 (machine_5.md), unlike Raiden's non-homing laser; run fyc1 (20000 frames vs CPU): 8 ground C
  presses, none hit. How its heading and homing work is not measured yet.
- Wait for the partner to die before challenging (user, 2026-12-04). A bot that lost to the CPU holds its coin until
  the partner is seen dead since its own loss: partner status 0x13, 0x10, 0xFE, or 0x14 after a 0x63 (its continue
  screen; rz1). Latched, since the partner may coin in again first; the coin is still held while the partner shows
  an in-game "not available" status (0x14, 0x62, 0x63, 0x70, 0x71, 0x90, 0x91, 0xA0, 0xA1), so state 0 does not send
  the bot on alone. Entering a versus fight clears the wish and the latch. Review wf_158bf9fd-863 (3 findings, all
  confirmed): the two above fixed; the third left: 0x63 is only sent on the KO + replay path (replay.md), so after a
  time-over loss, stage 9 or REPLAY 0 / 2 the partner's continue screen is not recognised and the bot waits for its
  0x13 (up to the 900-frame continue timer); no measured status marks that case. Not run.
- Turning (user, 2026-12-04: bots vibrated back and forth without moving, as if turning slowly; "you can only turn
  at one speed", "stop predicting overshoot ... correct it after it happens, that's why there's a spring, for a more
  random human feel"). Logs showed the lever sign flipping frame to frame (ccf03_bot0 f3545 -1 -> f3546 +1, f3569 +1
  -> f3570 -1; 96 direct flips, mostly state 0, act 16 / 0) from turn_choice picking the opposite levers to brake on
  a predicted end yaw. turn_choice now turns toward the target (sign of the error) with no prediction, and never
  reverses while the hold counters (obj+0x114 / +0x124) still turn the robot the other way: it releases and turns
  back once that has run out. Not run.

## Texture filtering: MAME vs hardware (2026-12-04)

User: the filtering should be exactly the original hardware's, not MAME's. Checked (workflows wf_cccfee75-636 and
wf_9129f464-484, each finding re-checked against its source):
- The port's texture path (src/video/m2video.c 144-237) is MAME's model2rd.ipp line for line; nothing from the PS2
  or PC versions is in it (the VR colours only rewrite colour-table rows). Differences: the deepest mip level is
  capped at 5 (carried over from the Motor Raid port, measured on Motor Raid's texture RAM, commit 2d2b136 there;
  never measured for Virtual-On), the GPU interpolates u/v/z instead of MAME's scanline stepping (last-bit
  rounding), and the Motor Raid graphics options (nearest filter, smooth shading, dither modes).
- No primary Model 2 evidence (manual, board capture with values, die/RTL analysis, test program) was found for any
  filter detail. MAME's filter (PRs 14293, 14318, 14323, 14433, 14439, 14992) is a reconstruction checked against
  videos; its developers say the exact implementation in the custom VLSI is not known. The MiSTer core and the other
  reimplementations are checked against MAME. GE patents US4727365 / US4974176 (earlier image generators) and the
  Real3D PRO-1000 description (Model 3 lineage) give lineage evidence only (half-texel cell centre, PROM weights,
  per-span LOD, 4-bit trilinear alpha), not Model 2 numbers.
- What would settle it: the Model 2B-CRX manual ("Texturing", "Data Format"), captures of known textures from a
  real board, the log RAM width from the board's chips.

## Shadows draw all their faces (2026-12-04)

User: "the shadow geometry appears to be culling faces, when it shouldn't. it needs to draw all faces to stay filled".

- How the game draws a shadow: the robot's own part chain a second time, flattened by copro scale command 0x13 with
  y = 1.0e-10 (0x2EDBE6FF, lda at 0x351A4), drawn through 0x8E030 (call at 0x3521C) and 0x8E200 (call at 0x35304).
  Solid, opaque, untextured (th0 0x00C0), luma 255, window 8.
- No polygon bit marks a shadow. The flattened object matrix does: |det| 1e-8..1.6e-7 on every shadow object in the
  captures, 1 for robots and scenery, 0.0013..0.0029 for the HUD window (work/scratch/shadow).
- Some shadow models are one-sided (attr bit 17 clear: Viper II 0xA30E28/0xA30F13/0xA3106C/0xA31121, Fei-Yen
  0xA8F21E/0xA8F24D/0xA8F2DA/0xA8F309, Temjin 0x9E5345/0x9E5430/0x9E5663). The back-face rule (MAME check_culling)
  dropped their away-facing faces: holes up to 351 native px (Viper II f2240), 4-31 px every frame for Fei-Yen.
- PORT CHANGE (m2geo.c): while an object with |det| < 1e-5 is parsed, its polygons skip the back-face rule. The
  cutoff sits in the measured gap (1.6e-7 .. 0.0013). Turning the cull off for everything was wrong: it shows robot
  inner faces.
- Result: Viper II holes 1317 px -> 0, Fei-Yen 291 -> 0; every non-shadow polygon identical in all 63 frames
  compared. The relay links the same m2geo.o.
- Not captured: Belgdor, Dorkas, Bal-Bas-Bow, Apharmd, Raiden.

## Relay: no region setting; Japan warning skipped (2026-12-04)

User: "set the export version of the relay", "there's no internal region setting?", then "Yes, skip it".

- The Relay program has no region, destination or language setting. None was found in the ROM header, EEPROM,
  backup RAM, DIP switches or test menu. Region is compiled into each set's low program ROMs (.15/.16; MAME lists
  von Export / vonu USA / vonj Japan as separate program pairs and vonr only as Japan). The vonr/vonu ROMs differ only
  in the low 1 MB of the program. Details: work/scratch/region.
- Its only Japan-specific part is main mode 0 (0x2670): the "THIS GAME IS TO BE USED ONLY IN JAPAN" warning (data
  ROM 0x2EA2918), 0x234 frames, once per power-on (flag 0x501DB4, set at 0x2774; no other reader). vonu's mode 0
  (0x3C40) only advances the mode.
- PORT CHANGE (tools/i960recomp.py VONR_PATCHES 0x26B4): always take the game's own "already shown" branch 0x272C.
  Measured (work/scratch/region/set, test hub regtest, network up at relay frame 366):
  - old relay: the warning at frame 700, the SEGA logo at frame 1000
  - new relay: the SEGA logo at 450, the title at 550, the attract demo at 700

## VR colours: standard-look duplicates removed (2026-12-04)

User: "some of the alternate colors still have the color of the normal robot on them". Research (workflow wf_b355561f-42d,
scratch work/scratch/vrcol2):
- PC colours 0 and 1 are the PC's own standard colours (FUN_005cbf60: 1P colour 0x69FFF0[m] = 0, 2P colour 0x6A0010[m] = 1
  with colour select off); their ramp pairs are the arcade's standard 1P / 2P pairs. Added as (A, B, A, B) they became
  choices 8 and 9 of every machine, which looked like the standard robot. PORT CHANGE (tools/vrcolours.py): a PC
  colour whose pair is one of choice 0's standard pairs is left out (16 -> 14 choices per machine).
- Not a port bug (user agreed, "you are right on the colors"): on every robot 31-65% of polygons use fixed palette
  entries (grey rows, shared ramp rows 11/13/15, side-specific entries such as Fei-Yen 0x15B / 0x362, Bal-Bas-Bow 0x17E /
  0x347) that no colour choice changes, on the PS2 too; several PS2 / PC records also keep one standard ramp.
- Fei-Yen side 1 row 7 is reloaded from ramp 0x2FB7D50 (outside the machine ids) during a fight; not substituted.
