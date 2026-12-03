"""pc -> containing function (from tools/i960discover.py), cached in work/owners.pkl.
Library: owner(pc) -> function start or None. CLI: python tools/owners.py <log> [base]  -- annotates W/R lines of a
measurement log with the function and, if base (hex) is given, the offset from base: prints per offset the
writers/readers (function:pc) and values seen."""
import os, sys, pickle
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = os.path.join(HERE, '..', 'work', 'owners.pkl')
_own = None


def owner(pc):
    global _own
    if _own is None:
        if os.path.exists(CACHE):
            _own = pickle.load(open(CACHE, 'rb'))
        else:
            import i960discover as D
            img = D.Image(open(os.path.join(HERE, '..', 'work', 'prog.bin'), 'rb').read())
            funcs = D.discover(img, [])
            _own = {}
            for e in sorted(funcs, reverse=True):
                for a in funcs[e]['insns']:
                    _own[a] = e
            pickle.dump(_own, open(CACHE, 'wb'))
    return _own.get(pc)


if __name__ == '__main__':
    base = int(sys.argv[2], 16) if len(sys.argv) > 2 else None
    acc = {}
    for line in open(sys.argv[1]):
        p = line.split()
        if len(p) != 6 or p[0] not in 'WR':
            continue
        k, f, pc, a, n, v = p[0], int(p[1]), int(p[2], 16), int(p[3], 16), int(p[4]), int(p[5], 16)
        key = (a - base if base is not None else a, n)
        d = acc.setdefault(key, {})
        d.setdefault((k, owner(pc) or 0, pc), []).append(v)
    for (o, n), d in sorted(acc.items()):
        s = '  '.join('%s %x:%x x%d [%s]' % (k, fn, pc, len(vs), ' '.join('%x' % x for x in sorted(set(vs))[:4]))
                      for (k, fn, pc), vs in sorted(d.items()))
        print(('+%03x' if base is not None else '%06x') % o, n, s)
