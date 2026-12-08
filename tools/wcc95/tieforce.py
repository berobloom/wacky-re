#!/usr/bin/env python3
"""tieforce.py: force the register allocator's conflict order inside the real 9.5b compiler.

usage: tieforce.py PROBE.C FUNC 0xADDR [id:POS[,id:POS...]]   (no moves: baseline)
       tieforce.py PROBE.C FUNC 0xADDR list[LO-HI]             (dump pre-sort lists, no rewrite;
                                                                LO-HI filters by source line)

Compiles PROBE.C with wcc95emu (same flags as vtrace: -s -3r -oneatx -d1), then scores the result
with tools/wc/fndiff.py.  At SortConflicts' SortList call (image 0x44ac3, the pre-sort conflict
list head in EAX -- the same site ratrace.py breaks at), each id:POS move pulls the conflict of
temp id `id` out of the list and re-inserts it at index POS (positions flipsim.py reports, e.g.
`2:0` puts n's conflict first, which flipsim says makes id2 allocate before id3).  The compiler
sorts whatever list it is handed, so the sort itself stays the compiler's.

This answers causality: if the forced compile flips pcx_load's ESI/EDI pairing to the game's,
the coin flip really is this order, and the search is for C that reaches that list (flipsim
positions); if not, the pairing has another cause.  See findings/compiler.md "iter 105".
"""
import os
import struct
import sys
import time

from unicorn import UcError
from unicorn import x86_const as X

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'wcc95'))
from wcc95emu import Wcc95Emu  # noqa: E402

PRESORT = 0x44AC3          # SortConflicts' `call SortList` (verified: e8 -> 0x3D387, then
                           # mov [0x6FEE4],eax); EAX = the pre-sort conflict list head.  The
                           # findings' addresses are linear in this layout (file = addr + 0x2B724),
                           # so no BASE here -- entry 0x5F5F0 = BASE + ENTRY_OFF confirms it.
HEAP_LO, HEAP_HI = 0x710000, 0x1E00000


