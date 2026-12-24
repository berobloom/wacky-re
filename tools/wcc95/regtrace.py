#!/usr/bin/env python3
"""regtrace.py: why does each value of one function get its register, or none? (WCC386 9.5b in wcc95emu, no DOSBox, ~4 s)

usage: regtrace.py FILE.C FUNC                      every conflict of the variables' pass and the constants' passes, in order
       regtrace.py FILE.C FUNC --lines LO-HI        the intermediate code of these lines (counted from FUNC's first line), then
                                                    only the conflicts of the temps in it
       regtrace.py FILE.C FUNC --const 3,1c         only these constants (hex), with the reason per register
       regtrace.py FILE.C FUNC --force 42!34500     rewrite the savings of temp 42 in the variables' pass; the object is left
                                                    next to the work copy: score it to see whether the order is the cause
Cut FILE.C down to the function and the helpers it inlines first: a whole ww.c takes a minute.

A line: #order sSAVINGS idTEMP what Lline register  with[registers in use somewhere in the value's range]
        worth W (0: saving the register costs more, WorthProlog 0x463f1)  REG:x in use, REG:greedy, REG:score.
Values with more savings go first; equal savings: the Shell sort's order (flipsim.py, shellsort.py). A constant is tried
twice; in the second pass one that is loaded in front of a loop takes any register that is free in the whole loop.
Sites are findings/compiler.md's ("The register trace of cars_menu").
"""
import argparse
import os
import re
import struct
import sys

from unicorn import UC_HOOK_CODE

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'wcc95'), os.path.join(ROOT, 'tools', 'wc')]
import tieforce as T            # noqa: E402
from grind import csrc          # noqa: E402

BITS = [('EAX', 3), ('EBX', 0xc), ('ECX', 0x30), ('EDX', 0xc0), ('ESI', 0x100), ('EDI', 0x200), ('EBP', 0x400)]
HEAP = range(0x710000, 0x1E00000)
OP_BLOCK = 0x4B


def regs(v):
    return ' '.join(n for n, m in BITS if v & m) or '-'


