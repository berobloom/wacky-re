#!/usr/bin/env python3
"""test_stmtsearch.py: stmtsearch.py's interpreter keeps harmless edits and rejects the others, and the tool finds both
matches of 2026-12-25 again from the near misses at commit ec9bf94 (needs Wine and the Watcom 10.0 release; about a minute).

usage: test_stmtsearch.py [--quick]        --quick: the interpreter only"""
import os
import random
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stmtsearch as Q      # noqa: E402

SRC = '''int g; int A[ 9 ]; int B[ 9 ]; int C[ 9 ][ 2 ];
void f
   (
   int n,
   unsigned char *p
   )

   {
   int a;
   int b;
   volatile unsigned char t;

   a = n + 1;
   b = C[ n ][ 0 ];
   t = p[ 0 ] & 0x3f;
   A[ b ] = 63 - t;
   t = p[ 1 ];
   B[ b ] = t;
   call( a, b );
   a = g;
   call( a, 2 );
   n++;
   if ( n )
      {
      b = 4;
      }
   A[ b ] = n;
   }
'''
t = Q.Text(SRC, 'f', None, None, {'pure'}, random.Random(1))
S = t.start
assert len(S) == 12 and t.same(S), S


def edit(*pairs):
    text = '\n'.join(S)
    for a, b in pairs:
        assert text.count(a) == 1, a
        text = text.replace(a, b)
    return t.same([x for x in text.split('\n')]) if '{' not in ''.join(b for _, b in pairs) else None


def moved(i, k):
    x = list(S)
    x.insert(k, x.pop(i))
    return t.same(x)


i = {s: k for k, s in reversed(list(enumerate(S)))}
good = [moved(i['b = C[ n ][ 0 ];'], 0), moved(i['a = n + 1;'], 5)]
bad = [moved(i['a = g;'], 6),                       # a load past a call that may store
       moved(i['t = p[ 1 ];'], 3),                  # t still has a reader
       moved(i['n++;'], 1), moved(i['A[ b ] = n;'], 9), moved(i['call( a, 2 );'], 6)]
join = lambda a, b: t.same([a if s == b else s for s in S])
good += [join('t = 0x3f & p[ 0 ];', 't = p[ 0 ] & 0x3f;'), join('A[ b ] = -t + 63;', 'A[ b ] = 63 - t;'),
         join('a = 1 + n;', 'a = n + 1;'), join('b = *C[ n ];', 'b = C[ n ][ 0 ];') is False]
bad += [join('A[ b ] = 62 - t;', 'A[ b ] = 63 - t;'), join('B[ b ] = t;', 'A[ b ] = 63 - t;'),
        join('b = C[ n ][ 1 ];', 'b = C[ n ][ 0 ];'), join('t = p[ 0 ] & 0x7f;', 't = p[ 0 ] & 0x3f;'),
        join('call( b, a );', 'call( a, b );'), join('a = n + 1; ', 'a = g;'),
        t.same(S[:-1]), t.same(S + ['call( 1, 1 );'])]
assert all(good) and not any(bad), (good, bad)
plain = t.plain(S)
assert 'A[ b ] = 63 - ( p[ 0 ] & 0x3f );' in plain and 'B[ b ] = p[ 1 ];' in plain, plain
rng_ok = 0
for _ in range(400):
    s = t.mutate((S, t.order, {}, True))
    rng_ok += t.same(s[0])
assert 40 < rng_ok < 400, rng_ok
print('interpreter: ok')

if '--quick' not in sys.argv:
    tool, d = os.path.join(Q.ROOT, 'tools', 'ass', 'stmtsearch.py'), os.path.join(Q.OUT, 'test')
    os.makedirs(d, exist_ok=True)
    for mod, func, more in (('MIDI', 'MIDI_PlaySong', ['--helper', '_MIDI_ReadNumber']),
                            ('FMCHIP', 'FM_SetChannelTimbre', ['--seed', '1', '--seconds', '55'])):
        old = os.path.join(d, mod + '.C')
        open(old, 'wb').write(subprocess.run(['git', 'show', 'ec9bf94:src/ass/%s.C' % mod], cwd=Q.ROOT, capture_output=True, check=True).stdout)
        r = subprocess.run([sys.executable, tool, mod, func, '--src', old] + more, capture_output=True, text=True)
        assert r.returncode == 0, r.stdout[-1500:] + r.stderr[-1500:]
        print('%s: found again (%s)' % (func, next(x for x in r.stdout.split('\n') if 'as it stands' in x)))
