#!/usr/bin/env python3
"""tiesweep.py: which near misses are an allocation-ORDER tie? (tieforce over every conflict move)

For one function: set up its alone probe (tools/wc/wcperm.py setup --alone), dump the pre-sort
conflict lists (tools/wcc95/tieforce.py list), then compile once per single move (each conflict to
each position) and per savings nudge (each conflict's savings -1, +1, x2, 0), and record the best
row count; up to ROUNDS rounds, each keeping the best combination so far and sweeping the rest. If some forced order reaches 0 rows, the function is a pure order tie and a C search
for that order is worth running (pcx_load, iter 111-114, was found this way); if nothing moves,
the difference is not the allocation order and spellings aimed at it are wasted.

  tiesweep.py NAME 0xADDR [ROWS_IN_PLACE]    one function; prints a result line
  tiesweep.py --all [--jobs N]               every function of .work/rewrite/ranked.txt not gated
                                             by src/rewrites.txt; .work/tiesweep/results.tsv

An alone probe is trusted only when its baseline equals the in-place row count (ROWS_IN_PLACE):
callees that inline in ww.c make the alone function a different one (com_expect, net_recv).
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
PY = os.path.join(ROOT, '.work', 'venv', 'bin', 'python')
OUT = os.path.join(ROOT, '.work', 'tiesweep')
ROUNDS = 3          # coordinate descent: each round keeps the best combination and sweeps the rest
sys.path.insert(0, os.path.join(ROOT, 'tools', 'wc'))
sys.path.insert(0, os.path.join(ROOT, "tools", "wcc95"))


def next_addr(addr):
    import objmatch as M
    known = M.names('ww')
    return min(v for v in known.values() if v > addr)


def rows_of(text):
    m = re.search(r'(\d+) instruction diffs', text)
    return int(m.group(1)) if m else None


LINES = {}          # probe -> 'LO-HI', the target's source lines (the probe has its callees too)


def tieforce(probe, name, addr, spec=None):
    rng = LINES.get(probe)
    if spec == 'list' and rng:
        spec = 'list:' + rng
    args = [PY, 'tools/wcc95/tieforce.py', probe, name, '0x%x' % addr] + ([spec] if spec else [])
    if spec and spec != 'list' and not spec.startswith('list') and rng:
        args.append(rng)
    try:
        r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired:
        return 'timeout'
    return r.stdout + r.stderr


def write_probe(pdir, probe):
    """the alone probe exactly as `wcperm.py cc` builds it (struct copies stripped from base.c,
    repeated typedefs dropped, the six headers ww.c includes, then header.h)"""
    import shutil
    import wcperm as W
    text = W.STRUCT.sub('', open(os.path.join(pdir, 'base.c')).read())
    typedefs = set(re.findall(r'typedef\s[^;{]*?\b(\w+)\s*;', text))
    text = '\n'.join(l for l in text.splitlines()
                     if not (l.startswith('typedef ') and set(re.findall(r'\b(\w+)\s*;', l)) & typedefs
                             and 'typedef int' in l))
    shutil.copyfile(os.path.join(pdir, 'header.h'), os.path.join(os.path.dirname(probe), 'header.h'))
    open(probe, 'w').write('#include <stdio.h>\n#include <conio.h>\n#include <dos.h>\n#include <i86.h>\n'
                           '#include <string.h>\n#include <stdlib.h>\n#include "header.h"\n%s\n' % text)


def func_defs(src):
    """[(name, sig_start, body_open, body_end)] of SRC's top-level function definitions: a line at
    brace depth 0 that ends a parameter list and is followed by `{` (no `=`, so no initialisers)"""
    out, depth, i, n = [], 0, 0, len(src)
    # depth at each candidate: count braces outside comments/strings up to it
    clean = re.sub(r'/\*.*?\*/', lambda m: ' ' * len(m.group(0)), src, flags=re.S)
    clean = re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '"' + ' ' * (len(m.group(0)) - 2) + '"', clean)
    clean = re.sub(r"'(?:\\.|[^'\\\n])+'", lambda m: ' ' * len(m.group(0)), clean)
    starts = [m for m in re.finditer(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*\{',
                                     clean, re.M)]
    pos = 0
    for m in starts:
        if m.group(1) in ('if', 'while', 'for', 'switch', 'return', 'sizeof') or '=' in m.group(0):
            continue
        depth += clean.count('{', pos, m.start()) - clean.count('}', pos, m.start())
        pos = m.start()
        if depth != 0:
            continue
        o = clean.index('{', m.end() - 1)
        k, d = o + 1, 1
        while d and k < n:
            c = clean[k]
            d += (c == '{') - (c == '}')
            k += 1
        out.append((m.group(1), m.start(), o, k))
        depth += clean.count('{', pos, k) - clean.count('}', pos, k)
        pos = k
    return out


def module_probe(name, probe):
    """src/ww.c with every function body replaced by its prototype except NAME's and those of the
    functions NAME calls (two levels: -oe inlines a callee defined earlier in the module)"""
    import wcperm as W
    src = open(os.path.join(ROOT, 'src', 'ww.c'), encoding='latin-1').read()
    defs = func_defs(src)
    by = {d[0]: d for d in defs}
    if name not in by:
        name = W.cname_of(src, name)        # the C name behind a `#pragma aux C "sym_"` alias
    if name not in by:
        return False
    keep, frontier = {name}, {name}
    for _ in range(2):
        nxt = set()
        for f in frontier:
            _, s0, o, e = by[f]
            nxt |= set(re.findall(r'\b(\w+)\s*\(', src[o:e])) & set(by)
        frontier = nxt - keep
        keep |= nxt
    out, last = [], 0
    for f, s0, o, e in defs:
        if f in keep:
            continue
        out.append(src[last:o].rstrip() + ';\n')
        last = e
    out.append(src[last:])
    text = ''.join(out)
    open(probe, 'w', encoding='latin-1').write(text)
    hit = [d for d in func_defs(text) if d[0] == name]
    if hit:
        _, s0, o, e = hit[0]
        LINES[probe] = '%d-%d' % (text.count('\n', 0, s0) + 1, text.count('\n', 0, e) + 1)
    return True


def sweep(name, addr, inplace=None, log=print):
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    probe = os.path.join(d, 'P.C')
    if not module_probe(name, probe):
        return name, inplace, None, None, 'not found in src/ww.c'
    base = rows_of(tieforce(probe, name, addr))
    if base is None:
        return name, inplace, None, None, 'probe does not compile'
    lst = tieforce(probe, name, addr, 'list')
    passes = []                                    # each pre-sort list: [(id, savings)] head first
    for line in lst.splitlines():
        if 'PRESORT list' in line:
            passes.append([])
        m = re.match(r'^tieforce:\s+\w+ s(\d+) id(\d+) sym', line)
        if m and passes:
            passes[-1].append((int(m.group(2)), int(m.group(1))))
    ids = {}
    for p_ in passes:
        for i, s_ in p_:
            ids.setdefault(i, s_)
    n = max((len(p_) for p_ in passes), default=0)
    seen_orders = set()

    def outcome(spec):
        """the allocation order(s) 9.5b's sort gives under SPEC (shellsort.py's model): two specs
        with the same outcome compile to the same code, so only the first is compiled"""
        from shellsort import shellsort
        mv, sv = {}, {}
        for x in spec.split(','):
            if '!' in x:
                a_, b_ = x.split('!'); sv[int(a_)] = int(b_)
            elif ':' in x:
                a_, b_ = x.split(':'); mv[int(a_)] = int(b_)
        res = []
        for p_ in passes:
            lst_ = [(i, sv.get(i, s_)) for i, s_ in p_]
            for i, pos in mv.items():
                hit = [x for x in lst_ if x[0] == i]
                if hit:
                    lst_.remove(hit[0]); lst_.insert(min(pos, len(lst_)), hit[0])
            order = shellsort(lst_, lambda a, b: (a[1] & 0xFFFFFFFF) > (b[1] & 0xFFFFFFFF))
            res.append(tuple((i, s_ == 0) for i, s_ in order))
        return tuple(res)
    seen_orders.add(outcome(''))
    best = (base, 'baseline')
    specs = []
    step = 1
    for i in sorted(ids)[:40]:
        for p in range(0, n, step):
            specs.append('%d:%d' % (i, p))
        s = ids[i]
        for v in sorted({max(0, s - 1), s + 1, 0}):     # (x2 sent some compiles past 300 s)
            if v != s:
                specs.append('%d!%d' % (i, v))
    done = 0
    for rnd in range(ROUNDS):
        prefix = '' if best[1] == 'baseline' else best[1] + ','
        used = {x.split(':')[0].split('!')[0] for x in prefix.split(',') if x}
        start = best
        for spec in specs:
            if spec.split(':')[0].split('!')[0] in used:
                continue
            o_ = outcome(prefix + spec)
            if o_ in seen_orders:
                continue
            seen_orders.add(o_)
            r_ = rows_of(tieforce(probe, name, addr, prefix + spec))
            done += 1
            if r_ is not None and r_ < best[0]:
                best = (r_, prefix + spec)
                if r_ == 0:
                    break
        if best[0] == 0 or best == start:
            break
    valid = 'alone=in-place' if inplace is None or base == inplace else 'ALONE %d != in-place %d' % (base, inplace)
    return name, inplace, base, best, '%d conflicts, %d compiles, %s' % (len(ids), done, valid)


def fmt(res):
    name, inplace, base, best, note = res
    if best is None:
        return '%-20s %s' % (name, note)
    return '%-20s in-place %-4s alone %-4s best %-4d %-14s %s' % (name, inplace, base, best[0], best[1], note)


def main():
    a = sys.argv[1:]
    if not a:
        print(__doc__); return 2
    if a[0] == '--all':
        jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else 4
        gated = set()
        lp = os.path.join(ROOT, 'src', 'rewrites.txt')
        if os.path.exists(lp):
            gated = {l.split()[1] for l in open(lp) if l.startswith('0x')}
        os.makedirs(OUT, exist_ok=True)
        rp = os.path.join(OUT, 'results.tsv')
        done = set()
        if os.path.exists(rp):                     # keep finished lines; redo errors and misses
            keep = [l for l in open(rp) if ' in-place ' in l and 'error' not in l]
            done = {l.split()[0] for l in keep}
            open(rp, 'w').write(''.join(keep))
        todo = []
        for l in open(os.path.join(ROOT, '.work', 'rewrite', 'ranked.txt')):
            r, ad, nm = l.split()
            if nm not in gated and nm not in done and r.isdigit() and int(r) <= 60:
                todo.append((nm, int(ad, 16), int(r)))
        resf = open(rp, 'a')

        def one(t):
            try:
                res = sweep(*t)
            except Exception as e:                 # one bad probe must not stop the batch
                res = (t[0], t[2], None, None, 'error: %s' % e)
            line = fmt(res)
            print(line, flush=True)
            resf.write(line + '\n'); resf.flush()
            return res
        with ThreadPoolExecutor(jobs) as ex:
            list(ex.map(one, todo))
        return 0
    name, addr = a[0], int(a[1], 16)
    inplace = int(a[2]) if len(a) > 2 else None
    print(fmt(sweep(name, addr, inplace)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
