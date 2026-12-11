#!/usr/bin/env python3
"""test_rewrite.py: each soundness condition of rewrite.py refuses the unsound case and allows the
sound twin. Snippets are assembled with nasm (BITS 32). Run with the venv python."""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'wc'))
import rewrite as R                                # noqa: E402


def code(asm):
    with tempfile.TemporaryDirectory() as d:
        src, out = os.path.join(d, 'a.asm'), os.path.join(d, 'a.bin')
        open(src, 'w').write('BITS 32\n' + asm + '\n')
        subprocess.run(['nasm', '-f', 'bin', src, '-o', out], check=True)
        raw = open(out, 'rb').read()
    ins = R.decode(raw, raw, 0, {}, 0, 'ours', lambda a: 'f', None)
    for i in ins:
        R.absmem(i)
    R.refine_calls(ins)             # 'f' is unknown: the conservative call model
    return ins


def ok(r):
    return r is not None


# move: a stack slot written then read is a dependency; two different slots are not
t = code('mov [esp+4], ebx\nmov eax, [esp+4]\nret')
assert not ok(R.do_move(t, 1, 0)), 'read moved above the write of the same slot'
t = code('mov [esp+4], ebx\nmov eax, [esp+8]\nret')
assert ok(R.do_move(t, 1, 0))
# move: register RAW
t = code('mov eax, 1\nmov edx, eax\nret')
assert not ok(R.do_move(t, 1, 0))
# move: two flag writers swap only if nothing reads the flags afterwards
t = code('add eax, 1\nadd edx, 1\njc x\nx: ret')
assert not ok(R.do_move(t, 1, 0)), 'jc reads the second add\'s carry'
t = code('add eax, 1\nadd edx, 1\ncmp eax, edx\njc x\nx: ret')
assert ok(R.do_move(t, 1, 0))
# move: nothing crosses a call
t = code('mov esi, 1\ncall x\nx: ret')
assert not ok(R.do_move(t, 0, 1))

# a plain instruction crossing a jcc: refused when its result is live at the jump target
t = code('cmp eax, 0\nje l\nmov edx, 1\nl: mov eax, edx\nret')
assert not ok(R.do_move(t, 2, 1)), 'edx is read at the target'
t = code('cmp eax, 0\nje l\nmov edx, 1\nmov eax, edx\nl: mov edx, 2\nret')
assert ok(R.do_move(t, 2, 1))
# ... and when it writes flags (the jcc reads them)
t = code('cmp eax, 0\nje l\nxor edx, edx\nl: mov edx, 2\nret')
assert not ok(R.do_move(t, 2, 1))

# rename: renamed registers dead at entry and exit; ret keeps every register but EAX the caller's
t = code('push ecx\npush esi\nmov ecx, 5\nadd eax, ecx\npop esi\npop ecx\nret')
assert ok(R.do_rename(t, 2, 4, {'ecx': 'esi', 'esi': 'ecx'})), 'both saved and restored'
t = code('push ecx\nmov ecx, 5\nadd eax, ecx\npop ecx\nret')
assert not ok(R.do_rename(t, 1, 3, {'ecx': 'edx', 'edx': 'ecx'})), 'edx is the caller\'s at ret'
# rename: a value read after the region
t = code('push ecx\npush esi\nmov ecx, 5\nadd eax, ecx\nadd eax, ecx\npop esi\npop ecx\nret')
assert not ok(R.do_rename(t, 2, 4, {'ecx': 'esi', 'esi': 'ecx'})), 'ecx read after the region'
# rename: a call reads EDX as an argument (unknown callee: all four)
t = code('push esi\nmov edx, 3\ncall x\npop esi\nx: ret')
assert not ok(R.do_rename(t, 1, 3, {'edx': 'esi', 'esi': 'edx'}))
# rename: no byte form for esi
t = code('push ebx\npush esi\nmov bl, 1\nmov [esp], bl\npop esi\npop ebx\nret')
assert not ok(R.do_rename(t, 2, 4, {'ebx': 'esi', 'esi': 'ebx'}))
# rename: a branch from outside into the middle of the region
t = code('push ecx\npush esi\ntest eax, eax\nje m\nmov ecx, 5\nm: add eax, ecx\npop esi\npop ecx\nret')
assert not ok(R.do_rename(t, 4, 6, {'ecx': 'esi', 'esi': 'ecx'}))
# partial writes: `mov cx` kills only the low half, so ecx's upper half stays live through it
t = code('push ecx\nmov cx, [esp]\nmov eax, ecx\npop ecx\nret')
live, _ = R.liveness(t)
assert 'ecx.2' in live[1] and 'ecx.0' not in live[1], live[1]

