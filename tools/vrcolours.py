#!/usr/bin/env python3
"""vrcolours.py: the home versions' custom VR colours for the arcade port's machine select (user, 2026-12-04: restore
the home ports' up/down colour choice at the select screen; the PS2 set first, then the PC set, duplicates removed).

Reads the user's own copies of the games (nothing is copied into the repository) and writes a text file the port
loads with M2_VRCOL=<file> (src/board/vrcol.c):
    m c s <384 hex digits>
machine id m 0-7 (TEMJIN VIPER2 BELGDOR RAIDEN DORKAS FEI-YEN APHARMD BAL-BAS-BOW), choice c (0 = the arcade's own
colours), slot s 0-3 = the arcade ramp ids m*4+s (table 0x142E94: slots 0/1 colour side 0, rows 1/3; 2/3 side 1, rows
5/7), then the ramp: 64 x (R, G, B) bytes, dark to light, as the arcade loader 0xE2C80 reads it.

Where the data is (measured, docs/notes.md "VR colours"; workflow wf_a956c277-f0b, both reports re-checked):
- PS2 (SLPM-62767): choice tables in the ELF: 0x31F040 u32 pointers per VR to 16-byte records (u32 ramp id per slot),
  counts 0x541B08; ramp id -> address: ids 40-43 0x116E98 / 0x116F58 / 0x117018 / 0x1170D8 in datarom.bin, others
  bank2.bin u32[0x42E94 + 4 id] - 0x02EA0BB8 (FUN_0014ac50). datarom.bin and bank2.bin are entries of BIN.PAK.
  Choice 0 is the arcade's own set (ids 4m..4m+3).
- PC (V_ON.EXE): machine table 0x6A0038 (16 bytes per machine) -> colour table, 8 pairs of ramp pointers (A, B);
  the battle loader puts the chosen colour's A / B in rows 1 / 3 (side 1) or 5 / 7 (side 2) (FUN_004f358b), so a PC
  colour is the same pair on either side: slots (A, B, A, B). .data file offset = VA - 0x401200.

usage: python -I tools/vrcolours.py <PS2 folder with SLPM_627.67 and BIN.PAK> <V_ON.EXE> <out file>"""
import os, struct, sys


def ps2_choices(folder):
    elf = open(os.path.join(folder, 'SLPM_627.67'), 'rb').read()
    phoff, phnum = struct.unpack_from('<I', elf, 0x1C)[0], struct.unpack_from('<H', elf, 0x2C)[0]
    segs = []
    for i in range(phnum):
        t, off, va, pa, fs, ms, fl, al = struct.unpack_from('<8I', elf, phoff + i * 32)
        if t == 1:
            segs.append((va, off, fs, ms))

    def u32(va):
        for s, o, fs, ms in segs:
            if s <= va < s + fs:
                return struct.unpack_from('<I', elf, o + va - s)[0]
        raise KeyError(hex(va))
    with open(os.path.join(folder, 'BIN.PAK'), 'rb') as f:
        h = f.read(0x8000)
        assert h[:7] == b'PAKFILE', 'BIN.PAK header'
        ents = {}
        for i in range(struct.unpack_from('>I', h, 8)[0]):
            o = 0x10 + i * 64
            ents[h[o:o + 56].split(b'\0')[0].decode('ascii')] = struct.unpack_from('>II', h, o + 56)

        def pak(nm):
            sec, sz = ents[nm]
            f.seek(sec * 2048)
            return f.read(sz)
        dr, b2 = pak('datarom.bin'), pak('bank2.bin')

    def ramp(v):
        o = [0x116E98, 0x116F58, 0x117018, 0x1170D8][v - 40] if 40 <= v <= 43 else struct.unpack_from('<I', b2, 0x42E94 + 4 * v)[0] - 0x02EA0BB8
        return dr[o:o + 0xC0]
    out = []
    for m in range(8):
        p, n = u32(0x31F040 + 4 * m), u32(0x541B08 + 4 * m)
        out.append([tuple(ramp(u32(p + 16 * c + 4 * s)) for s in range(4)) for c in range(n)])
    return out


def pc_choices(exe):
    d = open(exe, 'rb').read()
    F = lambda va: va - 0x401200
    u32 = lambda va: struct.unpack_from('<I', d, F(va))[0]
    out = []
    for m in range(8):
        t = u32(0x6A0038 + 16 * m)
        ch = []
        for c in range(8):
            a, b = d[F(u32(t + 8 * c)):F(u32(t + 8 * c)) + 192], d[F(u32(t + 8 * c + 4)):F(u32(t + 8 * c + 4)) + 192]
            ch.append((a, b, a, b))
        out.append(ch)
    return out


def main():
    ps2, pc, outp = sys.argv[1], sys.argv[2], sys.argv[3]
    A, B = ps2_choices(ps2), pc_choices(pc)
    lines, counts = [], []
    for m in range(8):
        seen, ch = set(), []
        # PORT CHANGE (user report 2026-12-04: "some of the alternate colors still have the color of the normal robot
        # on them"): PC colours 0 and 1 are the PC's own standard colours (FUN_005cbf60: 1P colour 0x69FFF0[m] = 0,
        # 2P colour 0x6A0010[m] = 1 when colour select is off); their ramp pairs are the arcade's standard 1P / 2P
        # pairs (ids 4m, 4m+1 / 4m+2, 4m+3, measured for every machine). As (A, B, A, B) they gave choices that show
        # the standard robot (1P or 2P look). A PC colour whose pair is a standard pair of choice 0 is left out.
        std = {(A[m][0][0], A[m][0][1]), (A[m][0][2], A[m][0][3])}
        for c in A[m] + [c for c in B[m] if (c[0], c[1]) not in std]:   # PS2 first, then PC; a choice equal in all 4 ramps to an earlier one is left out
            if c not in seen:
                seen.add(c); ch.append(c)
        counts.append(len(ch))
        for ci, c in enumerate(ch):
            for s in range(4):
                lines.append(f'{m} {ci} {s} {c[s].hex()}')
    os.makedirs(os.path.dirname(os.path.abspath(outp)), exist_ok=True)
    open(outp, 'w').write('\n'.join(lines) + '\n')
    print('choices per machine:', counts)


if __name__ == '__main__':
    main()
