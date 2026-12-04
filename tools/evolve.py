#!/usr/bin/env python3
"""evolve.py: the bots improve themselves by playing each other, the way Quake 3 interbreeds its bots' fuzzy weights
(user request, 2026-12-03).

A population of gene files (the bot's tuning values, mbuild/src/bot.c G[]) plays linked bot-vs-bot versus games
(tools/runvsbot.sh). Each generation plays every robot pair (user request; schedule in main()), each bot getting
every robot and every opponent robot once per board, so the matchup does not favour one bot (with random pairs the
matchup decided most of the score: run 1, work/evolve_run1). Score of a bot in a game = damage dealt - damage taken / 2 (bravery, user request)
(from the per-frame "hp own/opp" in its bot log) + 700 per KO win plus (3600 - frames the round took) / 6 (a quick
KO is cooler, user request), + 200 per round won on time, - 500 per round lost (0x503AB0 = 3 / 4 in the write log). After each generation the better half survives and the rest is replaced by children: each gene taken
from one of two parents (picked by score), then mutated. Nothing here is a fact about the game; the genes are the
bot's own choices.

usage: python tools/evolve.py [generations] [population] [frames] [parallel games]
State: work/evolve/ (pop.json, log.tsv, best.txt, genes of the current generation). Re-running continues from
pop.json.
"""
import json, os, random, subprocess, sys

ROOT = 'J:/von-decomp'
EV = ROOT + '/work/evolve'
RUNS = ROOT + '/work/runs'

# name: (default, low, high, kind) - kind 'f' float, 'i' integer, 'b' switch (0/1)
GENES = {
    'hit_r': (30, 10, 80, 'f'),
    'lookahead': (30, 5, 90, 'f'),
    'jump_ad': (4096, 1024, 12288, 'i'),
    'jc_ad': (512, 64, 2048, 'i'),
    'jc_t': (20, 6, 40, 'i'),
    'strafe_t': (120, 20, 400, 'i'),
    'dash_safe': (10, 0, 40, 'i'),
    'dash_t': (25, 6, 60, 'i'),
    'shotlock': (15, 4, 60, 'i'),
    'dashshot': (1, 0, 1, 'b'),
    'dashlock': (30, 4, 90, 'i'),
    'block': (1, 0, 1, 'b'),
    'turn': (1, 0, 1, 'b'),
    'spring_k': (0.04, 0.005, 0.5, 'f'),
    'spring_d': (0.9, 0.3, 0.99, 'f'),
    'dodge': (1, 0, 1, 'b'),
    'down_dist': (100, 0, 400, 'f'),
    'far_dist': (150, 60, 600, 'f'),
    'guard_dist': (200, 40, 600, 'f'),
    'los_h': (11.5, 0, 40, 'f'),
    'cq_guard': (1, 0, 1, 'b'),
    'cq_hold': (20, 0, 60, 'i'),
    'fdash': (1, 0, 1, 'b'),
    'fd_min': (60, 0, 300, 'f'),
    'fd_max': (250, 60, 500, 'f'),
    'fd_cd': (120, 20, 400, 'i'),
    'w_r': (1, 0, 1, 'f'),
    'w_l': (1, 0, 1, 'f'),
    'w_c': (1, 0, 1, 'f'),
    'w_gr': (0.9, 0, 1, 'f'),
    'w_gl': (1.0, 0, 1, 'f'),
    'w_gc': (0.15, 0, 1, 'f'),
    'jshot': (1, 0, 1, 'b'),
    'jdodge': (0.3, 0, 1, 'f'),
    'jcd': (120, 20, 400, 'i'),
    'bomb': (1, 0, 1, 'b'),
    'c_air': (1, 0, 1, 'b'),
    'queue': (1, 0, 1, 'b'),
    'bore_hl': (600, 30, 2400, 'i'),
    'bore_max': (2, 1, 8, 'f'),
}


def clamp(name, v):
    d, lo, hi, k = GENES[name]
    v = min(max(v, lo), hi)
    return int(round(v)) if k in 'ib' else round(v, 4)


def mutate(g, rate=0.25):
    g = dict(g)
    for n, (d, lo, hi, k) in GENES.items():
        if random.random() < rate:
            g[n] = clamp(n, 1 - g[n] if k == 'b' else g[n] + random.gauss(0, 0.15 * (hi - lo)))
    return g


def breed(a, b):
    return mutate({n: random.choice((a[n], b[n])) for n in GENES})


def write_genes(path, g):
    with open(path, 'w') as f:
        for n in GENES:
            f.write(f'{n} {g[n]}\n')


def fight_score(dealt, taken, won, lost, kos, ko_bonus):
    """the score of one or more fights from their totals (also used by tools/learn.py)"""
    timeover = max(0, won - kos)
    # user: being brave beats running away (damage taken counts half); a quick KO is cooler than a win on time
    return dealt - 0.5 * taken + 700 * min(kos, won) + ko_bonus + 200 * timeover - 500 * lost


