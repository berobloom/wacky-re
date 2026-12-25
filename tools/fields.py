#!/usr/bin/env python3
"""fields.py: the fields of the game's structures: where each is used, or another name for it.

usage: tools/fields.py STRUCT [FIELD ...]       each use, with its line (without FIELD: those that have only an offset)
       tools/fields.py -r FILE                  FILE has `struct.old new LEVEL why` lines: renames in src/game and structs.h,
                                                and writes a line for each field, with its offset and `why`
Fields do not go through a preprocessor or a compiler here: the type of `x` in `x[..].f` and `x->f` comes from its
declaration in the same function, the same file's macros or globals.h. After -r, src/check.sh finds what was missed."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ww  # noqa: E402

DECL = re.compile(r'\bstruct (\w+)\s+([^;(){}]*)[;)]|\bstruct (\w+) \*+(\w+)(?=[,)])')
ACCESS = re.compile(r'(\.|->)\s*([A-Za-z_]\w*)')
LEVELS = ('CONFIRMED', 'STRONGLY', 'LIKELY', 'SPECULATIVE')


def read(p):
    return open(p, encoding='latin-1', newline='').read()


def types(text):
    out = {}
    for m in DECL.finditer(text):
        if m[1]:
            for part in re.sub(r'\[[^\]]*\]|=[^,]*', '', m[2]).split(','):
                n = re.search(r'\w+', part)
                if n:
                    out[n[0]] = m[1]
        else:
            out[m[4]] = m[3]
    for m in re.finditer(r'^#define (\w+)(?:\(\w+\))? .*?\(struct (\w+) \*', text, re.M):
        out[m[1]] = m[2]
    return out


def blank(text):
    return re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)


def base(t, i):
    """the variable, or `struct x` of a cast, that the expression ending at i starts with"""
    while True:
        while i and t[i - 1].isspace():
            i -= 1
        if i and t[i - 1] in ')]':
            close, depth, j = t[i - 1], 0, i
            while j:
                j -= 1
                depth += (t[j] in ')]') - (t[j] in '([')
                if not depth:
                    break
            if close == ')':
                cast = re.match(r'\(+\s*struct (\w+) \*', t[j:i])
                if cast:
                    return 'struct ' + cast[1]
                before = re.search(r'\w+$', t[:j])
                if before:
                    return before[0]
                inner = re.match(r'\(\s*[*&(]*\s*(\w+)', t[j:i])
                return inner[1] if inner else ''
            i = j
            continue
        m = re.search(r'(?:(->|\.)\s*)?(\w+)$', t[:i])
        return ('.' if m and m[1] else '') + (m[2] if m else '')


SIZE = {'char': 1, 'short': 2, 'int': 4, 'long': 4}


def layout(body, whys):
    """a structure with a line for each named field: its offset and meaning; the notes of the others stay"""
    out, at, notes = [], 0, {}
    head, rest = body.split('{', 1)
    first = re.match(r'\s*/\*(.*?)\*/', rest, re.S)          # about the structure itself
    if first:
        rest = rest[first.end():]
        head = '/* ' + ' '.join(first[1].split()).replace(' * ', ' ') + ' */\n' + head
    for m in re.finditer(r'([^;{}]*);[ \t]*(/\*.*?\*/)?', rest, re.S):
        code = ' '.join(re.sub(r'/\*.*?\*/', '', m[1], flags=re.S).split())
        if not code:
            continue
        note = ' '.join((m[2] or '')[2:-2].split())
        kind, names = re.match(r'((?:(?:un)?signed )?(?:char|short|int|long)|struct \w+)\s*(.*)', code).groups()
        for part in names.split(','):
            d = part.strip()
            n = re.search(r'\w+', d)[0]
            dims = [eval(x, {}) for x in re.findall(r'\[([^\]]*)\]', d)]
            size = 4 if '*' in d else SIZE[kind.split()[-1]]
            for x in dims:
                size *= x
            why = whys.get(n)
            if why is None:
                why = notes.get(note, 0) and '' or re.sub(r'^0x[0-9A-Fa-f/x-]+:? ?', '', note)
                notes[note] = 1
            out.append('%-32s/* 0x%02x%s */' % ('    %s %s;' % (kind, d), at, ': ' + why if why else ''))
            at += size
    return head + '{\n' + '\n'.join(out) + '\n};', at


def uses():
    shared = types(blank(read('src/game/globals.h')))
    for f in ww.files():                                   # the macros, also those of another file
        shared.update(types('\n'.join(re.findall(r'^#define.*', blank(read('src/game/' + f)), re.M))))
    for f in ww.files():
        t = blank(read('src/game/' + f))
        starts = [m.start() for m in re.finditer(r'^\{', t, re.M)] + [len(t)]
        top = types('\n'.join(re.findall(r'^#define.*|^(?:extern|static|struct)[^\n(]*;', t, re.M)))
        k, local = -1, {}
        for m in ACCESS.finditer(t):
            while k + 1 < len(starts) and starts[k + 1] <= m.start():
                k += 1
                local = types(t[t.rfind('\n\n', 0, starts[k]) + 1:t.find('\n}', starts[k])])
            b = base(t, m.start())
            kind = b[7:] if b.startswith('struct ') else local.get(b) or top.get(b) or shared.get(b)
            yield f, m.start(2), kind, m[2], b


def main():
    os.chdir(ww.ROOT)
    if len(sys.argv) < 2 or sys.argv[1] in ('-h', '--help'):
        sys.exit(__doc__)
    if sys.argv[1] != '-r':
        text = {}
        for f, at, kind, name, b in sorted(uses(), key=lambda u: (u[3], u[0], u[1])):
            if kind == sys.argv[1] and (name in sys.argv[2:] if sys.argv[2:] else re.fullmatch('f[0-9a-f]{1,3}', name)):
                t = text.setdefault(f, read('src/game/' + f))
                print('%-5s %s:%d %s' % (name, f, t.count('\n', 0, at) + 1, t[t.rfind('\n', 0, at) + 1:t.find('\n', at)].strip()[:110]))
        return
    new = {}
    for line in open(sys.argv[2]):
        if line.strip() and line[0] != '#':
            key, name, level, why = (line.rstrip('\n').split(None, 3) + [''])[:4]
            assert level in LEVELS and key not in new, line
            new[tuple(key.split('.'))] = name, level, why
    h = 'src/game/structs.h'
    t = read(h)
    for (s, old), (name, level, why) in new.items():
        m = re.search(r'^struct %s \{.*?^\};|^struct %s \{[^\n]*\};' % (s, s), t, re.M | re.S)
        body = m[0]
        code = blank(body)
        assert re.search(r'\b%s\b' % old, code), 'no field %s.%s' % (s, old)
        assert not re.search(r'\b%s\b' % name, code) or (s, name) in new, '%s.%s is in use' % (s, name)
    for s in {s for s, _ in new}:
        m = re.search(r'^struct %s \{.*?^\};|^struct %s \{[^\n]*\};' % (s, s), t, re.M | re.S)
        body, code = m[0], blank(m[0])
        for w in reversed(list(re.finditer(r'\b[A-Za-z_]\w*\b', code))):
            if (s, w[0]) in new and code[:w.start()].rstrip()[-1:] not in '{':
                body = body[:w.start()] + new[s, w[0]][0] + body[w.end():]
        body, size = layout(body, {n: why for (k, _), (n, _, why) in new.items() if k == s})
        t = t[:m.start()] + body + t[m.end():]
    open(h, 'w', encoding='latin-1', newline='').write(t)
    change = {}
    for f, at, kind, name, b in uses():
        if (kind, name) in new:
            change.setdefault(f, []).append((at, name, new[kind, name][0]))
    for f, list_ in change.items():
        p = 'src/game/' + f
        t = read(p)
        for at, name, to in sorted(list_, reverse=True):
            assert t[at:at + len(name)] == name
            t = t[:at] + to + t[at + len(name):]
        open(p, 'w', encoding='latin-1', newline='').write(t)
    print('%d fields, %d places' % (len(new), sum(map(len, change.values()))))
    olds = {old for _, old in new}
    for i, line in enumerate(read('port/CMakeLists.txt').split('\n'), 1):       # its patches quote lines of the source
        if any(m[2] in olds for m in ACCESS.finditer(line)):
            print('look at port/CMakeLists.txt:%d %s' % (i, line.strip()[:100]))


if __name__ == '__main__':
    main()
