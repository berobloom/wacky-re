#!/usr/bin/env python3
"""vevo.py: evolve how a function's uses are grouped into variables, their order, weights and spellings.

usage: vevo.py NAME MODEL.py OUT.json [--seconds S (100)] [--jobs N (4)] [--seed N] [--start OUT.json] [--frame]

For a near miss whose rows are register ties that no single spelling moves (findings/compiler.md "Which uses share a
variable"). Rows whose only difference is a stack slot number are not counted first: order the frame afterwards
(slotsearch.py), or let the total row count, the second key, get there. Masked like check.sh, so at 0 rows run vfast.py:
it compares the addresses too. OUT is rewritten every 20 s and --start goes on from it.

MODEL is Python that sees F (the function's text) and sets:
  HEAD, TAIL  the text before and after the locals' declarations, every separate use of a local under its own name
  ALL, TY     those names; the C type of each (a group takes the type of its first name)
  OV          sets of names that are live together and must not share a variable
  AT          [(anchor text, name)]: places where a self-copy of the name may stand as weight, before the anchor
  SP          [(text, [other spellings])]
  ORDER       optional: the names in the first declaration order"""
import argparse
import collections
import json
import os
import random
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vfast                            # noqa: E402
from grind import asm, csrc             # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import ww                               # noqa: E402

ROOT = vfast.ROOT


def cut_down(name):
    """the smallest module, with the functions NAME calls (they may be inlined), that gives NAME its bytes"""
    src = open(ww.joined(), encoding='latin-1', newline='').read()
    defs = set(csrc.definitions(src)); full = vfast.body(vfast.compiled(src), name)
    a, b = csrc.func_span(src, name)
    size = {c: csrc.func_span(src, c)[1] - csrc.func_span(src, c)[0]
            for c in set(re.findall(r'\b(\w+)\s*\(', src[a:b])) & defs - {name}}
    for most in (0, 450, 1000, 3000):
        t = csrc.without_bodies(src, {name} | {c for c in size if size[c] < most}); o = vfast.compiled(t)
        if isinstance(o, str):
            continue
        x = vfast.body(o, name)         # up to 4 bytes of end padding, and relative calls, may differ
        if abs(len(x) - len(full)) <= 4 and sum(p != q for p, q in zip(x, full)) <= 8:
            return t
    return src


def freeze(groups, weights, spell):
    return (tuple(map(tuple, groups)), tuple(sorted((k, c) for k, c in weights.items() if c)),
            tuple(sorted((k, v) for k, v in spell.items() if v)))