# mirror: flags dead after the jcc only
t = code('cmp eax, ebx\njl l\nadc ecx, 0\nl: ret')
assert not ok(R.do_mirror(t, 0)), 'adc reads the carry of the cmp'
t = code('cmp eax, ebx\njl l\nmov ecx, 0\nl: xor eax, eax\nret')
r = R.do_mirror(t, 0)
assert ok(r) and r[0].ops == 'ebx, eax' and r[1].mn == 'jg'
t = code('cmp eax, 5\njl l\nl: ret')
assert not ok(R.do_mirror(t, 0)), 'an immediate cannot come first'

# swapsaved: a register read before written (an argument) refuses
t = code('push esi\npush edi\nmov esi, 1\nadd eax, esi\npop edi\npop esi\nret')
assert ok(R.do_swapsaved(t, 'esi', 'edi'))
t = code('push ebx\npush esi\nadd eax, ebx\nmov esi, 1\npop esi\npop ebx\nret')
assert not ok(R.do_swapsaved(t, 'ebx', 'esi')), 'ebx is an argument'
t = code('push esi\nmov esi, 1\nmov edi, 2\nadd eax, edi\npop esi\nret')
assert not ok(R.do_swapsaved(t, 'esi', 'edi')), 'edi written without a save'

# swapblocks: two groups through the same register swap only if it is dead afterwards
t = code('mov al, [esp]\nmov [esp+4], al\nmov al, [esp+8]\nmov [esp+12], al\nxor eax, eax\nret')
assert ok(R.do_swapblocks(t, 0, 2, 4)), 'al is overwritten after the pairs'
t = code('mov al, [esp]\nmov [esp+4], al\nmov al, [esp+8]\nmov [esp+12], al\nmov [esp+16], al\nret')
assert not ok(R.do_swapblocks(t, 0, 2, 4)), 'al is read after the pairs'
t = code('mov al, [esp]\nmov [esp+8], al\nmov al, [esp+8]\nmov [esp+12], al\nxor eax, eax\nret')
assert not ok(R.do_swapblocks(t, 0, 2, 4)), 'the second pair reads what the first stores'
t = code('mov eax, 1\nmov edx, eax\nmov ebx, 2\nret')
assert not ok(R.do_swapblocks(t, 0, 1, 3)), 'the second group reads eax from the first'

# a branch target on the moved instruction: the label goes to the new first instruction
t = code('test eax, eax\nje l\nmov ebx, 1\nl: mov word [esp+8], 5\nmov ax, [esp+4]\nret')
r = R.do_move(t, 3, 4)
assert ok(r) and r[1].target is r[3], 'je now lands on the load, which runs first'
t = code('test eax, eax\nje l\nmov ebx, 1\nl: mov word [esp], 5\nmov ax, [esp]\nret')
assert not ok(R.do_move(t, 3, 4)), 'the load reads the stored slot'
t = code('test eax, eax\nje l\nmov word [esp], 5\nl: mov ax, [esp+4]\nret')
assert not ok(R.do_move(t, 2, 3)), 'a label on the second instruction refuses'

print('test_rewrite: all assertions hold')
