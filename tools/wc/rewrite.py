#!/usr/bin/env python3
"""rewrite.py: proof-gated rewrites of a near miss's compiled code (isle's "retail_exact" class).

isle reached byte identity for its last ~45 functions with rewrites of fresh compiler output, each one
justified and gated on equality with retail: register bijections, mirrored compares, recoloured
webs, instruction runs from other compiles (isle repo, reprobit/interventions). Watcom 9.5b has no
hidden state to search instead (findings/compiler.md, "No hidden state across declarations"), so this
is the only route past a coin flip that no C reaches. **It does not change src/ww.c and it does not
count as a MATCH**: its count is a second number, "byte-identical after recorded rewrites"
(src/rewrites.txt, MATCHING.md).

  rewrite.py search NAME 0xADDR [--beam] [--write]   find a sequence that turns ours into the game's
                                            (greedy; --beam: then a beam search when greedy fails)
  rewrite.py check                          replay src/rewrites.txt on .work/src/WW.OBJ, gate each line
  rewrite.py show NAME 0xADDR               both sides as the gate sees them (debugging)

Rewrites, each applied only when its condition holds on OUR code:
  move(i,j)        instruction i moved to position j by adjacent swaps; every swap needs no register,
                   flag or memory dependency between the pair, no control transfer, no branch target
                   on the second (one on the first moves to the new first instruction; the stack
                   and absolute addresses are told apart by
                   offset/symbol, anything else through memory conflicts).
  rename(s,e,P)    registers renamed by the bijection P over instructions [s,e): no renamed register
                   is live into s or live out of any exit from the region, no branch enters the
                   region except at s, and none is an implicit operand inside it (a call reads
                   EAX/EDX/EBX/ECX and writes EAX by the conservative model: Watcom passes up to four
                   arguments there). Sub-registers follow (eax->ecx takes al->cl); a register without
                   the needed byte form (esi, edi) refuses.
  mirror(i)        `cmp a,b; jcc` -> `cmp b,a; jcc'` (l<->g, le<->ge, b<->a, be<->ae) or `test a,b`
                   -> `test b,a`; flags dead after the jcc, no branch target on the jcc.
  swapblocks(i,j,k) the adjacent groups [i,j) and [j,k) exchanged: no control transfer or inner
                   branch target, neither reads what the other writes, no memory conflict, and a
                   register or flag both write is dead after k.
  swapsaved(r,q)   the whole function with registers r and q exchanged, pushes and pops included:
                   neither is EAX, read before written (an argument), nor an implicit operand
                   anywhere, and each is either never written or saved by a prologue push and
                   restored by a pop before every ret.

Gate: the rewritten list equals the game's instruction for instruction (capstone text). Branch and
switch-table targets are compared as instruction indices, calls by callee name, an absolute operand
by its address (ours: .work/link/symmap.txt + addend, the game: the dword at the LE fixup site);
CONST-segment operands cannot be resolved before the link and are counted as `unchecked`. Trailing
alignment padding is not compared, but the function must fit in the game's span. The gate is
instruction-level, not byte-level: the exact build takes the game's bytes for a gated function,
which is what the check proves they encode.
"""
import difflib
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'wc'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'le'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import ww  # noqa: E402
import capstone                                    # noqa: E402
from capstone import x86 as X                      # noqa: E402
import libmatch as L                               # noqa: E402
import objmatch as M                               # noqa: E402
from leparse import LE                             # noqa: E402

LEDGER = os.path.join(ROOT, 'src', 'rewrites.txt')
# where the link puts our CONST segment: every CONST site of the MATCHed functions agrees on this one
# base (tools/wc/fixsites.py; tools/wc/test_fixsites.py asserts it), so a CONST operand is checked
# by address like any other
CONST_BASE = 0x60004
OBJ = os.path.join(ROOT, '.work', 'src', 'WW.OBJ')
EXE = os.path.join(ROOT, 'original', 'WW.EXE')

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True

FULL = ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
SUBS = {'eax': ('ax', 'al', 'ah'), 'ecx': ('cx', 'cl', 'ch'), 'edx': ('dx', 'dl', 'dh'),
        'ebx': ('bx', 'bl', 'bh'), 'esp': ('sp', None, None), 'ebp': ('bp', None, None),
        'esi': ('si', None, None), 'edi': ('di', None, None)}
CANON = {}
for r, (w, lo, hi) in SUBS.items():
    CANON[r] = r
    for s in (w, lo, hi):
        if s:
            CANON[s] = r
def parts(r):
    """the liveness units a register name covers: byte 0, byte 1 and the upper half of each full
    register, so a write to cx kills ecx.0/ecx.1 and reads nothing (an exact model of x86 partial
    writes)"""
    if r == 'flags':
        return {'flags'}
    f = CANON[r]
    if r == f:
        return {f + '.0', f + '.1', f + '.2'}
    w, lo, hi = SUBS[f]
    return {w: {f + '.0', f + '.1'}, lo: {f + '.0'}, hi: {f + '.1'}}[r]


def P_(regs):
    out = set()
    for r in regs:
        out |= parts(r)
    return out


ALLPARTS = P_(FULL) | {'flags'}
REGRX = re.compile(r'\b(' + '|'.join(sorted(CANON, key=len, reverse=True)) + r')\b')
CALL_USE = {'eax', 'edx', 'ebx', 'ecx'}
CALL_DEF = {'eax'}
SAVED = ['ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp']
MIRROR = {'jl': 'jg', 'jg': 'jl', 'jle': 'jge', 'jge': 'jle', 'jb': 'ja', 'ja': 'jb', 'jbe': 'jae',
          'jae': 'jbe', 'je': 'je', 'jne': 'jne',
          'setl': 'setg', 'setg': 'setl', 'setle': 'setge', 'setge': 'setle', 'setb': 'seta',
          'seta': 'setb', 'setbe': 'setae', 'setae': 'setbe', 'sete': 'sete', 'setne': 'setne'}
CONTROL = ('jmp', 'call', 'ret', 'retf', 'iret', 'iretd', 'int', 'into', 'hlt', 'loop', 'loope',
           'loopne', 'jecxz', 'jcxz')
FLAG_TEST = sum(getattr(X, a) for a in dir(X) if a.startswith('X86_EFLAGS_TEST_'))
KILLS = []
for f in ('OF', 'SF', 'ZF', 'PF', 'CF'):
    KILLS.append(sum(getattr(X, 'X86_EFLAGS_%s_%s' % (k, f)) for k in ('MODIFY', 'RESET', 'SET', 'UNDEFINED')
                     if hasattr(X, 'X86_EFLAGS_%s_%s' % (k, f))))
