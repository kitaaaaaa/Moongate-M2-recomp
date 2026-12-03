# Link board and two-cabinet play

Verified by an independent check: about 150 claims re-checked against the code (pseudoc/xref) and the cited run
logs (linkms1, linkreg1, linkvs1, linkvs2, linkblk1, linkk4); 26 places corrected or rewritten as **unknown**: 0xC6410 waits
299 frames (not 300); the 0x2F20 table is read zero-extended; status 0x50 and 0x70 senders are known (0xF4BD4/0xF4C30,
0xD4554); FG bit-0 use at 0xE2F88 differs and seven more FG readers exist; 0xC6740 does not repeat every success
line; the round-end 0x183F8 codes map differently; slave 0xFF from f635 (not f608); state 1 has no 0xFF wait;
interpretations ("enable", "network up", "frame size", "row", "every frame") replaced by what the code does.

Sources: code addresses (listings in work/scratch/link/f*.txt) and runs. Runs named `linkms1`, `linkvs1`, `linkvs2`,
`linkreg1` are MASTER + SLAVE pairs made with work/scratch/link/run2b.sh (a copy of tools/run2.sh that gives each
board its own backup file through M2_BACKUP); `linkblk1` and `linkk4` are plain tools/run2.sh runs (both boards NOLINK).
Frame numbers of the two processes in a pair are not comparable (the slave waits on frame sync); each frame below is
that board's own frame.

## Setting a MASTER / SLAVE pair for measurement

- The backup settings checksum is 0x3120(g0 = 0x1D00016, g1 = 1, g2 = 34) stored as u16 at 0x1D00014 (0x22F0,
  checked at 0x2594-0x25C0 and 0x2604-0x2630). 0x3120: `s = 0xDEBDEB00; per byte b: s = (T[s>>24] << 16) ^ ((b + s)
  << 8)`, end `((s << 8) >> 16) ^ T[s>>24]`, T = u16 table at 0x2F20 (ldos = load short ordinal, zero-extended), result & 0xFFFF.
- Port: work/scratch/link/mkbackup.py; it reproduces the stored value of work/runs/hp1_backup.bin (0xA002). With
  0x1D00028 set to 1 / 0 and the checksum rewritten (and 0x1D00000..0x20B copied to 0x1D0020C), the game kept the
  setting: run linkms1 board 0 `0x5770B1 = 1` at 0x1896C (f302), board 1 `0x5770B1 = 2` at 0x18938 and
  `0x503A04 = 1` at 0x18944 (f302). Files: work/scratch/link/bk_master.bin, bk_slave.bin.

## Link board registers (as used by the program)

| address | access | use | source |
|---|---|---|---|
| 0x1A14000 (CN) | read byte | bit 0 set = no board ("THERE IS NO COMMUNICATION BOARD!") | 0xC64B4-0xC64C4 |
| 0x1A14000 (CN) | write byte | 1 written after a 60-frame wait (0xC64FC); 0 written by 0xC6238 (0xC6240); meaning of the values **unknown** | 0xC64FC; 0xC6240 |
| 0x1A14002 (FG) | read byte | bit 7 polled: wait while set at 0xC6504, wait until set at 0xC6644 | 0xC6504-0xC6518, 0xC6624-0xC6658 |
| 0x1A14002 (FG) | read byte | bit 0 × 0x700 indexes 0x5024F0 at 0x73AF0 and 0xD44B4 (both only when 0x503A04 == 2); at 0xE2F88 bit 0 is compared with 0x5770D0 − 0x5770D1 (used when 0x503A04 == 2). Other readers 0x2C700 (lda), 0x878F4, 0x88658, 0x886F0, 0x9BB84 (lda), 0xD33D4, 0xE2D88: use **unknown** | xref 0x1A14002 |
| 0x1A14002 (FG) | write byte | 0 | 0xC6248 |
| 0x1A10000 | read byte | the link check goes on only when it is 1 (tested every 30 loop frames, 0xC66EC-0xC66F8); the vblank exchange runs only when it is 1 (0x14A4-0x14B0); meaning **unknown**. Measured 0 (f394/f395), 1 (master f604, slave f455), 0xFF (slave f548), run linkreg1 | 0xC68D8 |
| 0x1A10001 | write byte | this board's role = 0x5770B1 (1 master, 2 slave) | 0xC6664 |
| 0x1A10002 | read byte | node id → 0x5770D1 | 0xC68F8 |
| 0x1A10003 | read byte | total nodes → 0x5770D0 (must be 2) | 0xC6918, 0xC670C-0xC6714 |
| 0x1A10012 | read u16 | meaning **unknown** (0x0E00 measured) | 0xC666C |
| 0x1A10014 | write u16 | 0x1A10012 >> 1 (shrdi); meaning **unknown** | 0xC6678-0xC667C |
| 0x1A12000..0x1A126FF | write | this board's 0x700-byte block (from 0x5032F0), each vblank when 0x5770B0 == 1 and 0x1A10000 == 1 | 0x14C4-0x1508 |
| 0x1A12700..0x1A12DFF | read | the partner's 0x700-byte block (to 0x501CE0), same condition | 0x150C-0x1520 |

