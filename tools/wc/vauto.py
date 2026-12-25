"""vfast.py's --search over places it finds itself:  vfast.py NAME tools/wc/vauto.py --search SECONDS

At every statement line: a block cut `if (v) ;` before it, one or two extra uses of a local (`{ T c = v; v = c; }`, no
code) before or after it, `x = a op b;` in two steps, `x op= b;` spelled out; a right side, call argument or operand
through a new local; the declarations in other orders and widths. All keep the meaning (a declaration made
narrower is the exception: read a winner that has one; a temp is short only where its target is). Your own text to start from: .work/vfast/NAME.start.c."""
import itertools
import random
import os
import re
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import ww                               # noqa: E402
p_ = os.path.join(ROOT, '.work/vfast', NAME + '.start.c')
if os.path.exists(p_):
    F = open(p_, encoding='latin-1').read()
F = re.sub(r'[ \t]*/\*.*?\*/', '', F, flags=re.S)
L = [x for x in F.split('\n') if x.strip()]
k_ = next(i for i, x in enumerate(L) if x.startswith('{')) + 1          # `T v = e;` as a declaration and a statement
late = []
while k_ < len(L) and re.match(r'^    (?:\w+ )+\**\w+(?:\[\w+\])*(?: = [^;]+)?(?:, \*?\w+(?:\[\w+\])*)*;$', L[k_]) \
        and not re.match(r'^    (return|goto|break)\b', L[k_]):
    m = re.match(r'^(    (?:\w+ )+\**(\w+)) = ([^;]+);$', L[k_])
    if m and not m.group(3).startswith('{'):
        L[k_] = m.group(1) + ';'
        late.append('    %s = %s;' % (m.group(2), m.group(3)))
    k_ += 1
L[k_:k_] = late
rng = random.Random(NAME)
top = next(i for i, x in enumerate(L) if x.startswith('{'))
DECL = re.compile(r'^    ((?:volatile |unsigned |signed |register |struct )*\w+) ((?:\*?\w+(?:\[\w+\])*(?:, )?)+);$')
decls = [i for i in range(top + 1, len(L)) if DECL.match(L[i]) and not re.match(r'\s*(return|goto|break)\b', L[i])]
types = {}
for i in decls:
    t, names_ = DECL.match(L[i]).groups()
    for n in names_.split(', '):
        if re.match(r'^\*?\w+$', n):
            types[n.lstrip('*')] = t + (' *' if n[0] == '*' else '')
for t, star, n in re.findall(r'((?:unsigned |struct )*\w+) (\*?)(\w+)[,)]', ' '.join(L[:top])):
    if n != 'void':
        types[n] = t + (' *' if star else '')
INTS = {'int', 'short', 'unsigned', 'char', 'unsigned short', 'unsigned char', 'unsigned int', 'long'}


SRC_ = open(ww.joined(), encoding='latin-1').read()


def width(lv):
    """the declared type of an assignment's target: a local, a global, or a field name with one type in every struct"""
    m = re.match(r'^(\w+)$', lv)
    if m and lv in types:
        return types[lv]
    n = re.search(r'(\w+)(?:\[[^\]]*\])*$', lv)
    if not n:
        return ''
    had = {t.split()[-1] for t in re.findall(r'^\s*(?:extern )?((?:unsigned |signed )?\w+)\s[^;(]*\b%s\b[^;(]*;' % n.group(1), SRC_, re.M)}
    return had.pop() if len(had) == 1 else ''


def dose(v, n=1):
    return ' '.join(['{ %s c_ = %s; %s = c_; }' % (types[v], v, v)] * n)