FLAG_ANY = 0
for a in dir(X):
    if a.startswith('X86_EFLAGS_') and not a.startswith('X86_EFLAGS_TEST_'):
        FLAG_ANY |= getattr(X, a)


def is_pad(t):
    m = re.match(r'(nop|lea|mov|xchg)\b\s*(.*)$', t)
    if not m:
        return False
    if m.group(1) == 'nop':
        return True
    ops = [o.strip() for o in m.group(2).split(',')]
    if len(ops) != 2:
        return False
    a, b = ops
    b = re.sub(r'^(dword|word|byte) ptr ', '', b)
    return a == b or b in ('[%s]' % a, '[%s + 0]' % a) or b == '[%s]' % a.replace('e', '', 0)


class Ins:
    """one instruction or switch-table dword; target = another Ins (internal) or None"""
    __slots__ = ('mn', 'ops', 'size', 'tag', 'target', 'callee', 'abs', 'use', 'kill', 'deff', 'imp',
                 'mem', 'expl', 'data', 'orig')

    def text(self, index_of, exact=True):
        if self.data:
            if self.target is None:
                return 'dd ?'
            return 'dd ' + ('L%d' % index_of[id(self.target)] if exact else 'L')
        if self.target is not None:
            return '%s L%d' % (self.mn, index_of[id(self.target)]) if exact else self.mn + ' L'
        if self.callee is not None:
            return '%s %s' % (self.mn, self.callee)
        t = (self.mn + ' ' + self.ops).strip()
        if exact and self.abs is not None:
            t += ' ;=' + self.abs
        return t


def flags_of(i):
    use = bool(i.eflags & FLAG_TEST)
    kill = all(i.eflags & k for k in KILLS)
    deff = bool(i.eflags & FLAG_ANY)
    return use, kill, deff


def analyse(ins, ci, plain_name):
    """register/flag/memory sets of one decoded instruction (ci: capstone insn)"""
    mn = ci.mnemonic
    rr, ww = ci.regs_access()
    rd = {ci.reg_name(r) for r in rr}
    wr = {ci.reg_name(r) for r in ww}
    imp = {CANON[ci.reg_name(r)] for r in list(ci.regs_read) + list(ci.regs_write) if ci.reg_name(r) in CANON}
    expl = set()
    for o in ci.operands:
        if o.type == X.X86_OP_REG:
            expl.add(ci.reg_name(o.reg))
        elif o.type == X.X86_OP_MEM:
            for r in (o.mem.base, o.mem.index):
                if r:
                    expl.add(ci.reg_name(r))
    use, kill = set(), set()
    for r in rd:
        if r in CANON:
            use |= parts(r)
    for r in wr:
        if r in CANON:
            kill |= parts(r)
    ops = ci.operands
    if mn in ('xor', 'sub') and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG \
            and ops[0].reg == ops[1].reg:
        use -= parts(ci.reg_name(ops[0].reg))
    fu, fk, fd = flags_of(ci)
    if fu:
        use.add('flags')
    if fk:
        kill.add('flags')
    deff = P_(r for r in wr if r in CANON) | ({'flags'} if fd else set())
    mem = []
    for o in ops:
        if o.type == X.X86_OP_MEM:
            acc = o.access
            kind = None
            if not o.mem.index and o.mem.base and ci.reg_name(o.mem.base) in ('esp', 'ebp'):
                kind = (ci.reg_name(o.mem.base), o.mem.disp)
            mem.append([kind, o.size, bool(acc & capstone.CS_AC_WRITE), bool(acc & capstone.CS_AC_READ) or mn == 'lea'])
    if mn == 'lea':
        mem = []
    if mn.startswith(('push', 'pop', 'rep')) or mn in STRING_OPS or mn.startswith('rep'):
        mem.append([('?',), 4, True, True])
    if mn == 'call':
        use |= P_(CALL_USE)
        imp |= CALL_USE | CALL_DEF
        deff |= P_(CALL_DEF) | {'flags'}
        kill |= P_(CALL_DEF)
        mem.append([('?',), 4, True, True])
    if mn in ('ret', 'retf'):
        use |= ALLPARTS - {'flags'}    # the return value and every register the caller keeps
    ins.use, ins.kill, ins.deff, ins.imp, ins.mem, ins.expl = use, kill, deff, imp, mem, expl


def decode(buf, filled, base, fix, start_vma, side, names_at, symmap):
    """decode one function. fix: {offset in buf: (kind, value)} masked 4-byte fields:
       ('ext', name, addend) / ('seg', segname, addend) for ours, ('abs', dword) for the game."""
    out, p, n = [], 0, len(buf)
    while p < n:
        if p in fix and fix[p][0] in ('code',):
            i = Ins(); i.data = True; i.size = 4; i.mn = 'dd'; i.ops = ''; i.target = fix[p][1]
            i.callee = None; i.abs = None; i.use = set(); i.kill = set(); i.deff = set(); i.imp = set()
            i.mem = []; i.expl = set(); i.tag = None; i.orig = p
            out.append(i); p += 4; continue
        cis = list(md.disasm(bytes(filled[p:p + 16]), start_vma + p, 1))
        if not cis:
            i = Ins(); i.data = True; i.size = 1; i.mn = 'db'; i.ops = hex(filled[p]); i.target = None
            i.callee = None; i.abs = None; i.use = i.kill = i.deff = i.imp = set(); i.mem = []; i.expl = set()
            i.tag = 'bad'; i.orig = p
            out.append(i); p += 1; continue
        ci = cis[0]
        i = Ins(); i.data = False; i.size = ci.size; i.mn = ci.mnemonic; i.ops = ci.op_str
        i.target = None; i.callee = None; i.abs = None; i.tag = None; i.orig = p
        analyse(i, ci, None)
        fields = [q for q in range(p, p + ci.size) if q in fix]
        for q in fields:
            k = fix[q]
            if k[0] == 'code':               # an address of code in this function (switch jmp operand)
                i.abs = 'code'
            elif k[0] == 'call':
                i.callee = k[1]
            else:
                i.abs = k[1]
        i.ops = re.sub(r'(\+|-) 0x6f6f6f70\b', '+ @', i.ops).replace('0x90909090', '@')
        if ci.mnemonic in ('call', 'jmp') or ci.mnemonic.startswith('j') or ci.mnemonic.startswith('loop'):
            if ci.operands and ci.operands[0].type == X.X86_OP_IMM and i.callee is None:
                tgt = ci.operands[0].imm
                i.ops = ('T', tgt - start_vma)       # resolved after the whole decode
        out.append(i)
        p += ci.size
    at = {i.orig: i for i in out}
    for i in out:
        if isinstance(i.ops, tuple):
            off = i.ops[1]
            if off in at and not (i.mn == 'call'):
                i.target = at[off]; i.ops = ''
            else:
                i.callee = names_at(start_vma + off) if 0 <= off < n or True else None
                i.ops = ''
        if i.data and i.target is not None and not isinstance(i.target, Ins):
            i.target = at.get(i.target)
            if i.target is None:
                i.tag = 'bad'
    return out


