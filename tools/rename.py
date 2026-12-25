#!/usr/bin/env python3
"""rename.py: gives the game's functions and variables other names, everywhere at once.

usage: tools/rename.py [-n] FILE        (-n: only the checks)

FILE has a line for each: `old new LEVEL why`, and `#` lines are skipped. LEVEL is CONFIRMED, STRONGLY (SUPPORTED),
LIKELY or SPECULATIVE (METHOD.md); `why` goes into analysis/ww_names.txt with the old name behind it. All are done at the
same time, so two names can change places. The C, the assembler, the port, the lists in analysis/ and the findings change.

It stops when a new name is in use already, by anything of any kind: a local variable of that name would hide the new one.
The exception is a second name of the same address, which goes away. Afterwards: src/check.sh must say REFERENCE SAME."""
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ww  # noqa: E402

LEVELS = {'CONFIRMED': 'CONFIRMED', 'STRONGLY': 'STRONGLY SUPPORTED', 'LIKELY': 'LIKELY', 'SPECULATIVE': 'SPECULATIVE'}
NAMES, LD = 'analysis/ww_names.txt', 'port/game.ld'
CODE = ['src/game/*.[ch]', 'src/wwasm.asm', 'tools/link/extra.c', 'port/src/*.[ch]', 'port/compat/*.h', 'port/CMakeLists.txt',
        'port/tests/*.c']
TEXT = ['port/tests/*.py', 'port/tests/*.sh', 'GOTCHAS.md', 'MATCHING.md', 'analysis/ww_subsystems.txt', 'tools/link/*.sh', 'tools/link/*.py', 'findings/*.md', 'QUESTIONS.md']


def main():
    os.chdir(ww.ROOT)
    args = [a for a in sys.argv[1:] if a != '-n']
    if len(args) != 1:
        sys.exit(__doc__)
    new, notes = {}, {}
    for line in open(args[0]):
        if line.strip() and not line.startswith('#'):
            a, b, level, why = (line.rstrip('\n').split(None, 3) + [''])[:4]
            assert a not in new, a + ' twice'
            new[a], notes[a] = b, (LEVELS[level], why)
    paths = [p for g in CODE + TEXT for p in sorted(glob.glob(g))] + [NAMES, LD]
    text = {p: open(p, encoding='latin-1', newline='').read() for p in paths}
    at = {m[1]: int(m[2], 16) for m in re.finditer(r'^(\w+) = 0x([0-9a-f]+);', text[LD], re.M)}
    for m in re.finditer(r'^0x([0-9a-f]+)\s+(\w+)(?=\s|$)', text[NAMES], re.M):
        at.setdefault(m[2], int(m[1], 16))
    code = '\n'.join(re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"', ' ', text[p], flags=re.S) for p in paths
                     if re.search(r'\.[ch]$', p))
    used, bad = set(re.findall(r'\b[A-Za-z_]\w*\b', code)), []
    for a, b in new.items():
        if a not in at and a not in used:
            bad.append('there is no ' + a)
        if list(new.values()).count(b) > 1:
            bad.append('more than one becomes ' + b)
        if b not in new and (b in used or b in at) and not (b in at and at[b] == at.get(a) and b not in set(
                re.findall(r'\b\w+\b', ww.text()))):
            bad.append('%s: %s is in use' % (a, b))
    if bad or '-n' in sys.argv:
        print('\n'.join(bad) or 'fine: %d names' % len(new))
        return bool(bad)
    # `_name` and `name_` are the names in the object files
    pattern = re.compile(r'(?<![A-Za-z0-9_])(_?)(%s)(_?)(?![A-Za-z0-9_])' % '|'.join(sorted(map(re.escape, new), key=len, reverse=True)))
    count = 0
    for p in paths:
        if p == NAMES:
            out, done = [], set()
            for line in text[p].splitlines(True):
                m = re.match(r'(0x[0-9a-f]+\s+)(\w+)(\s*)(.*)', line)
                if m and m[2] in new and at.get(m[2]) == int(m[1], 16):
                    a = m[2]
                    done.add(a)
                    old = re.sub(r'^#\s*', '', m[4]).strip()
                    line = '%s%-16s # %s: %s; was %s%s\n' % (m[1], new[a], notes[a][0], notes[a][1], a, ' | ' + old if old else '')
                elif m and m[2] in new.values() and any(at.get(a) == int(m[1], 16) and b == m[2] for a, b in new.items()):
                    line = '# (the same address, noted before) ' + line
                out.append(line)
            for a in new:
                if a in at and a not in done:
                    out.append('0x%06x %-16s # %s: %s; was %s\n' % (at[a], new[a], notes[a][0], notes[a][1], a))
            t = ''.join(out)
        else:
            t, n = pattern.subn(lambda m: m[1] + new[m[2]] + m[3], text[p])
            count += n
            if p == LD:                 # one line for a name
                seen, out = set(), []
                for line in t.splitlines(True):
                    key = line.split(' = ')[0] if ' = ' in line else None
                    if not key or key not in seen:
                        out.append(line)
                    seen.add(key)
                t = ''.join(out)
        if t != text[p]:
            with open(p, 'w', encoding='latin-1', newline='') as f:
                f.write(t)
    print('%d names, %d places' % (len(new), count))


if __name__ == '__main__':
    sys.exit(main())
