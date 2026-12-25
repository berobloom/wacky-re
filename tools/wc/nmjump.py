#!/usr/bin/env python3
"""nmjump.py: do the jumps and calls of a near miss go where the game's go?

usage: nmjump.py [NAME...]      (no name: every function of src/nearmiss.txt with a count above 0)

A count with masked jump targets does not see a branch to the wrong place (cars_menu 2026-12-24: a net game skips two
checks, ours did them; 73 behaviour runs did not see it either). The listings of src/ww.c's function and the game's are
aligned; a jump is reported when the instruction it goes to is not the partner of the one the game's jump goes to.
Next to a difference in the listing a report can be harmless (the partner is one instruction off): read the site.
"""
import difflib
import os
import re
import sys

import capstone

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
os.chdir(ROOT)
sys.path.insert(0, 'tools/wc')
sys.path.insert(0, 'tools')
import ww  # noqa: E402
import vfast                    # noqa: E402

names = sys.argv[1:]
addr = {}
for l in open('analysis/ww_names.txt'):
    p = l.split()
    if len(p) > 1 and p[0].startswith('0x'):
        addr[p[1]] = int(p[0], 16)
if not names:
    names = [q[1] for q in re.findall(r'(?m)^([1-9]\d*)\s+0x[0-9a-f]+ (\w+)', open('src/nearmiss.txt').read())]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
game = open('.work/le/ww.obj1.bin', 'rb').read()
obj = vfast.compiled(ww.text())
if isinstance(obj, str):
    sys.exit(obj[-600:])


def listing(code, at):
    out = []
    for i in md.disasm(code, at):
        jump = i.mnemonic[0] == 'j' and i.op_str.startswith('0x')
        text = i.mnemonic if jump or i.mnemonic == 'call' else re.sub(
            r'0x[0-9a-f]{5,}', '@', re.sub(r'\[esp[^]]*\]', '[S]', i.mnemonic + ' ' + i.op_str))
        out.append((i.address, text, int(i.op_str, 16) if jump else None))
    return out


for n in names:
    at = addr[n]
    ours = listing(bytes(vfast.body(obj, n)), at)
    theirs = listing(game[at - 0x10000:vfast.function_end(n, at) - 0x10000], at)
    pair, jumps = {}, []
    sm = difflib.SequenceMatcher(None, [x[1] for x in ours], [x[1] for x in theirs], autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal' or i2 - i1 == j2 - j1:
            for a, b in zip(ours[i1:i2], theirs[j1:j2]):
                pair[a[0]] = b[0]
                if tag == 'equal' and a[2] is not None:
                    jumps.append((a, b))
    bad = [(a, b) for a, b in jumps if pair.get(a[2]) != b[2]]
    print('%-18s %d jumps paired, %d go elsewhere' % (n, len(jumps), len(bad)))
    for a, b in bad[:30]:
        p = pair.get(a[2])
        print('   0x%x %-4s game to 0x%x, ours to %s' % (b[0], b[1], b[2], 'the partner of 0x%x' % p if p else 'an instruction without partner'))
