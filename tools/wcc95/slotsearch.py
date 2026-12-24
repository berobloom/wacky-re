#!/usr/bin/env python3
"""slotsearch.py: which declaration order and use weights give a wanted stack frame, searched in simulation.

usage: slotsearch.py LOG FN DECL                 the frame's 4-byte (--size N, or 4,80) locals as they are, highest slot first
       slotsearch.py LOG FN DECL WANT [--seconds S (40)] [--seed N] [--steps v=2/40,w=40]
       slotsearch.py LOG FN DECL WANT --fast [--hits N (200)] ...    the same search in C (slotfast.c), some 50 times quicker
                 --move a,b,c   (with --fast) exchange only these: the others keep their places, and with them their registers
                 --heat T      (with --fast) annealing from temperature T (try 1 to 3) instead of climbing with restarts
                 --free a,b     names the first form lists that get no slot in the end (dead values): leave them out of WANT
       slotsearch.py LOG FN DECL --test ORDER [v=40 ...]     the frame predicted for one order and added weights

LOG is wcc95slots.py's trace (or, 90 times faster, wcc95native --slot-log's) of a module cut down to the function, FN the function's number in it (END lines).
DECL is the C's locals in declaration order (all of them, unused ones too); --sym HEX is the first one's symbol when it
is not the lowest in the list. WANT is the order to reach, in the names the first form prints; compiler temps are tID.
--steps names the variables that may gain weight and by what: 2 is one self-copy outside loops, 40 in a loop, 800 in a
nested one. The search never drops weight. A hit is only a prediction: compile it. Copies must stand where the value
is live, or they are deleted, and a weight can change registers too (volume_menu: 13 rows for that alone).
No hit in tens of thousands of tries: the C lacks a name or has one too many (add a temporary and trace again)."""
import argparse
import os
import random
import subprocess
import sys
import time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shellsort import shellsort  # noqa: E402
from slotsim import blocks, rough, slot  # noqa: E402


def fast(a, want, full, name, lab, r1, rs, ps, fresh, entry, pos, ids, own):
    """the same search in slotfast.c, compiled to .work/slotfast when missing or old"""
    here = os.path.dirname(os.path.abspath(__file__)); src = os.path.join(here, 'slotfast.c')
    exe = os.path.join(here, '../../.work/slotfast')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        subprocess.check_call(['cc', '-O3', '-march=native', '-w', '-o', exe, src, '-lm'])
    rounds = rs + [ps]; nodes = {}
    for b in rounds:
        for t in b['pre']:
            nodes.setdefault(t['n'], len(nodes))
    num = {v: i for i, v in enumerate(full)}; steps = {x.split('=')[0]: x.split('=')[1].split('/') for x in a.steps.split(',') if x}
    rank = {v: i for i, v in enumerate(want)}
    o = ['%d %d %d %g %d %d %g' % (len(full), len(nodes), len(rounds), a.seconds, a.seed, a.hits, a.heat), ' '.join(map(str, ids))]
    o += ['%d %d' % (nodes[r1[entry[v]]['n']], p) for v, p in zip(full, pos)]
    o += [' '.join([str(len(steps.get(v, [])))] + steps.get(v, [])) for v in full]
    mv = [i for i, v in enumerate(full) if not a.move or v in a.move.split(',')]; o.append(' '.join(map(str, [len(mv)] + mv)))
    o.append(' '.join(str(num.get(name.get(n), -1)) for n in nodes)); o.append(' '.join(str(rank.get(lab.get(n), -1)) for n in nodes))
    for k, b in enumerate(rounds):
        f = r1 if not k else fresh[k - 1]; by = {t['n']: t for t in b['pre']}
        o.append('%d %d ' % (b is ps, len(f)) + ' '.join(str(nodes[t['n']]) for t in f))
        for n in nodes:
            t = by.get(n)
            o.append('0 0 0 0 0 0' if t is None else '%d %d %d %d %d %d' % (1 + (t['id'] != own.get(name.get(n))), t['f2d'], t['id'], -1 if t['sav'] is None else t['sav'], t['sz'], t['off']))
    r = subprocess.run([exe], input='\n'.join(o) + '\n', capture_output=True, text=True)
    for ln in r.stdout.split('\n'):
        q = ln.split()
        if not q:
            continue
        if q[0] == 'START':
            print('start %s pairs: %s' % (q[1], ','.join(want[int(x)] for x in q[2:])))
        elif q[0] == 'DONE':
            print('%s tries, best %s of %s pairs' % tuple(q[1:]))
        else:
            print(q[0], '' if q[0] == 'HIT' else q[1], ','.join(full[int(x)] for x in q[2:2 + len(full)]),
                  ' '.join('%s=%s' % (full[int(x.split('=')[0])], x.split('=')[1]) for x in q[2 + len(full):]))


