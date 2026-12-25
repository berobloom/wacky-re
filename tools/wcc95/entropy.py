#!/usr/bin/env python3
"""entropy.py: does WCC386 9.5b carry hidden state across declarations? (isle's "entropy" test)

isle (MSVC 4.2) reached byte identity partly by compiling each file with declaration-only headers
that emit nothing but move the compiler's hidden bookkeeping state (reprobit/interventions:
forward_declaration_run, declaration_shape, pad_shape). This sweep asks whether 9.5b has such state:
it inserts declaration-only carriers into a copy of src/ww.c, compiles every variant in wcc95emu
(WCC_EMU=1 tools/wc/wcc.sh, the game's options) and compares each OBJ with two baseline controls.

  tools/wcc95/entropy.py run [--jobs N] [--only NAME,...]   compile the variants (.work/entropy/<v>/)
  tools/wcc95/entropy.py report                             per-variant verdict + changed functions

A variant whose OBJ is byte-identical to the control changed nothing at all. For one that differs,
`report` splits the OBJ's code into public functions and names the ones whose bytes moved; run
tools/wc/fndiff.py on those to see whether rows went up or down.
"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, '.work', 'entropy')
WC = os.path.join(ROOT, '.work', 'toolchains', 'inst', 'WC95B')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import ww  # noqa: E402

SRC = ww.joined()
TOP_AFTER = '#include <stdio.h>\n'        # carriers go right after the includes
MID_BEFORE = 'void shot_hit(void)\n'      # or at top level in the middle of the file (line ~9575)


def carrier(kind, n, longname=False):
    p = 'qq_entropy_carrier_name_padding_' if longname else 'qq'
    L = []
    for i in range(n):
        if kind == 'extern':
            L.append(f'extern int {p}e{i};')
        elif kind == 'proto':
            L.append(f'int {p}f{i}(int, char *);')
        elif kind == 'struct':
            L.append(f'struct {p}s{i} {{ int a; char b[{i % 7 + 1}]; }};')
        elif kind == 'typedef':
            L.append(f'typedef int {p}t{i};')
        elif kind == 'enum':
            L.append(f'enum {p}n{i} {{ {p.upper()}N{i} = {i} }};')
        elif kind == 'macro':
            L.append(f'#define {p.upper()}M{i} {i}')
        elif kind == 'mixed':
            L.append(['extern int {0}e{1};', 'int {0}f{1}(int);', 'typedef short {0}t{1};',
                      'struct {0}s{1} {{ char c; }};'][i % 4].format(p, i))
    return '\n'.join(L) + '\n'


def variants():
    v = [('control_a', None, None, 0, False), ('control_b', None, None, 0, False)]
    for kind in ('extern', 'proto', 'struct', 'typedef', 'enum', 'mixed'):
        for n in (1, 3, 13, 100, 1000):
            v.append((f'top_{kind}_{n}', 'top', kind, n, False))
    for kind in ('extern', 'proto'):
        for n in (13, 100):
            v.append((f'top_{kind}_{n}_long', 'top', kind, n, True))
    for kind in ('extern', 'proto', 'struct', 'mixed'):
        for n in (3, 100):
            v.append((f'mid_{kind}_{n}', 'mid', kind, n, False))
    v.append(('top_macro_100', 'top', 'macro', 100, False))
    return v


def make(name, where, kind, n, longname):
    src = open(SRC, encoding='latin-1').read()
    if where:
        anchor = TOP_AFTER if where == 'top' else MID_BEFORE
        assert src.count(anchor) == 1, anchor
        c = carrier(kind, n, longname)
        src = src.replace(anchor, anchor + c, 1) if where == 'top' else src.replace(anchor, c + anchor, 1)
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    for f in ('WW.OBJ', 'WW.obj'):
        if os.path.exists(os.path.join(d, f)):
            os.remove(os.path.join(d, f))
    open(os.path.join(d, 'WW.C'), 'w', encoding='latin-1').write(src)
    return d


def compile_one(v):
    d = make(*v)
    r = subprocess.run([os.path.join(ROOT, 'tools/wc/wcc.sh'), WC, d, 'WW.C', '-s', '-3r', '-oneatx'],
                       env=dict(os.environ, WCC_EMU='1', WCC_EMU_SECONDS='3600'),
                       capture_output=True, text=True)
    # wcc.sh succeeds on a timed-out emulator run too, leaving a truncated OBJ: demand the summary
    log = open(os.path.join(d, 'WCC.OUT'), encoding='latin-1').read()
    ok = os.path.exists(os.path.join(d, 'WW.OBJ')) and 'Code size' in log and 'did not exit' not in log
    print(f'{v[0]:24} {"ok" if ok else "FAILED"}', flush=True)
    return ok


def omf_records(b):
    i = 0
    while i + 3 <= len(b):
        t = b[i]; ln = b[i + 1] | b[i + 2] << 8
        yield t, b[i + 3:i + 2 + ln]
        i += 3 + ln


def code_and_pubs(path):
    """LEDATA bytes per segment index and PUBDEF offsets (enough to cut functions apart)."""
    b = open(path, 'rb').read()
    segs, pubs, other = {}, [], hashlib.sha256()

    def idx(r, k):
        if r[k] & 0x80:
            return ((r[k] & 0x7F) << 8) | r[k + 1], k + 2
        return r[k], k + 1
    for t, r in omf_records(b):
        if t in (0xA0, 0xA1):
            seg, k = idx(r, 0)
            w = 4 if t & 1 else 2
            off = int.from_bytes(r[k:k + w], 'little'); data = r[k + w:]
            buf = segs.setdefault(seg, bytearray())
            if len(buf) < off + len(data):
                buf.extend(b'\0' * (off + len(data) - len(buf)))
            buf[off:off + len(data)] = data
        elif t in (0x90, 0x91):
            _, k = idx(r, 0)
            seg, k = idx(r, k)
            if seg == 0:
                k += 2
            w = 4 if t & 1 else 2
            while k < len(r):
                ln = r[k]; nm = r[k + 1:k + 1 + ln].decode('latin-1'); k += 1 + ln
                off = int.from_bytes(r[k:k + w], 'little'); k += w
                _, k = idx(r, k)
                pubs.append((seg, off, nm))
        elif t not in (0x80, 0x88):           # THEADR and COMENTs carry the file name and path only
            other.update(bytes([t]) + r)
    return segs, pubs, other.hexdigest()


def functions(path):
    segs, pubs, _ = code_and_pubs(path)
    out = {}
    by = {}
    for seg, off, nm in pubs:
        by.setdefault(seg, []).append((off, nm))
    for seg, L in by.items():
        L.sort(); buf = segs.get(seg, b'')
        for j, (off, nm) in enumerate(L):
            end = L[j + 1][0] if j + 1 < len(L) else len(buf)
            out[nm] = bytes(buf[off:end])
    return out


def report():
    vs = variants()
    base = os.path.join(OUT, 'control_a', 'WW.OBJ')
    bf = functions(base); bsha = code_and_pubs(base)[2]
    print(f'{"variant":24} {"OBJ":10} changed functions')
    for name, *_ in vs:
        p = os.path.join(OUT, name, 'WW.OBJ')
        log = os.path.join(OUT, name, 'WCC.OUT')
        if not os.path.exists(p) or 'Code size' not in open(log, encoding='latin-1').read():
            print(f'{name:24} MISSING (no OBJ, or the compile did not finish)'); continue
        sha = code_and_pubs(p)[2]
        if sha == bsha:
            print(f'{name:24} {"identical":10} -'); continue
        f = functions(p)
        ch = sorted(n for n in bf if f.get(n) != bf[n])
        print(f'{name:24} {"differs":10} {len(ch)}: {" ".join(ch[:12])}{" ..." if len(ch) > 12 else ""}')


def main():
    a = sys.argv[1:]
    if not a or a[0] not in ('run', 'report'):
        print(__doc__); sys.exit(2)
    if a[0] == 'report':
        return report()
    jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else 6
    vs = variants()
    if '--only' in a:
        keep = set(a[a.index('--only') + 1].split(','))
        vs = [v for v in vs if v[0] in keep]
    with ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(compile_one, vs))
    print(f'{sum(res)}/{len(res)} compiled')


if __name__ == '__main__':
    main()
