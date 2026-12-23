#!/usr/bin/env python3
"""wcc95slots.py: trace Watcom 9.5b WCC386's stack-slot assignment inside wcc95emu (no DOSBox).

usage: wcc95slots.py FILE.C OUT.txt [--no-check]

The wcc95emu port of redcat's wccslots.py (there: wcc386 10.5 under unicorn, with --regs for the
ConfBefore register sort) and of slottrace.py (the same trace under DOSBox-X/GDB, which needed the
live harness). Output is slottrace's log format byte for byte, so tools/wcc95/slotsim.py consumes
either trace unchanged. Sites are findings/compiler.md "Stack slots" addresses, in the tieforce.py
convention (linear in the wcc95emu layout):

  0x3e674 AssignOtherLocals' SortList call: PRE (eax); PASS n starts here
  0x3e679 after the sort: POST (eax); 0x3e712 after the AllocNewLocal loop: LOC from [0x6ff56], END n
  0x3e7f3 AllocNewLocal(eax): ALLOC; 0x4580a SetTempLocation(eax,edx): SETLOC
  0x2dfa4/0x2dfa9 RoughSortTemps (0x2dec2): ROUGHSORT + RPRE/RPOST; 0x46220/0x46225 the id sort: IDSORT
  0x44ac3 SortConflicts' SortList call (--regs here is tieforce.py's list mode): RASORT conflict count
  0x457aa/0x457ce AssignPushLocals: PUSHLOC / PUSHSTOP

Name record (+0 next, +8 size, +0x10 v.offset, +0x14 FE symbol, +0x18 usage, +0x20 t.location,
+0x24 t.v.id, +0x28 blk_id word, +0x2c temp_flags): same fields slottrace prints. Symbol handles are
not resolved to names (redcat calls the compiler's symbol routine; 9.5b's is not identified yet --
sym%08x plus id is what slotsim and the findings work from).

The tool checks that the probed compile wrote the same OBJ as a plain wcc95emu compile (say so if not).
"""
import os
import shutil
import struct
import sys
import tempfile

from unicorn import UC_HOOK_CODE
from unicorn import x86_const as X

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'wcc95'))
from wcc95emu import Wcc95Emu  # noqa: E402

WC = os.path.join(ROOT, '.work/toolchains/inst/WC95B')
HEAP_LO, HEAP_HI = 0x710000, 0x1E00000
SITES = {0x3E674: 'pre', 0x3E679: 'post', 0x3E712: 'loc', 0x3E7F3: 'alloc', 0x4580A: 'setloc',
         0x2DFA4: 'rough', 0x2DFA9: 'rpost', 0x46220: 'id', 0x46225: 'rpost',
         0x44AC3: 'rasort', 0x457AA: 'pushloc', 0x457CE: 'pushstop'}
OPTS = ['-s', '-3r', '-oneatx', '-d1']