def main():
    p = argparse.ArgumentParser(usage=__doc__)
    p.add_argument('log'); p.add_argument('fn', type=int); p.add_argument('decl'); p.add_argument('want', nargs='?')
    p.add_argument('--size', default='4'); p.add_argument('--sym'); p.add_argument('--steps', default='')
    p.add_argument('--seconds', type=float, default=40); p.add_argument('--seed', type=int, default=1)
    p.add_argument('--test', nargs='+'); p.add_argument('--fast', action='store_true'); p.add_argument('--move'); p.add_argument('--free', default=''); p.add_argument('--heat', type=float, default=0)
    p.add_argument('--hits', type=int, default=200)
    a = p.parse_args()
    bs = blocks(a.log)[a.fn]
    rs = [b for b in bs if b['kind'] == 'ROUGHSORT']; ps = [b for b in bs if b['kind'] == 'PASS'][-1]
    r1 = rs[0]['pre']; decl = a.decl.split(',')
    first = int(a.sym, 16) if a.sym else min(int(t['sym'], 16) for t in r1 if int(t['sym'], 16))
    var = {'%x' % (first + k): v for k, v in enumerate(decl)}
    name = {t['n']: var[t['sym']] for t in ps['pre'] + r1 if t['sym'] in var}
    entry = {name[t['n']]: i for i, t in enumerate(r1) if t['n'] in name}      # the last of its sym: the variable itself
    own = {v: r1[i]['id'] for v, i in entry.items()}       # a split-off piece, or a node used again, has another id
    pos = sorted(entry.values()); full = sorted(entry, key=entry.get)
    ids = sorted((r1[i]['id'] for i in pos), reverse=True)
    fresh = []; last = [t['n'] for t in rs[0]['post']]                         # a name can go and come back
    for r in rs[1:] + [ps]:
        old = set(last); fresh.append([t for t in r['pre'] if t['n'] not in old]); last = [t['n'] for t in r['post']]
    lab = {t['n']: name.get(t['n'], 't%d' % t['id']) for t in ps['pre']
           if t['us'] & 0x80 and not t['f2c'] & 2 and str(t['sz']) in a.size.split(',') and name.get(t['n']) not in a.free.split(',')}

    def frame(order, add):
        idm = dict(zip(order, ids))

        def adj(t):
            v = name.get(t['n'])
            return t if v is None or t['id'] != own.get(v) else dict(t, id=idm.get(v, t['id']),
                                            sav=None if t['sav'] is None else t['sav'] + add.get(v, 0))
        cur = list(r1)
        for i, v in zip(pos, order):
            cur[i] = r1[entry[v]]
        cur = [t['n'] for t in shellsort([adj(t) for t in cur], rough)]
        for r, new in zip(rs[1:], fresh):
            by = {t['n']: t for t in r['pre']}
            cur = [t['n'] for t in shellsort([adj(t) for t in new] + [adj(by[n]) for n in cur if n in by], rough)]
        by = {t['n']: t for t in ps['pre']}
        return [lab[t['n']] for t in shellsort(fresh[-1] + [by[n] for n in cur if n in by], slot) if t['n'] in lab]

    real = [lab[t['n']] for t in ps['post'] if t['n'] in lab]
    print('declared:', ','.join(full)); print('frame:   ', ','.join(real))
    if frame(full, {}) != real:
        raise SystemExit('the simulation does not give the traced frame: check DECL and --sym')
    if a.test:
        add = {x.split('=')[0]: int(x.split('=')[1]) for x in a.test[1:]}
        print('test:    ', ','.join(frame([v for v in a.test[0].split(',') if v in entry], add))); return
    if not a.want:
        return
    want = a.want.split(',')
    if sorted(want) != sorted(real):
        raise SystemExit('WANT is not the same names as the frame')
    if a.fast:
        return fast(a, want, full, name, lab, r1, rs, ps, fresh, entry, pos, ids, own)
    steps = {x.split('=')[0]: [int(y) for y in x.split('=')[1].split('/')] for x in a.steps.split(',') if x}
    rank = {v: i for i, v in enumerate(want)}
    top = len(want) * (len(want) - 1) // 2
    rng = random.Random(a.seed); end = time.time() + a.seconds
    cur, curs, best, tries, hits, stale = (full, {}), -1, -1, 0, set(), 0
    while time.time() < end:
        o, d = list(cur[0]), dict(cur[1])
        for _ in range(rng.choice((1, 1, 2, 3))):
            if not steps or rng.random() < .6:
                i, j = rng.sample(range(len(o)), 2); o[i], o[j] = o[j], o[i]
            else:
                v = rng.choice(sorted(steps)); d[v] = rng.choice((0, 0, 1, 1, 2, 3, 4)) * rng.choice(steps[v])
        q = frame(o, d); tries += 1; stale += 1
        s = sum(rank[q[j]] < rank[q[i]] for i in range(len(q)) for j in range(i))
        if s >= curs:
            stale = stale if s == curs else 0
            cur, curs = (o, d), s
        if s > best:
            best = s; print('%d of %d pairs: %s' % (s, top, ','.join(q)), flush=True)
        if s == top:
            h = ','.join(o) + ''.join(' %s=%d' % x for x in sorted(d.items()) if x[1])
            if h not in hits:
                hits.add(h); print('HIT', h, flush=True)
        if s == top or stale > 1500:
            cur, curs, stale = (rng.sample(full, len(full)), {}), -1, 0
    print('%d tries, %d hits' % (tries, len(hits)))


if __name__ == '__main__':
    main()
