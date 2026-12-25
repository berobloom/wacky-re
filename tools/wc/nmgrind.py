#!/usr/bin/env python3
"""nmgrind.py: one grind run after another over the near misses, here, with the behaviour check working.

usage: nmgrind.py [--minutes M] [--jobs N (2)] [--tricks SHARE] [NAME...]     (no names: every near miss, fewest rows first)

grind's behaviour check needs the game address of every external the module uses, and turns itself off when
one is missing. tools/link/symmap.py knows them all, so its table goes into each run's externs.json.
Results: .work/perm/NAME[.N]/ (rows.txt) and one line per function in .work/nmgrind.tsv
(name, base rows, best rows, best candidate's directory, tab-separated)."""
import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
GRIND = os.path.join(ROOT, '.work/venv/bin/grind')


def near_misses():
    rows = re.findall(r'^\| 0x\w+ \| `(\w+)` .*near miss, (\d+) instr', open(os.path.join(ROOT, 'PROGRESS.md')).read(), re.M)
    return [n for n, r in sorted(rows, key=lambda x: int(x[1]))]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--minutes', type=float, default=5)
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--tricks', type=float, default=0.6)
    ap.add_argument('names', nargs='*')
    a = ap.parse_args()
    os.chdir(ROOT)
    syms = {}
    for line in open('.work/link/symmap.txt'):
        n, addr, _ = line.split()
        if addr != '-':
            syms[n] = int(addr, 16)
    for name in a.names or near_misses():
        r = subprocess.run([GRIND, 'setup', '.work/ww.c:' + name], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        d = re.search(r'\S*\.work/perm/\S+', r.stdout)
        if r.returncode or not d:
            print('%s: setup failed: %s' % (name, r.stdout[-300:]), flush=True)
            continue
        d = os.path.abspath(d.group(0).rstrip(':,'))
        p = os.path.join(d, 'behave', 'externs.json')
        ext = dict(json.load(open(p)), **syms)
        json.dump(ext, open(p, 'w'), indent=0, sort_keys=True)
        subprocess.run([os.path.join(ROOT, '.work/venv/bin/python'), '-m', 'grind.runner', d, '--hours', str(a.minutes / 60),
                        '--jobs', str(a.jobs), '--tricks', str(a.tricks), '--permuter', os.path.join(ROOT, '.work/decomp-permuter')],
                       stdout=open(os.path.join(d, 'out.log'), 'w'), stderr=subprocess.STDOUT)
        rows = open(os.path.join(d, 'rows.txt')).read().split('\n') if os.path.exists(os.path.join(d, 'rows.txt')) else ['base ?']
        base, best = rows[0].split()[-1], (rows[1].split() if len(rows) > 1 and rows[1] else ['-', '-'])
        with open('.work/nmgrind.tsv', 'a') as f:
            f.write('\t'.join([name, base, best[0], os.path.join(os.path.relpath(d), best[1])]) + '\n')
        print(name, base, '->', *best, flush=True)


if __name__ == '__main__':
    sys.exit(main())
