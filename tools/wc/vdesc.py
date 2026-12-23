#!/usr/bin/env python3
"""vdesc.py: coordinate descent over a function's spellings, with some of them held fixed.

usage: vdesc.py NAME MODEL.py OUT.json [--seconds S (60)] [--jobs N (4)] [--fix SITE=OPTION ...]

For a big function (a few texts a second), where vevo.py's random changes are too slow. MODEL is vevo.py's: HEAD, TAIL,
ALL, TY and SP; site K is SP[K], option 0 its text as it stands, option N its Nth other spelling. Every single change of
the best text is tried, the best kept, until none is better. --fix holds the spellings that are right in their own place
but raise the total by swapping registers elsewhere: switch them on together, let the rest follow (findings/compiler.md
"race_run"). OUT keeps every text scored, by rows and the 64-byte blocks they are in, and the next run goes on from it."""
import argparse
import json
import os
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vevo                             # noqa: E402
import vfast                            # noqa: E402
from grind import asm, csrc             # noqa: E402


def main():
    p = argparse.ArgumentParser(usage=__doc__)
    p.add_argument('name'); p.add_argument('model'); p.add_argument('out')
    p.add_argument('--seconds', type=float, default=60); p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--fix', nargs='*', default=[])
    a = p.parse_args(); began = time.time(); fix = dict(map(int, x.split('=')) for x in a.fix)
    mod = vevo.cut_down(a.name); lo, hi = csrc.func_span(mod, a.name)
    m = {'F': mod[lo:hi]}; exec(open(a.model).read(), m); sp = m['SP']
    decl = ''.join('    %s %s;\n' % (m['TY'][x], x) for x in m['ALL'])
    addr = [int(ln.split()[0], 16) for ln in open(os.path.join(vfast.ROOT, 'analysis/ww_names.txt'))
            if ln.startswith('0x') and ln.split()[1:2] == [a.name]][-1]
    end = vfast.function_end(a.name, addr)
    base = json.load(open(os.path.join(vfast.ROOT, '.work/le/ww.json')))['objects'][0]['base']
    game = open(os.path.join(vfast.ROOT, '.work/le/ww.obj1.bin'), 'rb').read()[addr - base:]

    def text(s):
        t = m['TAIL']
        for k, v in s:
            assert t.count(sp[k][0]) == 1, sp[k][0]
            t = t.replace(sp[k][0], sp[k][1][v - 1])
        return m['HEAD'] + decl + t

    def score(s):
        o = vfast.compiled(mod[:lo] + text(s) + mod[hi:])
        if isinstance(o, str):
            return 9999, ''
        x = vfast.body(o, a.name); k, pairs = asm.diff(x, game, addr, end); where = set()
        for ln in asm.format_diff(a.name, len(x), k, pairs).split('\n')[:-1]:
            if '|' in ln:
                h = re.match(r'\s*0x(\w+)', ln.split('|')[1]) or re.match(r'\s*0x(\w+)', ln)
                where.add(int(h[1], 16) & ~63)
        return k, ' '.join('%x' % w for w in sorted(where))

    def frozen(d):
        return tuple(sorted((k, v) for k, v in d.items() if v))

    def best():
        ok = [s for s in seen if all(dict(s).get(k, 0) == v for k, v in fix.items())]
        return min(ok, key=lambda s: seen[s][0], default=frozen(fix))
    seen = {}
    if os.path.exists(a.out):
        seen = {tuple(map(tuple, s)): (k, w) for s, k, w, _ in json.load(open(a.out))}
    with ThreadPoolExecutor(a.jobs) as ex:
        while time.time() - began < a.seconds:
            cur = best()
            todo = [cur] + [frozen({**dict(cur), k: v}) for k in range(len(sp)) if k not in fix
                            for v in range(len(sp[k][1]) + 1)]
            todo = [s for s in dict.fromkeys(todo) if s not in seen]
            if not todo:
                print('no single change is better')
                break
            for i in range(0, len(todo), a.jobs * 4):
                part = todo[i:i + a.jobs * 4]; seen.update(zip(part, ex.map(score, part)))
                if time.time() - began > a.seconds:
                    break
            rank = sorted(seen, key=lambda s: seen[s][0])
            with open(a.out + '.new', 'w') as f:
                json.dump([(s, *seen[s], text(s) if n < 20 else '') for n, s in enumerate(rank)], f)
            os.replace(a.out + '.new', a.out)
    print(len(seen), 'scored; best (rows, blocks, (site, option)):')
    for s in sorted(seen, key=lambda s: seen[s][0])[:5]:
        print(*seen[s], s)


if __name__ == '__main__':
    main()