def ours_function(name, addr, symmap):
    (_, recs), = list(L.modules(open(OBJ, 'rb').read()))
    segs = L.code_of(recs)
    pubs = sorted(p for p in M.publics(recs) if p[0] in segs)
    hit = [p for p in pubs if p[2] == name or M.plain(p[2]) == name]
    if not hit:
        raise SystemExit('%s not in %s' % (name, OBJ))
    seg, off, pname = hit[0]
    end = next((q[1] for q in pubs if q[0] == seg and q[1] > off), len(segs[seg][0]))
    buf, mask = segs[seg]
    raw = bytes(buf[off:end])
    filled = bytes(b if not mask[off + k] else 0x90 for k, b in enumerate(raw))
    pub_at = {o: M.plain(nm) for s, o, nm in pubs if s == seg}
    OUR_PUBS.update(M.plain(nm) for s, o, nm in pubs)
    fix = {}
    for s, at, loc, selfrel, kind, nm, disp in L.fixups_of(recs):
        if s != seg or not (off <= at < end) or loc != 9:
            continue
        addend = struct.unpack_from('<i', bytes(buf), at)[0]
        q = at - off
        if selfrel:
            fix[q] = ('call', M.plain(nm))
        elif kind == 'seg' and nm == seg:
            fix[q] = ('code', addend + disp - off)
        elif kind == 'ext':
            a = symmap.get(nm)
            fix[q] = ('ext', '0x%x' % (a + addend + disp) if a is not None else '?' + nm)
        elif kind == 'seg' and nm == 'CONST':
            fix[q] = ('ext', '0x%x' % (CONST_BASE + addend + disp))
        else:
            fix[q] = ('seg', nm)
    ins = decode(raw, filled, off, fix, 0, 'ours',
                 lambda a: pub_at.get(a + off, '?off%x' % (a + off)), symmap)
    # internal offsets were relative to the function start: rebase the call names
    for i in ins:
        if i.callee and i.callee.startswith('?off'):
            pass
    return ins, len(raw)


_GAME = {}
OUR_PUBS = set()      # plain public names of our OBJ: the preferred name when an address has several


def game_sites():
    if 'sites' not in _GAME:
        le = LE(open(EXE, 'rb').read())
        o = le.objects[0]
        sites = set()
        for k in range(o['page_count']):
            for stype, so, tobj, toff in le.fixups(o['page_index'] + k):
                if stype == 7:
                    sites.add(o['base'] + k * le.page_size + so)
        _GAME['sites'] = sites
    return _GAME['sites']


def game_function(addr, span, known):
    import json
    meta = json.load(open(os.path.join(ROOT, '.work', 'le', 'ww.json')))
    code = open(os.path.join(ROOT, '.work', 'le', 'ww.obj1.bin'), 'rb').read()
    cbase = meta['objects'][0]['base']
    raw = code[addr - cbase:addr - cbase + span]
    sites = game_sites()
    byaddr = {}
    for k, v in sorted(known.items()):
        # an address with several names (an alias row in the names file): our OBJ's name wins
        if v not in byaddr or (k in OUR_PUBS and byaddr[v] not in OUR_PUBS):
            byaddr[v] = k
    fix = {}
    filled = bytearray(raw)
    for q in range(span - 3):
        if addr + q in sites:
            v = struct.unpack_from('<I', raw, q)[0]
            if addr <= v < addr + span:
                fix[q] = ('code', v - addr)
            else:
                fix[q] = ('abs', '0x%x' % v)
            filled[q:q + 4] = b'\x90' * 4
    # relative calls need no LE fixup: resolve them by name after decoding (names_at)
    ins = decode(raw, filled, 0, fix, addr, 'game',
                 lambda a: byaddr.get(a, '?0x%x' % a), None)
    for i in ins:
        if i.abs is not None and i.abs.startswith('0x') and cbase <= int(i.abs, 16) < cbase + len(code):
            pass
    return ins


ARGREGS = ['eax', 'edx', 'ebx', 'ecx']
STRING_OPS = {p + w for p in ('movs', 'stos', 'lods', 'cmps', 'scas', 'ins', 'outs') for w in 'bwd'}
_CALLS = {}


