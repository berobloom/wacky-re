#!/usr/bin/env python3
"""frevo.py: last step of a match: registers and frame together, by self-copies and declaration order.

usage: frevo.py NAME MODULE.C OUT.C [--seconds 60] [--jobs 6] [--seed N] [--start OUT.json ...] [--minimize OUT.json]

MODULE.C is a module cut down to NAME (vfast's slim form, or any C that compiles alone) whose text already has the
game's instructions, or nearly. Our stack slots are renamed to the game's by the best one-to-one map before comparing,
so a wrong slot number no longer hides a wrong instruction. Score = wrong instructions + inverted slot pairs.
A gene is the order of the locals' declarations (one `short|int|char x;` or `char x[N];` a line, together) and self-copies
`{ short c_ = x; x = c_; }` (or int), which make no code but add use weight. OUT.json keeps the best 60, OUT.C the best text.
--minimize takes the first of OUT.json and drops every copy that is not needed. Fixup targets are not compared: check the
result with vfast.py. fn_1832c: this tool's scratch version found the match in
about six runs of a minute, 24 copies minimized to 6; this one takes it from 22 inverted pairs to 1 in a minute."""
import argparse, collections, itertools, json, os, random, re, sys, time
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import vfast  # noqa: E402
from grind import csrc  # noqa: E402

DECL = r'(?m)^ +(?:(?:unsigned )?(?:short|int|char|long)|struct \w+) \**\w+(?:\[\w+\])?;.*\n'


class Metric:
    def __init__(self, name, mod):
        self.name, self.mod = name, mod
        self.addr = [int(l.split()[0], 16) for l in open('analysis/ww_names.txt') if l.startswith('0x') and l.split()[1:2] == [name]][-1]
        base = json.load(open('.work/le/ww.json'))['objects'][0]['base']
        b = open('.work/le/ww.obj1.bin', 'rb').read()[self.addr - base:vfast.function_end(name, self.addr) - base]
        self.a, self.b = csrc.func_span(mod, name); self.text = mod[self.a:self.b]
        self.arrays = self.sub = 0; self.game = self.dis(b)

    def dis(self, x):
        """(address, masked instruction, slot): slots corrected for pushes since the last call or jump"""
        p, o, sub = 0, [], None
        for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(x, self.addr):
            s, v = i.mnemonic + ' ' + i.op_str, None
            h = re.search(r'\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]', s)
            if h and sub is not None:
                v = int(h[1] or '0', 0) - p; s = s.replace(h[0], '[SLOT]')
            else:
                s = s.replace('- 0x6f6f6f', '+ 0x909090'); s = re.sub(r'0x909[0-9a-f]{5}|0x[1-9][0-9a-f]{4}\b', '@', s)
            o.append((i.address, s, v))
            if i.mnemonic == 'sub' and i.op_str.startswith('esp,'): sub = int(i.op_str.split(',')[1], 0)
            elif i.mnemonic == 'push' and sub is not None: p += 4
            elif i.mnemonic == 'pop' and p: p -= 4
            elif i.mnemonic in ('call', 'jmp'): p = 0
        return o

    def score(self, text):
        """(wrong instructions, inverted slot pairs, wrong rows), or None if it does not compile"""
        o = vfast.compiled(self.mod[:self.a] + text + self.mod[self.b:])
        if isinstance(o, str): return None
        x = self.dis(vfast.body(o, self.name)); g = self.game
        votes = collections.Counter((q[2], r[2]) for q, r in zip(x, g) if q[1] == r[1] and q[2] is not None); mp, used = {}, set()
        for (p, r), _ in votes.most_common():
            if p not in mp and r not in used: mp[p] = r; used.add(r)
        bad = [(q, r) for q, r in zip(x, g) if q[1] != r[1] or mp.get(q[2]) != r[2]]
        k = sorted(mp); inv = sum(mp[p] > mp[q] for p, q in itertools.combinations(k, 2))
        if not inv: inv = sum(p != mp[p] for p in k)
        return len(bad) + abs(len(x) - len(g)), inv, bad


