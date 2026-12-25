#!/usr/bin/env python3
"""stmtsearch.py: search the text of one sound library function for the game's bytes, statement by statement.

usage: stmtsearch.py MODULE FUNC [--src FILE.C] [--helper NAME] [--pure NAME,..] [--seconds 50] [--jobs 7] [--seed N]
                     [--from TEXT --to TEXT] [--start OUT.json]
       stmtsearch.py MODULE FUNC --rows          only the instruction diff of the text as it stands

Compiles with the Watcom 10.0 release under Wine, as tools/ass/build.sh does (about 40 texts a second with 7 jobs).
The statements between --from and --to (default: the whole body) are moved, renamed, split, folded and cut (`if (v) ;`),
the declarations shuffled and retyped. A small interpreter runs each text on random values and drops the ones that do
something else; what it cannot read (blocks, *p, &x, ?:) stays where it is and nothing moves across it. It is a
filter, not a proof: read the winner. The search starts from the text as it stands and from its plain form, every
single-use temporary folded back and `volatile` gone: FM_SetChannelTimbre came from the second start, not the first.
--helper NAME first varies a function that FUNC inlines: a parameter copied to a local, in every place and order. The
helper can match on its own and still be wrong inlined (MIDI_PlaySong: _MIDI_ReadNumber's FromPtr).
--pure: functions that change nothing and may be moved. The best text goes to .work/ass/search/FUNC.C, the pool to .json.
A 0 is not a match yet: put it in src/ass and run tools/ass/asscheck.py, which also checks the addresses."""
import argparse
import itertools
import json
import os
import queue
import random
import re
import subprocess
import sys
import time
import zlib
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'wc'), os.path.join(ROOT, 'tools', 'le')]
import fndiff as F       # noqa: E402
import libmatch as L     # noqa: E402
import objmatch as M     # noqa: E402

INST = os.path.join(ROOT, '.work', 'toolchains', 'inst', 'WC100R')
OUT = os.path.join(ROOT, '.work', 'ass', 'search')
BASE = 0x10000
W32 = 0xffffffff


def flags(mod):             # build.sh's, for Wacky Wheels' revision
    return {'GUS': '/zq /w4 /d2', 'GUSMIDI': '/zq /w4 /d1 /omaxnet /5r', 'MULTIVOC': '/zq /w4 /d1 /omaxne /zp4 /5r',
            'AL_MIDI': '/zq /w4 /d1 /omaxnet /zp4 /5r /zu'}.get(mod, '/zq /w4 /d1 /omaxnet /zp4 /5r').split()