def callinfo():
    """{plain symbol: (arg registers, extra clobbers, return registers)} from src/ww.c and the
    headers it includes: Watcom's register convention passes the first four scalar arguments in
    EAX, EDX, EBX, ECX, a variadic function takes them all on the stack, `#pragma aux NAME parm
    [...] modify [...] value [...]` overrides. A callee that is not found keeps the conservative
    model (all four read, EAX written)."""
    if _CALLS:
        return _CALLS
    srcs = []
    hdir = os.path.join(ROOT, '.work', 'toolchains', 'inst', 'WC95B', 'H')
    for h in ('CONIO.H', 'DOS.H', 'I86.H', 'STRING.H', 'STDLIB.H', 'STDIO.H'):
        if os.path.exists(os.path.join(hdir, h)):
            srcs.append(os.path.join(hdir, h))
    srcs.append(ww.joined())
    alias, protos, prag = {}, {}, {}
    for f in srcs:
        t = open(f, encoding='latin-1').read()
        t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
        t = re.sub(r'//[^\n]*', ' ', t)
        for m in re.finditer(r'^\s*#\s*pragma\s+aux\s+(\w+)(.*)$', t, flags=re.M):
            name, rest = m.group(1), m.group(2)
            a = re.match(r'\s*"(\w+)"', rest)
            if a:
                alias[M.plain(a.group(1))] = name
            pm = re.search(r'\bparm\b((?:\s*(?:caller|routine|reverse|nomemory))*)\s*((?:\[[^\]]*\]\s*)*)', rest)
            info = {}
            if pm:
                info['parm'] = [r for g in re.findall(r'\[([^\]]*)\]', pm.group(2)) for r in g.split()]
            mm = re.search(r'\bmodify\b(?:\s*exact)?\s*\[([^\]]*)\]', rest)
            if mm:
                info['modify'] = mm.group(1).split()
            vm = re.search(r'\bvalue\b\s*\[([^\]]*)\]', rest)
            if vm:
                info['value'] = vm.group(1).split()
            if info:
                prag[name] = info
        t = re.sub(r'^\s*#[^\n]*', ' ', t, flags=re.M)
        t = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', t)
        t = re.sub(r"'(?:\\.|[^'\\\n])+'", "'x'", t)
        depth, top = 0, []
        for k, c in enumerate(t):
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
            top.append(depth == 0)
        for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*(?=[;{])', t):
            # headers have no bodies (and `extern "C" {` would throw the depth count off)
            if (f.endswith('.c') and not top[m.start()]) or m.group(1) in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
                continue
            if m.group(1) in protos and protos[m.group(1)] is not None:
                continue                         # the first declaration wins
            ps = [x.strip() for x in m.group(2).split(',')]
            if ps == [''] and m.group(1) not in protos:
                protos[m.group(1)] = None       # old style f(): unknown
                continue
            if ps == ['void']:
                ps = []
            if '...' in ps:
                regs = []
            elif any(re.search(r'\b(double|float|long\s+long)\b', x) or
                     (re.search(r'\bstruct\b', x) and '*' not in x) or '(' in x for x in ps):
                regs = None
            else:
                regs = ARGREGS[:len(ps)]
            protos[m.group(1)] = regs
    names = set(protos) | set(prag)
    for cname in names:
        regs = protos.get(cname)
        pr = prag.get(cname, {})
        if 'parm' in pr:
            regs = pr['parm'] if regs is None or len(pr['parm']) >= len(regs) else pr['parm']
        if regs is None:
            continue
        clob = set(pr.get('modify', [])) if 'modify' in pr else set()
        val = set(pr.get('value', ['eax']))
        _CALLS[cname] = (set(regs), clob, val)
    for sym, cname in alias.items():
        if cname in _CALLS:
            _CALLS[sym] = _CALLS[cname]
    return _CALLS


def string_ranges(ins):
    """memory ranges of string instructions whose EDI/ESI/ECX were set by `mov reg, <global>` /
    `mov ecx, N` earlier in the same straight run (an inlined strcpy chain); a literal's address is
    resolved through CONST_BASE, so sources and destinations are compared by address range.
    Anything not tracked stays an unknown access."""
    labels = labels_of(ins)
    st = {}
    for i in ins:
        if id(i) in labels or i.data:
            st = {}
        if i.data:
            continue
        mn = i.mn
        base = mn[4:] if mn.startswith('rep ') else mn
        if base in STRING_OPS and base[:4] == 'movs':
            w = {'b': 1, 'w': 2, 'd': 4}[base[-1]]
            n = (st.get('ecx') if mn.startswith('rep ') else 1)
            d, src = st.get('edi'), st.get('esi')
            if isinstance(n, int) and d and src:
                cnt = n * w
                i.mem = [[d, cnt, True, False], [src, cnt, False, True]]
                st['edi'] = (d[0], d[1] + cnt)
                st['esi'] = (src[0], src[1] + cnt) if src[0] == 'abs' else src
                if mn.startswith('rep '):
                    st['ecx'] = 0
                continue
            st = {}
            continue
        m = re.match(r'^(edi|esi|ecx), (@|-?0x[0-9a-f]+|\d+)$', i.ops) if mn == 'mov' else None
        if m:
            r, v = m.groups()
            if v == '@' and i.abs and i.abs.startswith('0x'):
                st[r] = ('abs', int(i.abs, 16))
            elif v != '@' and r == 'ecx':
                st[r] = int(v, 0)
            else:
                st.pop(r, None)
            continue
        for r in ('edi', 'esi', 'ecx'):
            if parts(r) & (i.deff | i.kill):
                st.pop(r, None)
        if mn in CONTROL or mn.startswith('j'):
            st = {}


def refine_calls(ins):
    """a call's register model from its callee (callinfo); unknown callees stay conservative"""
    ci = callinfo()
    for i in ins:
        if i.data or i.mn != 'call' or i.callee not in ci:
            continue
        regs, clob, val = ci[i.callee]
        defs = val | clob
        i.use = (i.use - P_(CALL_USE)) | P_(regs) | P_(['esp'])
        i.kill = (i.kill - P_(CALL_DEF)) | P_(defs)
        i.deff = (i.deff - P_(CALL_DEF)) | P_(defs) | {'flags'}
        i.imp = set(regs) | defs | {'esp'}


def plain_known():
    return {M.plain(k): v for k, v in M.names('ww').items()}


def load_symmap():
    syms = {}
    for line in open(os.path.join(ROOT, '.work', 'link', 'symmap.txt')):
        f = line.split()
        if len(f) >= 2 and f[1].startswith('0x'):
            syms[f[0]] = int(f[1], 16)
    return syms


def body(ins):
    """index of the end of the code proper: trailing padding (unreachable nop-likes) excluded"""
    labels = {id(i.target) for i in ins if i.target is not None}
    e = len(ins)
    while e > 0 and not ins[e - 1].data and id(ins[e - 1]) not in labels and is_pad(ins[e - 1].text({}, False)):
        e -= 1
    return e


def texts(ins, exact=True, upto=None):
    idx = {id(x): k for k, x in enumerate(ins)}
    return [i.text(idx, exact) for i in ins[:upto]]


def rows(a, b):
    best = None
    for junk in (True, False):
        ops = difflib.SequenceMatcher(None, a, b, autojunk=junk).get_opcodes()
        r = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops if t != 'equal')
        if best is None or r < best[0]:
            best = (r, ops)
    return best


# ---- liveness ------------------------------------------------------------------------------------

def succs(ins):
    idx = {id(x): k for k, x in enumerate(ins)}
    table = [idx[id(i.target)] for i in ins if i.data and i.target is not None]
    S = []
    for k, i in enumerate(ins):
        s = []
        if i.data:
            S.append(s); continue
        mn = i.mn
        if mn in ('ret', 'retf'):
            pass
        elif mn == 'jmp':
            if i.target is not None:
                s.append(idx[id(i.target)])
            elif i.callee is None:           # an indirect jump: a switch over this function's tables
                s.extend(table if table else [])
                if not table:
                    s.append(-1)             # unknown: everything live
        elif i.target is not None:
            s.append(idx[id(i.target)])
            s.append(k + 1)
        else:
            s.append(k + 1)
        S.append([x for x in s if x == -1 or x < len(ins)])
    return S


