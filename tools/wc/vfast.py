#!/usr/bin/env python3
"""vfast.py: score hand-written variants of one near miss in place, about 0.1 s each.

usage: vfast.py NAME VARIANTS.py [--jobs N (2)] [--top 15] [--diff LABEL] [--search SECONDS]
       vfast.py NAME                 the instruction diff of the function as it stands in src/ww.c

VARIANTS.py is Python with the function's text from src/ww.c in F. It fills the list V with (label, new text of the
function). r(text, a, b [, a2, b2...]) replaces, and stops when a text does not occur exactly once; cross([text],
[(label, a, b)...], ...) gives every combination of one choice from each list ('' = leave as it is).
The compiler is the native 9.5b (wcc95native.c) on a copy of ww.c without the other bodies, used only when the copy
gives the function the same bytes, or the same diff against the game, as the whole file does. Rows are `grind fndiff`'s count, which stops at the game
function's end (fndiff.py's is often a few higher: it runs on into the next function). At 0 rows every fixup's target is
compared with the game's too, and each wrong one counts as a row.
With --search SECONDS the file fills C instead: a list of (text in F, [other texts for it]), each a place with
alternatives. The search changes one to three places at a time and keeps what is not worse (sideways moves too, with
restarts), so choices that only pay together are found. It prints each new best and saves it to .work/vfast/NAME.c.
With --oracle SECONDS (VARIANTS then being a function text such as .work/vfast/NAME.c, or left out) the C stays and
the compiler's allocator is nudged: every value's priority (its weighted use count) up and down, the nudges that
lower the rows printed with their source line, then combined. 0 rows: the C is right but for those use counts (a
copy `{ int c = v; v = c; }` adds uses and no code). No nudge helps: the C itself is another one.
With --sched SECONDS the instruction scheduler is forced instead: at every step where it had a choice, each other ready
instruction. It fills a block from its end and takes the least stall cost, then the greatest height, the most
stallable, the highest id (the last in the source order), so the line printed says which of those the C has to change.
A winner still has to go through src/check.sh, and its behaviour through difffn.py."""
import argparse
import itertools
import json
import math
import os
import random
import re
import sys
import shutil
import struct
import subprocess
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
from grind import asm, csrc, omf                         # noqa: E402  (.work/venv has it)
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import ww                               # noqa: E402

INST = os.path.join(ROOT, '.work/toolchains/inst/WC95B')
NATIVE = os.path.join(ROOT, '.work/wcc95native')          # tools/wc/wcc.sh builds it (WCC_EMU=1)
OPTS = ['-s', '-3r', '-oneatx']