class Scorer:
    def __init__(self, mod, func, jobs):
        self.mod, self.func, self.jobs = mod, func, jobs
        names = {}
        for line in open(os.path.join(ROOT, 'analysis', 'ww_names.txt')):
            m = re.match(r'0x([0-9a-f]+)\s+(\w+)', line)
            if m:
                names[m[2]] = int(m[1], 16)
        self.addr = names[func]
        self.end = min(a for a in names.values() if a > self.addr)
        self.code = open(os.path.join(ROOT, '.work', 'le', 'ww.obj1.bin'), 'rb').read()
        w = lambda p: 'Z:' + p.replace('/', '\\')
        self.w = w
        self.env = dict(os.environ, WINEPREFIX=os.path.join(ROOT, '.work', 'toolchains', 'wineprefix'), WINEDEBUG='-all',
                        WATCOM=w(INST), INCLUDE=w(INST + '/H'),
                        PATH=INST + '/BINB:' + INST + '/BINNT:' + os.environ['PATH'])
        self.slots = queue.Queue()
        for k in range(jobs):
            os.makedirs(os.path.join(OUT, 'w%d' % k), exist_ok=True)
            self.slots.put(k)

    def rows(self, text):
        """(rows, [(ours, game address, game's)]) of TEXT, the whole module; (999, message) when it does not compile"""
        k = self.slots.get()
        d = os.path.join(OUT, 'w%d' % k)
        o = d + '/V.OBJ'
        try:
            open(d + '/V.C', 'w', encoding='latin-1').write(text)
            if os.path.exists(o):
                os.remove(o)
            r = subprocess.run(['wine', INST + '/BINNT/wcc386.exe', *flags(self.mod), '/i=' + self.w(ROOT + '/src/ass'),
                                '/i=' + self.w(ROOT + '/.work/ass/inc'), '-DLIBVER_ASSREV=19941101L', 'V.C', '/fo=' + self.w(o)],
                               cwd=d, env=self.env, capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=60)
            if not os.path.exists(o):
                return 999, r.stdout[-400:]
            (_, recs), = list(L.modules(open(o, 'rb').read()))
        finally:
            self.slots.put(k)
        segs = L.code_of(recs)
        pubs = sorted(p for p in M.publics(recs) if p[0] in segs)
        seg, off, _ = next(p for p in pubs if p[2] in (self.func + '_', self.func))
        buf, mask = segs[seg]
        end = next((p[1] for p in pubs if p[0] == seg and p[1] > off), len(buf))
        ours = bytes(0x90 if mask[off + i] else b for i, b in enumerate(buf[off:end]))
        a, size = self.addr, self.end - self.addr
        trim = lambda ins: ins[:next((n for n in range(len(ins), 0, -1) if ins[n - 1][2].startswith(('ret', 'jmp'))), len(ins))]
        A, B = trim(F.dis(ours, a, a + len(ours))), trim(F.dis(self.code[a - BASE:a - BASE + size], a, a + size))
        ops = F.align([x[2] for x in A], [x[2] for x in B])
        return F.rows(ops), [([x[2] for x in A[i1:i2]], '0x%x' % B[j1][0] if j1 < len(B) else '', [x[2] for x in B[j1:j2]])
                             for t, i1, i2, j1, j2 in ops if t != 'equal']

    def many(self, items):
        """[(score, rows, diff, key, text)] for (key, text), best first"""
        with ThreadPoolExecutor(self.jobs) as ex:
            res = list(ex.map(lambda it: self.rows(it[1]), items))
        return sorted(((score(*r), r[0], r[1], k, t) for r, (k, t) in zip(res, items)), key=lambda x: x[0])


def score(rows, diff):
    """wrong instructions weigh more than instructions in the wrong place"""
    if rows >= 999:
        return 999
    a, b = Counter(x for d in diff for x in d[0]), Counter(x for d in diff for x in d[2])
    return 2 * max(sum((a - b).values()), sum((b - a).values())) + .35 * rows


def show(diff):
    for ours, at, game in diff if isinstance(diff, list) else [([diff], '', [])]:
        print('  %-8s ours: %-60s game: %s' % (at, ' ; '.join(ours), ' ; '.join(game)))


# ---- the text

DECL = re.compile(r'^\s*((?:volatile\s+|const\s+|unsigned\s+|signed\s+|struct\s+)*\w+)\s*(\**)\s*(\w+)\s*;')
ASG = re.compile(r'^(\w+) = (.*);$', re.S)


def span(src, func):
    """FUNC's first definition (the older revision stands first): (start, body start, end)"""
    m = re.search(r'(?m)^(?:static )?[\w *]*?\b%s\s*\n?\s*\((?:[^;{]*)\)\s*\{' % re.escape(func), src)
    if not m:
        sys.exit('no definition of %s' % func)
    depth, i = 1, m.end()
    while depth:
        depth += {'{': 1, '}': -1}.get(src[i], 0)
        i += 1
    return m.start(), m.end(), i


def statements(text):
    """simple statements on one line each, and everything with a block as one piece"""
    text = re.sub(r'(?m)[ \t]*//.*$', '', re.sub(r'/\*.*?\*/', '', text, flags=re.S))
    out, i, n = [], 0, len(text)
    while i < n:
        while i < n and text[i].isspace():
            i += 1
        if i >= n:
            break
        j, par, brace = i, 0, 0
        while j < n:
            c = text[j]
            par += {'(': 1, ')': -1}.get(c, 0)
            brace += {'{': 1, '}': -1}.get(c, 0)
            j += 1
            if not par and not brace and (c == ';' or c == '}' and not re.match(r'\s*(else\b|while\b.*;)', text[j:])):
                break
        s = text[i:j].strip()
        out.append(' '.join(s.split()) if '{' not in s and '#' not in s else s)
        i = j
    return out