Measured (run linkreg1): CN read 0xFE (f303), CN = 1 (f363, both boards); 0x1A10012 read 0x0E00, 0x1A10014 written
0x0700 (master f364, slave f365); 0x1A10001 written 1 (master) / 2 (slave); status 1 and total nodes 2 read at f604
(master, node id 1) and f455 (slave, node id 2).

## Boot: role and link check

"Prints s" below means: the code calls 0x1CA28(8, n) (stores 8 to 0x504CDC/0x504CE0 and n to 0x504CE4) and passes
the string s to 0x1D9F0, 0x1CC30 or 0xF5D40. These four functions are not decoded; that they draw text, and that n
is a row, is **unknown**.

- **0x18920** (link_setup): backup 0x1D00028: 0 → 0x5770B1 = 2 and 0x503A04 = 1; (v & 0xFF) == 1 → 0x5770B1 = 1,
  0x503A04 = 0; else 0x5770B1 = 3, 0x503A04 = 0 (0x18920-0x18984). Calls 0xC64A0; if it returns 0 and mode != 5:
  0x503A04 = 0 and 120 frames of 0x189C0 (0x189A0-0x189B8).
- **0xC64A0** (link_check):
  1. 0xC6238 (CN = 0, FG = 0), one frame, read CN. Bit 0 set → 0xC6410 calls 0x1CA28(8, 27), 0xF5D40("%s", string
     0xC6470), clears 0x5770D0/D1/D4/D8, then 299 calls of frame_end 0x189C0 (r4 = 0x12B, 0xC6438-0xC645C);
     0x5770B0 = 0xFF; returns 0.
  2. Otherwise 60 frames, CN = 1, wait for FG bit 7 = 0, clear 0x5024F0..0x502BEF and 0x5032F0..0x5039EF (0x700
     each), print the role from 0x5770B1: 0 "THIS IS RELAY SITE", 1 "THIS IS MASTER SITE", 2 "THIS IS SLAVE SITE",
     3 "THIS IS STANDALONE MACHINE", other "Illegal link_ID Number." (strings 0xC6260-0xC62E0).
  3. Role 3: 0x503A04 = 0, return (0x5770B0 stays 0).
  4. Wait for FG bit 7 = 1, write role to 0x1A10001, halve the frame size into 0x1A10014. Then every frame: test
     switch (0xEBA28) → mode 5 (0xC65F8: 0x503A08 = −1, 0x503A0C = 0, state 0, mode 5); "Checking Network Now"
     printed when loop count % 60 > 30, 20 spaces otherwise; every 30 loop frames: 0x1A10000 == 1 → read total nodes; == 2 →
     success; else "Illegal Nodes: %d" and, unless mode == 5, the whole check restarts (0xC6724-0xC673C).
  5. Success (0xC67E0): "Network Total Nodes: 2", "Network Check Success", **0x5770B0 = 1**, 0x5770D1 = node id,
     0x5770D0 = total nodes, 0x5770D4 = total − 1, 0x5770D8 = 0, "Result : Node ID = %d", "Total Nodes = %d",
     **0x5032F4 = 0xFF**, return 1.
  6. Entry with 0x5770B0 != 0 (0xC6740) prints "Network Check Success", the node id and total lines and sets
     0x5770B0/D0/D1/D4/D8 as in 5, but does not print "Network Total Nodes" and does not write 0x5032F4. Only caller of 0xC64A0
     is 0x18920 (and its own restart branch); when 0x5770B0 is non-zero at that entry is **unknown**.
- Measured (run linkms1): master 0x5770B0 = 1, 0x5770D1 = 1, 0x5770D0 = 2, 0x5770D4 = 1 at f664; slave the same with
  0x5770D1 = 2 at f396. 0x503A04 stays 1 on the slave.

| variable | meaning | source |
|---|---|---|
| 0x5770B0 | 0: no exchange (0x1440-0x149C, 0xFE path); 1: set by a successful check; 0xFF: CN bit 0 set. Also cleared at 0x185DC, 0x187E8, 0xEDE94, 0xF48C0 | 0xC64D8, 0xC680C, 0x1440 |
| 0x5770B1 | role: 1 master, 2 slave, 3 standalone (0 relay is printed by 0xC6594 but no store of 0 found); 3 is also stored by 0x185D4 (run linkms1 f0) | 0x18920, 0x185D4 |
| 0x5770D0 / D1 / D4 / D8 | total nodes / node id / total − 1 / 0 | 0xC6818-0xC6844 |
| 0x503A04 | 1 on the SLAVE setting, else 0. Many paths test for 2; no instruction that stores 2 was found (xref 0x503A04) | 0x18920, 0xC65EC |

