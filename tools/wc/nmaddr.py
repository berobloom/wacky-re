#!/usr/bin/env python3
"""nmaddr.py [NAME...]: wrong data addresses in the near misses.

The masked row counts hide every address, so a store to the wrong struct field (`ents[i].y` for
`ents[i].frame`) counts as equal. The hybrid build (tools/link/build.sh, then leparse.py
.work/link/WWNEW.EXE .work/le/wwnew) keeps the game's data at the game's addresses: here both
functions are disassembled from the two images, aligned with the addresses masked, and the data
operands of the instructions paired that way are compared. Without NAME: every open line of
src/nearmiss.txt. Exit 1 when a pair differs. A pair in a badly aligned stretch can be a false
alarm, so read the listing before calling it a bug; a clean run does not cover unpaired rows.
"""
import difflib
import os
import re
import sys

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import difffn  # noqa: E402
import vfast  # noqa: E402

ROOT = difffn.ROOT
DATA = 0x60000
LITERALS = 0x90000            # our own string literals start behind this, the game's data ends before it
HEX = re.compile(r'0x[0-9a-f]+')


def listing(image, start, end, base=0x10000):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    out = []
    for i in md.disasm(image[start - base:end - base], start):
        text = i.mnemonic + ' ' + i.op_str
        if i.mnemonic[0] == 'j' or i.mnemonic == 'call':
            text = i.mnemonic
        data = [int(h, 16) for h in HEX.findall(text) if DATA <= int(h, 16) < 0x100000]
        key = HEX.sub(lambda m: '@' if DATA <= int(m[0], 16) < 0x100000 else m[0], text)
        key = re.sub(r'\[esp( \+ e\w\w)?( \+ (0x[0-9a-f]+|\d+))?\]', r'[S\1]', key)
        out.append((i.address, key, data, text))
    return out


def literal(name, address):
    """the C string at an address of one image, None outside it"""
    base = difffn.json_base(name)[1]
    data = open(os.path.join(ROOT, '.work', 'le', name + '.obj2.bin'), 'rb').read()
    if not base <= address < base + len(data):
        return None
    return data[address - base:].split(b'\0')[0]


def same(game, ours):
    """equal addresses, or string literals (ours are linked behind the game's data) of equal text"""
    if len(game) != len(ours):
        return False
    for g, o in zip(game, ours):
        if g != o and (o < LITERALS or literal('ww', g) is None or literal('ww', g) != literal('wwnew', o)):
            return False
    return True


def compare(game, ours):
    """[(game row, our row)]: paired instructions whose data addresses differ"""
    match = difflib.SequenceMatcher(None, [r[1] for r in game], [r[1] for r in ours], False)
    return [(game[a + k], ours[b + k]) for a, b, n in match.get_matching_blocks() for k in range(n)
            if not same(game[a + k][2], ours[b + k][2])]


def new_addr(name, base, cls, pubs):
    for cand in (name + '_', name, '_' + name):
        if cand in pubs and cls[pubs[cand][0]] == 'CODE':
            return base + pubs[cand][1]
    return None


def main():
    addrs = {}
    for line in open(os.path.join(ROOT, 'analysis', 'ww_names.txt')):
        f = line.split()
        if len(f) > 1 and f[0].startswith('0x'):
            addrs[f[1]] = int(f[0], 16)
    names = sys.argv[1:]
    if not names:
        for line in open(os.path.join(ROOT, 'src', 'nearmiss.txt')):
            f = line.split()
            if len(f) > 2 and f[0].isdigit() and int(f[0]) and f[1].startswith('0x'):
                names.append(f[2])
    images = [open(os.path.join(ROOT, '.work', 'le', n + '.obj1.bin'), 'rb').read() for n in ('ww', 'wwnew')]
    link = os.path.join(ROOT, '.work', 'link')
    cls, pubs, _ = difffn.map_publics(os.path.join(link, 'WWNEW.MAP'), os.path.join(link, 'WW.LNK'))
    base = difffn.json_base('wwnew')[0]
    bad = 0
    for name in names:
        start, new = addrs[name], new_addr(name, base, cls, pubs)
        size = vfast.function_end(name, start) - start
        rows = compare(listing(images[0], start, start + size), listing(images[1], new, new + size + 0x100, base))
        print('%-16s %d differing addresses' % (name, len(rows)))
        for g, o in rows[:40]:
            print('    game 0x%x %-46s ours 0x%x %s' % (g[0], g[3], o[0], o[3]))
        bad += len(rows)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