def score(botlog, wlog):
    dealt = taken = 0
    po = pp = None
    kos, ko_bonus = 0, 0.0
    start = last = None
    ko_done = False
    if os.path.exists(botlog):
        for line in open(botlog):
            w = line.split()
            if 'hp' not in w:
                continue
            f = int(w[0])
            if last is None or f != last + 1:   # the log has fight frames only: a gap starts a new round
                start, ko_done = f, False
            last = f
            o, p = (int(x) for x in w[w.index('hp') + 1].split('/'))
            if po is not None and o < po:
                taken += po - o
            if pp is not None and p < pp:
                dealt += pp - p
            if p <= 0 and o > 0 and not ko_done:   # KO of the opponent: the quicker, the better (user request)
                kos += 1
                ko_done = True
                ko_bonus += max(0, 3600 - (f - start)) / 6
            po, pp = o, p
    won = lost = 0
    if os.path.exists(wlog):
        for line in open(wlog):
            w = line.split()
            if len(w) >= 6 and w[0] == 'W' and w[3] == '00503ab0':
                won += w[5] == '00000003'
                lost += w[5] == '00000004'
    sc = fight_score(dealt, taken, won, lost, kos, ko_bonus)
    return sc, dict(dealt=dealt, taken=taken, won=won, lost=lost, ko=kos, ko_bonus=round(ko_bonus))


def play(gen, games, frames, par):
    """games: list of (i, j, m0, m1). Runs them par at a time; returns per game (score0, info0, score1, info1)."""
    out = [None] * len(games)
    for s in range(0, len(games), par):
        procs = []
        for k in range(s, min(s + par, len(games))):
            i, j, m0, m1 = games[k]
            name = f'ev{gen}_{k}'
            p = subprocess.Popen(['sh', 'tools/runvsbot.sh', name, str(frames), str(m0), str(m1),
                                  f'{EV}/g{gen}_{i}.txt', f'{EV}/g{gen}_{j}.txt'], cwd=ROOT,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            procs.append((k, name, p))
        for k, name, p in procs:
            p.wait()
            s0, i0 = score(f'{RUNS}/{name}_bot0.txt', f'{RUNS}/{name}.txt')
            s1, i1 = score(f'{RUNS}/{name}_bot1.txt', f'{RUNS}/{name}_b1.txt')
            out[k] = (s0, i0, s1, i1)
            for suf in ('_bot0.txt', '_bot1.txt', '_bk0.bin', '_bk1.bin'):   # keep only the small write logs
                try:
                    os.remove(f'{RUNS}/{name}{suf}')
                except OSError:
                    pass
    return out


def main():
    os.environ['M2_BOTKEEP'] = '1'   # a bot keeps its machine on a continue here, so both bots of a game stay comparable
    gens = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    size = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    frames = int(sys.argv[3]) if len(sys.argv) > 3 else 12000
    par = int(sys.argv[4]) if len(sys.argv) > 4 else 8   # user: not all 64 at once; 8 games = 16 emulators
    os.makedirs(EV, exist_ok=True)
    pj = EV + '/pop.json'
    if os.path.exists(pj):
        st = json.load(open(pj))
        for g in st['pop']:   # genes added since the population was saved start at their defaults
            for n, v in GENES.items():
                g.setdefault(n, v[0])
    else:
        base = {n: v[0] for n, v in GENES.items()}
        st = {'gen': 0, 'pop': [base] + [mutate(base, 0.5) for _ in range(size - 1)]}
    log = open(EV + '/log.tsv', 'a')
    for _ in range(gens):
        gen, pop = st['gen'], st['pop']
        random.seed(gen)   # each generation's pairings and machines are reproducible from its number
        for i, g in enumerate(pop):
            write_genes(f'{EV}/g{gen}_{i}.txt', g)
        # user: every robot pair (8 x 8 = 64 games, mirror matches included) in each generation. The bot on board 0 of
        # game (m0, m1) is (m0 + m1) % 8, on board 1 (m1 + 3*m0 + 1) % 8 (never the same bot: they differ by 2*m0 + 1,
        # odd), through a random relabelling of the bots. So every bot plays 16 games: each robot once on each board,
        # against each opponent robot once on each board.
        assert len(pop) == 8, 'the all-robot-pairs schedule needs a population of 8'
        perm = list(range(8))
        random.shuffle(perm)
        games = [(perm[(m0 + m1) % 8], perm[(m1 + 3 * m0 + 1) % 8], m0, m1) for m0 in range(8) for m1 in range(8)]
        res = play(gen, games, frames, par)
        fit = [0.0] * len(pop)
        for (i, j, m0, m1), r in zip(games, res):
            fit[i] += r[0]
            fit[j] += r[2]
            log.write(f'{gen}\tgame\t{i}\t{j}\tm{m0}\tm{m1}\t{r[0]}\t{r[2]}\t{json.dumps(r[1])}\t{json.dumps(r[3])}\n')
        rank = sorted(range(len(pop)), key=lambda k: -fit[k])
        for k in rank:
            log.write(f'{gen}\tfit\t{k}\t{fit[k]}\t{json.dumps(pop[k])}\n')
        log.flush()
        best = pop[rank[0]]
        write_genes(EV + '/best.txt', best)
        keep = [pop[k] for k in rank[:len(pop) // 2]]
        # parents picked by rank (the better, the likelier), as a tournament of two
        kids = []
        while len(keep) + len(kids) < len(pop):
            a = keep[min(random.randrange(len(keep)), random.randrange(len(keep)))]
            b = keep[min(random.randrange(len(keep)), random.randrange(len(keep)))]
            kids.append(breed(a, b))
        st = {'gen': gen + 1, 'pop': keep + kids}
        json.dump(st, open(pj, 'w'), indent=1)
        print(f'gen {gen}: best {fit[rank[0]]:.0f} (bot {rank[0]}), mean {sum(fit) / len(fit):.0f}', flush=True)


if __name__ == '__main__':
    main()
