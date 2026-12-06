#!/usr/bin/env python3
"""wcc95emu.py: run Watcom 9.5b's WCC386 (BIN/WCC386.EXE) in unicorn, no DOSBox/Wine.

The 9.5b compiler is an MZ stub (Phar Lap/DOS-4G-era extender) + a Phar Lap P3 flat
image (findings/compiler.md "The binary"): no relocations, entry = the `jmp` before
the "WATCOM C 386 Run-Time system" banner (image offset 0x5E5F0). Under DOSBox-X the
image loads at linear 0x9A1000; here we choose the base. The extender passes nothing
in registers at entry (CONFIRMED via GDB: all zero, cs=0x0C ss=0x14); the runtime
finds everything through int 21h, which in protected mode goes through the extender's
IDT handler -- here we answer int 21h ourselves (UC_HOOK_INTR), with the functions
the runtime's stub sites use (tools capture: .work/wcc/sites_classified.txt):
30 4E 4F 3D 3C 3E 3F 40 41 42 43 44 47 4A 19 1A 2A 2C 3B 4C 62 67 25 05 06 08 44.

usage: wcc95emu.py [--root DIR] [--trace-dos] [--step-startup N] -- ARGS...
       e.g. wcc95emu.py --root .work/wcc/probe -- T.C -s -3r -oneatx
"""
import argparse
import fnmatch
import os
import struct
import sys
import time

import unicorn as U
from unicorn import x86_const as X

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
EXE = os.path.join(ROOT, '.work/toolchains/inst/WC95B/BIN/WCC386.EXE')
P3_AT = 0x2C524                # end of the MZ stub (setup.sh)
IMG_SIZE = 0x6CE96
ENTRY_OFF = 0x5E5F0            # the jmp before the banner (GDB-verified)
BASE = 0x1000                  # the P3 header's own base load offset (+0x5E). The
                               # init table's function pointers are linear addresses
                               # in this layout (0x61A18 = file 0x60A18, the env
                               # builder), and the runtime's data references are the
                               # absolute 0x6Dxxx-0x70xxx -- so one copy here is
                               # self-consistent. The real extender additionally maps
                               # a second copy at 0x9A0000 and runs the main code
                               # from there; behaviour is identical either way.
GDT_AT = 0x1F00000             # up here so the heap can use 0x710000..0x1E00000
LDT_AT = 0x1F10000             # the PSP selector 0x24 is an LDT selector (TI bit)
PSP_SEG = 0x24                 # the runtime reads its PSP at [0x24:0x2C] (env segment)
ENV_SEG = 0x100                # value the PSP's 0x2C field holds; its descriptor's
ENV_AT = 0x400                 # base points at the env block (see the GDT loop);
                               # below the image and outside the BSS zeroing

def gdt_entry(base, limit, access, flags):
    e = (limit & 0xFFFF) | ((base & 0xFFFFFF) << 16) | ((access & 0xFF) << 40) | (((limit >> 16) & 0xF) << 48)
    e |= ((flags & 0xF) << 52) | (((base >> 24) & 0xFF) << 56)
    return struct.pack('<Q', e)