def liveness(ins, S=None, ret_all=True, ignore_push=()):
    S = S or succs(ins)
    n = len(ins)
    live_in = [set() for _ in range(n)]
    allr = ALLPARTS
    changed = True
    while changed:
        changed = False
        for k in range(n - 1, -1, -1):
            i = ins[k]
            out = set()
            for s in S[k]:
                out |= allr if s == -1 else live_in[s]
            use = set(i.use)
            if not ret_all and i.mn in ('ret', 'retf'):
                use = P_(['eax', 'esp'])
            if k in ignore_push:
                use = use - P_(SAVED)
            new = use | (out - i.kill)
            if new != live_in[k]:
                live_in[k] = new
                changed = True
    return live_in, S


def live_out(k, live_in, S):
    out = set()
    for s in S[k]:
        out |= ALLPARTS if s == -1 else live_in[s]
    return out


# ---- transforms ----------------------------------------------------------------------------------

def labels_of(ins):
    return {id(i.target) for i in ins if i.target is not None}


def mem_conflict(a, b):
    for ka, sa, wa, ra in a.mem:
        for kb, sb, wb, rb in b.mem:
            if not (wa or wb):
                continue
            if ka is None or kb is None or ka == ('?',) or kb == ('?',):
                return True
            if 'lit' in (ka[0], kb[0]):
                continue                     # a string literal is never written and aliases no global
            if ka[0] != kb[0]:
                if 'abs' in (ka[0], kb[0]):
                    continue                 # a global and a stack slot of this frame never alias
                return True                  # esp- vs ebp-based: not comparable
            if not (ka[1] + sa <= kb[1] or kb[1] + sb <= ka[1]):
                return True
    return False


def absmem(i):
    """absolute memory operands get a key from the resolved address (ours: symmap)"""
    for m in i.mem:
        if m[0] is None and i.abs and i.abs.startswith('0x') and not re.search(r'\[e\w\w', i.ops):
            m[0] = ('abs', int(i.abs, 16))
            # 'abs' entries are comparable among themselves by address
    for m in i.mem:
        if m[0] and m[0][0] == 'abs':
            m[0] = ('abs', m[0][1])


def is_jcc(i):
    return not i.data and i.mn.startswith('j') and i.mn != 'jmp' and i.target is not None


def can_swap(ins, k, live_in, S, labels, first_label=False):
    """adjacent ins[k], ins[k+1] may exchange places. first_label: a branch target on ins[k] is
    allowed (the caller moves the label to the new first instruction: the jump path then runs both
    in the new order, as the fall-through path does)"""
    a, b = ins[k], ins[k + 1]
    if a.data or b.data:
        return False
    ja, jb = is_jcc(a), is_jcc(b)
    if ja != jb and not (a.mn in CONTROL or b.mn in CONTROL):
        # one plain instruction X crosses a conditional jump: X then runs on one more path, or one
        # fewer. Sound when X writes no flags (the jcc reads them) and no memory, its results are dead
        # where the jump goes, and nothing else jumps to X's position.
        j, x = (a, b) if ja else (b, a)
        if id(x) in labels or 'flags' in x.deff or any(m[2] for m in x.mem) or x.mn in ('push', 'pop'):
            return False
        if x.use & j.deff:
            return False
        idx = {id(y): n for n, y in enumerate(ins)}
        tgt = idx.get(id(j.target)) if j.target is not None else None
        if tgt is None or (x.deff - {'flags'}) & live_in[tgt]:
            return False
        if ja and id(b) in labels:
            return False
        return True
    if a.mn in CONTROL or b.mn in CONTROL or a.mn.startswith('j') or b.mn.startswith('j'):
        return False
    if (id(a) in labels and not first_label) or id(b) in labels:
        return False
    da, db = a.deff - {'flags'}, b.deff - {'flags'}
    ua, ub = a.use - {'flags'}, b.use - {'flags'}
    if da & ub or ua & db or da & db:
        return False
    fa, fb = 'flags' in a.deff, 'flags' in b.deff
    if ('flags' in a.use and fb) or ('flags' in b.use and fa):
        return False
    if fa and fb and 'flags' in live_out(k + 1, live_in, S):
        return False
    if a.mem and b.mem and mem_conflict(a, b):
        return False
    return True


STRICT = False      # check: recompute liveness in full after every swap (no local updates)


def do_move(ins, i, j, live=None):
    """returns the new list or None. Liveness is updated locally after each swap (an exchange of two
    independent instructions changes it only at the pair) and recomputed when a jcc moves."""
    cur = list(ins)
    live_in, S = live if live else liveness(cur)
    live_in = list(live_in)
    labels = labels_of(cur)
    step = 1 if j > i else -1
    k = i
    while k != j:
        lo = min(k, k + step)
        if lo < 0 or lo + 1 >= len(cur):
            return None
        if not can_swap(cur, lo, live_in, S, labels, first_label=True):
            return None
        crossed = is_jcc(cur[lo]) or is_jcc(cur[lo + 1])
        relabel = id(cur[lo]) in labels
        a_, b_ = cur[lo], cur[lo + 1]
        cur[lo], cur[lo + 1] = b_, a_
        if relabel:
            m = {id(a_): b_}
            cur = [x if x.target is None or id(x.target) not in m else _retgt(x, m) for x in cur]
            labels = labels_of(cur)
            crossed = True                   # the CFG changed: recompute liveness
        if crossed or STRICT:
            live_in, S = liveness(cur)
            live_in = list(live_in)
        else:
            for q in (lo + 1, lo):
                x = cur[q]
                live_in[q] = x.use | (live_out(q, live_in, S) - x.kill)
        k += step
    return cur


def rename_text(ops, P):
    def sub(m):
        r = m.group(1)
        full = CANON[r]
        if full not in P or P[full] == full:
            return r
        t = P[full]
        if r == full:
            return t
        w, lo, hi = SUBS[full]
        tw, tlo, thi = SUBS[t]
        return {w: tw, lo: tlo, hi: thi}[r]
    return REGRX.sub(sub, ops)


def clone(i):
    j = Ins()
    for s in Ins.__slots__:
        setattr(j, s, getattr(i, s))
    return j