out, last = [], max(decls or [top])
for i, x in enumerate(L):
    tag = '/*@%d*/' % i
    if i <= last or x in ('{', '}'):
        out.append(x)
        continue
    s = x.strip()
    prev = L[i - 1].rstrip()
    ids = [w for w in dict.fromkeys(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)', re.sub(r'"[^"]*"', '', s))) if w in types]
    whole = prev.endswith((';', '{', '}')) and not s.startswith(('}', 'else', 'case', 'default')) and not s.endswith((',', '&&', '||'))
    simple = whole and s.endswith(';') and not s.startswith(('return', 'break', 'continue', 'goto', 'if', 'while', 'for', 'do'))
    alt = []
    if whole:
        cond = (ids + [w for w in types if types[w] in INTS])[:1]
        alt += ['if (%s) ; %s' % (c, s) for c in cond]
        for v in ids[:4]:
            alt += [dose(v, n) + ' ' + s for n in (1, 2)]
    if simple:
        alt += [s + ' ' + dose(v, n) for v in ids[:2] for n in (1, 2)]
        m = re.match(r'^([\w.>\[\]-]+) = (.+);$', s)
        if m and '=' not in m.group(2).replace('==', '').replace('!=', '').replace('<=', '').replace('>=', ''):
            a, b = m.groups()
            for t in ('int', 'short', 'unsigned') if width(a) in ('short', 'char') else ('int', 'unsigned'):
                alt.append('{ %s v_ = %s; %s = v_; }' % (t, b, a))
            q = re.match(r'^([^()]+?|\([^()]*\)) ([-+*/%&|]|<<|>>) ([^()?:<>=]+)$', b)
            if q and re.match(r'^\w+$', a) and not re.search(r'\b%s\b' % a, q.group(3)) and q.group(2) in '+-*/%&|<<>>':
                alt.append('%s = %s; %s %s= %s;' % (a, q.group(1), a, q.group(2), q.group(3)))
        m = re.match(r'^([\w.>\[\]-]+) ([-+*/&|])= (.+);$', s)
        if m:
            alt.append('%s = %s %s (%s);' % (m.group(1), m.group(1), m.group(2), m.group(3)))
        m = re.match(r'^(\w+)(\+\+|--);$', s)
        if m:
            alt += ['%s %s= 1;' % (m.group(1), m.group(2)[0]), '%s = %s %s 1;' % (m.group(1), m.group(1), m.group(2)[0])]
    if whole or simple:                 # an index or a loaded value through a block local
        for e in list(dict.fromkeys(re.findall(r'\[([a-zA-Z_][\w>.-]*)\]', s)))[:2]:
            if simple:
                alt.append('{ int i_ = %s; %s }' % (e, s.replace('[%s]' % e, '[i_]')))
    m = re.search(r'(?:if|while) \((.+)\)( \{)?$', s)
    if m and whole and s.startswith('if'):
        q = re.match(r'^([\w.>\[\]-]+) (<|>|<=|>=|==|!=) ([\w.>\[\]-]+)$', m.group(1))
        if q:
            f = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}.get(q.group(2), q.group(2))
            alt.append(s.replace(m.group(1), '%s %s %s' % (q.group(3), f, q.group(1))))
    if alt:
        pad = x[:len(x) - len(x.lstrip())]
        C.append((x + tag, [pad + y for y in alt]))
        x += tag
    out.append(x)
F = '\n'.join(out)
if decls:
    a, b = decls[0], decls[-1]
    block = '\n'.join(L[a:b + 1])
    if b - a + 1 == len(decls) and F.count(block) == 1:
        every = []
        for i in decls:
            t, names_ = DECL.match(L[i]).groups()
            every += [(t, n) for n in names_.split(', ')]
        opts = [' '.join('%s %s;' % d for d in rng.sample(every, len(every))) for _ in range(40)]
        for k, (t, n) in enumerate(every):
            if t in INTS and re.match(r'^\w+$', n):
                opts += [' '.join('%s %s;' % (u if j == k else d[0], d[1]) for j, d in enumerate(every))
                         for u in ('int', 'short', 'unsigned', 'unsigned short') if u != t]
        C.append((block, ['    ' + o for o in opts]))
print(len(C), 'places')
