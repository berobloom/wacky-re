#!/usr/bin/env python3
"""wcperm.py: run decomp-permuter (github.com/simonlindholm/decomp-permuter, MIT) on a ww.c near miss,
with WCC386 9.5b in wcc95emu as its compiler and the game's bytes as its target. The port of redcat's
wcperm.py (tools/wc/wcperm.py there, wcc386 10.5); what astperm.py does not cover: the upstream
permuter's own driver (parallel workers, --stop-on-zero, --best-only, output-* candidates), where
astperm reuses only its randomization passes inside permlib's batched walk (cheaper per try here:
candidates share a whole-file compile, but the walk and pass set are astperm's own).

usage:
  wcperm.py setup SRC.c FUNC 0xADDR 0xEND [--alone]
                                              make .work/perm/FUNC[.N]/ (base.c, target.o, compile.sh,
                                              settings.toml, module/SRC.c snapshot, header.h for --alone)
  wcperm.py cc [--module M.c --func F | --header H --func F] IN.c -o OUT.obj
                                              (compile.sh) one candidate: FUNC's body from IN.c in place
                                              of FUNC in a copy of M.c, or IN.c under header.h alone
  wcperm.py objdump --func F FILE             (objdump_command) list FILE as objdump -d text
  wcperm.py run [--hours H] [--jobs N] [--alone] SRC.c:FUNC:0xADDR:0xEND ...
                                              setup + permuter (at most H hours, stops on a match), then
                                              every kept candidate recounted with fndiff.py into rows.txt

In place by default: a function can compile differently depending on what follows it in ww.c
(permlib's compile_round appends copies after the original for the same reason), so an alone score
optimises the wrong target; --alone is the fast scouting mode, but verify a winner in place before
believing it: `wcperm.py cc --module src/ww.c --func F CAND.c -o OUT.obj` then fndiff (astperm/permlib
already score in place, batched).

The permuter's own score (5 per register field, 100 per inserted instruction) is not fndiff's row
count, so `run` recounts every output-* candidate and writes rows.txt best first. decomp-permuter
scores 32-bit ELF objects with GNU objdump; neither fits, so this file stands in for both ends:
target.o is a bare ELF header (e_machine 3) carrying addr/end, `objdump` lists the game's bytes from
.work/le/ww.obj1.bin; a candidate is listed from its OMF object with fixup bytes masked (fndiff's
normalisation). base.c is the function, the externs and struct definitions it uses lifted from the
module (ww.c declares its globals throughout), and `typedef int T;` stand-ins for the typedef names
it uses (pycparser needs them; in-place cc compiles the module itself, alone cc uses header.h).
"""
import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, HERE)
PY = os.path.join(ROOT, '.work/venv/bin/python')
PERMUTER = os.path.join(ROOT, '.work/decomp-permuter/permuter.py')
WCCSH = os.path.join(ROOT, 'tools/wc/wcc.sh')
WC = os.path.join(ROOT, '.work/toolchains/inst/WC95B')
OPTS = ['-s', '-3r', '-oneatx']
MARK = b'WCPERM'
WATCOM_WORDS = re.compile(r'\b(?:__interrupt|__far|__near|__huge|__pascal|__cdecl|__loadds|__saveregs|_Packed|__export)\b\s*')


