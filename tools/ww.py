#!/usr/bin/env python3
"""ww.py: the game's C (src/game) as the one file that the game was compiled from.

usage: tools/ww.py [OUT]        writes it to OUT, or to standard output

WW.EXE's C is one module: the compiler (-oe) puts functions of one subject into those of another, and the order of
the functions is the order in the program. src/game/files.txt has the files in that order. An `#include "x.h"` of
one of our own headers is replaced by the header, the first time; the compiler never sees more than one file.

As a module: ww.text() is the whole, ww.joined() the path of a file with it (.work/ww.c), ww.lines() has (file, line
number, text) of each line."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, 'src', 'game')


def files():
    with open(os.path.join(GAME, 'files.txt')) as f:
        return [x.split('#')[0].strip() for x in f if x.split('#')[0].strip()]


def lines():
    out, seen = [], set()

    def add(name):
        with open(os.path.join(GAME, name), encoding='latin-1', newline='') as f:
            for n, line in enumerate(f, 1):
                m = re.match(r'#include "(\w+\.h)"', line)
                if not m:
                    out.append((name, n, line))
                elif m[1] not in seen:
                    seen.add(m[1])
                    add(m[1])
    for name in files():
        add(name)
    return out


def text():
    return ''.join(line for _, _, line in lines())


def joined():
    path = os.path.join(ROOT, '.work', 'ww.c')
    now = text().encode('latin-1')
    if not os.path.exists(path) or open(path, 'rb').read() != now:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path + '.%d' % os.getpid(), 'wb') as f:
            f.write(now)
        os.replace(path + '.%d' % os.getpid(), path)
    return path


if __name__ == '__main__':
    if len(sys.argv) > 2 or sys.argv[1:] in (['-h'], ['--help']):
        sys.exit(__doc__)
    if sys.argv[1:]:
        with open(sys.argv[1], 'w', encoding='latin-1', newline='') as f:
            f.write(text())
    else:
        sys.stdout.reconfigure(encoding='latin-1', newline='')
        sys.stdout.write(text())