## Per-frame exchange (vblank code in 0x1380, 0x1438-0x15A8)

| 0x5770B0 | action |
|---|---|
| 0 | 0x5024F4 = 0x502BF4 = 0xFE (no partner, game may start alone) |
| 1, status byte 0x1A10000 == 1 | 1. 0x5032F2 = (0x5032F2 + 3) × 1823 (u16), 0x503846 = that ^ 0xAE5E; 2. copy 0x700 bytes 0x5032F0 → 0x1A12000; 3. copy 0x700 bytes 0x1A12700 → 0x501CE0; 4. if (0x501CE2 ^ 0xAE5E) == 0x502236 (the partner block's own check pair, offsets +0x02 / +0x556): copy 0x501CE0 → **0x5024F0** (0x700), and if the test switch (0x5023F0 bit 2) is on or the partner's status (0x501CE4) == 0x50: 0x515080 = 2; else 0x5024F4 = 0xFF |
| 1, status != 1, or any other value | 0x5024F4 = 0xFF |

So each board sends one 0x700-byte block per frame (its own state at **0x5032F0**) and keeps the last good copy of
the partner's block at **0x5024F0** (offset n of one is offset n of the other: partner field = own field − 0xE00).
0xF6980 is the copy routine (g0 dst, g1 src, g2 bytes; 16-byte ldq/stq when both addresses are 16-aligned).

**Measurement limit (this build).** In runs linkvs1/linkvs2 the partner block never arrived: 0x501CE0.. stayed 0,
0x5024F4 = 0xFF from f608 (master) and f635 (slave) in run linkvs1, and both stayed in game state 0 after their coin (f1607/f1608 → 0, no later write to the
log end, master f3199 / slave f3399). Run linkvs2 f700 logged the four words of each `stq` at 0xF69C0 all at 0x1A12000, and the four `ldq` words
at 0xF69B0 all at 0x1A12700. mbuild/src/cpu/i960.h `burst_addr` steps the address of multi-word accesses only for
direct-mapped pages and 0x11400000-0x1140FFFF (model2.c `m2_mmio_burst`), so the link RAM gets one word per 16
bytes. A linked versus game can therefore not be measured with the current build; everything below about the
receiving side is from the code only.

**Fixed 2026-12-02 (see docs/notes.md "Linked versus").** MAME maps 0x01a00000-0x01a03fff (mirror 0x10000) with
the BURST flag (model2.cpp map line 1069); `m2_mmio_burst` now steps the address there too. With the fix the block
arrives and a linked versus game runs (runs vs2, vs3, vs4). The code-only statements below were not all re-checked
against those runs; the ones that were are listed in notes.md.

## Block layout (offset from 0x5032F0 sent / 0x5024F0 received)

| offset | size | content | writer (sender) | reader (receiver) |
|---|---|---|---|---|
| +0x000 | 2 | no writer found except clears | | |
| +0x002 | 2 | check counter (x+3)·1823 | 0x14F8 | 0x1524 (as 0x501CE2) |
| +0x004 | 2 | **status word** (values below) | 63 instructions (xref 0x5032F4) | 0x5024F4: 0x187D8, 0x18B44, 0x18CEC, 0x18F80, 0x190BC, 0x195D0, 0x1A230, 0x1A930, 0x1B4F4, 0x1B504, 0x2ECB0, 0x2ECBC, 0x87950, 0x88678, 0x88A68, 0xCE728, 0xCE798 |
| +0x008 | 2 | −1 (states 1, 2), 0x503A80 (0x19720), other values from 0x19740, 0x1B380, 0xCE1E0 | | 0x5024F8 → 0x503A84 (0x19680) |
| +0x00A | 2 | from 0x19740 | 0x19A38 | none found |
| +0x00C | 2 | this board's machine id 0x503A98 | 0x19598 (state 5), 0xCE4EC | 0x5024FC → **0x503A9C** (0x19678, 0x196CC); 0xCE1F8, 0xCED44 |
| +0x00E | 2 | 0x503A14 (counts +1 per fight frame; run linkblk1 0, 1, 2 … from f2398) | 0x1A478 | slave: 0x5024FE → 0x503A14 (0x1A400) |
| +0x010 | 2 | 0x503A20 (+1 per fight frame, held at 0xF00) | 0x1A480 | slave: 0x502500 → 0x503A20 (0x1A408) |
| +0x014 | 4 | from 0x19740 (0x5A in run linkblk1 f2136) | 0x19864, 0x19A18 | none found |
| +0x018..+0x01E | 2 ×4 | from 0x19740 and 0x1AEF0 | | none found |
| +0x020 | 2 | 0x503A8C (+1 per robot set-up, 0x19F40) | 0x19F5C | none found |
| +0x022 | 2 | last byte sent to I/O register 0x1C00008 from this board's own queue (mirrored bytes do not update it) (queue 0x504C60, 16 entries, put 0x183F8, send 0x18448) | 0x1848C | 0x502512: when this board's queue is empty, 0x18448 writes the partner's byte to 0x1C00008 if it changed |
| +0x028..+0x113 | | robot 0 state (table below) | 0x27970 (player), 0x28160 (init) | kind-3 handler 0x27D40 |
| +0x114..+0x513 | 0x400 | robot 0 obj+0x200..+0x5FF (raw copy) | 0x27D34 | 0x27FC4 → obj+0x200 |
| +0x514, +0x515 | 1, 1 | 0x504DAC, 0x504DB0 | CPU handlers 0x28000/0x280B0 | 0x73B10 (only when 0x503A04 == 2) |
| +0x516 | 2 | obj+0x108 (stick codes) | 0x28000/0x280B0 | none found |
| +0x518, +0x51A, +0x51C | 2 ×3 | obj+0x1D0, +0x1D2, +0x1D8 | 0x28000/0x280B0 | none found |
| +0x520, +0x524, +0x528 | 4 ×3 | obj+0x8, +0xC, +0x10 | 0x28000/0x280B0 | none found |
| +0x52C | 4 | (float) s16 obj+0x2E | 0x28098 | none found |
| +0x530..+0x541 | 2 ×9 | **robot 1** (opponent object) +0x3E, +0x40, +0x42, +0x44, +0x46, +0x48, +0x4A, +0x4C, +0x50 | 0x278C8 (every fight frame, 0x1AD38) | 0x502A20..0x502A30 → own robot 0 +0x3E..+0x50 (0x27998-0x27A00) |
| +0x542..+0x555 | 20 | copy of backup 0x1D00016..0x1D00029 (game assignments), every mode-4 frame | 0x19164-0x19178 | slave in versus, states 7-10 (0x191A4-0x191D4): +0x546 → backup 0x1D0001A (PLAY TIME VERSUS), +0x54B → 0x1D0001F (MATCH COUNT VERSUS), +0x54C → 0x503AA0 (WINNING BY DECISION), +0x551 → 0x503AA4 (REPLAY AND POSING), +0x550 → 0x503AA8 (VERSUS ALWAYS FINISH); master uses its own backup bytes (0x191E0) |
| +0x556 | 2 | +0x002 ^ 0xAE5E | 0x1500 | 0x152C (as 0x502236) |
| +0x558..+0x6FF | 0x1A8 | test mode: every byte = low byte of frame counter 0x5024E8 | 0xF4CD0 | **unknown** |

0xD44A0 (state 28): when 0x503A04 != 2 it calls 0xD4268, copies 40 bytes 0x503A30 → own +0x2C, own +0x54 = 0x503A1C,
+0x5C = 0x577294, +0x28 = 0x89456712 and status = 0x70 (0xD4524-0xD4574). When 0x503A04 == 2 it waits for partner
status 0x70, checks partner +0x28 == 0x89456712, then copies partner +0x2C (40 bytes) to 0x503A30, +0x54 to 0x503A1C
and +0x5C to 0x577294 (0xD44D4-0xD4518). These offsets overlap the robot 0 area below.

### Robot 0 area (+0x028..+0x113): obj field → offset (0x27A10-0x27D2C); the kind-3 handler reads each back into the same field

| offset | obj field | offset | obj field | offset | obj field |
|---|---|---|---|---|---|
| +0x028 | +0x00 (2) | +0x0B8 | +0x150 (4) | +0x0E2 | +0x19A (2), then set to 0xFFFF on the sender (0x27C18) |
| +0x02A | +0x02 (2) | +0x0BC | +0x154 floor height (4) | +0x0E6..+0x0EC | +0x19E, +0x1A0, +0x1A2, +0x1A4 (2 each) |
| +0x02C..+0x040 | +0x08..+0x1C (6 × 4; +0x14..+0x1C position) | +0x0C0 | +0xAC (4) | +0x0EE, +0x0EF | +0x1A8, +0x1A9 (1) |
| +0x044, +0x046 | +0x2C, +0x2E display yaw (2) | +0x0C4..+0x0D2 | +0x170..+0x17E (8 × 2; +0x172 action, +0x17A anim frame) | +0x0F0, +0x0F1 | +0x1AB, +0x1AC (1) |
| +0x048..+0x052 | +0x32..+0x3C (6 × 2) | +0x0D4, +0x0D6 | +0x184 yaw, +0x186 twist | +0x0F2..+0x0F5 | +0x1AD, +0x1AE, +0x1B0, +0x1B1 (1) |
| +0x054 | +0x50 (2) | +0x0D8 | +0x188 move direction | +0x0F8, +0x0FC, +0x100 | +0x1C4 speed, +0x1C8 vx, +0x1CC vz (4) |
| +0x058 | +0x7C distance to opponent (4) | +0x0DE, +0x0E0 | +0x190, +0x192 (2) | +0x104..+0x10A | +0x1D0, +0x1D2 (health), +0x1D6, +0x1D8 (2 each) |
| +0x05C, +0x05E | +0x84, +0x86 (2) | | | +0x10C, +0x10E | +0x1F8, +0x1FA (2) |
| +0x060..+0x0B7 | +0xEC..+0x143 (ldq ×5 + ldl: inputs, commands, hold counters, button timers) | | | +0x110 | +0x1FC (2, sound code, below) |

Gaps not written by 0x27970: +0x056, +0x0DA..+0x0DD, +0x0E4, +0x0F6, +0x112. 0x28160 (robot init, 0x28528-0x2884C)
writes the same offsets once from the new object.

### Status word +0x004 (0x5032F4 sent, 0x5024F4 received)

| value | written by | meaning established from the code |
|---|---|---|
| 0x00 | 0x186C0, 0x18B30, 0x18BDC, 0x19668/0x196D4/0x19714 | cleared (boot right after 0x18920 at 0x186C0, state 0 entry, state 6 exit) |
| 0x10 | 0x2C66C (mode 1, 0x2C610) | written 1091 times f366-f1607 in run linkblk1; meaning **unknown** |
| 0x20 | 0x19108, 0x195AC (state 5 when 0x503A7C != 0), 0x19618 | see the decision section |
| 0x21 | 0x18DFC, 0x18EF4, 0x18F8C (state 2 every frame, with +0x008 = −1) | versus chosen in state 1 |
| 0x23 | 0x18C70, 0x18D94, 0x18E18, 0x18F24 | going on alone (0x503A7C = 0, state 3); measured f1626 run linkblk1 |
| 0x25 | 0x195AC (state 5 when 0x503A7C == 0), 0xCE7C8 | measured f2133 run linkblk1 |
| 0x30 | 0x1A048 (end of robot set-up, state 8) | measured f2277 |
| 0x31 | 0x1A2B0 (state 9) | measured f2397 |
| 0x40..0x43 | fight end, 0x1A8DC..0x1AB44 | round result, see below |
| 0x50 | 0xF4BD4 (0xF4B40, mode 5), 0xF4C30 (0xF4C20, mode 6) | receiver: partner 0x50 → 0x515080 = 2 (0x1588); meaning of 0x515080 **unknown** |
| 0x70 | 0xD4554 (0xD44A0 when 0x503A04 != 2) | receiver 0xD44DC (see 0xD44A0 above) |
| 0xFE | written into 0x5024F4 by 0x1494 | no link (0x5770B0 = 0) |
| 0xFF | 0xC6890 (own, end of a successful check); 0x1594/0x15A4 into 0x5024F4 | own: overwritten with 0 by 0x186C0 in the same frame (run linkvs1 f607), meaning **unknown**; received: check pair mismatch (0x1594) or 0x5770B0/0x1A10000 not 1 (0x15A4) |

State 0 (0x18B10) treats partner values 0x10, 0x13-0x14, 0x50-0x52, 0x62-0x63, 0x70-0x71, 0x90-0x91, 0xA0-0xA1,
0xFE as "partner not available" (alone → state 3, status 0x23; a slave waits until 0x504C98 > 4 first), 0xFF as
"wait", and any other value as "partner available" (0x503A7C = 1, timer 0x503A10 = 0x293, state 1). State 1
(0x18CB0) uses the same list, except that 0xFF is also "not available" there (no wait case, 0x18D78-0x18D84).

Other values stored to 0x5032F4 (value from the instruction before each store; meaning **unknown**): 0x13, 0x14, 0x32
(0x1B284-0x1B848, 0xE4EB4, 0xE53A4, 0xE573C), 0x24 (0xCE784, 0xCE7B0), 0x52 (0xF48B0), 0x60/0x62 (0x879CC), 0x63
(0x886A8), 0x61/0x63 (0x88B70), 0x71 (0xD4794), 0x90 (0xD6AF4), 0x91 (0xDCFB4), 0xA0 (0xDD034), 0xA1 (0xDD744).

## Master / slave decision and the versus start (from the code; the state order was measured later, notes.md "Linked versus")

- Who is master: 0x5770B1 is stored only by 0x185D4 (3) and 0x18920 (from backup 0x1D00028) (xref 0x5770B1); the
  board writes it to 0x1A10001 and read node id 1 (master) / 2 (slave) in runs linkms1/linkreg1.
- 0x503A7C = 1 means the robot 1 object is driven from the partner block: robot set-up 0x19C30 tests it first
  (0x19C30-0x19C48).
  - 0x503A7C != 0, master: robot 1 = kind 3, colour side 1, machine 0x503A9C; robot 0 = kind 0, side 0 (0x19C4C-0x19CDC).
  - 0x503A7C != 0, slave: robot 1 = kind 3, side 0; robot 0 = kind 0, side 1 (0x19CE4-0x19D74).
  - 0x503A7C == 0: robot 1 = kind 1 (CPU); robot 0 side = 0x503A04 (0x19D88-0x19EF8).
- In versus 0x503A9C (opponent machine) is the partner's machine id: partner +0x00C read in state 6 (0x19678,
  0x196CC); the partner wrote its 0x503A98 there in state 5 (0x19598).