def func_span(src, func):
    """(start, end) of FUNC's definition in SRC text: signature line to the matching close brace.
    A prototype or call cannot match: stops at ';' before '{'."""
    # First try the original regex (fast path for simple cases)
    m = re.search(r'^[A-Za-z_][^\n;]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(func), src, re.M)
    if m:
        i, depth = m.end(), 1
        while depth:
            depth += {'{': 1, '}': -1}.get(src[i], 0)
            i += 1
        return m.start(), i
    # Fallback: find the function definition in original source (second occurrence after prototype)
    # Search for 'return_type func(' pattern
    pattern = r'\b[A-Za-z_][\w\s*]*\b%s\s*\(' % re.escape(func)
    matches = list(re.finditer(pattern, src))
    for m in matches:
        # Check if this is a definition (has { before ;) or prototype
        after_paren = src[m.end():]
        # Find the next { or ;
        brace_pos = after_paren.find('{')
        semi_pos = after_paren.find(';')
        if brace_pos >= 0 and (semi_pos < 0 or brace_pos < semi_pos):
            # This is a definition - find the matching }
            # First find the opening {
            abs_brace = m.end() + brace_pos
            i, depth = abs_brace + 1, 1
            while depth and i < len(src):
                depth += {'{': 1, '}': -1}.get(src[i], 0)
                i += 1
            return m.start(), i
    raise SystemExit('wcperm: definition of %s not found' % func)


def cname_of(src, func):
    """the C name of the definition: FUNC, or an alias `#pragma aux X "FUNC_"` that is defined"""
    for cn in [func] + re.findall(r'#pragma aux (\w+) "%s_"' % re.escape(func), src):
        try:
            func_span(src, cn)
            return cn
        except SystemExit:
            continue
    raise SystemExit('wcperm: definition of %s not found' % func)


def top_lines(src):
    return [l for l in src.splitlines() if l[:1] and not l[:1].isspace()]


KEYWORDS = {'if', 'else', 'while', 'for', 'do', 'switch', 'return', 'break', 'continue', 'sizeof',
            'case', 'default', 'goto', 'struct', 'union', 'enum', 'typedef', 'const', 'volatile',
            'static', 'extern', 'register', 'unsigned', 'signed', 'short', 'long', 'char', 'int',
            'void', 'float', 'double'}


def typedef_names(src):
    return {n for n in (set(re.findall(r'typedef\s[^;{]*?\b(\w+)\s*;', src))
                        | set(re.findall(r'\}\s*(\w+)\s*;', src))) if n not in KEYWORDS}


def externs(idents, src):
    """plain column-0 declarations `[extern|static] TYPE a, b[N], *c [= init];` naming a used global,
    re-emitted as extern lines (the permuter fails on names it cannot type)"""
    out = []
    for line in top_lines(src):
        line = WATCOM_WORDS.sub('', line.split('/*')[0].split('//')[0]).strip().rstrip(';')
        m = re.match(r'(?:extern\s+|static\s+)?((?:(?:unsigned|signed|short|long|char|int|volatile|const|struct\s+\w+|enum\s+\w+|[A-Z]\w*)\s+)+)'
                     r'((?:\*\s*)?\w+(?:\s*\[[^\]]*\])?(?:\s*,\s*(?:\*\s*)?\w+(?:\s*\[[^\]]*\])?)*)$', line)
        if not m:
            continue
        parts = [p.strip() for p in m.group(2).split(',')]
        if idents & {re.sub(r'[\s*]|\[.*', '', p) for p in parts}:
            out.append('extern %s%s;' % (m.group(1), ', '.join(parts)))
    return out


STRUCT = re.compile(r'^struct\s+(\w+)\s*\{.*?^\};', re.M | re.S)


def struct_defs(src):
    """{tag: (start, text)} for SRC's column-0 struct definitions, by brace matching (the regex
    form can be swallowed whole by an earlier definition whose body has a column-0 `}` line)"""
    out = {}
    for m in re.finditer(r'^struct\s+(\w+)\s*\{', src, re.M):
        i, depth = m.end(), 1
        while depth and i < len(src):
            depth += {'{': 1, '}': -1}.get(src[i], 0)
            i += 1
        if depth == 0 and src[i:i + 1] == ';':
            packed = re.findall(r'#pragma pack\((\d*)\)', src[max(0, m.start() - 400):m.start()])
            out[m.group(1)] = (m.start(), src[m.start():i + 1], bool(packed and packed[-1]))
    return out


def structs(text, src):
    """struct definitions SRC gives for the tags TEXT names, and the tags those name, in order"""
    defs = struct_defs(src)
    want, todo = set(), set(re.findall(r'\bstruct\s+(\w+)', text))
    while todo:
        t = todo.pop()
        if t in defs and t not in want:
            want.add(t)
            todo |= set(re.findall(r'\bstruct\s+(\w+)', defs[t][1]))
    out = []
    for t in sorted(want, key=lambda t: defs[t][0]):
        txt = re.sub(r'/\*.*?\*/', '', defs[t][1], flags=re.S)
        out.append('#pragma pack(1)\n%s\n#pragma pack()' % txt if defs[t][2] else txt)
    return out


def macros_for(body, src):
    """SRC's column-0 object-like and function-like #defines that BODY uses (and the ones those
    use), in source order: alone mode has no ww.c, so `CR->f04` must find its macro in header.h"""
    defs = {}
    for k, m in enumerate(re.finditer(r'^#define\s+(\w+)(.*(?:\\\n.*)*)$', src, re.M)):
        defs.setdefault(m.group(1), (k, m.group(0)))
    want, todo = set(), set(re.findall(r'\b\w+\b', body)) & set(defs)
    while todo:
        t = todo.pop()
        if t not in want:
            want.add(t)
            todo |= set(re.findall(r'\b\w+\b', defs[t][1].split(None, 2)[-1])) & set(defs)
    return [defs[t][1] for t in sorted(want, key=lambda t: defs[t][0])]


def stubs_for(body, src):
    ext = externs(set(re.findall(r'\b\w+\b', body)), src)
    strs = structs(body + '\n'.join(ext), src)
    return strs, ext


def setup(a):
    src = open(a.src).read()
    cn = cname_of(src, a.func)
    s, e = func_span(src, cn)
    body = src[s:e]
    d, k = os.path.join(ROOT, '.work', 'perm', a.func), 1
    while os.path.exists(d):            # a new directory per setup: earlier outputs stay where they are
        k += 1
        d = os.path.join(ROOT, '.work', 'perm', '%s.%d' % (a.func, k))
    os.makedirs(d)
    strs, ext = stubs_for(body, src)
    clib_types = {'FILE', 'size_t', 'fpos_t', 'time_t', 'clock_t', 'div_t', 'ldiv_t', 'va_list', 'wchar_t'}
    used = set(re.findall(r'\b\w+\b', body + '\n'.join(ext))) & (typedef_names(src) | clib_types)
    stubs = ''.join('typedef int %s;\n' % t for t in sorted(used))
    stubs += ''.join(x + '\n' for x in strs) + ''.join(x + '\n' for x in ext)
    open(os.path.join(d, 'base.c'), 'w').write(stubs + WATCOM_WORDS.sub('', body) + '\n')
    # alone mode's header: the same structs/externs (no typedef-int stand-ins: real types must compile)
    plain_typedefs = [l for l in top_lines(src) if l.startswith('typedef ') and l.rstrip().endswith(';')]
    open(os.path.join(d, 'header.h'), 'w').write(
        ''.join(x + '\n' for x in plain_typedefs + strs + ext + macros_for(body, src)))
    hdr = bytearray(52)
    hdr[0:4] = b'\x7fELF'
    hdr[4], hdr[5], hdr[6] = 1, 1, 1
    struct.pack_into('<H', hdr, 18, 3)
    open(os.path.join(d, 'target.o'), 'wb').write(bytes(hdr) + MARK + json.dumps(
        dict(addr=a.addr if isinstance(a.addr, int) else int(a.addr, 0),
             end=a.end if isinstance(a.end, int) else int(a.end, 0), func=a.func, cname=cn)).encode())
    me = os.path.abspath(__file__)
    if a.alone:
        extra = ' --header %s --func %s' % (os.path.join(d, 'header.h'), a.func)
    else:
        os.makedirs(os.path.join(d, 'module'))
        module = os.path.join(d, 'module', os.path.basename(a.src))
        shutil.copyfile(a.src, module)   # snapshot: src/ may change while the run goes on
        extra = ' --module %s --func %s' % (module, cn)
    open(os.path.join(d, 'compile.sh'), 'w').write('#!/bin/bash\nexec %s %s cc%s "$@"\n' % (PY, me, extra))
    os.chmod(os.path.join(d, 'compile.sh'), 0o755)
    open(os.path.join(d, 'settings.toml'), 'w').write(
        'func_name = "%s"\ncompiler_type = "base"\nobjdump_command = "%s %s objdump --func %s"\n'
        % (a.func, PY, me, a.func))
    print(d)
    return d


def module_of(d):
    m = os.path.join(d, 'module')
    return os.path.join(m, os.listdir(m)[0]) if os.path.isdir(m) else None


def rows_of(c_file, func, addr, cname=None, module=None, header=None):
    obj = c_file + '.obj'
    if cc(argparse.Namespace(input=c_file, o=obj, module=module, header=header, func=cname or func)):
        return None
    r = subprocess.run([PY, os.path.join(HERE, 'fndiff.py'), 'ww', obj, func + '_', hex(addr)],
                       capture_output=True, text=True)
    m = re.search(r', (\d+) instruction diffs', r.stdout)
    return int(m.group(1)) if m else None


def run(a):
    import signal
    os.nice(19)                         # lowest priority, inherited by the permuter and every compile
    for job in a.jobs_:
        src, func, addr, end = job.split(':')
        addr, end = int(addr, 0), int(end, 0)
        d = setup(argparse.Namespace(src=src, func=func, addr=addr, end=end, alone=a.alone))
        meta = json.loads(open(os.path.join(d, 'target.o'), 'rb').read().split(MARK)[1])
        cn = meta['cname']
        module = module_of(d)
        header = os.path.join(d, 'header.h') if a.alone else None
        base = rows_of(os.path.join(d, 'base.c'), func, addr, cn, module, header)
        print('%s: base %s rows; permuter for at most %g h%s' % (func, base, a.hours,
                                                                 ' (alone)' if a.alone else ''), flush=True)
        with open(d + '.log', 'w') as log:
            p = subprocess.Popen([PY, PERMUTER, d, '-j', str(a.jobs), '--stop-on-zero', '--best-only'],
                                 cwd=os.path.dirname(PERMUTER), stdout=log, stderr=subprocess.STDOUT,
                                 start_new_session=True)
            try:
                p.wait(timeout=a.hours * 3600)
            except subprocess.TimeoutExpired:
                os.killpg(p.pid, signal.SIGINT)         # the permuter's workers are in its process group
                try:
                    p.wait(timeout=60)
                except subprocess.TimeoutExpired:
                    os.killpg(p.pid, signal.SIGKILL)
                    p.wait()
        found = []
        for o in sorted(x for x in os.listdir(d) if x.startswith('output-')):
            n = rows_of(os.path.join(d, o, 'source.c'), func, addr, cn, module, header)
            if n is not None:
                found.append((n, o))
        found.sort(key=lambda t: (t[0], t[1]))
        with open(os.path.join(d, 'rows.txt'), 'w') as f:
            f.write('base %s\n' % base)
            f.writelines('%d %s\n' % t for t in found)
        best = found[0] if found else None
        print('%s: %d candidates; best %s (base %s); %s' % (
            func, len(found), '%d rows, %s' % best if best else '-', base, os.path.join(d, 'rows.txt')), flush=True)


def cc(a):
    text = open(a.input).read()
    work = tempfile.mkdtemp(prefix='wcperm.', dir=os.path.join(ROOT, '.work', 'perm'))
    try:
        if getattr(a, 'module', None):
            mod_text = open(a.module).read()
            ms, me_ = func_span(mod_text, a.func)
            ns, ne = func_span(text, a.func)
            new = mod_text[ms:mod_text.index('{', ms)] + text[text.index('{', ns):ne]  # body only: signature stays
            path = os.path.join(work, 'WW.C')
            open(path, 'w').write(mod_text[:ms] + new + mod_text[me_:])
        else:
            text = STRUCT.sub('', text)          # header.h defines them; base.c repeats them for the permuter
            typedefs = set(re.findall(r'typedef\s[^;{]*?\b(\w+)\s*;', text))
            text = '\n'.join(l for l in text.splitlines()
                             if not (l.startswith('typedef ') and set(re.findall(r'\b(\w+)\s*;', l)) & typedefs
                                     and 'typedef int' in l))
            shutil.copyfile(a.header, os.path.join(work, 'header.h'))   # the emulator cannot open host paths
            path = os.path.join(work, 'p.c')
            open(path, 'w').write('#include <stdio.h>\n#include <conio.h>\n#include <dos.h>\n#include <i86.h>\n#include <string.h>\n#include <stdlib.h>\n#include "header.h"\n%s\n' % text)
        env = dict(os.environ, WCC_EMU='1')
        r = subprocess.run([WCCSH, WC, work, os.path.basename(path)] + OPTS,
                           capture_output=True, text=True, env=env)
        obj = os.path.join(work, os.path.splitext(os.path.basename(path))[0] + '.OBJ')
        if not os.path.exists(obj):
            obj = obj[:-4] + '.obj'
        if not os.path.exists(obj):
            sys.stderr.write('wcperm: compile failed\n%s\n' % (r.stdout + r.stderr)[-2000:])
            return 1
        shutil.copyfile(obj, a.o)
        return 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


def listing(a):
    import capstone
    import libmatch as L
    import objmatch as M
    from fndiff import norm
    if not os.path.exists(a.file):
        return 1
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    data = open(a.file, 'rb').read()
    if data.startswith(b'\x7fELF'):
        meta = json.loads(data[data.index(MARK) + len(MARK):])
        meta_le = json.load(open(os.path.join(ROOT, '.work', 'le', 'ww.json')))
        code = open(os.path.join(ROOT, '.work', 'le', 'ww.obj1.bin'), 'rb').read()
        cbase = meta_le['objects'][0]['base']
        buf, vma = code[meta['addr'] - cbase:meta['end'] - cbase], meta['addr']
    else:
        (_, recs), = list(L.modules(data))
        segs = L.code_of(recs)
        pubs = sorted(p for p in M.publics(recs) if p[0] in segs)
        hit = [p for p in pubs if M.plain(p[2]) == a.func or p[2] == a.func]
        if not hit:
            return 1
        seg, off, _ = hit[0]
        end = next((q[1] for q in pubs if q[0] == seg and q[1] > off), len(segs[seg][0]))
        raw, mask = segs[seg]
        buf, vma = bytes(b if not mask[off + k] else 0x90 for k, b in enumerate(raw[off:end])), 0
    out = ['%s:     file format wcperm' % a.file]
    for i in md.disasm(buf, vma):
        t = norm(i.mnemonic + ' ' + i.op_str).split(' ', 1)
        # objdump's layout: "addr:\tmnemonic\targs"; jump targets as offsets from the function start
        args = t[1] if len(t) > 1 else ''
        if i.mnemonic.startswith('j') or i.mnemonic in ('call', 'loop'):
            args = re.sub(r'0x[0-9a-f]+|@', lambda m: m.group(0) if m.group(0) == '@' else hex(int(m.group(0), 16) - vma), args)
        out.append('%8x:\t%s\t%s' % (i.address - vma, t[0], args))
    print('\n'.join(out))
    return 0


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    s = sub.add_parser('setup')
    s.add_argument('src')
    s.add_argument('func')
    s.add_argument('addr')
    s.add_argument('end')
    s.add_argument('--alone', action='store_true')
    c = sub.add_parser('cc')
    c.add_argument('--module')
    c.add_argument('--header')
    c.add_argument('--func', required=True)
    c.add_argument('input')
    c.add_argument('-o', required=True)
    o = sub.add_parser('objdump')
    o.add_argument('--func', required=True)
    o.add_argument('file')
    r = sub.add_parser('run')
    r.add_argument('jobs_', nargs='+', metavar='SRC.c:FUNC:0xADDR:0xEND')
    r.add_argument('--hours', type=float, default=1.0)
    r.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) - 1))
    r.add_argument('--alone', action='store_true')
    a = ap.parse_args()
    if a.cmd == 'setup':
        return setup(a)
    if a.cmd == 'cc':
        return cc(a)
    if a.cmd == 'run':
        return run(a)
    return listing(a)


if __name__ == '__main__':
    sys.exit(main() or 0)