class Machine:
    """runs a statement list on made-up values; two lists do the same when their traces are equal"""
    CAST = re.compile(r'\(\s*(?:const |volatile |unsigned |signed |struct )*(?:char|short|int|long|unsigned|void|\w+(?=\s*\*))\s*(?:int\s*)?\**\s*\)')

    def __init__(self, types, pure, tail, seed):
        self.types, self.pure, self.tail, self.seed = types, pure, tail, seed

    def h(self, *k):
        return zlib.crc32(repr((self.seed,) + k).encode())

    def width(self, name, v):
        t = self.types.get(name, 'int')
        if '*' in t:
            return v
        bits = 8 if 'char' in t else 16 if 'short' in t else 32
        v &= (1 << bits) - 1
        return v if 'unsigned' in t or not v >> (bits - 1) else v - (1 << bits)

    def load(self, base, idx):
        idx = idx if idx is None else int(idx) & W32
        if (base, idx) in self.mem:
            return self.mem[base, idx]
        v = self.h('load', base, idx, self.version)
        t = self.types.get(base if isinstance(base, str) else self.names.get(base), '')
        return v & 0xff if 'char' in t else v & 0xffff if 'short' in t else v

    def value(self, e):
        e = self.CAST.sub(' ', e)
        if re.search(r'\?|(?:^|[=(,+\-*/&|]\s*)[*&]\s*[\w(]|\+\+|--|->|"|\'', e):
            raise ValueError(e)
        e = re.sub(r'\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b', r'\1', e)
        e = e.replace('&&', ' and ').replace('||', ' or ')
        e = re.sub(r'!(?!=)', ' not ', e)
        e = re.sub(r'(?<!/)/(?!/)', '//', e)
        m = self

        class Row(int):         # a[i] is a value, and the row that a[i][j] reads from
            def __getitem__(s, j):
                return m.load(s.row, j)

        class Mem:
            def __init__(s, name):
                s.name = name

            def __getitem__(s, i):
                if s.name in m.types:
                    m.names[m.env[s.name]] = s.name
                    return m.load(m.env[s.name], i)
                v = Row(m.load(s.name, i))
                v.row = '%s[%d]' % (s.name, int(i) & W32)
                return v

        def call(name):
            def run(*args):
                args = tuple(int(x) & W32 for x in args)
                if name not in m.pure:
                    m.trace.append((name, args, tuple(sorted(m.mem.items(), key=repr))))
                    m.version += 1
                    m.mem = {}
                return m.h('call', name, args, None if name in m.pure else len(m.trace))
            return run
        names = {}
        for w, after in re.findall(r'(?<![\w.])([A-Za-z_]\w*(?:\.\w+)*)\s*([\[(]?)', e):
            if w in ('and', 'or', 'not'):
                continue
            key = w.replace('.', '__')
            if after == '[':
                names[key + '_M'] = Mem(w)
            elif after == '(':
                names[key] = call(w)
            else:
                names[key] = m.env[w] if w in m.types else m.load(w, None)
        e = re.sub(r'([A-Za-z_]\w*(?:\.\w+)*)', lambda x: x[1].replace('.', '__'), e)
        e = re.sub(r'([A-Za-z_]\w*)\s*\[', r'\1_M[', e)
        return int(eval(e, {'__builtins__': {}}, names)) & W32

    def opaque(self, s):
        used = [w for w in dict.fromkeys(re.findall(r'\b[A-Za-z_]\w*\b', s)) if w in self.types]
        self.trace.append(('block', s, tuple((w, self.env[w]) for w in used), tuple(sorted(self.mem.items(), key=repr))))
        self.version += 1
        self.mem = {}
        for w in used:
            if re.search(r'\b%s\b\s*(?:[-+*/&|^]|<<|>>)?=(?!=)|(?:\+\+|--|&)\s*%s\b|\b%s\s*(?:\+\+|--)' % (w, w, w), s):
                self.env[w] = self.width(w, self.h('set', w, len(self.trace)))

    def readable(self, s):
        """one statement run for real, None when it has to stay a block"""
        if s.startswith('{') or '\n' in s or '#' in s:
            return None
        m = re.match(r'if \( (\w+) \) ;$', s)
        if m:
            return self.value(m[1])
        m = re.match(r'(\w+)\s*(\+\+|--);$', s)
        if m:
            s = '%s %s= 1;' % (m[1], m[2][0])
        m = re.match(r'([\w.]+)(?:\[(.*?)\])?\s*([-+*&|^]|<<|>>)?=(?!=)\s*(.*);$', s)
        if not m:
            m = re.match(r'(\w+)\s*\((.*)\);$', s)
            return self.value(s[:-1]) if m and m[1] not in ('if', 'while', 'for', 'switch', 'return') else None
        to, idx, op, e = m.groups()
        local = to in self.types and idx is None
        v = self.value(e)
        at = None if idx is None else self.value(idx)
        if op:
            old = self.env[to] if local else self.load(to if to not in self.types else self.env[to], at)
            v = eval('a %s b' % op, {}, {'a': old, 'b': v})
        if local:
            self.env[to] = self.width(to, v)
        elif to in self.types:          # through a pointer: it may be any memory
            self.trace.append(('store', self.env[to], at, v & W32))
            self.version += 1
        else:
            self.mem[to, at] = v & W32
        return v

    def run(self, stmts):
        self.trace, self.mem, self.version, self.names = [], {}, 0, {}
        self.env = {v: self.width(v, self.h('start', v)) for v in self.types}
        for s in stmts:
            keep = dict(self.env), dict(self.mem), self.version, len(self.trace)
            try:
                done = self.readable(s) is not None
            except (ValueError, SyntaxError, TypeError, KeyError, ZeroDivisionError, OverflowError, NameError):
                done = False
            if not done:
                self.env, self.mem, self.version = keep[:3]
                del self.trace[keep[3]:]
                self.opaque(s)
        return self.trace, self.mem, [(v, self.env[v]) for v in self.tail]