class ForceEmu(Wcc95Emu):
    def __init__(self, root, args, moves, drives=None, dump=None):
        Wcc95Emu.__init__(self, root, args, drives=drives)
        self.moves = moves                  # {temp id: position}; empty in list mode
        self.dump = dump                    # (lo, hi) source lines: dump every pre-sort list
        self.log = []
        # a unicorn range hook fires on every instruction (slow); patch the call site with
        # int3 instead, like ratrace.py's breakpoint, and restore the byte to single-step it
        self.bp = PRESORT
        self.bp_orig = bytes(self.uc.mem_read(self.bp, 1))
        self.uc.mem_write(self.bp, b'\xcc')

    def _node_id(self, node):
        name = struct.unpack('<I', self.uc.mem_read(node + 8, 4))[0]
        return struct.unpack('<I', self.uc.mem_read(name + 0x24, 4))[0], \
            struct.unpack('<I', self.uc.mem_read(name + 0x14, 4))[0]

    def _walk(self, head):
        out, c, n = [], head, 0
        while c and HEAP_LO < c < HEAP_HI and n < 400:
            out.append(c)
            c = struct.unpack('<I', self.uc.mem_read(c, 4))[0]
            n += 1
        return out

    def _interrupt(self, uc, intno, _):
        if intno == 3 and self.r(X.UC_X86_REG_EIP) == self.bp + 1:
            # the patched call site: reorder with EAX as-is, restore the byte, park EIP on it
            # and stop; run() single-steps the original instruction and re-arms (a nested
            # emu_start from inside the hook does not work)
            eax = self.r(X.UC_X86_REG_EAX)
            if eax:
                self._reorder(eax)
            self.uc.mem_write(self.bp, self.bp_orig)
            self.w(X.UC_X86_REG_EIP, self.bp)
            uc.emu_stop()
            return
        Wcc95Emu._interrupt(self, uc, intno, _)

    def run(self):
        """like Wcc95Emu.run, but resumes across the int3 parks at the presort site"""
        t = time.time()
        while True:
            try:
                self.uc.emu_start(self.r(X.UC_X86_REG_EIP), 0,
                                  timeout=int(self.max_seconds * 1e6))
            except UcError as e:
                if not self.fault:
                    self.fault = 'unicorn: %s at image +%#x' % (e, self.r(X.UC_X86_REG_EIP))
                break
            if self.exit_code is not None or self.fault:
                break
            if self.r(X.UC_X86_REG_EIP) == self.bp:      # parked by _interrupt
                self.uc.emu_start(self.bp, 0, count=1)   # the original call instruction
                self.uc.mem_write(self.bp, b'\xcc')      # re-arm for the next call
                continue
            break
        self.seconds = time.time() - t
        for f in self.files.values():
            f.close()
        self.files.clear()
        if self.fault:
            raise SystemExit('wcc95emu: ' + self.fault)
        if self.exit_code is None:
            raise SystemExit('wcc95emu: did not exit (timeout?) at image +%#x' % (
                self.r(X.UC_X86_REG_EIP),))
        return self.exit_code

    def _line(self, node):
        # ratrace's line(): conflict +0xc -> block, block +4 -> instruction, +0x20 -> line (-d1)
        blk = self.d32(self.d32(node + 0xc) + 4)
        return struct.unpack('<H', self.uc.mem_read(blk + 0x20, 2))[0]

    def _reorder(self, head):
        try:
            nodes = self._walk(head)
            ids = [self._node_id(c)[0] for c in nodes]
        except Exception:
            return
        if self.dump:
            try:
                ln = self._line(nodes[0])
            except Exception:
                ln = -1
            if self.dump[0] <= ln <= self.dump[1]:
                pairs = [self._node_id(c) for c in nodes]
                self.log.append('PRESORT line %d n %d' % (ln, len(nodes)))
                self.log.extend('    c%x s%d id%d sym%x' % (c, self.d32(c + 0x14), i, s)
                                for c, (i, s) in zip(nodes, pairs))
            return
        hit = {i for i in self.moves} & set(ids)
        if not hit:
            return
        self.log.append('PRESORT ids %s (sym %s)' % (ids, [self._node_id(c)[1] for c in nodes]))
        lst = list(nodes)
        for i, pos in self.moves.items():
            if i not in ids:
                continue
            node = lst[ids.index(i)]
            lst.remove(node)
            if pos >= 0:
                lst.insert(min(pos, len(lst)), node)
            ids = [self._node_id(c)[0] for c in lst]
        # rewrite the chain and point EAX (the call's list argument) at the new head
        for a, b in zip(lst, lst[1:] + [0]):
            self.uc.mem_write(a, struct.pack('<I', b))
        self.w(X.UC_X86_REG_EAX, lst[0])
        self.log[-1] += ' -> %s' % ids


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    probe, func, addr = argv[0], argv[1], argv[2]
    moves, dump = {}, None
    rest = argv[3:]
    if rest and rest[0].startswith('list'):
        dump = (0, 1 << 30)
        if ':' in rest[0]:
            lo, hi = rest[0][5:].split('-')
            dump = (int(lo), int(hi))
    elif rest and ':' in rest[0]:
        moves = dict((int(p), int(q)) for p, q in (x.split(':') for x in rest[0].split(',')))
        # pos -1 = remove the conflict from the list instead of moving it
    root = os.path.dirname(os.path.abspath(probe))
    name = os.path.basename(probe)
    for f in (name[:-2] + '.obj', name[:-2] + '.OBJ', 'WCC.OUT'):
        p = os.path.join(root, f)
        if os.path.exists(p):
            os.remove(p)
    emu = ForceEmu(root, [name, '-s', '-3r', '-oneatx', '-d1'], moves,
                   drives={'C': os.path.join(ROOT, '.work/toolchains/inst/WC95B')}, dump=dump)
    code = emu.run()
    for l in emu.log:
        sys.stderr.write('tieforce: %s\n' % l)
    if dump is not None:
        return
    obj = os.path.join(root, name[:-2] + '.obj')
    if os.path.exists(obj):
        os.rename(obj, os.path.join(root, name[:-2] + '.OBJ'))
    import subprocess
    r = subprocess.run([os.path.join(ROOT, '.work/venv/bin/python'), 'tools/wc/fndiff.py',
                        'ww', os.path.join(root, name[:-2] + '.OBJ'), func, addr],
                       cwd=ROOT, capture_output=True, text=True)
    out = r.stdout.strip().splitlines()
    print('%s%s' % ('moves %s: ' % (moves or 'none (baseline)'), out[-1] if out else 'fndiff: ' + r.stderr.strip()))


if __name__ == '__main__':
    main(sys.argv[1:])