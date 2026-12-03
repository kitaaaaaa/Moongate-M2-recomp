"""Dump the per-machine parameter blocks (0x19270[id]) for a range of offsets, all 10 machines side by side.
usage: python tools/params.py work/prog.bin <from_hex> <to_hex> [f|i]   (f = show floats where they look like floats)"""
import struct, sys
d = open(sys.argv[1], 'rb').read()
lo, hi = int(sys.argv[2], 16), int(sys.argv[3], 16)
names = ['TEMJIN', 'VIPER2', 'BELGDOR', 'RAIDEN', 'DORKAS', 'FEIYEN', 'APHARMD', 'BALBAS', 'id8', 'id9']
base = [struct.unpack_from('<I', d, 0x19270 + 4 * i)[0] for i in range(10)]


def fmt(v):
    f = struct.unpack('<f', struct.pack('<I', v))[0]
    if v and 0x30000000 <= (v & 0x7fffffff) <= 0x4a000000:
        return '%.4g' % f
    if v >= 0x80000000 and v > 0xffff0000:
        return '%d' % (v - 0x100000000)
    return '0x%x' % v if v > 0xffff else '%d' % v


print('off   ' + ' '.join('%10s' % n for n in names))
for o in range(lo, hi, 4):
    print('+%03x ' % o + ' '.join('%10s' % fmt(struct.unpack_from('<I', d, b + o)[0]) for b in base))
