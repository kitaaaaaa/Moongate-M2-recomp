# Link board (Model 2 COMMUNICATION board, firmware EPR-18643A) — what is established

Sources: static reading of the firmware epr-18643a.7 (Z80 disassembler and crawler in work/scratch/link_fw/z80fw/,
listing epr18643a.lst), the NEC uPD72103A user's manual (S10766EJ9V0UM00, 9th ed. 1997, local copy
work/scratch/link_fw/upd72103_doc/), MAME m2comm.cpp/.h and model2.cpp (ref/mame), and the i960 programs of vonu and
vonr (tools/xref.py, tools/pseudoc.py). Workflow "m2comm-understand", 2026-12-03, with a critic pass that re-checked
the claims against the files. **Nothing here has been run on an emulated Z80 yet.** Raw reports:
work/scratch/link_fw/understand.md.

## Parts (MAME board lists, m2comm.cpp)
Z80 (Z0840008PSC), NEC uPD72103A HDLC controller, SRAMs (5× MB84256A on the 18643A board), PALs 315-5751, 315-5752,
315-5753A, 315-5547 (not dumped), jumpers JP1-JP9.

## Firmware
- Byte order: the file is plain Z80 order (offset 0 `c3 a2 01` = JP 01A2h; CRC b5e048ec as MAME). MAME's
  ROM_LOAD16_WORD_SWAP is not the Z80's view (MAME runs no Z80 for it). Text at 0080: "Copyright SEGA ENTERPRISES,
  LTD. 1995", "$Id: 837-10074.s,v 2.1 1995/08/08 08:50:54 match Rel $".
- Z80 map as used: ROM 0000-7FFF (code 0000-0739, IM2 tables 7DE0/7EE0, rest FF; no banking); work RAM 8000-9FFF
  (SP A000); shared RAM C000-FFFF (= i960 0x1A00000-0x1A03FFF), two banks selected by port 50h bit 0 (ZFG).
- Ports used: 00h/01h/03h = uPD72103A (A1A0 = 00 control/status, 01 FIFO-active, 11 FIFO); 50h ZFG; 40h, 60h, 70h,
  20h board latches (purpose **unknown**; see gaps). No IN reads jumpers.
- uPD72103A set-up (manual Fig 2-10 path): MSET `34 00 00 c1 00 10 10 04` → command ring C100 (16×16 bytes), status
  ring C200 (16×16), receive buffer table C300 (4×4); chip DMA address = Z80 address. MDST
  `35 ff 62 10 40 05 00 00 10 00 10 00 00` → 16-bit FCS, marks between frames, NRZI, external clocks, 8-byte DMA
  blocks, no address check, OCT=1, **LAPD mode on**, STBC=5, RXBS=MAXD=0x1000, retry for ever. Then LOPN, GOWR 01.
- Mode byte shared[1] (read once after power-on): 0 relay, 1 master, ≥2 slave. **FG is not used** by the firmware
  (port 50h is read once at boot into 8029, never read again) — contradicting MAME's "fallback to m_fg".
- Negotiation (frame type 11h: +9 count, +10 id, +11 sync flags, +12 relay counter): only the master (0356, on each
  vector-EF interrupt) originates it. Slaves decrement the id as it passes, relays add 1 to the relay counter.
  Result with S slaves, R relays: master id 1, slaves S+1 .. 2 downstream, node count shared[3] = S+1 (relays not
  counted), shared[4] = relays upstream; a relay's id = the id value passing it (not 0 as MAME's simulation sets).
- **All cabinets in mode 0 → no node ever starts the count**: shared[3] stays FF, shared[0] stays 0. A Relay
  cabinet (vonr, which always writes mode 0) needs one master and exactly one slave in the ring to see
  "Network Total Nodes: 2".
- Data phase: each node sends E000-EDFF (0xE00 bytes, inline header 02) and receives into E000+[0x14]
  (the i960 writes 0x700 → E700 = shared 0x2700). Each node therefore passes on the first 0x700 bytes it received
  (a shift register round the ring). Frame type 12h is handled and forwarded but never originated by this firmware.

## Main board side
- i960: CN 0x1A14000, FG 0x1A14002 (bit 7 polled), shared RAM 0x1A10000 mirror. vonu link_check 0xC64A0: CN=1,
  wait on FG bit 7, write mode [1] and [0x14] = [0x12] >> 1. vonr: 0xA2800 (see notes.md "Relay set").
- Boot handshake timing (B5 in the raw report): with MAME's `fg_r = ~zfg << 7` the i960 would write [1] and [0x14]
  after the Z80 has read them. Only "FG bit 7 = ZFG bit 0, not inverted, i960 on the opposite bank" lets the
  handshake work (MAME's own m2comm.h comment says bit 7 is connected to ZFG bit 0). Deduction from code timing,
  **not measured**.

## Gaps (not established; PAL dumps, a board trace or hardware measurement needed)
- G1 bank-select rule (which bank the i960 and the chip's DMA see vs ZFG).
- G2 FG/ZFG polarity (B5 deduction only).
- G3 whether CN=0 holds the Z80 and the uPD72103A in reset (the code implies yes).
- G4 IM2 vector sources: EF (candidate: main-board VINT) and FF (candidate: uPD72103A INT, port 60h = CLRINT).
- G5 ports 20h (LED?), 40h (bit 1 with EI, bit 0 pulsed per token), 60h, 70h (set around each send).
- G6 LAPD wiring: GI2 (transmit enable), GO3 (transmit request), GO1/GO2; whether hardware repeats RxD to TxD.
- G7 clocks: Z80, uPD72103A CLK, TxC/RxC baud.
- G9 who originates frame type 12h. G10 uPD72103A AC timing (data sheet S10189J not found), FFh stop rule (Q.42),
  RBAFIFO depth 3 vs 4. G11 ring wiring and jumper roles.

## epr-18022.ic2 (vonr archive)
Z80 (DI; IM 1; JP 0100h), RAM E000-FFFF, ports IN 20h/21h/26h, OUT 22h-26h/28h/2Eh, command byte from port 21h,
outputs to 22h-25h; error codes C0h/F9h/86h (7-segment "0"/"1"/"E" patterns, identification **unknown**).
Not a link firmware; which board it belongs to is **unknown**.