class Trace(T.ForceEmu):
    """events: dicts in allocation order; ir: {block: [(line, op, result, operands)]} of the first big list"""

    def __init__(self, root, name, first, last, force):
        T.ForceEmu.__init__(self, root, [name, '-s', '-3r', '-oneatx', '-d1'], {},
                            drives={'C': os.path.join(ROOT, '.work/toolchains/inst/WC95B')}, dump=(0, 1 << 30))
        self.first, self.last, self.force = first, last, force
        self.events, self.ir, self.npass, self.on = [], [], 0, False
        self.big = None
        for site, f in ((T.ASSIGN, self._assign), (T.GIVEN, self._given), (0x44176, self._cand), (0x441A3, self._greedy),
                        (0x441BB, self._score), (0x44239, self._worth)):
            self.uc.hook_add(UC_HOOK_CODE, f, begin=site, end=site)

    # --- the compiler's records
    def line(self, c):
        try:
            return self._line(c) - self.first + 1
        except Exception:
            return None

    def name(self, n):
        r = bytes(self.uc.mem_read(n, 0x34))
        d = lambda o: struct.unpack('<I', r[o:o + 4])[0]
        if r[4] == 0:
            return '#%x' % d(0x10)
        if r[4] == 1:
            return 'm%x+%x' % (d(0x14), d(0x10))
        if r[4] == 2:
            return 'K%d(%s)' % (d(0x24), self.const(n)) if r[0x2D] & 1 else 't%d' % d(0x24)
        if r[4] == 3:
            return regs(d(0x10))
        return '[%s]' % (self.name(d(0x14)) if d(0x14) in HEAP else '?')

    def const(self, n):
        try:
            return '%x' % self.d32(self.d32(n + 0x14) + 0x10)
        except Exception:
            return '?'

    def _dump(self, head):
        nodes = self._walk(head)
        self.npass += 1
        lines = [self.line(c) for c in nodes]
        inside = [x for x in lines if x is not None and 1 <= x <= self.last - self.first + 1]
        self.on = bool(inside)
        if not self.on:
            return
        if self.big is None:
            self.big = self.npass
            self._code(nodes)
            for c in nodes:
                i = self.d32(self.d32(c + 8) + 0x24)
                if i in self.force:
                    sys.stderr.write('forced t%d: %d -> %d\n' % (i, self.d32(c + 0x14), self.force[i]))
                    self.uc.mem_write(c + 0x14, struct.pack('<I', self.force[i]))

    def _code(self, nodes):
        seen = set()
        for c in nodes:
            b = self.d32(c + 0xC)
            while b in HEAP and b not in seen:
                seen.add(b)
                i, out = self.d32(b + 4), []
                while i in HEAP and len(out) < 1000:
                    raw = bytes(self.uc.mem_read(i, 0x60))
                    if raw[0x22] == OP_BLOCK:
                        break
                    w = struct.unpack('<24I', raw)
                    out.append((struct.unpack('<H', raw[0x20:0x22])[0] - self.first + 1, raw[0x22],
                                self.name(w[12]) if w[12] in HEAP else '-',
                                [self.name(w[j]) for j in (17, 18, 19) if w[j] in HEAP]))
                    i = w[1]
                self.ir.append(out)
                b = self.d32(b + 0x28)

    # --- the allocator's sites
    def _assign(self, uc, *_):
        if self.on:
            c = self.r(T.X.UC_X86_REG_EBX)
            n = self.d32(c + 8)
            k = bool(bytes(uc.mem_read(n + 0x2D, 1))[0] & 1)
            self.events.append(dict(npass=self.npass, c=c, s=self.d32(c + 0x14), id=self.d32(n + 0x24), sym=self.d32(n + 0x14),
                                    const=self.const(n) if k else None, line=self.line(c), reg='mem', used=0, worth=None, cand=[]))

    def _given(self, uc, *_):
        c = self.r(T.X.UC_X86_REG_ESI)
        for e in reversed(self.events):
            if e['c'] == c:
                g = self.r(T.X.UC_X86_REG_EAX)
                e['reg'] = T.REG.get(g, '%08x' % g)
                break

    def _cand(self, uc, *_):
        if self.on and self.events:
            e = self.events[-1]
            e['used'] = self.d32(self.r(T.X.UC_X86_REG_EDI) + 0x20)
            e['cand'].append([self.r(T.X.UC_X86_REG_ESI), 'x'])

    def _greedy(self, uc, *_):
        if self.on and self.events and self.r(T.X.UC_X86_REG_EAX) & 255:
            self.events[-1]['cand'][-1][1] = 'greedy'

    def _score(self, uc, *_):
        if self.on and self.events:
            v = self.r(T.X.UC_X86_REG_EAX)
            self.events[-1]['cand'][-1][1] = v - (1 << 32) if v >> 31 else v

    def _worth(self, uc, *_):
        if self.on and self.events:
            self.events[-1]['worth'] = self.r(T.X.UC_X86_REG_EAX) & 255


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file')
    ap.add_argument('func')
    ap.add_argument('--lines')
    ap.add_argument('--const')
    ap.add_argument('--force', default='')
    ap.add_argument('--work', default=os.path.join(ROOT, '.work/regtrace'), help='work directory (REGTRACE.C and its object)')
    a = ap.parse_args()
    text = open(a.file, encoding='latin-1').read()
    s, e = csrc.func_span(text, a.func)
    first, last = text[:s].count('\n') + 1, text[:e].count('\n') + 1
    os.makedirs(a.work, exist_ok=True)
    with open(os.path.join(a.work, 'REGTRACE.C'), 'w', encoding='latin-1', newline='') as f:
        f.write(text)
    force = {int(i): int(v) for i, v in (x.split('!') for x in a.force.split(',') if x)}
    t = Trace(a.work, 'REGTRACE.C', first, last, force)
    t.run()
    want = None
    if a.lines:
        lo, hi = map(int, a.lines.split('-'))
        want = set()
        for block in t.ir:
            if any(lo <= x[0] <= hi for x in block):
                print('--- block')
                for ln, op, res, ops in block:
                    print('L%-5s op%02x %-14s <- %s' % (ln if ln > 0 else '', op, res, ' , '.join(ops)))
                    want |= {int(x) for x in re.findall(r'\bt(\d+)', res + ' ' + ' '.join(ops))}
    vals = set(a.const.split(',')) if a.const else None
    order, last_pass = 0, None
    for v in t.events:
        if v['npass'] != last_pass:
            last_pass, order = v['npass'], 0
            print('== pass %d%s' % (last_pass, ' (variables)' if last_pass == t.big else ''))
        order += 1
        if want is not None and (v['id'] not in want or v['npass'] != t.big) or vals and v['const'] not in vals:
            continue
        what = 'K' + v['const'] if v['const'] else 'sym%x' % v['sym'] if v['sym'] else '.'
        print('#%-4d s%-7d t%-4d %-10s L%-5s %-8s with[%s]%s %s' % (
            order, v['s'], v['id'], what, v['line'], v['reg'], regs(v['used']),
            '' if v['worth'] is None else ' worth %d' % v['worth'],
            ' '.join('%s:%s' % (regs(r), x) for r, x in v['cand'])))


if __name__ == '__main__':
    main()
