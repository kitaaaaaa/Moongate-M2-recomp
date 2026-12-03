"""usage: python tools/xref.py work/prog.bin HEX [HEX...]  -- instructions whose 32-bit displacement/word equals HEX
(lda/ld/st absolute or disp(reg)), and direct call/branch targets equal to HEX, with the containing function."""
import sys, os, struct, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i960discover as D
img = D.Image(open(sys.argv[1], 'rb').read())
funcs = D.discover(img, [])
owner = {}
for e, f in funcs.items():
    for a in f['insns']:
        owner.setdefault(a, e)
from i960dis import decode
targets = [int(x, 16) for x in sys.argv[2:]]
for a in sorted(owner):
    w = img.word(a)
    op = w >> 24
    hit = None
    if op >= 0x80 and (w >> 12) & 1 and ((w >> 10) & 15) in (12, 13, 14, 15) and a + 4 in owner or op >= 0x80 and (w >> 12) & 1 and ((w >> 10) & 15) in (12, 13, 14, 15):
        v = img.word(a + 4)
        if v in targets: hit = v
    if 0x08 <= op <= 0x0b or 0x10 <= op <= 0x17:
        d = w & 0xfffffc
        if d & 0x800000: d -= 0x1000000
        if (a + d) in targets: hit = a + d
    if hit is not None:
        print('%06x in %06x: %s' % (a, owner[a], decode(img.data, a)[1]))
