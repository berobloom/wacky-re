#!/usr/bin/env python3
"""refcheck.py: has a change of names, files or declarations left the compiled game as it was?

usage: refcheck.py [--save] [--all] [FILE.OBJ]        (.work/src/WW.OBJ, which src/check.sh makes)

src/check.sh compares the functions with WW.EXE, but a reference to a variable that analysis/ww_names.txt does not have
passes there. This compares the whole object with src/match.ref, made (--save) when all functions matched:

    code        every byte of the code segment, but for the places that references fill in
    references  for each fixup, the address it gives: that of its name (analysis/ww_names.txt and port/game.ld) and the
                offset in the code, so the same place may be called another way, karts[0].score or score_one
    strings     each string constant that the code refers to

A name without an address is an error, and so is one with two."""
import hashlib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libmatch as L  # noqa: E402
import objmatch as M  # noqa: E402

OFFSET32 = 9
LIBRARY = ('__GETDS', 'atoi_', 'fflush_', '___iob')          # Watcom's own, by name
REF = os.path.join(L.ROOT, 'src', 'match.ref')


def addresses():
    known, clash = {}, {}
    for file, pattern in (('analysis/ww_names.txt', r'0x([0-9a-f]+)\s+(\w+)(?:\s|$)'), ('port/game.ld', r'(\w+) = 0x([0-9a-f]+);')):
        for line in open(os.path.join(L.ROOT, file)):
            m = re.match(pattern, line)
            if m:
                name, at = (m[2], int(m[1], 16)) if 'names' in file else (m[1], int(m[2], 16))
                if known.setdefault(name, at) != at:
                    clash[name] = '%s is 0x%x and 0x%x' % (name, known[name], at)
    for line in open(os.path.join(L.ROOT, 'port/game.ld')):         # another name of a function
        m = re.match(r'(\w+) = ([A-Za-z_]\w*);', line)
        if m and m[2] in known:
            known[m[1]] = known[m[2]]
    return known, clash


def main():
    args = [a for a in sys.argv[1:] if a not in ('--save', '--all')]
    (_, recs), = L.modules(open(args[0] if args else os.path.join(L.ROOT, '.work/src/WW.OBJ'), 'rb').read())
    (known, clash), wrong = addresses(), []
    segs = L.code_of(recs, False)
    pubs = {n: (s, o) for s, o, n in M.publics(recs)}
    text = next(s for s in segs if s.endswith('_TEXT') or s == '_TEXT')
    code = bytes(segs[text][0])
    funcs = sorted((o, n) for n, (s, o) in pubs.items() if s == text)
    data = {s: bytearray(segs[s][0]) for s in segs}
    start = {known[M.plain(n)]: p for n, p in pubs.items() if M.plain(n) in known}      # where our functions are
    refs, strings = [], []
    for seg, at, loc, rel, kind, name, disp in L.fixups_of(recs):
        if kind == 'ext' and name in pubs:
            kind, (name, more) = 'seg', pubs[name]
            disp += more
        if kind == 'ext':
            plain = M.plain(name)
            array = re.fullmatch(r'(?:arr|v)([0-9a-f]{5})', plain)    # `#pragma aux name "_arr72350"`
            where = int(array[1], 16) if array else known.get(plain)
            if plain in clash and clash[plain] not in wrong:
                wrong.append(clash[plain])
            if rel and where in start:                      # a function's second name counts as the function
                target = '%s+%x' % (start[where][0], start[where][1] + disp)
            elif where is None:
                if name not in LIBRARY:
                    wrong.append('no address for ' + name)
                target = '%s+%x' % (name, disp)
            else:
                if not rel and loc == OFFSET32:         # the variable's start and the offset in it: only the sum counts
                    part = data[seg]
                    where += int.from_bytes(part[at:at + 4], 'little')
                    part[at:at + 4] = bytes(4)
                target = '%x' % ((where + disp) & 0xffffffff)
        else:
            target = '%s+%x' % (name, disp)
            if name == 'CONST' and seg == text and not rel:
                o = disp + int.from_bytes(code[at:at + 4], 'little')
                strings.append(bytes(segs['CONST'][0][o:]).split(b'\0')[0])
        refs.append((seg, at, loc, rel, target))
    refs.sort()
    code = bytes(data[text])                            # without the offsets that the references have now
    h = lambda x: hashlib.sha256(x).hexdigest()[:32]        # noqa: E731
    now = ['code %d %s' % (len(code), h(code)), 'references %d %s' % (len(refs), h(repr(refs).encode())),
           'strings %d %s' % (len(strings), h(repr(strings).encode()))]
    ends = [o for o, _ in funcs[1:]] + [len(code)]
    for (o, n), e in zip(funcs, ends):
        now.append('%05x %s %s' % (o, h(code[o:e])[:12], h(repr([(a - o,) + (l, r, t) for s, a, l, r, t in refs if s == text and o <= a < e]).encode())[:12]))
    if '--save' in sys.argv:
        open(REF, 'w').write('\n'.join(now) + '\n')
        print('saved src/match.ref: ' + ', '.join(x.rsplit(' ', 1)[0] for x in now[:3]))
    else:
        was = open(REF).read().split('\n')[:-1]
        names = dict(('%05x' % o, n) for o, n in funcs)
        for a, b in zip(was, now):
            if a != b:
                wrong.append('differs: %s   %s' % (b.rsplit(' ', 1)[0], names.get(b[:5], '')))
        if len(was) != len(now):
            wrong.append('%d functions, not %d' % (len(now) - 3, len(was) - 3))
    for w in wrong if '--all' in sys.argv else wrong[:20]:
        print('  ' + w)
    print('REFERENCE ' + ('DIFFERS (%d)' % len(wrong) if wrong else 'SAME: %s' % ', '.join(x.rsplit(' ', 1)[0] for x in now[:3])))
    return bool(wrong)


if __name__ == '__main__':
    sys.exit(main())
