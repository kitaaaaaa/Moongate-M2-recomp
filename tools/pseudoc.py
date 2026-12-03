"""i960 -> pseudo-C lister for one function (or several), for reading and annotating.

usage: python tools/pseudoc.py work/prog.bin <func_hex> [...]   (functions as found by tools/i960discover.py)

One C-like statement per instruction, with the instruction address in a comment, labels on branch targets and
names from docs/symbols.tsv (address<TAB>name, functions and RAM) where present. Operand semantics follow the i960
KA/KB manuals: `op src1,src2,dst` means dst = src2 OP src1 (subo, shlo, divo, remo, subr, divr ...);
`cmpX a,b` + `bY` compares a with b; `cmpibY a,b,t` branches when (a Y b). Real ops: suffix r = single (32-bit
float in one register), rl = double (register pair, e.g. g4:g5). fp0-fp3 are the 80-bit float registers.
This is a reading aid, not a decompiler: registers keep their names, there is no type or variable recovery.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i960discover as D
from i960dis import decode

HERE = os.path.dirname(os.path.abspath(__file__))
SYMS = {}
p = os.path.join(HERE, '..', 'docs', 'symbols.tsv')
if os.path.exists(p):
    for line in open(p, encoding='utf-8'):
        if line.startswith('#') or not line.strip():
            continue
        a, n = line.rstrip('\n').split('\t')[:2]
        SYMS[int(a, 16)] = n

LAST = [None]
SIZE = {'ld': 'u32', 'st': 'u32', 'ldos': 'u16', 'stos': 'u16', 'ldis': 's16', 'stis': 's16', 'ldob': 'u8',
        'stob': 'u8', 'ldib': 's8', 'stib': 's8', 'ldl': 'u64', 'stl': 'u64', 'ldt': 'u96', 'stt': 'u96',
        'ldq': 'u128', 'stq': 'u128'}
CC = {'e': '==', 'ne': '!=', 'l': '<', 'le': '<=', 'g': '>', 'ge': '>=', 'o': 'unordered', 'no': 'ordered'}
BIN = {'addo': '+', 'addi': '+', 'subo': '-', 'subi': '-', 'mulo': '*', 'muli': '*', 'divo': '/', 'divi': '/',
       'remo': '%', 'remi': '%', 'and': '&', 'or': '|', 'xor': '^', 'shlo': '<<', 'shli': '<<', 'shro': '>>u',
       'shri': '>>s', 'addr': '+f', 'subr': '-f', 'mulr': '*f', 'divr': '/f', 'addrl': '+d', 'subrl': '-d',
       'mulrl': '*d', 'divrl': '/d', 'andnot': '&~', 'notand': '~&', 'shrdi': '>>s(rnd)', 'modi': 'mod'}


def sym(v):
    if v in SYMS:
        return SYMS[v]
    return None


def num(t):
    if re.fullmatch(r'0x[0-9a-f]+', t):
        v = int(t, 16)
        s = sym(v)
        return s if s else t
    return t


def mem(t):
    """i960dis memory operand text -> C expression of the address."""
    m = re.fullmatch(r'(0x[0-9a-f]+)?(?:\((\w+)\))?(?:\[(\w+)\*(\d+)\])?', t)
    if not m:
        return t
    disp, base, idx, sc = m.groups()
    parts = []
    if base:
        parts.append(base)
    if disp:
        v = int(disp, 16)
        if base or idx:
            if v >= 0x80000000:
                parts.append('- 0x%x' % (0x100000000 - v))
            else:
                parts.append('+ ' + (sym(v) or disp) if parts else (sym(v) or disp))
        else:
            parts.append(sym(v) or disp)
    if idx:
        parts.append(('+ ' if parts else '') + '%s*%s' % (idx, sc))
    return ' '.join(parts) if parts else '0'


def stmt(a, text):
    p = text.split(None, 1)
    m = p[0]
    ops = [o.strip() for o in p[1].split(',')] if len(p) > 1 else []
    ops = [num(o) if not o.startswith('(') and '(' not in o and '[' not in o else o for o in ops]
    if m in SIZE and m.startswith('ld'):
        return '%s = *(%s *)(%s);' % (ops[1], SIZE[m], mem(p[1].split(',')[0].strip()))
    if m in SIZE and m.startswith('st'):
        return '*(%s *)(%s) = %s;' % (SIZE[m], mem(p[1].split(',')[1].strip()), ops[0])
    if m == 'lda':
        e = mem(p[1].split(',')[0].strip())
        return '%s = %s;' % (ops[1], e)
    if m in ('mov', 'movl', 'movt', 'movq', 'movr', 'movrl', 'movre'):
        return '%s = %s;%s' % (ops[1], ops[0], '' if m == 'mov' else '  /* %s */' % m)
    if m in BIN and len(ops) == 3:
        return '%s = %s %s %s;' % (ops[2], ops[1], BIN[m], ops[0])
    if m in ('cmpi', 'cmpo', 'cmpr', 'cmprl'):
        LAST[0] = (ops[0], ops[1], m)
        return 'cc = cmp(%s, %s);%s' % (ops[0], ops[1], '' if m in ('cmpi', 'cmpo') else '  /* %s */' % m)
    if m in ('b', 'call', 'bal'):
        t = int(ops[0], 16) if ops[0].startswith('0x') else None
        n = sym(t) if t is not None else None
        if m == 'b':
            return 'goto L_%s;' % ops[0][2:] if ops[0].startswith('0x') else 'goto %s;' % ops[0]
        return '%s(%s);  /* %s, g0..g3 args */' % (n or 'F_' + ops[0][2:], '', m) if t is not None else '%s %s;' % (m, ops[0])
    if m in ('callx', 'bx', 'balx'):
        return '%s %s;' % ('call *' if m != 'bx' else 'goto *', mem(p[1].strip()))
    if m == 'ret':
        return 'return;'
    if re.fullmatch(r'b(e|ne|l|le|g|ge|o|no)', m):
        if LAST[0] and m[1:] not in ('o', 'no'):
            x, y, k = LAST[0]
            return 'if (%s%s %s %s) goto L_%s;' % ('(unsigned)' if k == 'cmpo' else '(float)' if k == 'cmpr' else '(double)' if k == 'cmprl' else '', x, CC[m[1:]], y, ops[0][2:])
        return 'if (cc %s) goto L_%s;' % (CC[m[1:]], ops[0][2:])
    mm = re.fullmatch(r'cmp([io])b(e|ne|l|le|g|ge|o|no)', m)
    if mm:
        return 'if (%s%s %s %s) goto L_%s;' % ('' if mm.group(1) == 'i' else '(unsigned)', ops[0], CC[mm.group(2)], ops[1], ops[2][2:])
    if m in ('bbs', 'bbc'):
        return 'if (%s(%s >> %s) & 1) goto L_%s;' % ('' if m == 'bbs' else '!', ops[1], ops[0], ops[2][2:])
    if m == 'setbit':
        return '%s = %s | (1 << %s);' % (ops[2], ops[1], ops[0])
    if m == 'clrbit':
        return '%s = %s & ~(1 << %s);' % (ops[2], ops[1], ops[0])
    if m == 'notbit':
        return '%s = %s ^ (1 << %s);' % (ops[2], ops[1], ops[0])
    if m == 'chkbit':
        return 'cc = (%s >> %s) & 1;' % (ops[1], ops[0])
    if m == 'not':
        return '%s = ~%s;' % (ops[1], ops[0])
    if m in ('cvtir', 'cvtilr'):
        return '%s = (float)%s;  /* %s int -> real */' % (ops[1], ops[0], m)
    if m in ('cvtzri', 'cvtzril', 'cvtri'):
        return '%s = (int)%s;  /* %s real -> int%s */' % (ops[1], ops[0], m, ' (truncate)' if 'z' in m else '')
    if m in ('cmpdeci', 'cmpinci'):
        return 'cc = cmp(%s, %s); %s = %s %s %s;' % (ops[0], ops[1], ops[2], ops[1], '-' if 'dec' in m else '+', ops[0])
    return '/* %s */' % text


def lister(img, funcs, e):
    f = funcs[e]
    ins = f['insns']
    targets = set()
    for a in ins:
        ln, t, info = decode(img.data, a)
        if info.get('target') is not None and info.get('kind') != 'call':
            targets.add(info['target'])
    out = ['/* %s  (0x%x) */' % (sym(e) or 'F_%x' % e, e), 'void %s(void)' % (sym(e) or 'F_%x' % e), '{']
    prev = None
    for a in ins:
        ln, t, info = decode(img.data, a)
        if a in targets or (prev is not None and a != prev):
            out.append('L_%x:' % a)
        s = stmt(a, t)
        out.append('    %-60s /* %06x: %s */' % (s, a, t))
        prev = a + ln
    if e in f.get('tables', {}) or f['tables']:
        for at, (tb, tg) in sorted(f['tables'].items()):
            out.append('    /* switch at %x: table 0x%x -> %s */' % (at, tb, ' '.join('%x' % x for x in tg)))
    out.append('}')
    return '\n'.join(out)


if __name__ == '__main__':
    img = D.Image(open(sys.argv[1], 'rb').read())
    funcs = D.discover(img, [])
    for h in sys.argv[2:]:
        print(lister(img, funcs, int(h, 16)))
        print()
