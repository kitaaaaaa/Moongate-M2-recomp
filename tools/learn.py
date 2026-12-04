#!/usr/bin/env python3
"""learn.py: a bot learns while it plays (user request, 2026-12-04: the bots should learn as they play; the pool starts
from the current defaults, each gene set plays 4 fights in turn, one pool per board).

The bot (mbuild/src/bot.c, M2_BOTLEARN=<dir>) reloads <dir>/genes.txt at the start of each fight when it changed and
appends one line per fight to <dir>/results.txt:
    frame gen member dealt taken ko ko_frames result(3 won / 4 lost / 0) machine opp_machine versus
This script keeps a pool of 8 gene sets for that board in <dir>/state.json, the way tools/evolve.py does: the first
pool is the defaults plus 7 copies mutated at rate 0.5 (evolve.py's start); each member plays FIGHTS fights; its score
is the mean of evolve.py's fight score (fight_score) over its fights; after all 8, the better half stays and the rest
are bred from it (evolve.py's rank tournament, breed and mutate). Every fight goes to <dir>/log.tsv ("fight" lines)
and every generation's ranking too ("fit" lines, like evolve.py's).

usage: python -I tools/learn.py <dir>   (runs until stopped; checks results.txt every second)"""
import json, os, random, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from evolve import GENES, mutate, breed, fight_score

POP, FIGHTS = 8, 4   # user: 4 fights per gene set; a pool of 8 like evolve.py


def write_genes(d, st):
    g = st['pop'][st['member']]
    tmp = d + '/genes.tmp'
    with open(tmp, 'w') as f:
        f.write(f"gen {st['gen']}\nmember {st['member']}\n")
        for n in GENES:
            f.write(f'{n} {g[n]}\n')
    for _ in range(50):   # the bot may have the file open for a moment
        try:
            os.replace(tmp, d + '/genes.txt'); return
        except OSError:
            time.sleep(0.1)


def fight_points(w):
    dealt, taken, ko, kof, res = (int(x) for x in w[3:8])
    won, lost = int(res == 3), int(res == 4)
    return fight_score(dealt, taken, won, lost, ko, max(0, 3600 - kof) / 6 if ko else 0.0)


def main():
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)
    sp = d + '/state.json'
    if os.path.exists(sp):
        st = json.load(open(sp))
        for g in st['pop']:   # genes added since the pool was saved start at their defaults
            for n, v in GENES.items():
                g.setdefault(n, v[0])
    else:
        random.seed(f'{d} start')
        base = {n: v[0] for n, v in GENES.items()}
        st = {'gen': 0, 'member': 0, 'fights': 0, 'pts': [[] for _ in range(POP)], 'pop': [base] + [mutate(base, 0.5) for _ in range(POP - 1)], 'offset': 0}
    write_genes(d, st)
    json.dump(st, open(sp + '.tmp', 'w'), indent=1); os.replace(sp + '.tmp', sp)
    rp = d + '/results.txt'
    while True:
        lines = []
        if os.path.exists(rp):
            with open(rp, 'rb') as f:   # bytes: the offset must count the CRLF line ends the bot writes
                f.seek(st['offset'])
                data = f.read()
            keep = data[:data.rfind(b'\n') + 1]   # whole lines only
            st['offset'] += len(keep)
            lines = keep.decode().splitlines()
        log = open(d + '/log.tsv', 'a')
        for ln in lines:
            w = ln.split()
            if len(w) < 11:
                continue
            gen, mem = int(w[1]), int(w[2])
            pts = fight_points(w)
            log.write(f'{gen}\tfight\t{mem}\t{pts}\t' + '\t'.join(w) + '\n')
            if gen != st['gen'] or not 0 <= mem < POP:
                continue   # played with genes from before the last breeding: logged only
            st['pts'][mem].append(pts)
            if mem == st['member']:
                st['fights'] += 1
            if st['fights'] >= FIGHTS:
                st['member'] += 1; st['fights'] = 0
                if st['member'] >= POP:   # generation done: rank by the mean score, keep the better half, breed
                    fit = [sum(p) / len(p) if p else float('-inf') for p in st['pts']]
                    rank = sorted(range(POP), key=lambda k: -fit[k])
                    for k in rank:
                        log.write(f"{st['gen']}\tfit\t{k}\t{fit[k]}\t{len(st['pts'][k])}\t{json.dumps(st['pop'][k])}\n")
                    random.seed(f"{d} gen {st['gen']}")
                    keep = [st['pop'][k] for k in rank[:POP // 2]]
                    kids = []
                    while len(keep) + len(kids) < POP:
                        a = keep[min(random.randrange(len(keep)), random.randrange(len(keep)))]
                        b = keep[min(random.randrange(len(keep)), random.randrange(len(keep)))]
                        kids.append(breed(a, b))
                    st.update(gen=st['gen'] + 1, member=0, fights=0, pop=keep + kids, pts=[[] for _ in range(POP)])
                    print(f"gen {st['gen'] - 1}: best {fit[rank[0]]:.0f}, mean {sum(fit) / POP:.0f}", flush=True)
                write_genes(d, st)
        log.close()
        if lines:
            json.dump(st, open(sp + '.tmp', 'w'), indent=1); os.replace(sp + '.tmp', sp)
        time.sleep(1)


if __name__ == '__main__':
    main()