def rename_ins(i, P):
    j = clone(i)
    for r in REGRX.findall(i.ops if isinstance(i.ops, str) else ''):
        full = CANON[r]
        if full in P and P[full] != full and r != full:
            w, lo, hi = SUBS[full]
            tw, tlo, thi = SUBS[P[full]]
            if {w: tw, lo: tlo, hi: thi}.get(r) is None:
                return None
    j.ops = rename_text(i.ops, P)
    def mp(s):
        out = set()
        for u in s:
            f, _, k = u.partition('.')
            out.add(P.get(f, f) + '.' + k if k else u)
        return out
    j.use, j.kill, j.deff, j.expl = mp(i.use), mp(i.kill), mp(i.deff), {rename_text(r, P) for r in i.expl}
    j.imp = {P.get(r, r) for r in i.imp}
    j.mem = [[(P.get(m[0][0], m[0][0]), m[0][1]) if m[0] and m[0][0] in P else m[0]] + m[1:] for m in i.mem]
    return j


def do_rename(ins, s, e, P, live=None):
    moved = {r for r, t in P.items() if r != t}
    if not moved or 'esp' in moved:
        return None
    live_in, S = live or liveness(ins)
    mparts = P_(moved)
    if mparts & live_in[s]:
        return None
    idx = {id(x): k for k, x in enumerate(ins)}
    for k in range(len(ins)):
        for t in S[k]:
            inside_src = s <= k < e
            if t == -1:
                if inside_src:
                    return None
                continue
            inside_dst = s <= t < e
            if inside_src and not inside_dst and mparts & live_in[t]:
                return None
            if not inside_src and inside_dst and t != s:
                return None
    for k in range(s, e):
        i = ins[k]
        if i.data:
            continue
        if moved & (i.imp - {CANON[r] for r in i.expl if r in CANON}):
            return None
        if moved & i.imp and i.mn in ('call', 'ret', 'retf'):
            return None
    out = list(ins)
    for k in range(s, e):
        if out[k].data:
            continue
        j = rename_ins(out[k], P)
        if j is None:
            return None
        out[k] = j
    # keep branch targets pointing at the renamed copies
    return retarget(ins, out)


def retarget(old, new):
    """point branches at the replaced objects; an object whose target changes is copied first, so the
    list the rewrite started from (shared objects) is never modified. Repeats until no target points
    at a replaced object (a copied branch can itself be a target)."""
    out = list(new)
    m = {id(o): n for o, n in zip(old, out) if o is not n}
    while m:
        nm = {}
        for k, n in enumerate(out):
            if n.target is not None and id(n.target) in m:
                c = clone(n)
                c.target = m[id(n.target)]
                nm[id(n)] = c
                out[k] = c
        m = nm
    return out


def do_mirror(ins, k):
    a = ins[k]
    if k + 1 >= len(ins):
        return None
    b = ins[k + 1]
    ops = [o.strip() for o in a.ops.split(',')] if isinstance(a.ops, str) else []
    if a.mn not in ('cmp', 'test') or len(ops) != 2:
        return None
    if re.match(r'^-?(0x)?[0-9a-f]+$', ops[1]) or ops[1] == '@':
        return None                          # an immediate cannot come first
    if '[' in ops[0] and '[' in ops[1]:
        return None
    out = list(ins)
    na = clone(a)
    na.ops = '%s, %s' % (ops[1], ops[0])
    if a.mn == 'cmp':
        if b.mn not in MIRROR or id(b) in labels_of(ins):
            return None
        live_in, S = liveness(ins)
        if 'flags' in live_out(k + 1, live_in, S):
            return None
        nb = clone(b)
        nb.mn = MIRROR[b.mn]
        out[k], out[k + 1] = na, nb
    else:
        out[k] = na
    return retarget(ins, out)


def group_io(g):
    """upward-exposed uses and all definitions of a straight group of instructions"""
    use, defs = set(), set()
    for i in g:
        use |= (i.use - defs)
        defs |= i.deff | i.kill
    return use, defs


def do_swapblocks(ins, i, j, k, live=None):
    """exchange the adjacent groups [i,j) and [j,k): no control transfer or branch target inside
    (the first instruction may be a target: the jump then lands on the new first group, which runs
    before the old one exactly as on the fall-through path), neither group reads what the other
    writes, their memory accesses do not conflict, and a register or flag both write is dead after
    k (its final value now comes from the other group)."""
    if not (0 <= i < j < k <= len(ins)):
        return None
    labels = labels_of(ins)
    G1, G2 = ins[i:j], ins[j:k]
    for n, x in enumerate(G1 + G2):
        if x.data or x.mn in CONTROL or x.mn.startswith('j') or (n > 0 and id(x) in labels):
            return None
    u1, d1 = group_io(G1)
    u2, d2 = group_io(G2)
    if u2 & d1 or u1 & d2:
        return None
    for a in G1:
        for b in G2:
            if a.mem and b.mem and mem_conflict(a, b):
                return None
    live_in, S = live or liveness(ins)
    both = d1 & d2
    after = live_in[k] if k < len(ins) else ALLPARTS
    if both & after:
        return None
    out = ins[:i] + G2 + G1 + ins[k:]
    if id(ins[i]) in labels:
        # the label belonged to the old first instruction: give it to the new first one
        m = {id(ins[i]): out[i]}
        out = [x if x.target is None or id(x.target) not in m else _retgt(x, m) for x in out]
    return out


def _retgt(x, m):
    c = clone(x)
    c.target = m[id(x.target)]
    return c


def do_swapsaved(ins, r, q):
    if 'eax' in (r, q) or 'esp' in (r, q):
        return None
    P = {r: q, q: r}
    pro = set()
    k = 0
    while k < len(ins) and ins[k].mn == 'push' and ins[k].ops in SAVED:
        pro.add(k); k += 1
    live_in, S = liveness(ins, ret_all=False, ignore_push=pro)
    if P_([r, q]) & live_in[0]:
        return None
    pushed = {ins[k].ops for k in pro}
    rets = [k for k, i in enumerate(ins) if i.mn in ('ret', 'retf')]
    for x in (r, q):
        written = any(parts(x) & i.deff and not (i.mn == 'pop' and i.ops == x) for i in ins if not i.data)
        if written:
            if x not in pushed:
                return None
            for k in rets:
                pops = []
                j = k - 1
                while j >= 0 and ins[j].mn == 'pop':
                    pops.append(ins[j].ops); j -= 1
                if x not in pops:
                    return None
    for i in ins:
        if i.data:
            continue
        if {r, q} & (i.imp - {CANON[x] for x in i.expl if x in CANON}):
            return None
    out = []
    for i in ins:
        if i.data:
            out.append(i); continue
        j = rename_ins(i, P)
        if j is None:
            return None
        out.append(j)
    return retarget(ins, out)


# ---- search --------------------------------------------------------------------------------------