def main():
    p = argparse.ArgumentParser(usage=__doc__)
    p.add_argument('name'); p.add_argument('model'); p.add_argument('out')
    p.add_argument('--seconds', type=float, default=100); p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--seed', type=int, default=1); p.add_argument('--start')
    p.add_argument('--frame', action='store_true', help='count wrong instructions + inverted slot pairs (frevo.py), when the instructions are right')
    a = p.parse_args(); rnd = random.Random(a.seed); began = time.time()
    mod = cut_down(a.name); lo, hi = csrc.func_span(mod, a.name)
    m = {'F': mod[lo:hi]}; exec(open(a.model).read(), m)
    names, types, apart, at, sp = m['ALL'], m['TY'], m['OV'], m.get('AT', []), m.get('SP', [])
    addr = [int(ln.split()[0], 16) for ln in open(os.path.join(ROOT, 'analysis/ww_names.txt'))
            if ln.startswith('0x') and ln.split()[1:2] == [a.name]][-1]
    end = vfast.function_end(a.name, addr)
    base = json.load(open(os.path.join(ROOT, '.work/le/ww.json')))['objects'][0]['base']
    game = open(os.path.join(ROOT, '.work/le/ww.obj1.bin'), 'rb').read()[addr - base:]    # not cut at end: ww_funcs.tsv has false starts

    def text(g):
        t = m['TAIL']; decl = ''
        for k, v in g[2]:
            assert t.count(sp[k][0]) == 1, sp[k][0]
            t = t.replace(sp[k][0], sp[k][1][v - 1])
        for k, c in g[1]:
            s, v = at[k]
            if t.count(s) == 1:
                t = t.replace(s, '{ @%s@ c_ = %s; %s = c_; } ' % (v, v, v) * c + s)
        for q in g[0]:
            decl += '    %s %s_;\n' % (types[q[0]], q[0])
            for x in q:
                t = re.sub(r'(?<![>.\w])%s\b' % x, q[0] + '_', t.replace('@' + x + '@', types[q[0]]))
        return m['HEAD'] + decl + t

    if a.frame:
        import frevo
        metric = frevo.Metric(a.name, mod)

    def mask(s):
        return re.sub(r'\[esp \+ (?:0x)?[0-9a-f]+\]|\[esp\]', '[S]', re.sub(r'^0x\w+ +', '', s.strip()))

    def score(g):
        """rows without the slot-only ones, all rows, the 64-byte blocks that hold them"""
        if a.frame:
            q = metric.score(text(g))
            return (q[0] + q[1], q[0], '') if q else (9999, 9999, '')
        o = vfast.compiled(mod[:lo] + text(g) + mod[hi:])
        if isinstance(o, str):
            return 9999, 9999, ''
        x = vfast.body(o, a.name); k, pairs = asm.diff(x, game, addr, end); n = 0; where = set()
        for ln in asm.format_diff(a.name, len(x), k, pairs).split('\n')[:-1]:
            if '|' in ln and mask(ln.split('|')[0]) != mask(ln.split('|')[1]):
                n += 1; h = re.match(r'\s*0x(\w+)', ln.split('|')[1]) or re.match(r'\s*0x(\w+)', ln)
                where.add(int(h[1], 16) & ~63)
        return n, k, ' '.join('%x' % w for w in sorted(where))

    def mutate(g):
        gr, w, s = [list(q) for q in g[0]], dict(g[1]), dict(g[2])
        for _ in range(rnd.choice((1, 1, 2, 3))):
            r = rnd.random()
            if r < .35:
                gr.insert(rnd.randrange(len(gr)), gr.pop(rnd.randrange(len(gr))))
            elif r < .55:
                x = rnd.choice(names); q = next(q for q in gr if x in q); q.remove(x); gr = [q for q in gr if q]
                ok = [q for q in gr if not any(len(o & set(q + [x])) > 1 for o in apart)]
                if ok and rnd.random() < .6:
                    q = rnd.choice(ok); q.insert(rnd.randrange(len(q) + 1), x)
                else:
                    gr.insert(rnd.randrange(len(gr) + 1), [x])
            elif r < .8 and at:
                w[rnd.randrange(len(at))] = rnd.choice((0, 0, 1, 2, 3))
            elif sp:
                k = rnd.randrange(len(sp)); s[k] = rnd.randrange(len(sp[k][1]) + 1)
        return freeze(gr, w, s)

    pool = {}; first = freeze([[x] for x in m.get('ORDER', names)], {}, {}); saved = began
    if a.start:
        for r in json.load(open(a.start)):
            pool[freeze(r[3][0], dict(r[3][1]), dict(r[3][2]))] = tuple(r[:3])

    def ranked():
        return sorted(pool, key=lambda g: pool[g][:2])

    def save():
        with open(a.out + '.new', 'w') as f:
            json.dump([list(pool[g]) + [g, text(g)] for g in ranked()[:400]], f)
        os.replace(a.out + '.new', a.out)
    with ThreadPoolExecutor(a.jobs) as ex:
        todo = [] if pool else [first] + [mutate(mutate(mutate(first))) for _ in range(a.jobs * 30)]
        while time.time() - began < a.seconds:
            todo = [g for g in dict.fromkeys(todo) if g not in pool]
            pool.update(zip(todo, ex.map(score, todo)))
            seen = collections.Counter(); best = []
            for g in ranked():          # at most 4 with the same rows left, or it settles too early; not once only slots are
                seen[pool[g][2]] += 1
                if seen[pool[g][2]] <= (4 if pool[g][2] else 40):
                    best.append(g)
                if len(best) >= 50:
                    break
            if pool[best[0]][:2] == (0, 0):
                break
            if time.time() - saved > 20:
                save(); saved = time.time()

            def pick():
                return best[min(int(rnd.expovariate(1 / 12)), len(best) - 1)]
            todo = [mutate(pick()) if rnd.random() < .75 else
                    mutate((pick()[0], pick()[1], pick()[2])) for _ in range(a.jobs * 12)]
    save(); print(len(pool), 'scored; best (rows without slots, rows):')
    for g in ranked()[:6]:
        print(pool[g][:2], '{%s}' % pool[g][2], ' '.join('+'.join(q) for q in g[0]),
              'w', [(at[k][1], c) for k, c in g[1]], 'sp', g[2])


if __name__ == '__main__':
    main()