- State 1 (0x18CB0): lever bits 6/7 of 0x5024A5/0x5024A6 change 0x503A7C (bit 6 → 0, bit 7 → 1, sound 0x1100);
  the timer 0x503A10 reaching 0, or a new shot press (0x5024A5/0x5024A6 bit 0) or IN0 bit 4 (0x5024A4) while
  0x503A10 ≤ 0x27F, ends the choice (sound 0x1111): 0x503A7C != 0 → status 0x21 and +0x008 = −1; else 0x23. Which physical lever direction bits 6/7 are is in notes.md (bit 6 right, bit 7 left).
- State 2 (0x18F40): status 0x21 and +0x008 = −1 every frame; next state when the partner shows 0x20, or, when
  0x503A04 == 0, 0x21 (0x18F80-0x18FCC).
- State 6 (0x195D0): partner 0x21 → count 0x503A10 down, then status 0x20 and 0x503A7C = 1; partner 0x25 →
  0x503A7C = 1, 0x503A9C = partner +0x00C, 0x503A84 = partner +0x008, next; partner 0x20 → 0x503A7C = 1, 0x503A9C =
  partner +0x00C, next; anything else → 0x503A7C = 0, +0x008 = 0x503A80, next.
- 0x19090 (every mode-4 frame): if 0x503A7C == 0, partner status == 0x21 and own state is 8-12 or 27: clear bit 0 of
  0x10000000, status 0x20, sounds 0x111B and 2, state 5, 0x503A7C = 1 (0x190BC-0x19134).