class Genes:
    def __init__(self, t):
        t = re.sub(r'(\{ (?:short|int) (c_?) = (\w+); \3 = \2; \}\s*)+', '', t); self.t = t
        m = re.search(r'(?:%s)+' % DECL.replace('(?m)^', '(?<=\\n)'), t); assert m, 'no block of declarations'
        ds = m[0].splitlines(True); self.names = [re.search(r'(\w+)(\[|;)', d)[1] for d in ds]; self.decl = dict(zip(self.names, ds)); self.blk = m[0]
        self.ty = {n: q[1] for n in self.names for q in [re.search(r'\b(short|int) %s;' % n, self.decl[n])] if q}; sc = list(self.ty); self.sites = []; pos = m.end(); prev = ';'
        for ln in t[pos:].split('\n')[:-2]:
            z = ln.strip()
            if prev[-1:] in ';{}' and z and not re.match(r'else|\}|/\*|;|case|default|\w+:$', z) and '\\' not in ln:
                w = [v for v in sc if re.match(r'(if|while) \(.*\b%s\b' % v, z)]
                self.sites += [(pos + len(ln) - len(ln.lstrip()), v, v in w) for v in sc]
            pos += len(ln) + 1; prev = z or prev
        self.near = [k for k, s in enumerate(self.sites) if s[2]]

    def text(self, g):
        u = self.t
        for p, v, c in sorted(((self.sites[k][0], self.sites[k][1], c) for k, c in g[1].items()), reverse=True):
            u = u[:p] + '{ %s c_ = %s; %s = c_; } ' % (self.ty[v], v, v) * c + u[p:]
        return u.replace(self.blk, ''.join(self.decl[x] for x in g[0]))


def main():
    p = argparse.ArgumentParser(usage=__doc__); p.add_argument('name'); p.add_argument('module'); p.add_argument('out')
    p.add_argument('--seconds', type=float, default=60); p.add_argument('--jobs', type=int, default=6); p.add_argument('--seed', type=int, default=1)
    p.add_argument('--start', nargs='*', default=[]); p.add_argument('--minimize'); a = p.parse_args()
    M = Metric(a.name, open(a.module, encoding='latin-1').read()); G = Genes(M.text); R = random.Random(a.seed); t0 = time.time()
    load = lambda f: [(q[0], q[1], (q[2], {int(k): v for k, v in q[3].items()})) for q in json.load(open(f))]

    def run(g):
        q = M.score(G.text(g)); return g, q

    def save(g): open(a.out, 'w', encoding='latin-1').write(G.text(g))
    s = M.score(M.text); print('as given: %s' % (s and s[:2],), len(G.sites), 'sites', flush=True)
    if s:
        for u, w in s[2][:8]: print('  %x %s | %x %s' % (u[0], u[1], w[0], w[1]))
    with ThreadPoolExecutor(a.jobs) as ex:
        if a.minimize:
            bad, inv, (o, d) = load(a.minimize)[0]
            while time.time() - t0 < a.seconds:
                c = [{x: y for x, y in d.items() if x not in k} for n in (1, 2) for k in itertools.combinations(d, n)] + [{**d, k: v - 1} for k, v in d.items() if v > 1]
                ok = [g[1] for g, q in ex.map(run, [(o, e) for e in c]) if q and (q[0], q[1]) <= (bad, inv)]
                if not ok: break
                d = min(ok, key=lambda e: (len(e), sum(e.values())))
            save((o, d)); print((bad, inv), 'copies left:', sum(d.values()), [(G.sites[k][1], c) for k, c in d.items()]); return
        starts = [q[2] for f in a.start for q in load(f)[:12]]; pop, seen, F, n = [], set(), set(), 0

        def mut(g):
            o, d = list(g[0]), dict(g[1])
            for _ in range(R.choice((1, 1, 2, 3))):
                if R.random() < .35 and len(o) > 1: i, j = R.sample(range(len(o)), 2); o[i], o[j] = o[j], o[i]; continue
                k = R.choice(G.near) if G.near and R.random() < .5 else R.randrange(len(G.sites))
                if k in d and R.random() < .5: d.pop(k)
                else: d[k] = R.choice((1, 1, 2, 3))
            return o, d
        while F or time.time() - t0 < a.seconds:
            while len(F) < a.jobs * 2 and time.time() - t0 < a.seconds:
                if len(pop) < 30: g = mut(R.choice(starts) if starts and R.random() < .8 else (G.names[:], {}))
                elif R.random() < .7: g = mut(min(R.sample(pop, 5), key=lambda q: q[0])[1])
                else:
                    x, y = R.sample(pop[:15], 2); g = mut((x[1][0], {k: c for k in {*x[1][1], *y[1][1]} for c in [R.choice((x, y))[1][1].get(k, 0)] if c}))
                key = (tuple(g[0]), tuple(sorted(g[1].items())))
                if key not in seen: seen.add(key); F.add(ex.submit(run, g))
            D, F = wait(F, return_when=FIRST_COMPLETED)
            for f in D:
                g, q = f.result(); n += 1
                if q: pop.append((q[0] + q[1], g, q)); pop.sort(key=lambda z: z[0]); del pop[60:]
            if pop and not pop[0][0]: break
    json.dump([[q[0], q[1], g[0], g[1]] for _, g, q in pop], open(a.out + '.json', 'w'))
    if pop: save(pop[0][1])
    print(n, 'scored; best (wrong instructions, inverted slot pairs):', [q[:2] for _, g, q in pop[:5]])


if __name__ == '__main__':
    main()