def compiled(text, extra=(), opts=OPTS, out=None):
    """the object of a module's text, or the compiler's messages; EXTRA goes to wcc95native, OUT is a file name in
    the work directory whose text is returned with the object"""
    w = tempfile.mkdtemp(prefix='vfast.')
    try:
        with open(os.path.join(w, 'WW.C'), 'w', encoding='latin-1', newline='') as f:
            f.write(text)
        r = subprocess.run([NATIVE, '--exe', INST + '/BIN/WCC386.EXE', '--root', w, '--drive', 'C=' + INST,
                            '--seconds', '120'] + [x.replace('@W', w) for x in extra] + ['--', 'WW.C'] + list(opts),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        obj = os.path.join(w, 'WW.obj')
        if r.returncode or not os.path.exists(obj):
            return (r.stdout + r.stderr).decode('latin-1')
        with open(obj, 'rb') as f:
            data = f.read()
        return (data, open(os.path.join(w, out)).read()) if out else data
    finally:
        shutil.rmtree(w, ignore_errors=True)


def body(obj, name):
    hit = omf.function_bytes(obj, name + '_') or omf.function_bytes(obj, name)
    return hit[0]


def wrong_refs(obj, name, game, addr, syms):
    """fixup sites of a function of the game's shape that name another address than the game has there"""
    (_, recs), = list(omf.modules(obj))
    hit = next(p for p in omf.publics(recs) if omf.plain(p[2]) == name)
    size, bad = len(body(obj, name)), []
    buf = omf.code_of(recs)[hit[0]][0]
    for seg, at, loc, selfrel, kind, nm, disp in omf.fixups(recs):
        k = at - hit[1]
        if seg != hit[0] or not 0 <= k < size or loc != 9 or kind != 'ext' or nm not in syms:
            continue
        there = struct.unpack_from('<I', game, k)[0]
        there = (addr + k + 4 + there if selfrel else there - struct.unpack_from('<i', bytes(buf), at)[0]) - disp
        if there & 0xffffffff != syms[nm]:
            bad.append('%#x: %s, the game %#x' % (addr + k, nm, there & 0xffffffff))
    return bad


def replace(s, *pairs):
    for a, b in zip(pairs[::2], pairs[1::2]):
        if s.count(a) != 1:
            raise SystemExit('%d times in the function: %r' % (s.count(a), a))
        s = s.replace(a, b)
    return s


def cross(texts, *choices):
    out = []
    for t in texts:
        for pick in itertools.product(*[[('', '', '')] + list(c) for c in choices]):
            s = t
            for _, a, b in pick:
                s = replace(s, a, b) if a else s
            out.append((' + '.join(p[0] for p in pick if p[0]) or 'base', s))
    return out[1:]


def function_end(name, addr):
    """the start of the next function (.work/le/ww_funcs.tsv, and the names file for what it lacks)"""
    starts = sorted([int(ln.split()[0], 16) for ln in open(os.path.join(ROOT, '.work/le/ww_funcs.tsv'))
                     if ln.startswith('0x') and ln.split('\t')[1] != '0'] +   # 0 callers: a jump target, not a start
                    [int(ln.split()[0], 16) for ln in open(os.path.join(ROOT, 'analysis/ww_names.txt')) if ln.startswith('0x')])
    return next(s for s in starts if s > addr)


def oracle(text, name, a, slim, s, e, score):
    """which register-allocator priorities would make the function match (the compiler nudged, not the C)"""
    mod = slim[:s] + text + slim[e:]
    lo = mod[:s].count('\n') + 1
    hi = lo + text.count('\n')
    obj, dump = compiled(mod, ['--ra-out', '@W/ra.txt'], OPTS + ['-d1'], 'ra.txt')
    base = score(obj)[0]
    passes = []
    for ln in dump.split('\n'):
        if ln.startswith('pass'):
            passes.append([])
        elif ln:
            passes[-1].append(tuple(map(int, ln.split())))
    mine = [i for i, p in enumerate(passes) if any(lo <= c[5] <= hi for c in p)]
    handles = sorted({c[3] for i in mine for c in passes[i] if 0 < c[3] < 0x10000})

    def what(k):
        i, pos = k
        _, sav, tid, sym, cls, line = passes[i][pos]
        ln = mod.split('\n')[line - 1].strip()[:60] if line else ''
        return 'pass %d #%d t%d%s savings %d, line %d %s' % (
            i, pos, tid, ' symbol %d of %d' % (handles.index(sym) + 1, len(handles)) if sym in handles else '', sav, line, ln)

    def run(ch):
        o = compiled(mod, ['--ra', ','.join('%d:%d:%d' % (i, p, d) for (i, p), d in sorted(ch.items()))])
        return (99999 if isinstance(o, str) else score(o)[0]), ch
    lines = mod.split('\n')
    singles = [{(i, c[0]): d} for i in mine for c in passes[i]
               if not a.only or c[5] and re.search(a.only, lines[c[5] - 1]) for d in (-10 ** 9, -200, -24, -8, 8, 24, 200, 10 ** 8)]
    print('base %d rows; passes %s, %d values, %d nudges' % (base, mine, sum(len(passes[i]) for i in mine), len(singles)))
    end, best = time.time() + a.oracle, (base, {})
    with ThreadPoolExecutor(a.jobs) as ex:
        res = sorted((r for r in ex.map(run, singles)), key=lambda x: x[0])
        good = [r for r in res if r[0] < base]
        shown = set()
        for n, ch in good:
            (k, d), = ch.items()
            if k not in shown and len(shown) < 8:
                shown.add(k)
                print('%5d rows  %+d  %s' % (n, d, what(k)))
        best = min(res[0], best, key=lambda x: x[0])
        pool = [r[1] for r in good[:60]]
        while best[0] and time.time() < end:
            nxt = [{**best[1], **c} for c in singles if next(iter(c)) not in best[1]]
            random.Random(len(best[1])).shuffle(nxt)
            nxt = [{**best[1], **c} for c in pool if next(iter(c)) not in best[1]] + nxt
            got = best
            for k in range(0, len(nxt), a.jobs * 8):
                if time.time() > end:
                    break
                got = min([got] + [r for r in ex.map(run, nxt[k:k + a.jobs * 8])], key=lambda x: x[0])
            if got[0] >= best[0]:
                break
            best = got
    print('with %d nudges: %d rows' % (len(best[1]), best[0]))
    for k, d in sorted(best[1].items()):
        print('  %+d  %s' % (d, what(k)))


def search(F, C, one, a, src):
    for t, _ in C:
        if F.count(t) != 1:
            raise SystemExit('%d times in the function: %r' % (F.count(t), t))
    spans = sorted((F.index(t), t, [t] + [x for x in alts if x != t]) for t, alts in C)

    def text(pick):
        out, at = [], 0
        for (pos, t, alts), k in zip(spans, pick):
            out += [F[at:pos], alts[k]]
            at = pos + len(t)
        return ''.join(out) + F[at:]
    rng, seen, end = random.Random(1), {}, time.time() + a.search
    cur = best = (0,) * len(spans)
    n, size, _, pairs = one(('', F))
    seen[cur] = curn = bestn = n
    print('base %d rows, %d places, %d combinations' % (n, len(spans), math.prod(len(x[2]) for x in spans)))
    stale = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        while time.time() < end and bestn:
            batch = []
            for _ in range(200):
                if len(batch) >= a.jobs * 2:
                    break
                p = list(cur)
                for i in rng.sample(range(len(spans)), min(len(spans), rng.choice((1, 1, 1, 2, 2, 3)))):
                    p[i] = rng.randrange(len(spans[i][2]))
                p = tuple(p)
                if p not in seen and p not in batch:
                    batch.append(p)
            if not batch:
                cur = tuple(rng.randrange(len(x[2])) for x in spans)
                curn = seen.get(cur, 99999)
                stale += 1
                if stale > 200:
                    print('every combination near here is tried')
                    break
                continue
            for p, (n, size, _, pairs) in zip(batch, ex.map(one, [('', text(p)) for p in batch])):
                seen[p] = n
                stale += 1
                if n <= curn:
                    stale = 0 if n < curn else stale
                    cur, curn = p, n
                if n < bestn:
                    best, bestn = p, n
                    os.makedirs(os.path.join(ROOT, '.work/vfast'), exist_ok=True)
                    with open(os.path.join(ROOT, '.work/vfast', a.name + '.c'), 'w', encoding='latin-1') as f:
                        f.write(text(p))
                    print('%5d rows %6d bytes after %d tries: %s' % (n, size, len(seen), ' '.join(map(str, p))), flush=True)
            if stale > 400:                                 # stuck: back to the best, or somewhere else
                cur, curn, stale = (best, bestn, 0) if rng.random() < .7 else (tuple(
                    rng.randrange(len(x[2])) for x in spans), 99999, 0)
    print('%d tries, best %d rows' % (len(seen), bestn))
    for again in range(2):              # drop what the result does not need
        for i in range(len(best)):
            if best[i]:
                p = best[:i] + (0,) + best[i + 1:]
                if (seen[p] if p in seen else one(('', text(p)))[0]) <= bestn:
                    best = p
    if any(best):
        with open(os.path.join(ROOT, '.work/vfast', a.name + '.c'), 'w', encoding='latin-1') as f:
            f.write(text(best))
    n, size, _, pairs = one(('', text(best)))
    if pairs is None:
        pairs = []
    print(asm.format_diff(a.name, size, n, pairs[:60]))
    for (pos, t, alts), k in zip(spans, best):
        if k:
            print('- %s\n+ %s' % (t, alts[k]))


def sched(text, name, a, slim, s, e, score):
    """which single choices of the instruction scheduler would make the function match, and why it chose otherwise"""
    mod = slim[:s] + text + slim[e:]
    lo = mod[:s].count('\n') + 1
    hi = lo + text.count('\n')
    obj, dump = compiled(mod, ['--sched-out', '@W/s.txt'], OPTS + ['-d1'], 's.txt')
    base = score(obj)[0]
    steps = {}
    for ln in dump.split('\n'):
        f = ln.split()
        if f:
            d = dict(zip(f[2::2], map(int, f[3::2])))
            st = steps.setdefault(int(f[1]), dict(ready=[], pick=None))
            if f[0] == 'pick':
                st['pick'] = d
            else:
                st['ready'].append(d)
    src = mod.split('\n')

    def show(d):
        return 'id %d cost %d height %d stallable %d, line %d %s' % (
            d['id'], d['cost'], d['height'], d['stallable'], d['line'], src[d['line'] - 1].strip()[:50] if d['line'] else '')
    jobs = [(k, d) for k, st in steps.items() if st['pick'] and (lo <= st['pick']['line'] <= hi or any(
        lo <= d['line'] <= hi for d in st['ready'])) for d in st['ready'] if d['id'] != st['pick']['id']]
    print('base %d rows, %d other choices' % (base, len(jobs)))

    def run(j):
        o = compiled(mod, ['--sched', '%d:%d' % (j[0], j[1]['id'])], OPTS + ['-d1'])
        return 99999 if isinstance(o, str) else score(o)[0]
    end = time.time() + a.sched
    res = []
    with ThreadPoolExecutor(a.jobs) as ex:
        for k in range(0, len(jobs), 32):
            if time.time() > end:
                print('stopped at %d of %d' % (k, len(jobs)))
                break
            res += zip(ex.map(run, jobs[k:k + 32]), jobs[k:k + 32])
    for n, (k, d) in sorted((r for r in res if r[0] < base), key=lambda r: r[0])[:a.top]:
        print('%5d rows  step %d: take   %s\n%22s    not %s' % (n, k, show(d), '', show(steps[k]['pick'])))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('name')
    ap.add_argument('variants', nargs='?')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--top', type=int, default=15)
    ap.add_argument('--search', type=float, default=0, metavar='SECONDS')
    ap.add_argument('--oracle', type=float, default=0, metavar='SECONDS')
    ap.add_argument('--noslots', action='store_true', help='do not count rows that differ in a stack slot number only')
    ap.add_argument('--only', metavar='REGEX', help='--oracle: only values whose source line matches (a big function)')
    ap.add_argument('--sched', type=float, default=0, metavar='SECONDS')
    ap.add_argument('--diff', help='print the diff of the variant with this label')
    a = ap.parse_args()
    addr = [int(ln.split()[0], 16) for ln in open(os.path.join(ROOT, 'analysis/ww_names.txt'))
            if ln.startswith('0x') and ln.split()[1:2] == [a.name]][-1]
    end = function_end(a.name, addr)
    base = json.load(open(os.path.join(ROOT, '.work/le/ww.json')))['objects'][0]['base']
    game = open(os.path.join(ROOT, '.work/le/ww.obj1.bin'), 'rb').read()[addr - base:]

    syms = {ln.split()[0]: int(ln.split()[1], 16) for ln in open(os.path.join(ROOT, '.work/link/symmap.txt'))
            if ln.split()[1] != '-'}

    def score(obj):
        ours = body(obj, a.name)
        n, pairs = asm.diff(ours, game, addr, end)
        if not n:                       # rows mask addresses: the same shape can still read another variable
            pairs = [((0, 0, w), None) for w in wrong_refs(obj, a.name, game, addr, syms)]
            n = len(pairs)
        return n, pairs, len(ours)
    src = open(ww.joined(), encoding='latin-1', newline='').read()
    names = csrc.definitions(src)
    cname = a.name if a.name in names else a.name + '_def'     # showlines is defined as showlines_def
    s, e = csrc.func_span(src, cname)
    F = src[s:e]
    at = names.index(cname)
    whole = compiled(src)
    if not a.variants and not a.oracle and not a.sched:
        n, pairs, size = score(whole)
        print(asm.format_diff(a.name, size, n, pairs))
        return
    want, slim = body(whole, a.name), src
    bodies, need, todo = set(names), {cname}, [cname]
    while todo:                         # what it calls may be inlined, and what that calls
        i, j = csrc.func_span(src, todo.pop())
        for n in set(re.findall(r'\b(\w+)\s*\(', src[i:j])) & bodies - need:
            need.add(n)
            todo.append(n)
    direct = set(re.findall(r'\b(\w+)\s*\(', F)) & bodies

    def rows(o):                        # a call inside the module changes its distance, not the code: compare the diff
        n, pairs, size = score(o)
        return n, asm.format_diff(a.name, 0, n, pairs)
    shown = rows(whole)
    near = set(names[max(0, at - 1):at + 2])
    for keep in ({cname}, near, direct | {cname}, direct | near, need, need | near,
                 *({cname} | set(names[max(0, at - k):at + k]) for k in (4, 8, 16)), set(names[:at + 1])):
        t = csrc.without_bodies(src, keep)
        o = compiled(t)
        if not isinstance(o, str) and (body(o, a.name) == want or
                                       abs(len(body(o, a.name)) - len(want)) < 4 and rows(o) == shown):
            slim = t
            break
    else:
        print('note: only the whole file gives the same code; 2.5 s a variant')
    s, e = csrc.func_span(slim, cname)
    if a.noslots:                       # rows that differ in more than a stack slot's number
        slot = lambda ln: re.sub(r'\[esp \+ (?:0x)?[0-9a-f]+\]|\[esp\]', '[S]', re.sub(r'^\s*0x\w+ +', '', ln.strip()))
        full = score

        def score(o):
            n, pairs, size = full(o)
            two = [ln.split('|', 1) for ln in asm.format_diff(a.name, size, n, pairs).split('\n') if '|' in ln]
            return sum(slot(x) != slot(y) for x, y in two), pairs, size
    if a.oracle or a.sched:
        text = open(a.variants, encoding='latin-1').read().rstrip() if a.variants else F
        return (sched if a.sched else oracle)(text, a.name, a, slim, s, e, score)
    env = dict(F=F, V=[], C=[], r=replace, cross=cross, NAME=a.name, ROOT=ROOT, os=os)
    exec(compile(open(a.variants).read(), a.variants, 'exec'), env)

    def one(v):
        o = compiled(slim[:s] + v[1] + slim[e:])
        if isinstance(o, str):
            return 99999, 0, v[0] + '  ' + ' '.join(ln for ln in o.split('\n') if 'Error' in ln)[:200], None
        n, pairs, size = score(o)
        return n, size, v[0], pairs
    if a.search:
        return search(env['F'], env['C'], one, a, src)
    with ThreadPoolExecutor(a.jobs) as ex:
        res = sorted(ex.map(one, [('base', F)] + env['V']), key=lambda x: x[0])
    if a.diff:
        n, size, _, pairs = next(x for x in res if x[2] == a.diff)
        print(asm.format_diff(a.name, size, n, pairs))
        return
    for i, (n, size, label, _) in enumerate(res):
        if i < a.top or label == 'base' or (n == 99999 and i > len(res) - 6):
            print('%5d rows %6d bytes  %s' % (n, size, label))


if __name__ == '__main__':
    main()