class SlotEmu(Wcc95Emu):
    def __init__(self, root, args, out):
        Wcc95Emu.__init__(self, root, args, drives={'C': WC})
        self.out, self.npass = out, 0
        for a in SITES:
            self.uc.hook_add(UC_HOOK_CODE, self._hit, begin=a, end=a)

    def one(self, nm):
        b = bytes(self.uc.mem_read(nm, 0x30))
        u = lambda o: struct.unpack_from('<I', b, o)[0]
        c = u(0xc)
        sv = ''
        if c and HEAP_LO < c < HEAP_HI:
            sv = ' s%d' % self.d32(c + 0x14)
        loc = u(0x20)
        return ('n%x sz%d us%02x fl%02x%02x id%d sym%x off%d blk%d loc%d%s' % (
            nm, u(8), b[0x18], b[0x2d], b[0x2c], u(0x24), u(0x14),
            struct.unpack_from('<i', b, 0x10)[0], struct.unpack_from('<h', b, 0x28)[0],
            loc - (1 << 32) if loc >= 1 << 31 else loc, sv))

    def walk(self, h, tag):
        k = 0
        while h and HEAP_LO < h < HEAP_HI and k < 4000:
            self.out.write('  %s %s\n' % (tag, self.one(h)))
            h = self.d32(h)
            k += 1
        if k == 4000:
            print('wcc95slots: list %s cut off at %d entries, the simulation will be wrong' % (tag, k), file=sys.stderr)

    def _hit(self, uc, addr, size, _):
        try:
            self._site(SITES[addr], addr)
        except Exception:
            pass            # a half-built list mid-compile: next hit is a fresh one

    def _site(self, kind, addr):
        r = lambda n: self.r(getattr(X, 'UC_X86_REG_' + n.upper()))
        w = self.out.write
        if kind == 'pre':
            self.npass += 1
            w('PASS %d\n' % self.npass)
            self.walk(r('eax'), 'PRE ')
        elif kind == 'post':
            self.walk(r('eax'), 'POST')
        elif kind == 'loc':
            self.walk(self.d32(0x6FF56), 'LOC ')
            w('END %d\n' % self.npass)
        elif kind == 'alloc':
            w('  ALLOC %s from %x\n' % (self.one(r('eax')), self.d32(r('esp'))))
        elif kind == 'setloc':
            w('  SETLOC %s size %d from %x\n' % (self.one(r('eax')), r('edx'), self.d32(r('esp'))))
        elif kind in ('rough', 'id'):
            w('  %s\n' % ('ROUGHSORT' if kind == 'rough' else 'IDSORT'))
            self.walk(r('eax'), 'RPRE')
        elif kind == 'rpost':
            self.walk(r('eax'), 'RPOST')
        elif kind == 'rasort':
            c, k = r('eax'), 0
            while c and HEAP_LO < c < HEAP_HI and k < 400:
                c = self.d32(c)
                k += 1
            w('  RASORT %d conflicts\n' % k)
        elif kind == 'pushloc':
            blk = r('ebx')
            line = struct.unpack('<H', self.uc.mem_read(blk + 0x20, 2))[0] if blk else 0
            loc = r('eax')
            w('  PUSHLOC %s at %d line %d\n' % (self.one(r('edx')),
                                                loc - (1 << 32) if loc >= 1 << 31 else loc, line))
        elif kind == 'pushstop':
            blk = r('ebx')
            w('  PUSHSTOP ins %x op %02x line %d\n' % (
                blk, self.uc.mem_read(blk + 0x22, 1)[0] if blk else 0,
                struct.unpack('<H', self.uc.mem_read(blk + 0x20, 2))[0] if blk else 0))
        self.out.flush()


def objof(work, name):
    base = name.rsplit('.', 1)[0]
    for ext in ('.OBJ', '.obj'):
        p = os.path.join(work, base + ext)
        if os.path.exists(p):
            return open(p, 'rb').read()
    raise SystemExit('wcc95slots: no OBJ in %s' % work)


def compile_plain(work, name):
    e = Wcc95Emu(work, [name] + OPTS, drives={'C': WC})
    e.run()
    return objof(work, name)


def main():
    src, outp = sys.argv[1], sys.argv[2]
    check = '--no-check' not in sys.argv[3:]
    work = tempfile.mkdtemp(prefix='wcc95slots.')
    name = os.path.basename(src).upper()
    shutil.copyfile(src, os.path.join(work, name))
    with open(outp, 'w') as out:
        emu = SlotEmu(work, [name] + OPTS, out)
        code = emu.run()
    if code:
        print('wcc95slots: compile failed (%d); log in %s' % (code, outp))
        return 1
    if check:
        probed = objof(work, name)
        if compile_plain(work, name) != probed:
            print('WARNING: the probed compile wrote a different object than a plain one')
    print('passes %d -> %s (work %s)' % (emu.npass, outp, work))
    return 0


if __name__ == '__main__':
    sys.exit(main())
