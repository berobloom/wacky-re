#!/usr/bin/env python3
"""tieforce.py: force the register allocator's conflict order inside the real 9.5b compiler.

usage: tieforce.py PROBE.C FUNC 0xADDR [id:POS[,id:POS...]]   (no moves: baseline)
       tieforce.py PROBE.C FUNC 0xADDR id!SAV[,id!SAV...]      (rewrite a conflict's savings;
                                                                the lever for a savings-ordered tie)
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
ASSIGN = 0x44A5B           # AssignConflicts: EBX = the conflict, in allocation order
GIVEN = 0x444DD            # GiveRegister: EAX = the register handed out, ESI = the conflict
REG = {0x01000003: 'EAX', 0x0200000c: 'EBX', 0x04000030: 'ECX', 0x080000c0: 'EDX',
       0x10000100: 'ESI', 0x20000200: 'EDI', 0x00000003: 'AX', 0x0000000c: 'BX',
       0x00000030: 'CX', 0x000000c0: 'DX', 0: '-'}


class ForceEmu(Wcc95Emu):
    def __init__(self, root, args, moves, drives=None, dump=None, savs=None, linefilter=None):
        Wcc95Emu.__init__(self, root, args, drives=drives)
        self.moves = moves                  # {temp id: position}; empty in list mode
        self.savs = savs or {}              # {temp id: savings}; rewrite a conflict's savings
        self.linefilter = linefilter        # (lo, hi): only rewrite the list whose first node
        # is on a source line in range -- temp ids repeat across functions, so without this a
        # move/savings would hit every function's list that happens to reuse the id
        self.dump = dump                    # (lo, hi) source lines: dump every pre-sort list
        self.log = []
        self.logging = False                # a dumped list is open: log its ASSIGN/GIVEN too
        # a unicorn range hook fires on every instruction (slow); patch the sites with int3
        # instead, like ratrace.py's breakpoints, and restore the byte to single-step it.
        # Only PRESORT (a fall-through call site) is patched: a breakpoint at a call's return
        # address spins the guest (the ret-to-int3 is re-delivered by the park/single-step),
        # so the allocation order comes from the PRESORT list plus a ShellSort simulation
        # (tools/wcc95/shellsort.py), not from tracing the hand-out.
        self.bps = {}
        for a in ([PRESORT] if dump is not None else [PRESORT]):
            self.bps[a] = bytes(self.uc.mem_read(a, 1))
            self.uc.mem_write(a, b'\xcc')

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
        if intno == 3:
            bp = self.r(X.UC_X86_REG_EIP) - 1
            if bp in self.bps:
                # a patched site: act with the registers as-is, restore the byte, park EIP on
                # it and stop; run() single-steps the original instruction and re-arms (a
                # nested emu_start from inside the hook does not work).  NOTE: this only works
                # for fall-through sites like PRESORT -- a breakpoint at a call's return
                # address (GIVEN 0x444DD) spins the guest, the ret-to-int3 is re-delivered.
                self._hit(bp)
                self.uc.mem_write(bp, self.bps[bp])
                self.w(X.UC_X86_REG_EIP, bp)
                uc.emu_stop()
                return
        Wcc95Emu._interrupt(self, uc, intno, _)

    def _hit(self, bp):
        if bp == PRESORT:
            eax = self.r(X.UC_X86_REG_EAX)
            if not eax:
                self.logging = False
            elif self.dump is None:
                self._reorder(eax)
            else:
                self._dump(eax)
        elif bp == ASSIGN and self.logging:
            c = self.r(X.UC_X86_REG_EBX)
            i, s = self._node_id(c)
            self.log.append('ASSIGN c%x s%d id%d sym%x' % (c, self.d32(c + 0x14), i, s))
        elif bp == GIVEN and self.logging:
            c = self.r(X.UC_X86_REG_ESI)
            reg = self.r(X.UC_X86_REG_EAX)
            self.log.append('GIVEN c%x %s' % (c, REG.get(reg, '%08x' % reg)))

    def run(self):
        """like Wcc95Emu.run, but resumes across the int3 parks at the patched sites"""
        t = time.time()
        deadline = t + self.max_seconds
        while True:
            left = deadline - time.time()
            if left <= 0:
                break                      # global deadline, not reset by each park
            try:
                self.uc.emu_start(self.r(X.UC_X86_REG_EIP), 0, timeout=int(left * 1e6))
            except UcError as e:
                if not self.fault:
                    self.fault = 'unicorn: %s at image +%#x' % (e, self.r(X.UC_X86_REG_EIP))
                break
            if self.exit_code is not None or self.fault:
                break
            eip = self.r(X.UC_X86_REG_EIP)
            if eip in self.bps:              # parked by _interrupt
                self.uc.emu_start(eip, 0, count=1)   # the original instruction
                self.uc.mem_write(eip, b'\xcc')      # re-arm for the next call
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

    def _dump(self, head):
        try:
            nodes = self._walk(head)
        except Exception:
            self.logging = False
            return
        try:
            ln = self._line(nodes[0])
        except Exception:
            ln = -1
        if not (self.dump[0] <= ln <= self.dump[1]):
            self.logging = False
            return
        self.logging = True
        self.log.append('PRESORT list line %d n %d' % (ln, len(nodes)))
        self.log.extend('    c%x s%d id%d sym%x' % (c, self.d32(c + 0x14), *self._node_id(c))
                        for c in nodes)

    def _reorder(self, head):
        try:
            nodes = self._walk(head)
            ids = [self._node_id(c)[0] for c in nodes]
        except Exception:
            return
        if not ((set(self.moves) | set(self.savs)) & set(ids)):
            return
        if self.linefilter is not None:
            try:
                ln = self._line(nodes[0])
            except Exception:
                return
            if not (self.linefilter[0] <= ln <= self.linefilter[1]):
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
        for i, sav in self.savs.items():      # id!SAV: rewrite the conflict's savings (+0x14),
            if i in ids:                      # the lever for a savings-ordered tie (position
                self.uc.mem_write(lst[ids.index(i)] + 0x14,  # moves cannot reorder unequal
                                  struct.pack('<I', sav))    # savings, only equal-savings ties)
        # rewrite the chain and point EAX (the call's list argument) at the new head
        for a, b in zip(lst, lst[1:] + [0]):
            self.uc.mem_write(a, struct.pack('<I', b))
        self.w(X.UC_X86_REG_EAX, lst[0])
        self.log[-1] += ' -> %s' % ids


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    probe, func, addr = argv[0], argv[1], argv[2]
    moves, savs, dump, linefilter = {}, {}, None, None
    rest = argv[3:]
    if rest and rest[0].startswith('list'):
        dump = (0, 1 << 30)
        if ':' in rest[0]:
            lo, hi = rest[0][5:].split('-')
            dump = (int(lo), int(hi))
    elif rest and (':' in rest[0] or '!' in rest[0]):
        moves, savs = {}, {}
        for x in rest[0].split(','):
            if '!' in x:
                i, s = x.split('!')
                savs[int(i)] = int(s)
            else:
                i, p = x.split(':')
                moves[int(i)] = int(p)
        # pos -1 = remove the conflict from the list instead of moving it; id!SAV rewrites
        # the conflict's savings (the lever flipsim says a savings-ordered tie needs).
        # A trailing LO-HI restricts the rewrite to the list whose first node is on a source
        # line in that range (whole-file probes reuse temp ids across functions).
        if len(rest) > 1 and '-' in rest[1]:
            lo, hi = rest[1].split('-')
            linefilter = (int(lo), int(hi))
    root = os.path.dirname(os.path.abspath(probe))
    name = os.path.basename(probe)
    for f in (name[:-2] + '.obj', name[:-2] + '.OBJ', 'WCC.OUT'):
        p = os.path.join(root, f)
        if os.path.exists(p):
            os.remove(p)
    emu = ForceEmu(root, [name, '-s', '-3r', '-oneatx', '-d1'], moves,
                   drives={'C': os.path.join(ROOT, '.work/toolchains/inst/WC95B')}, dump=dump,
                   savs=savs, linefilter=linefilter)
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
    spec = ','.join(['%d:%d' % x for x in moves.items()] + ['%d!%d' % x for x in savs.items()])
    print('%s%s' % ('moves %s: ' % (spec or 'none (baseline)'),
                    out[-1] if out else 'fndiff: ' + r.stderr.strip()))


if __name__ == '__main__':
    main(sys.argv[1:])