class Text:
    """a function as (statements, declarations, types, volatile or not), and the edits on it"""
    SPARE = ('s1_', 's2_', 's3_')

    def __init__(self, src, func, lo, hi, pure, rng):
        self.src, self.rng = src, rng
        a, b, e = span(src, func)
        self.a, self.e = b, e
        body = src[b:e]
        k, self.types, self.order, self.vol = 0, {}, [], set()
        for line in body.splitlines(True):
            m = DECL.match(line)
            if line.strip() and not m:
                break
            if m:
                t = ' '.join((m[1] + ' ' + m[2]).split())
                if 'volatile' in t:
                    self.vol.add(m[3])
                self.types[m[3]] = t.replace('volatile ', '')
                self.order.append(m[3])
            k += len(line)
        params = {}
        for p in re.split(r',', re.search(r'\((.*)\)', src[a:b], re.S)[1]):
            m = re.match(r'\s*([\w ]+?)\s*(\**)\s*(\w+)\s*$', p)
            if m and m[3] != 'void':
                params[m[3]] = m[1] + ' ' + m[2]
        rest = body[k:]
        i = rest.index(lo) if lo else 0
        j = rest.index(hi, i) if hi else rest.rindex('}')
        self.head, self.tail = rest[:i], rest[j:]
        self.start = statements(rest[i:j])
        every = dict(self.types, **params, **{s: 'int' for s in self.SPARE})
        self.locals = list(self.types) + list(self.SPARE)
        live = [v for v in every if re.search(r'\b%s\b' % v, self.tail)]
        self.machines = [Machine(every, pure, live, n) for n in range(3)]
        self.want = [m.run(self.start) for m in self.machines]

    def same(self, stmts):
        return all(m.run(stmts) == w for m, w in zip(self.machines, self.want))

    def build(self, s):
        stmts, order, types, vol = s
        text = '\n'.join('   ' + x for x in stmts) + '\n\n   '
        used = self.head + text + self.tail
        dec = ''.join('   %s%s %s;\n' % ('volatile ' if vol and v in self.vol else '', types.get(v, self.types.get(v, 'int')), v)
                      for v in order if re.search(r'\b%s\b' % v, used))
        return self.src[:self.a] + '\n' + dec + '\n   ' + self.head + text.lstrip() + self.tail + self.src[self.e:]

    def plain(self, stmts):
        """every temporary that only carries a value to one reader folded away"""
        L_, again = list(stmts), True
        while again:
            again = False
            for i in range(len(L_)):
                T = self.fold(L_, i, far=True)
                if T and self.same(T):
                    L_, again = T, True
                    break
        return L_

    def fold(self, L_, i, far=False):
        m = ASG.match(L_[i])
        if not m or m[1] not in self.locals:
            return None
        for j in range(i + 1, len(L_) if far else min(len(L_), i + 2)):
            n = len(re.findall(r'\b%s\b' % m[1], L_[j]))
            if n:
                if n != 1 or '{' in L_[j] or re.match(r'%s\b' % m[1], L_[j]):
                    return None
                e = m[2] if re.fullmatch(r'[\w.]+(\[[^][]*\])?|\w+\([^()]*\)', m[2]) else '( %s )' % m[2]
                return L_[:i] + L_[i + 1:j] + [re.sub(r'\b%s\b' % m[1], lambda _: e, L_[j])] + L_[j + 1:]
        return None

    def mutate(self, s):
        rng = self.rng
        L_, order, types, vol = list(s[0]), list(s[1]), dict(s[2]), s[3]
        rn = lambda t, x, y: re.sub(r'\b%s\b' % x, y, t)
        for _ in range(rng.choice((1, 1, 2, 2, 3, 4))):
            z, i = rng.random(), rng.randrange(len(L_))
            m = ASG.match(L_[i])
            if z < .38:
                x = L_.pop(i)
                L_.insert(max(0, min(len(L_), i + rng.choice((-4, -3, -2, -1, 1, 2, 3, 4)))), x)
            elif z < .55 and m and m[1] in self.locals:         # another variable for one value
                x, y = m[1], rng.choice(self.locals)
                L_[i] = '%s = %s;' % (y, m[2])
                for j in range(i + 1, len(L_)):
                    k = ASG.match(L_[j])
                    if k and k[1] == x:
                        L_[j] = '%s = %s;' % (x, rn(k[2], x, y))
                        break
                    L_[j] = rn(L_[j], x, y)
            elif z < .68:                                       # a name for a right side, an index or an argument
                v = rng.choice(self.locals)
                k = re.match(r'(.*? = )(.*);$', L_[i])
                if k and not re.fullmatch(r'\w+', k[2]):
                    L_[i:i + 1] = ['%s = %s;' % (v, k[2]), k[1] + v + ';']
                else:
                    k = re.match(r'(\w+\( )(.*)( \);)$', L_[i])
                    if k and '(' not in k[2]:
                        args = k[2].split(', ')
                        n = rng.randrange(len(args))
                        e, args[n] = args[n], v
                        L_[i:i + 1] = ['%s = %s;' % (v, e), k[1] + ', '.join(args) + k[3]]
            elif z < .80:
                L_ = self.fold(L_, i) or L_
            elif z < .84:
                L_.insert(i, 'if ( %s ) ;' % rng.choice(self.locals))
            elif z < .87:
                cuts = [j for j, x in enumerate(L_) if re.match(r'if \( \w+ \) ;$', x)]
                if cuts:
                    L_.pop(rng.choice(cuts))
            elif z < .93 and len(order) > 1:
                x, y = rng.sample(range(len(order)), 2)
                order[x], order[y] = order[y], order[x]
            elif z < .97:
                plain = [v for v in self.locals if self.types.get(v, 'int') in ('int', 'long', 'unsigned', 'unsigned long')]
                if plain:
                    types[rng.choice(plain)] = rng.choice(('int', 'long', 'unsigned'))
            else:
                vol = not vol
        return L_, order, types, vol


