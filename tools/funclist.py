"""Whole-program function list for arcade Virtual-On (vonu) i960 image.

usage: python tools/funclist.py work/prog.bin docs/names.tsv > work/funcs_raw.tsv
Uses tools/i960discover.py (VO entry points) to find functions; per function prints address, size (bytes covered by
its instructions), callers, callees, work-RAM addresses it references (lda / absolute ld/st) and ROM strings it
references. Names and purposes come from docs/names.tsv (address<TAB>name<TAB>purpose<TAB>source), written by hand
from established facts only.
"""
import sys, os, re, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i960discover as D
from i960dis import decode

img = D.Image(open(sys.argv[1], 'rb').read())
data = img.data
names = {}
if len(sys.argv) > 2 and os.path.exists(sys.argv[2]):
    for line in open(sys.argv[2], encoding='utf-8'):
        if line.startswith('#') or not line.strip():
            continue
        p = line.rstrip('\n').split('\t')
        names[int(p[0], 16)] = p[1:]

funcs = D.discover(img, [])
callers = {}
for e, f in funcs.items():
    for c in f['calls']:
        callers.setdefault(c, set()).add(e)


def string_at(a):
    if not (0 <= a < len(data)):
        return None
    s = bytearray()
    while a < len(data) and 0x20 <= data[a] < 0x7f and len(s) < 60:
        s.append(data[a]); a += 1
    if len(s) >= 4 and (a >= len(data) or data[a] == 0):
        return s.decode()
    return None


def refs(f):
    """Absolute constants used by lda / ld / st with a 32-bit displacement (MEMB modes 12/13 abs)."""
    ram, strs = set(), set()
    for a in f['insns']:
        w = img.word(a)
        op = w >> 24
        if op < 0x80 or not (w >> 12) & 1:
            continue
        mode = (w >> 10) & 15
        if mode in (12, 13):       # disp / abs disp(reg)
            v = img.word(a + 4)
            if 0x500000 <= v < 0x600000 or 0x1000000 <= v < 0x2000000:
                ram.add(v)
            elif op == 0x8C:
                s = string_at(v)
                if s:
                    strs.add(s)
    return ram, strs


print('addr\tsize\tninsn\tcallers\tcallees\tram_refs\tstrings\tname\tpurpose\tsource')
for e in sorted(funcs):
    f = funcs[e]
    ins = f['insns']
    size = (max(ins) - min(ins) + 4) if ins else 0
    ram, strs = refs(f)
    nm = names.get(e, ['unknown', '', ''])
    while len(nm) < 3:
        nm.append('')
    print('%06x\t%d\t%d\t%s\t%s\t%s\t%s\t%s' % (
        e, size, len(ins),
        ' '.join('%x' % c for c in sorted(callers.get(e, ()))),
        ' '.join('%x' % c for c in sorted(f['calls'])),
        ' '.join('%x' % c for c in sorted(ram))[:400],
        ' | '.join(sorted(strs))[:300],
        '\t'.join(nm)))
