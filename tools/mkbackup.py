# usage: mkbackup.py <in_backup.bin(0x10000 file, 0x1D00000..)> <out> <attr byte> [difficulty byte]
# port of 0x3120 (checksum of 34 bytes from 0x1D00016, stored at 0x1D00014 by 0x22F0/0x26B8)
import sys, struct
prog = open('J:/von-decomp/work/prog.bin','rb').read()
def tbl(i):
    v = struct.unpack_from('<h', prog, 0x2f20 + 2*i)[0]   # ldos: sign-extended
    return v & 0xffffffff
def csum(b):
    g6 = 0xdebdeb00
    for x in b:
        g4 = tbl((g6 >> 24) & 0xff) & 0xffff
        g5 = ((x + g6) << 8) & 0xffffffff
        g6 = ((g4 << 16) ^ g5) & 0xffffffff
    g0 = tbl(g6 >> 24)
    g6 = ((g6 << 8) & 0xffffffff) >> 16
    return (g6 ^ g0) & 0xffff
d = bytearray(open(sys.argv[1],'rb').read())
print('stored %04x computed %04x' % (struct.unpack_from('<H', d, 0x14)[0], csum(d[0x16:0x16+34])))
if len(sys.argv) > 3:
    d[0x28] = int(sys.argv[3])
    if len(sys.argv) > 4:   # optional GAME DIFFICULTY 0x1D00021: 1 HARD, 2 VERY HARD, 3 EASY, other NORMAL (notes.md)
        d[0x21] = int(sys.argv[4])
    struct.pack_into('<H', d, 0x14, csum(d[0x16:0x16+34]))
    d[0x20c:0x20c+0x20c] = d[0:0x20c]
    open(sys.argv[2],'wb').write(d)
    print('wrote', sys.argv[2], 'attr', d[0x28], 'csum %04x' % csum(d[0x16:0x16+34]))