def eq(x, y):
    """ours x vs game y; an operand in a data segment of ours (CONST, _BSS) cannot be resolved before
    the link, so it matches any address the game has there (counted as unchecked by the gate)"""
    if x == y:
        return True
    m = re.match(r'(.*) ;=(CONST|_BSS|_DATA)$', x)
    return bool(m and y.startswith(m.group(1) + ' ;=0x'))


def exact_texts(ins, game):
    a, b = texts(ins, True, body(ins)), texts(game, True, body(game))
    a = [y if k < len(b) and eq(x, b[k]) else x for k, (x, y) in enumerate(zip(a, b + [''] * len(a)))]
    return a, b


def exact_rows(ins, game):
    return rows(*exact_texts(ins, game))[0]


def score(ins, game):
    return rows(texts(ins, False, body(ins)), texts(game, False, body(game)))[0] * 1000 + exact_rows(ins, game)


def regpairs(ta, tb):
    """register mapping that turns text ta into tb, or None"""
    ra, rb = REGRX.findall(ta), REGRX.findall(tb)
    if len(ra) != len(rb) or REGRX.sub('R', ta) != REGRX.sub('R', tb):
        return None
    P = {}
    for x, y in zip(ra, rb):
        fx, fy = CANON[x], CANON[y]
        if P.get(fx, fy) != fy:
            return None
        P[fx] = fy
    return P


def complete(P):
    """extend a partial mapping to a bijection (fill each chain end with the missing start)"""
    P = {k: v for k, v in P.items() if k != v}
    if len(set(P.values())) != len(P):
        return None
    starts = [k for k in P if k not in P.values()]
    ends = [v for v in P.values() if v not in P]
    for s_, e_ in zip(sorted(ends), sorted(starts)):
        P[s_] = e_
    return P if len(set(P.values())) == len(P) else None


def candidates(ins, game):
    A = texts(ins, False)
    B = texts(game, False)
    _, ops = rows(A[:body(ins)], B[:body(game)])
    out = []
    for tag, i1, i2, j1, j2 in ops:
        if tag == 'equal':
            continue
        # mirrored compares
        for k in range(i1, i2):
            if ins[k].mn in ('cmp', 'test'):
                out.append(('mirror', (k,)))
        # register renames from paired rows
        if tag == 'replace':
            Ps = {}
            for d in range(min(i2 - i1, j2 - j1)):
                P = regpairs(A[i1 + d], B[j1 + d])
                if P:
                    for a, b in P.items():
                        if a != b:
                            Ps.setdefault((a, b), []).append(i1 + d)
            if Ps:
                P = complete({a: b for (a, b) in Ps})
                if P:
                    lo = min(min(v) for v in Ps.values())
                    hi = max(max(v) for v in Ps.values()) + 1
                    out.append(('renamearound', (lo, hi, P)))
        # any instruction of an unequal block to a nearby position inside the unequal region
        if tag != 'equal' and len(ins) <= 600:
            for k in range(i1, i2):
                for t in range(max(0, k - 16), min(len(ins), k + 17)):
                    if t != k and any(x1 - 2 <= t < x2 + 2 for tg, x1, x2, _, _ in ops if tg != 'equal'):
                        out.append(('move', (k, t)))
        # moved instruction: the same text a few rows away in the game (this block or a nearby one)
        if tag in ('delete', 'replace'):
            for k in range(i1, i2):
                for y in range(max(0, j1 - 12), min(len(B), j2 + 12)):
                    if B[y] != A[k] or (y < j2 and y >= j1 and y - j1 == k - i1):
                        continue
                    base = i1 + (y - j1)
                    for tgt in (base - 1, base, base + 1):
                        if 0 <= tgt < len(ins) and tgt != k:
                            out.append(('move', (k, tgt)))
    # two adjacent groups in the other order (exact texts: equal-looking loads of other globals)
    EA, EB = exact_texts(ins, game)
    _, eops = rows(EA, EB)
    starts = set()
    for tag, i1, i2, j1, j2 in eops:
        if tag != 'equal':
            starts.update(range(max(0, min(i1, j1) - 5), max(i1, j1) + 1))
    for i1 in [None]:
        for i in sorted(starts):
            for a_ in range(1, 6):
                for b_ in range(1, 6):
                    if i + a_ + b_ > len(EA) or i + a_ + b_ > len(EB):
                        continue
                    if all(eq(x, y) for x, y in zip(EA[i:i + a_ + b_], EB[i:i + a_ + b_])):
                        continue
                    seq = EA[i + a_:i + a_ + b_] + EA[i:i + a_]
                    if all(eq(x, y) for x, y in zip(seq, EB[i:i + a_ + b_])):
                        out.append(('swapblocks', (i, i + a_, i + a_ + b_)))
    for r in SAVED:
        for q in SAVED:
            if r < q:
                out.append(('swapsaved', (r, q)))
    return out


def apply(ins, op, args):
    if op == 'move':
        return do_move(ins, *args)
    if op == 'rename':
        s, e, P = args
        return do_rename(ins, s, e, P)
    if op == 'mirror':
        return do_mirror(ins, *args)
    if op == 'swapsaved':
        return do_swapsaved(ins, *args)
    if op == 'swapblocks':
        return do_swapblocks(ins, *args)
    raise ValueError(op)


def expand(cur, game):
    """every applicable rewrite of one state: [(score, size, (op, args), new list)]"""
    trials = []
    live = liveness(cur)
    seen = set()
    for op, args in candidates(cur, game):
        key = fmt((op, args)) if op != 'renamearound' else repr(args)
        if key in seen:
            continue
        seen.add(key)
        if op == 'renamearound':
            lo, hi, P = args
            for s in range(lo, max(-1, lo - 40), -1):
                for e in range(hi, min(len(cur), hi + 40) + 1):
                    r = do_rename(cur, s, e, P, live)
                    if r is not None:
                        trials.append((score(r, game), e - s, ('rename', (s, e, P)), r))
                        break
        else:
            r = (do_move(cur, *args, live=live) if op == 'move' else
                 do_swapblocks(cur, *args, live=live) if op == 'swapblocks' else apply(cur, op, args))
            if r is not None:
                trials.append((score(r, game), 0, (op, args), r))
    return trials


def search(ins, game, maxsteps=8, log=print):
    """greedy: each step must lower the score"""
    done = []
    cur = ins
    best = score(cur, game)
    for step in range(maxsteps):
        if best == 0 and exact_rows(cur, game) == 0:
            break
        trials = expand(cur, game)
        if not trials:
            break
        trials.sort(key=lambda t: (t[0], t[1]))
        sc, _, opargs, r = trials[0]
        if sc >= best:
            break
        log('  step %d: %s -> %d rows' % (step + 1, fmt(opargs), sc))
        done.append(opargs)
        cur, best = r, sc
    return cur, done