- In the fight (0x1A3B0): the master counts 0x503A14/0x503A20 and sends them; the slave copies the partner's
  (0x1A400-0x1A418). The round end is decided only on the master (0x1A7F8-0x1A8DC), with r5 = 0x503A18 −
  (0x503A14/48 + 1) and r6 = (47 − 0x503A14 % 48)·99/48 (0x1A534-0x1A564):
  - 0x503A18 > 0xF423E, or r5 != 0, or r6 != 0 (0x1A8F0): robot 0 +0x1D2 (0x503CA2) == 0 → 0x41 (0x503AB0 = 1);
    else robot 1 +0x1D2 (0x5042A2) == 0 → 0x40 (0x503AB0 = 0); else no end.
  - otherwise, after 5 more frames (0x504CC8): 0x503AA0 == 0 (WINNING BY DECISION off) → 0x43 (5); else the ratios
    +0x1D2/+0x1D8 of robot 0 and robot 1: own lower → 0x41 (1), own higher → 0x40 (0), equal → 0x42 (2).
  The slave does not decide: it waits for partner status 0x40-0x43 and
  sets its own 0x41 / 0x40 / 0x42 / 0x43 respectively (0x1A930-0x1A9D8). Then, each pass of 0x1A3B0, by 0x503AB0
  (0x1AB9C-0x1ACAC): sound 0x1314 (0), 0x1315 (1), 0x1313 (2), 0x1312 (5) (skipped when 0x503A7C == 0 and
  0x503A80 == 9), and 0x183F8 code 0x93 (0) / 0x97 (1, 2, 5) when 0x503A04 == 0, 0x9B (0) / 0x9F (1, 2, 5) otherwise.
  0x1A770-0x1A7D8 also queues 0x97/0x9F or 0x91/0x99 when the robot-0 +0x1D2/+0x1D8 ratio drops below / returns to
  at least robot 1's (flag 0x504CC4).