def helpers(src, name):
    """[(what, module text)]: NAME with each parameter copied to a local of its own"""
    a, b, e = span(src, name)
    head, body = src[a:b], src[b:e]
    dec = [x for x in itertools.takewhile(lambda l: not l.strip() or DECL.match(l), body.splitlines(True))]
    decl = [x for x in dec if x.strip()]
    code = body[sum(map(len, dec)):]
    out = []
    for p in re.search(r'\((.*)\)', head, re.S)[1].split(','):
        m = re.match(r'\s*([\w ]+?)\s*(\**)\s*(\w+)\s*$', p)
        if not m or m[3] == 'void':
            continue
        t, v, c = '%s %s' % (m[1], m[2]), m[3], m[3] + 'Copy'
        first = min((x.start() for x in re.finditer(r'\b%s\b' % v, code)), default=0)
        tops = [x.start() for x in re.finditer(r'(?m)^   \w', code) if x.start() <= first] or [0]
        for at in range(len(decl) + 1):
            for init in (0, 1):
                for where in ([0] if init else sorted({tops[0], tops[-1]})):
                    line = '   %s%s%s;\n' % (t, c, ' = ' + v if init else '')
                    text = code[:where] + ('' if init else '   %s = %s;\n' % (c, v)) + re.sub(r'\b%s\b' % v, c, code[where:])
                    out.append(('%s copied, declaration %d%s' % (v, at, ', in the declaration' if init else ''), src[:a] + head + '\n'
                                + ''.join(decl[:at]) + line + ''.join(decl[at:]) + '\n' + text + src[e:]))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('module')
    ap.add_argument('func')
    ap.add_argument('--src')
    ap.add_argument('--helper', action='append', default=[])
    ap.add_argument('--pure', default='')
    ap.add_argument('--seconds', type=float, default=50)
    ap.add_argument('--jobs', type=int, default=max(1, min(7, (os.cpu_count() or 2) - 1)))
    ap.add_argument('--seed', type=int)
    ap.add_argument('--from', dest='lo')
    ap.add_argument('--to', dest='hi')
    ap.add_argument('--start')
    ap.add_argument('--rows', action='store_true')
    o = ap.parse_args()
    mod = o.module.upper()
    src = open(o.src or os.path.join(ROOT, 'src', 'ass', mod + '.C'), encoding='latin-1').read()    # CRLF read as LF
    sc, rng, t0 = Scorer(mod, o.func, o.jobs), random.Random(o.seed), time.time()
    rows, diff = sc.rows(src)
    print('as it stands: %s rows' % rows)
    if o.rows or rows in (0, 999):
        show(diff)
        return 0 if rows == 0 else 1
    for name in o.helper:
        r = sc.many(helpers(src, name))
        print('%s: %d forms, best %d rows (%s)' % (name, len(r), r[0][1], r[0][3]))
        if r[0][1] < rows:
            rows, src = r[0][1], r[0][4]
        if not rows:
            open(os.path.join(OUT, o.func + '.C'), 'w', encoding='latin-1').write(src)
            print('0 rows: .work/ass/search/%s.C' % o.func)
            return 0
    tx = Text(src, o.func, o.lo, o.hi, set(filter(None, o.pure.split(','))), rng)
    order = tx.order + list(tx.SPARE)
    plain = tx.plain(tx.start)
    starts = [(tx.start, order, {}, True), (tx.start, order, {}, False), (plain, order, {}, False)]
    if o.start:
        starts += [tuple(x) for x in json.load(open(o.start))]
    pool = [(r[0], r[3], r[1]) for r in sc.many([(s, tx.build(s)) for s in starts]) if r[1] < 999]
    print('%d statements, %d in the plain text; starts at %s rows' % (len(tx.start), len(plain), sorted(p[2] for p in pool)))
    # both kinds of start get half the tries for the first half of the time: the plain one is often further away
    kin = {json.dumps(s): n == 2 for n, s in enumerate(starts)}
    half = [[(p[0], p[1]) for p in pool if kin.get(json.dumps(p[1]), False) == side] for side in (False, True)]
    seen, n, best = set(), 0, None
    while time.time() - t0 < o.seconds:
        batch = []
        for tries in range(20000):
            if len(batch) == 9 * o.jobs:
                break
            late = time.time() - t0 > o.seconds / 2
            side = len(batch) % 2 if not late else int(half[1][:1] < half[0][:1])
            side = side if half[side] else 1 - side
            s = tx.mutate(rng.choice(half[side][:40])[1])
            t = tx.build(s)
            if t in seen or not tx.same(s[0]):
                continue
            seen.add(t)
            kin[json.dumps(s)] = bool(side)
            batch.append((s, t))
        if not batch:
            break
        res = sc.many(batch)
        n += len(res)
        for r in res:
            if r[1] < 999:
                half[kin[json.dumps(r[3])]].append((r[0] + rng.random() * .7, r[3]))
        for x in half:
            x.sort(key=lambda p: p[0])
            del x[200:]
        if best is None or res[0][0] < best[0]:
            best = res[0]
            print('%5.0f s %6d texts: %d rows, score %.1f (%s start)' % (time.time() - t0, n, best[1], best[0],
                                                                        'plain' if kin[json.dumps(best[3])] else 'given'), flush=True)
        if best[1] == 0:
            break
    if best is None:
        return 1
    print('\n'.join('   ' + x for x in best[3][0]))
    show(best[2])
    open(os.path.join(OUT, o.func + '.C'), 'w', encoding='latin-1').write(best[4])
    json.dump([p[1] for p in sorted(half[0][:20] + half[1][:20], key=lambda p: p[0])], open(os.path.join(OUT, o.func + '.json'), 'w'))
    print('%d texts, best %d rows: .work/ass/search/%s.C' % (n, best[1], o.func))
    return 0 if best[1] == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