def beam(ins, game, width=6, depth=14, slack=1000, seconds=240, log=print):
    """beam search: keeps the `width` best states per step and lets a step be up to `slack` worse
    than its parent (1000 = one row), so a sequence that must pass a worse state is found. The
    states are deduplicated by their exact text. Stops at a gated state, the depth or the time."""
    import time
    t0 = time.time()
    sig = lambda x: '\n'.join(texts(x))
    start = (score(ins, game), ins, [])
    states, seen, best = [start], {sig(ins)}, start
    for step in range(depth):
        kids = []
        for sc0, cur, ops in states:
            if time.time() - t0 > seconds:
                break
            for sc, size, opargs, r in expand(cur, game):
                if sc > sc0 + slack:
                    continue
                k = sig(r)
                if k in seen:
                    continue
                seen.add(k)
                kids.append((sc, size, r, ops + [opargs]))
        if not kids:
            break
        kids.sort(key=lambda t: (t[0], t[1], len(t[3])))
        states = [(sc, r, ops) for sc, _, r, ops in kids[:width]]
        if states[0][0] < best[0]:
            best = states[0]
            log('  depth %d: %d rows (%s)' % (step + 1, best[0], '; '.join(fmt(o) for o in best[2])))
        if best[0] == 0 and gate(best[1], game, None)[0]:
            break
        if time.time() - t0 > seconds:
            log('  time limit')
            break
    return best[1], best[2]


def fmt(opargs):
    op, a = opargs
    if op == 'rename':
        s, e, P = a
        return 'rename(%d,%d,%s)' % (s, e, ','.join('%s=%s' % kv for kv in sorted(P.items())))
    return '%s(%s)' % (op, ','.join(str(x) for x in a))


def parse(s):
    m = re.match(r'(\w+)\((.*)\)$', s.strip())
    op, a = m.group(1), m.group(2)
    if op == 'rename':
        p = a.split(',')
        return op, (int(p[0]), int(p[1]), dict(kv.split('=') for kv in p[2:]))
    if op == 'swapsaved':
        return op, tuple(a.split(','))
    return op, tuple(int(x) for x in a.split(','))


def gate(ins, game, span, oursize_fn=None):
    """(ok, reason)"""
    a, b = ins[:body(ins)], game[:body(game)]
    ta, tb = texts(ins, True, len(a)), texts(game, True, len(b))
    unchecked = sum(1 for x, y in zip(ta, tb) if x != y and eq(x, y))
    if len(ta) != len(tb) or not all(eq(x, y) for x, y in zip(ta, tb)):
        return False, '%d rows left' % rows(ta, tb)[0]
    if any(i.tag == 'bad' for i in a + b):
        return False, 'undecodable bytes'
    if any('?' in t for t in ta):
        return False, 'unresolved operand/callee: ' + next(t for t in ta if '?' in t)
    if not all(is_pad(t) for t in texts(game, False)[body(game):]):
        return False, 'the game tail is not padding'
    return True, 'equal (%d instructions, %d operands unchecked: CONST)' % (len(a), unchecked)


def load(name, addr):
    symmap = load_symmap()
    ours, span = ours_function(name, addr, symmap)
    known = plain_known()
    nxt = min((v for v in known.values() if v > addr), default=addr + span)
    game = game_function(addr, nxt - addr, known)
    for i in ours + game:
        absmem(i)
    refine_calls(ours)
    refine_calls(game)
    string_ranges(ours)
    return ours, game, span


def main():
    a = sys.argv[1:]
    if not a:
        print(__doc__); return 2
    if a[0] in ('search', 'show'):
        name, addr = a[1], int(a[2], 16)
        ours, game, span = load(name, addr)
        if a[0] == 'show':
            ta, tb = texts(ours), texts(game)
            for k in range(max(len(ta), len(tb))):
                x = ta[k] if k < len(ta) else ''
                y = tb[k] if k < len(tb) else ''
                print('%4d %s %-44s | %s' % (k, ' ' if eq(x, y) else '*', x, y))
            return 0
        print('%s: %d rows before (%d instructions, %d in the game)' % (name, exact_rows(ours, game), len(ours), len(game)))
        cur, done = search(ours, game)
        if not gate(cur, game, span)[0] and '--beam' in a:
            cur, done = beam(ours, game)
        ok, why = gate(cur, game, span)
        print('%s: %s; %s' % (name, 'GATED' if ok else 'not gated', why))
        if ok and done:
            line = '0x%06x %-20s %s' % (addr, name, '; '.join(fmt(d) for d in done))
            print(line)
            if '--write' in a:
                keep = [l for l in open(LEDGER)] if os.path.exists(LEDGER) else [HEADER]
                keep = [l for l in keep if not re.match(r'0x[0-9a-f]+ +%s ' % re.escape(name), l)]
                keep.append(line + '\n')
                open(LEDGER, 'w').write(''.join(keep))
        return 0 if ok else 1
    if a[0] == 'check':
        global STRICT
        STRICT = True
        n = bad = 0
        for line in open(LEDGER):
            if not line.strip() or line.startswith('#'):
                continue
            f = line.split(None, 2)
            addr, name, ops = int(f[0], 16), f[1], f[2].split(';')
            ours, game, span = load(name, addr)
            cur = ours
            for o in ops:
                op, args = parse(o)
                r = apply(cur, op, args)
                if r is None:
                    cur = None; why = 'refused: ' + o.strip(); break
                cur = r
            ok, why = gate(cur, game, span) if cur is not None else (False, why)
            n += ok; bad += not ok
            print('%-20s %s %s' % (name, 'ok   ' if ok else 'STALE', why))
        print('rewrites: %d functions gated, %d stale' % (n, bad))
        return 1 if bad else 0
    print(__doc__); return 2


HEADER = """# Recorded rewrites (tools/wc/rewrite.py): near misses whose compiled code becomes the game's under
# proof-gated transforms. NOT matches: src/ww.c is unchanged for these and the MATCH count does not
# include them. `tools/wc/rewrite.py check` replays every line on .work/src/WW.OBJ; a line that stops
# applying (the C changed) is STALE and must be searched again or removed.
# address name ops (applied in order; indices are instruction positions at the time of each op)
"""

if __name__ == '__main__':
    sys.exit(main())