- In versus the fight loop skips 0xDFCB0(robot 1) (0x1AD5C).

## Remote robot (control kinds 3 and 4)

**Kind 3, 0x27D40** (robot 1 in versus, both boards). Per frame, g1 = 0x502518 (= partner +0x028):
1. If own obj+0x02 != 1 and partner +0x02A != 1: obj+0x02 = partner +0x02A. (obj+0x02 is 1 after 0x28160; set to 0
   by 0x2EA78 in attract; its meaning is **unknown**.)
2. obj+0x00 = partner +0x028.
3. If obj+0x02 != 1: obj+0x08..+0x1C, +0x2C, +0x2E, +0x32..+0x3C, +0x50 from the partner (position, yaw etc.).
4. Always: obj+0x7C .. obj+0x1FA from the partner (table above).
5. obj+0x1FC: if the partner value differs from the stored one it is stored, and if it is not 0xFF and obj+0x02 != 1,
   **sound_cmd(obj+0x1FC)** (0x2B0F0) is called: the partner's robot sound is played on this board.
6. obj+0x200..+0x5FF = partner +0x114 (0x400 bytes, 0x27FC4).
7. robot_move 0x33440(obj). No input routine (0x37E10) is called.

The player's own board (0x27970) also takes, from the partner's +0x530 block (the partner's robot-1 fields), obj+0x3E,
+0x40, +0x42, +0x44, +0x46, +0x48, +0x4A, +0x4C, +0x50, when 0x503A7C != 0, own obj+0x02 == 0 and partner +0x53A
(its robot-1 +0x48) != 0 (0x27970-0x27A00). After sending, the partner's 0x278C8 clears its robot-1 +0x4A, +0x4C
and sets +0x46 = 0xFFFF (0x2794C-0x27958) in versus. What +0x3E..+0x46 hold is in "Hit request fields" below
(+0x48..+0x50 are the hit fields of damage.md).

**Kind 4, 0x27FE0**: 0x37E10, 0x33440, 0x24280 (no link data). Set for both robots by 0xD1450, 0xD1940, 0xD1EB0,
0xD26E0 (called from 0xD31A0, attract state 11). Measured run linkk4: 0x503AD4 and 0x5040D4 = 0x27FE0 at f11531
(attract state 12). Kind 4 is not used for linked play.

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0xC6238 | link_cn_fg_clear | writes 0 to CN 0x1A14000 and FG 0x1A14002 | 0xC6240, 0xC6248 |
| 0xC6410 | (name rejected by the check) | 0x1CA28(8, 27), 0xF5D40("%s", g0), clears 0x5770D0/D1/D4/D8, 299 × frame_end | 0xC6414-0xC645C |
| 0xC68D8 | (name rejected by the check: nothing names 0x1A10000 a status) | g0 = byte 0x1A10000 | 0xC68E0 |
| 0xC68F8 | link_read_node_id | g0 = byte 0x1A10002 | 0xC6900 |
| 0xC6918 | link_read_total_nodes | g0 = byte 0x1A10003 | 0xC6920 |
| 0xEBA28 | test_switch_pressed | g0 = 1 if 0x5023F0 bit 2 or 0x5024B4 bit 0 | 0xEBA30-0xEBA50 |
| 0xF6980 | mem_copy | copy g2 bytes from g1 to g0 (16/8/4/2/1-byte steps by alignment) | 0xF6980-0xF6ABC |
| 0x3120 | checksum16 | table (0x2F20) checksum of g2 bytes at g0, stride g1 | port matches backup 0x1D00014 |
| 0x27D40 | robot_handler_link | control kind 3: robot driven from the partner block 0x502518.. | listing above |
| 0x278C8 | link_put_opp_fields | copies robot-1 +0x3E..+0x50 to 0x503820..0x503830, clears some in versus | 0x278D0-0x27958 |
| 0x183F8 | io4_queue_put | puts g0 in the 16-byte queue 0x504C60 for I/O register 0x1C00008 | 0x18400-0x18430 |
| 0x18448 | io4_queue_send | sends one queued byte to 0x1C00008 and block +0x022, else mirrors partner +0x022 | 0x18450-0x184C4 |

## Open (unknown)

- A measured linked versus game: done after the burst fix (notes.md "Linked versus"); per-field checks of the
  block against the runs are still open.
- obj+0x02 and obj+0x3E..+0x50 meanings; block +0x000, +0x00A, +0x014..+0x020 consumers; meanings of most status
  values; what I/O register 4 (0x1C00008) drives; meanings of link registers 0x1A10000, 0x1A10012/14 and CN/FG values.
- The 0x503A04 == 2 paths (multi-node indexing by FG bit 0) have no store of 2 in the program.

## Hit request fields obj+0x3E..+0x46 and event obj+0x19A over the link (workflow wf_b54b3ba9-3ab, runs lf*, checked)

Runs: lf1 (`2510-2514:in1=fe,in2=fe`), lf2 (`2450-2650:in1=bf,in2=bf`), versus lfvs1 (tools/runvs.sh with the
master/slave backups, shots every 70 frames from f4410). Static scans in work/scratch/linkfld/.

- **+0x3E..+0x46** (five s16) are a pending request to add a pool-0x51AD10 record: +0x3E/+0x40/+0x42 an integer point,
  +0x44 an integer value, +0x46 the record type; +0x46 = −1 means nothing pending. Writers: init 0x28160 (0, and
  +0x46 = −1, 0x282C0-0x282D4); the kind-16 hit in 0xDFCB0 on the target (0xE29D4-0xE29F4: ints of the floats at
  0x577570/74/78, +0x44 = int(attacker +0x1B8), +0x46 = attacker +0x1BC); the hit code sets +0x46 = −1 on every applied
  hit (0x34514); in versus 0x278C8 on robot 1 (+0x46 = −1, clears +0x4A / +0x4C, 0x2794C-0x27958); 0x27970 copies the
  partner's block into robot 0 (0x279A0-0x279D0).
- Readers: 0x278C8 (robot 1's +0x3E..+0x50 to the send block 0x503820..0x503830), 0x28848 (init), and the hit code
  0x344A4-0x3450C, which calls 0x3F900((float)+0x3E, +0x40, +0x42, +0x44, +0x46) only in versus (0x503A7C != 0), with
  +0x46 bit 15 clear and obj+2 != 1. In 1-player they are never used apart from the copy.
- 0xDFCB0 adds its own record with a different point (fp+0x44..+0x4C) right after the stores (0xE2A08-0xE2A24); the
  coordinate frame of either point is **unknown**. lf1 f2542: 0x577570 = (−12.25, 0.491, −31.97) → ints (−12, 0, −31);
  the local record (−17.98, 0.491, −11.29), value 0.9, type 16.
- **Versus, measured (lfvs1):** master f4437 hit on robot 1: +0x3E..+0x4C = −12/16/54/0/16/10/350/16, local record
  (−26.28, 16.32, 73.01) value 0.9; sent at 0x503820.. the same frame. Slave f4463: 0x27970 copies it into robot 0, the
  hit code applies d = 350 (1000 → 650, 0x34470) and calls 0x3F900 → record (−12.0, 16.0, 54.0), value 0.0 (the value
  is int-truncated), type 16; then +0x46 = −1. Second hit master f4647 → slave f4673, 650 → 300.
- Each hit was applied once on the receiver: 0xBEF30 clears robot 1's +0x48 every frame, so the next block has
  0x502A28 = 0x0000FFFF and 0x27970's test (0x2798C, 0x502A2A != 0) fails. The master never applies hits to its robot
  1 because robot 1 has obj+0x30 = 3 in versus and 0x33440 skips the whole hit block then (0x33EB0-0x33EB4 → 0x34588).
- **obj+0x19A** is a one-frame event index into the per-machine table *(obj+0x70)+0x30 (12-byte records: kind, part
  index i, pointer p; damage_detail.md section 7). Kinds 0 / −2 set obj+0xDA[i], kinds 1 / −1 set obj+0xB6[i]; these
  are per-part model selectors passed as g3 to the part drawers (0x34A5C / 0x34AA0 / 0x34AD8 → 0x8E970;
  0x34BDC / 0x34C20 / 0x34C58 → 0x8EBF0), where a part's model entry = list word1 + 16·flag (animation_data.md). Kind 2
  sets obj+0xB0[i]; +0xB2 picks a model entry *(*(obj+0x70))+0xC + (+0xB2 << 4), drawn at 0x34DA0-0x34E3C. lf2:
  f5435 event 0 → (−1, 2): +0x19E = 2 (0x36218), 0x503B8A = 1 (0x36228); f5515 event 12 → (1, 8): 0x503B96 = 1;
  f5878 event 1 → (2, 1): 0x503B82 = 1.
- When the flag was 0 the event adds a 30-frame pool-0x51B070 record (0x40228(30, p); +2 counts down at 0x42C68;
  0x42B50 writes p's 12-byte entry (+2 >> 1) to 0x804000/4/8) and 0x33440 adds a type-4, value-1.5 pool-0x51AD10
  record at 0x36490 (0x3FAE0). When the flag was already > 0: type 6 and 0x3FB80. lf2 f5435: 0x51B074 = 0x2BF2294,
  30 down to 0 at f5464.
- **obj+0x19E** = the part index of a kind −1 / −2 event (the max/3 health entry 0 of every table). Temjin's 0x693A0
  (param+0x434) then writes obj+0xB6[+0x19E] = 2 + (frame & 3) every frame while +0x19E != 0 (lf2: 1264 frames,
  f5436-6699). Other writers: init 0x28438, the link copy 0x27ECC.
- **Link:** the sender's 0x27970 copies +0x19A to 0x5033D2 and sets it to −1 (0x27C10 / 0x27C18), and +0x19E to
  0x5033D6 (0x27C1C). The receiver's 0x27D40 copies block +0xBA into robot 1 +0x19A (0x27EC4) and block +0xBE into
  +0x19E (0x27ECC); robot 1's 0x33440 consumes the event and sets −1 (0x35B8C). The part-flag arrays are not in the
  block. lfvs1: slave f4543 event 3 → master f4522 (boards are not frame-locked); slave f4673 event 0 → master f4652
  +0x19E = 2.
- **Unknown:** what the records and model changes look like on screen; 0x3FB80; other machines' use of +0x19E;
  whether the link always delivers exactly once (2 hits and 3 events checked); shot-slot hits in versus; the cause of
  the run differences (lf1b had no hit at f2542, lf2b no CPU hit at all).