class Wcc95Emu:
    def __init__(self, root, args, trace_dos=False, max_seconds=300, drives=None):
        d = open(EXE, 'rb').read()
        assert d[P3_AT:P3_AT + 2] == b'P3'
        img = d[P3_AT + 0x200:P3_AT + 0x200 + IMG_SIZE]
        self.root = os.path.abspath(root)
        self.drives = {k.upper(): os.path.abspath(v) for k, v in (drives or {}).items()}
        self.stdout = bytearray()
        self.files = {}
        self.searches = {}
        self.next_handle = 5
        self.exit_code = None
        self.fault = None
        self.trace_dos = trace_dos
        self.int_counts = {}
        self.max_seconds = max_seconds
        uc = self.uc = U.Uc(U.UC_ARCH_X86, U.UC_MODE_32)
        uc.mem_map(0, (LDT_AT + 0x10000 + 0xFFF) & ~0xFFF)
        uc.mem_write(BASE, img)
        # GDT: null, code (0x08) and data (0x10) at base 0 for the flat image, then one
        # entry per possible selector with base S*16, so 0x24 (the PSP) and the env
        # segment behave like real mode. Unicorn refuses CS writes; CS stays at its
        # default -- addressing is flat anyway, and the segment values the runtime
        # reads back only need to be consistent.
        gdt = bytearray(8192 * 8)
        gdt[8:16] = gdt_entry(0, 0xFFFFF, 0x9A, 0xC)
        gdt[16:24] = gdt_entry(0, 0xFFFFF, 0x92, 0xC)
        # Every extender descriptor has base 0: the real extender keeps the pseudo-PSP
        # at segment 0 (the runtime reads its command line at es:0x81 with es=0x14 at
        # entry -- GDB-captured), and the flat image's data references are absolute.
        # DPL 3 because the runtime passes RPL-3 selectors (0x17) and unicorn checks
        # DPL >= max(CPL, RPL). Selector 0x24 and 0x14 are LDT selectors (TI bit).
        for sel in range(0x20, 0x10000, 8):
            if not sel & 4:                       # TI selectors go to the LDT below
                # the env segment is the one descriptor whose base is not 0: the
                # runtime walks the environment as es:[ptr] with the segment from the
                # PSP's 0x2C field, so its base must be the env block itself
                base = ENV_AT if sel == ENV_SEG else 0
                gdt[(sel >> 3) * 8:(sel >> 3) * 8 + 8] = gdt_entry(base, 0xFFFFF, 0xF2, 0xC)
        uc.mem_write(GDT_AT, bytes(gdt))
        uc.reg_write(X.UC_X86_REG_GDTR, (0, GDT_AT, len(gdt) - 1, 0))
        ldt = bytearray(4096 * 8)
        for i in range(1, 4096):
            ldt[i * 8:(i + 1) * 8] = gdt_entry(0, 0xFFFFF, 0xF2, 0xC)
        uc.mem_write(LDT_AT, bytes(ldt))
        uc.reg_write(X.UC_X86_REG_LDTR, (0, LDT_AT, len(ldt) - 1, 0))
        for r in (X.UC_X86_REG_DS, X.UC_X86_REG_ES, X.UC_X86_REG_FS, X.UC_X86_REG_GS):
            uc.reg_write(r, 0x14)               # what the extender had at entry
        uc.reg_write(X.UC_X86_REG_SS, 0x10)     # SS needs a DPL 0 descriptor (unicorn)
        self.make_psp(args)
        uc.hook_add(U.UC_HOOK_INTR, self._interrupt)
        uc.hook_add(U.UC_HOOK_MEM_UNMAPPED | U.UC_HOOK_MEM_PROT, self._fault)
        self.w(X.UC_X86_REG_ESP, 0x1EF0000)  # stack grows down; heap bump-allocates
                                            # up from 0x710000 to 0x1E00000
        self.w(X.UC_X86_REG_EBP, 0)
        self.w(X.UC_X86_REG_EFLAGS, 0x202)
        self.w(X.UC_X86_REG_EIP, BASE + ENTRY_OFF)

    def make_psp(self, args):
        """the pseudo-PSP at linear 0 (the extender's convention): command tail at
        0x80 (length byte + text, the runtime scans it from 0x81), environment
        segment ENV_SEG at 0x2C"""
        # the DOS command tail: everything after the program name, no program name
        cmd = (' '.join(args)).encode()
        self.uc.mem_write(0x80, bytes([len(cmd)]) + cmd)
        self.uc.mem_write(0x2C, struct.pack('<H', ENV_SEG))
        self.uc.mem_write(0, b'\xcd\x21')               # the int 20h every PSP starts with
        env = b'WATCOM=C:\\\x00INCLUDE=C:\\H\x00PATH=C:\\BIN;C:\\BINB\x00\x00'
        self.uc.mem_write(ENV_AT, env)

    # helpers
    def r(self, reg):
        return self.uc.reg_read(reg)

    def w(self, reg, v):
        self.uc.reg_write(reg, v & 0xFFFFFFFF)

    def d32(self, addr):
        return struct.unpack('<I', self.uc.mem_read(addr, 4))[0]

    def cstr(self, addr, n=260):
        b = bytes(self.uc.mem_read(addr, n))
        return (b[:b.index(0)] if 0 in b else b).decode('latin-1')

    def host(self, p, create=False):
        p = p.replace('/', '\\')
        base = self.root
        if len(p) >= 2 and p[1] == ':':
            base = self.drives.get(p[0].upper(), self.root)
            p = p[2:]
        parts = [x for x in p.split('\\') if x and x != '.']
        cur = base
        for k, part in enumerate(parts):
            if part == '..':
                cur = os.path.dirname(cur) if cur != base else cur
                continue
            try:
                hit = [n for n in os.listdir(cur) if n.upper() == part.upper()]
            except OSError:
                return None
            if hit:
                cur = os.path.join(cur, hit[0])
            elif create and k == len(parts) - 1:
                cur = os.path.join(cur, part)
            else:
                return None
        return cur

    def ok(self):
        self.w(X.UC_X86_REG_EFLAGS, self.r(X.UC_X86_REG_EFLAGS) & ~1)

    def err(self, code):
        self.w(X.UC_X86_REG_EAX, code)
        self.w(X.UC_X86_REG_EFLAGS, self.r(X.UC_X86_REG_EFLAGS) | 1)

    def _fault(self, uc, access, addr, size, value, _):
        g = lambda n: self.r(getattr(X, 'UC_X86_REG_' + n.upper()))
        self.fault = ('memory access %d at %#x (eip image +%#x) eax=%#x ebx=%#x ecx=%#x '
                      'edx=%#x esi=%#x edi=%#x ebp=%#x esp=%#x cs=%#x ds=%#x ss=%#x es=%#x') % (
            access, addr, g('EIP') - BASE, g('eax'), g('ebx'), g('ecx'), g('edx'),
            g('esi'), g('edi'), g('ebp'), g('esp'), g('cs'), g('ds'), g('ss'), g('es'))
        return False

    def _interrupt(self, uc, intno, _):
        eip = self.r(X.UC_X86_REG_EIP)
        if intno in (3,):
            self.exit_code = None
            uc.emu_stop()
            return
        if intno == 0x31:
            self._dpmi(uc)
            return
        if intno == 0xD:
            # unicorn validates the full 32-bit source of `mov sreg, r32` and #GPs when
            # the high bits are garbage; real hardware uses the low 16. Emulate the
            # faulting load by hand (the runtime does `mov ebx, 'PHAR'-magic` then
            # `mov es, ebx` with 0x5048 in the high word).
            if self._fix_seg_load(uc, eip):
                return
        if intno != 0x21:
            g = lambda n: self.r(getattr(X, 'UC_X86_REG_' + n.upper()))
            self.fault = ('interrupt %#x at image +%#x ecx=%#x ds=%#x cs=%#x esp=%#x '
                          'ebx=%#x edx=%#x') % (
                intno, eip - BASE, g('ecx'), g('ds'), g('cs'), g('esp'), g('ebx'), g('edx'))
            uc.emu_stop()
            return
        # int 21h: 32-bit register conventions are the extender's business; the runtime's
        # stubs set the 16-bit parts in AX/BX/CX/DX/DS:DX/ES etc. and expect DOS results.
        eax = self.r(X.UC_X86_REG_EAX)
        ah, al = (eax >> 8) & 0xFF, eax & 0xFF
        self.int_counts[(ah, al)] = self.int_counts.get((ah, al), 0) + 1
        if self.trace_dos:
            sys.stderr.write('int21 %02X al=%02X bx=%x cx=%x dx=%x si=%x di=%x eip=%+x\n' % (
                ah, al, self.r(X.UC_X86_REG_EBX), self.r(X.UC_X86_REG_ECX),
                self.r(X.UC_X86_REG_EDX), self.r(X.UC_X86_REG_ESI),
                self.r(X.UC_X86_REG_EDI), eip - BASE))
        fn = getattr(self, 'dos_%02X' % ah, None)
        if fn is None:
            self.fault = 'int 21h AH=%02Xh not emulated (eip image +%#x)' % (ah, eip - BASE)
            uc.emu_stop()
            return
        fn(al)
        # unicorn already advanced EIP past the int instruction

    HEAP_AT = 0x710000         # where DPMI 0501 blocks come from (above the low
                               # image copy's BSS, below the stack at 0x991000)

    def _dpmi(self, uc):
        ax = self.r(X.UC_X86_REG_EAX) & 0xFFFF
        if self.trace_dos:
            sys.stderr.write('dpmi %04X bx=%x cx=%x dx=%x si=%x di=%x es=%x\n' % (
                ax, self.r(X.UC_X86_REG_EBX), self.r(X.UC_X86_REG_ECX),
                self.r(X.UC_X86_REG_EDX), self.r(X.UC_X86_REG_ESI),
                self.r(X.UC_X86_REG_EDI), self.r(X.UC_X86_REG_ES)))
        if ax == 0x0500:       # get upper memory size: DX:AX = paragraphs available
            self.w(X.UC_X86_REG_EDX, 0x000F)
            self.w(X.UC_X86_REG_EAX, 0x0000)   # 0xF0000 paragraphs = 15 MB
            # and, unlike plain DPMI, this runtime passes ES:DI and reads the size back
            # from it (startup: ebx = [ebp+0x12] - 0x400 is its total memory): write bytes.
            # Flat addressing: every extender descriptor has base 0, so ES:DI == DI.
            self.uc.mem_write(self.r(X.UC_X86_REG_EDI) & 0xFFFFFFFF,
                              struct.pack('<I', 0x00F00000))
            self.ok()
        elif ax == 0x0501:     # the extender's own API, not plain DPMI: BX:CX = size in
            # BYTES; success = CF clear (standard) and the linear address comes back in
            # BX:CX (NOT DX:AX -- plain DPMI would use DX:AX). The runtime's alloc
            # wrapper (image+0x5ec49) does sbb/not/jne: with CF clear, sbb leaves ZF=1
            # so jne falls through to rebuilding the address from BX:CX; with CF set
            # the wrapper takes the error path and returns -1. (not does not touch
            # flags -- the jne tests the sbb's ZF.)
            n = (self.r(X.UC_X86_REG_EBX) << 16) | (self.r(X.UC_X86_REG_ECX) & 0xFFFF)
            at = (self.HEAP_AT + 0xF) & ~0xF
            if n == 0 or at + n > 0x1E00000:
                return self.dpmi_err()
            self.HEAP_AT = at + n
            self.w(X.UC_X86_REG_EBX, (at >> 16) & 0xFFFF)
            self.w(X.UC_X86_REG_ECX, at & 0xFFFF)
            self.ok()
        else:
            self.fault = 'DPMI AX=%04X not emulated (eip image +%#x)' % (
                ax, self.r(X.UC_X86_REG_EIP) - BASE)
            uc.emu_stop()

    def dpmi_err(self):
        self.w(X.UC_X86_REG_EFLAGS, self.r(X.UC_X86_REG_EFLAGS) | 1)

    def _fix_seg_load(self, uc, eip):
        b = bytes(self.uc.mem_read(eip, 2))
        if b[0] != 0x8E or (b[1] >> 6) != 3:      # mov sreg, r/m16 with r/m = register
            return False
        segs = ('ES', 'CS', 'SS', 'DS', 'FS', 'GS')
        regs16 = ('AX', 'CX', 'DX', 'BX', 'SP', 'BP', 'SI', 'DI')
        regs32 = ('EAX', 'ECX', 'EDX', 'EBX', 'ESP', 'EBP', 'ESI', 'EDI')
        target = getattr(X, 'UC_X86_REG_' + segs[(b[1] >> 3) & 7])
        i = b[1] & 7
        src = getattr(X, 'UC_X86_REG_' + (regs32 if bytes(self.uc.mem_read(eip - 1, 1)) == b'\x66' else regs16)[i])
        try:
            self.w(target, self.r(src) & 0xFFFF)
        except Exception as e:
            self.fault = 'segment load %#x into %s failed: %s (eip image +%#x)' % (
                self.r(src) & 0xFFFF, segs[(b[1] >> 3) & 7], e, eip - BASE)
            uc.emu_stop()
            return True
        self.w(X.UC_X86_REG_EIP, eip + 2)
        return True

    # ---- int 21h functions (semantics per the runtime's use; see sites_classified.txt)
    def dos_30(self, al):
        # startup asks with BX='RAHP'-magic? (0x50484152) and reads the extender id from
        # EAX bits 16-31 ('XD' 0x4458 or 'CB' 0x4243); neither known yet: answer plain DOS 3.x
        # plus a guess the disasm accepts: 0x4458 ('DX'?) would take the DOS/4GW path.
        self.w(X.UC_X86_REG_EAX, 0x030A)   # DOS 3.10-ish: AL=3, AH=10
        self.ok()

    def dos_19(self, al):
        # default drive D: -- the probe dir is mounted as D: in the real harness,
        # and the OBJ module name embeds the drive letter (D:\MJ.C)
        self.w(X.UC_X86_REG_EAX, 3)
        self.ok()

    def dos_1A(self, al):
        # set DTA: this runtime passes the DTA as a flat pointer in DX (it sets it to
        # a stack buffer, then calls 4E/4F without re-passing it); remember it
        self.dta_ptr = self.r(X.UC_X86_REG_EDX)
        self.ok()

    def dos_2A(self, al):
        self.w(X.UC_X86_REG_EAX, (self.r(X.UC_X86_REG_EAX) & ~0xFF) | 3)
        self.w(X.UC_X86_REG_ECX, (self.r(X.UC_X86_REG_ECX) & ~0xFFFF) | (12 << 8))
        self.w(X.UC_X86_REG_EDX, (self.r(X.UC_X86_REG_EDX) & ~0xFFFF) | (6 << 8) | 1)
        self.ok()

    def dos_2C(self, al):
        self.w(X.UC_X86_REG_ECX, (self.r(X.UC_X86_REG_ECX) & ~0xFFFF) | (12 << 8))
        self.w(X.UC_X86_REG_EDX, self.r(X.UC_X86_REG_EDX) & ~0xFFFF)
        self.ok()

    def dos_3B(self, al):
        self.ok()

    def _new(self, f):
        h = self.next_handle
        self.next_handle += 1
        self.files[h] = f
        return h

    def _bx(self):
        return self.r(X.UC_X86_REG_EBX) & 0xFFFF

    def dos_3C(self, al):
        p = self.host(self.cstr(self.r(X.UC_X86_REG_EDX)), create=True)
        try:
            f = open(p, 'w+b')
        except (OSError, TypeError):
            return self.err(3)
        self.w(X.UC_X86_REG_EAX, self._new(f))
        self.ok()

    def dos_3D(self, al):
        p = self.host(self.cstr(self.r(X.UC_X86_REG_EDX)))
        if p is None or not os.path.isfile(p):
            return self.err(2)
        self.w(X.UC_X86_REG_EAX, self._new(open(p, 'rb' if (al & 3) == 0 else 'r+b')))
        self.ok()

    def dos_3E(self, al):
        f = self.files.pop(self._bx(), None)
        if f:
            f.close()
        self.ok()

    def dos_3F(self, al):
        h = self._bx()
        f = self.files.get(h)
        if h != 0 and f is None:
            return self.err(6)
        data = f.read(self.r(X.UC_X86_REG_ECX)) if f else b''
        self.uc.mem_write(self.r(X.UC_X86_REG_EDX), data)
        self.w(X.UC_X86_REG_EAX, len(data))
        self.ok()

    def dos_40(self, al):
        h, n = self._bx(), self.r(X.UC_X86_REG_ECX)
        data = bytes(self.uc.mem_read(self.r(X.UC_X86_REG_EDX), n)) if n else b''
        if h in (1, 2):
            self.stdout += data
        else:
            f = self.files.get(h)
            if f is None:
                return self.err(6)
            if n:
                f.write(data)
            else:
                f.truncate()
        self.w(X.UC_X86_REG_EAX, n)
        self.ok()

    def dos_41(self, al):
        p = self.host(self.cstr(self.r(X.UC_X86_REG_EDX)))
        if p is None or not os.path.isfile(p):
            return self.err(2)
        os.remove(p)
        self.ok()

    def dos_42(self, al):
        f = self.files.get(self._bx())
        if f is None:
            return self.err(6)
        off = ((self.r(X.UC_X86_REG_ECX) << 16) + (self.r(X.UC_X86_REG_EDX) & 0xFFFF)) & 0xFFFFFFFF
        if off & 0x80000000:
            off -= 1 << 32
        pos = f.seek(off, al)
        self.w(X.UC_X86_REG_EAX, pos)
        self.w(X.UC_X86_REG_EDX, (self.r(X.UC_X86_REG_EDX) & ~0xFFFF) | (pos >> 16))
        self.ok()

    def dos_43(self, al):
        # AH=43 get (AL bit0=0) / set (bit0=1) file attributes; the filename is the
        # flat pointer in DX (as for 3Ch/3Dh). The 9.5b temp-file generator (0x7a15)
        # calls this on candidate names and retries while the answer says "unavailable";
        # a stub that clears CF with garbage in AX leaves it spinning forever, so a
        # missing file must come back CF=1 / error 2.
        if al & 1:
            self.ok()          # set attributes: accept
            return
        p = self.host(self.cstr(self.r(X.UC_X86_REG_EDX)))
        if p is not None and os.path.isfile(p):
            self.w(X.UC_X86_REG_EAX, 0x20)   # archive attribute
            self.ok()                          # CF=0
        else:
            self.err(2)                        # CF=1, AX=2 file not found

    def dos_44(self, al):
        if al == 0:
            h = self._bx()
            self.w(X.UC_X86_REG_EDX, 0x80 if h in (0, 1, 2) else 0)
            self.ok()
        elif al == 1:
            self.ok()      # set device data (the AH=44 sites pass AL=0/1)
        else:
            self.err(1)

    def dos_47(self, al):
        # get current directory into the flat buffer at EBX (the runtime's 47 site
        # passes it in BX); our "current directory" is the compile root
        buf = self.r(X.UC_X86_REG_EBX) & 0xFFFFFFFF
        self.uc.mem_write(buf, b'.\0')
        self.ok()

    def dos_4A(self, al):
        self.ok()          # resize: never fails in our flat world

    def dos_4E(self, al):
        dta = getattr(self, 'dta_ptr', 0) or self.r(X.UC_X86_REG_EBX)
        pat = self.cstr(self.r(X.UC_X86_REG_EDX)).replace('/', '\\')
        d, _, name = pat.rpartition('\\')
        hd = self.host(d) if d else self.root
        hits = []
        if hd and os.path.isdir(hd):
            hits = sorted(os.path.join(hd, n) for n in os.listdir(hd) if fnmatch.fnmatch(n.upper(), name.upper()))
            if not self.r(X.UC_X86_REG_ECX) & 0x10:
                hits = [x for x in hits if os.path.isfile(x)]
        if not hits:
            self.uc.mem_write(dta, struct.pack('<i', -1))
            return self.err(2)
        sh = len(self.searches) + 1
        self.searches[sh] = hits[1:]
        self.uc.mem_write(dta, struct.pack('<I', sh))
        self._dta(dta, hits[0])
        self.ok()

    def dos_4F(self, al):
        dta = getattr(self, 'dta_ptr', 0) or self.r(X.UC_X86_REG_EDX)
        sh = struct.unpack('<i', self.uc.mem_read(dta, 4))[0]
        if al != 0:
            self.searches.pop(sh, None)
            return self.ok()
        rest = self.searches.get(sh)
        if not rest:
            return self.err(18)
        self._dta(dta, rest.pop(0))
        self.ok()

    def dos_62(self, al):
        self.w(X.UC_X86_REG_BX, PSP_SEG)
        self.ok()

    def dos_67(self, al):
        self.err(1)        # set blockmove: fail, the runtime falls back

    def dos_25(self, al):
        self.ok()          # set vector: the runtime installs its own handlers; ignore

    def dos_05(self, al):
        self.ok()

    def dos_06(self, al):
        self.w(X.UC_X86_REG_EAX, 0xFF)      # direct console I/O: nothing pending
        self.w(X.UC_X86_REG_EFLAGS, self.r(X.UC_X86_REG_EFLAGS) | 1)
        self.ok()

    def dos_08(self, al):
        self.uc.mem_write(self.r(X.UC_X86_REG_DX), bytes([3]))   # 3 CPUs? one is fine
        self.ok()

    def dos_35(self, al):
        # get interrupt vector: hand back a dummy iret stub in scratch memory
        # (linear 0xF00, below the image); the runtime only stores/compares vectors
        self.uc.mem_write(0xF00, b'\xcf')
        self.w(X.UC_X86_REG_ES, 0x14)          # base-0 descriptor
        self.w(X.UC_X86_REG_EBX, 0xF00)
        self.ok()

    def dos_37(self, al):
        # swap-area query (AX=3700h): BX=0 = no swap area supported
        self.w(X.UC_X86_REG_EBX, 0)
        self.ok()

    def dos_ED(self, al):
        # extender free-memory call (startup shrinks its block after the PSP scan;
        # the paragraph is below the image in our flat world): accept, no carry
        self.w(X.UC_X86_REG_EAX, 0)
        self.ok()

    def dos_FF(self, al):
        # extender capability query (startup, DX=78h): AL=1 puts the runtime in DPMI
        # host mode ([0x6dce6]=1), the path we emulate: every later memory call goes
        # through int 31 (0500/0501), not the extender's own API
        self.w(X.UC_X86_REG_EAX, 1)
        self.ok()

    def dos_4C(self, al):
        self.exit_code = self.r(X.UC_X86_REG_EAX) & 0xFF
        self.uc.emu_stop()

    def _dta(self, dta, path):
        st = os.stat(path)
        t = time.localtime(st.st_mtime)
        ftime = (t.tm_hour << 11) | (t.tm_min << 5) | (t.tm_sec // 2)
        fdate = ((t.tm_year - 1980) << 9) | (t.tm_mon << 5) | t.tm_mday
        attr = 0x10 if os.path.isdir(path) else 0x20
        name = os.path.basename(path).upper().encode()[:12] + b'\0'
        self.uc.mem_write(dta + 0x15, struct.pack('<BHHI', attr, ftime, fdate, st.st_size if attr == 0x20 else 0) + name)

    def run(self):
        t = time.time()
        try:
            self.uc.emu_start(BASE + ENTRY_OFF, 0, timeout=int(self.max_seconds * 1e6))
        except U.UcError as e:
            if not self.fault:
                self.fault = 'unicorn: %s at image +%#x' % (e, self.r(X.UC_X86_REG_EIP) - BASE)
        self.seconds = time.time() - t
        for f in self.files.values():
            f.close()
        self.files.clear()
        if self.trace_dos:
            sys.stderr.write('int counts: %s\n' % sorted(
                ((('%02X' % ah), c) for (ah, al), c in self.int_counts.items()), key=lambda x: -x[1])[:12])
        if self.fault:
            raise SystemExit('wcc95emu: ' + self.fault)
        if self.exit_code is None:
            raise SystemExit('wcc95emu: did not exit (timeout?) at image +%#x' % (
                self.r(X.UC_X86_REG_EIP) - BASE))
        return self.exit_code


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', default='.')
    ap.add_argument('--trace-dos', action='store_true')
    ap.add_argument('--seconds', type=int, default=300)
    ap.add_argument('--drive', action='append', default=[], metavar='L=DIR',
                    help='map a drive letter to a host dir (e.g. --drive C=WC95B); '
                         'the env already points WATCOM/INCLUDE at C:\\')
    ap.add_argument('args', nargs='*')
    a = ap.parse_args()
    drives = dict(x.split('=', 1) for x in a.drive)
    emu = Wcc95Emu(a.root, a.args, trace_dos=a.trace_dos, max_seconds=a.seconds,
                   drives=drives)
    code = emu.run()
    sys.stdout.write(emu.stdout.decode('latin-1').replace('\r', ''))
    sys.stderr.write('exit %d, %.2fs\n' % (code, emu.seconds))
    sys.exit(code)


if __name__ == '__main__':
    main()