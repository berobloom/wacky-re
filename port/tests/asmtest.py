#!/usr/bin/env python3
"""asmtest.py: the assembler routines of WW.EXE (and rand) against their C in port/src/video.c, input.c and dos.c.

usage: .work/venv/bin/python port/tests/asmtest.py [ROUTINE ...] [--cases 12] [--seed 1] [--jobs N]

The game's own bytes run under Unicorn, with a VGA of planes, map mask, read map and latches written here; the C
runs in build/port/asmdriver. Both get the same random data, heap, video memory and palette, and must leave the same
(but for the assembler's own scratch variables). Needs .work/le/ww.* (tools/le/leparse.py) and a built port."""
import argparse
import os
import random
import struct
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

from unicorn import Uc, UcError, UC_ARCH_X86, UC_HOOK_INSN, UC_MODE_32
from unicorn.x86_const import UC_X86_INS_IN, UC_X86_INS_OUT, UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'le'))
from lelib import Image  # noqa: E402

DATA, DATA_MAP, HEAP, HEAP_SIZE = 0x60000, 0x34000, 0x10000000, 0x100000
STACK, RETURN = 0x20000000, 0x30000000
SCRATCH = [(0x88ccf, 1), (0x88b58, 2), (0x88b54, 4)]        # plane_bit, pcx_row, joy_ax and joy_ay
A = dict(getpalette=0x36cca, rowtab_init=0x36d42, rows_restore=0x36e66, band_mirror=0x36ec2, page_copy=0x36f14,
         horizon_upload=0x36f55, rec_swap=0x36f8c, spr_draw=0x36fd0, spr_draw_clip=0x3707e, spr_draw_key=0x37132,
         box_draw=0x371e4, spr_grab=0x372c7, grab32=0x3735c, spr_draw_opaque=0x373ee, spr_draw_scaled=0x37487,
         pcx_blit=0x375cd, pcx_tiles=0x376d7, buttons_poll=0x377ae, joy_poll=0x3784b, tilemap_fill=0x37a06,
         path_pt_scale=0x37a21, surface_at=0x37b04, vec_scale=0x37bb1, pixel_plot=0x37bf0, dac_put5=0x37c43,
         dac_put8=0x37c84, dac_load=0x37cf1, page_show=0x37de0, vram_clear=0x37e23, modex_init=0x37e41,
         floor_draw=0x37e94, floor_draw_upper=0x3c3e9, kbd_isr=0x40907, rand=0x43088)
SRAND = 0x430ac
SLOW = {'getpalette', 'pcx_blit', 'floor_draw', 'floor_draw_upper', 'dac_load', 'joy_poll', 'page_copy', 'vram_clear',
        'modex_init', 'horizon_upload', 'band_mirror'}


class Vga:
    def __init__(self, vram, dac, code):
        self.m, self.dac, self.code = bytearray(vram), bytearray(dac), code
        self.seq, self.gc, self.si, self.gi, self.latch = {2: 15, 4: 6}, {4: 0, 5: 0x40, 6: 5}, 0, 0, b'\0' * 4
        self.r = self.w = self.n = 0

    def read(self, uc, at, size, _):
        v = 0
        for i in range(size):
            if at + i > 0xffff:
                continue
            self.latch = bytes(self.m[(at + i) * 4:(at + i) * 4 + 4])
            v |= self.latch[self.gc[4] & 3] << 8 * i
        return v

    def write(self, uc, at, size, value, _):
        for i in range(size):
            o = (at + i) * 4
            if self.gc[5] & 3 == 1:
                self.m[o:o + 4] = self.latch
            else:
                for p in range(4):
                    if self.seq[2] >> p & 1:
                        self.m[o + p] = value >> 8 * i & 255

    def inp(self, uc, port, size, _):
        self.n += 1
        if port == 0x3da:                       # display enable and retrace come and go
            return (self.n >> 3 & 1) | (self.n >> 6 & 1) << 3
        if port == 0x3c9:
            self.r += 1
            return self.dac[self.r - 1]
        return {0x60: self.code, 0x201: 0xf3}.get(port, 0)

    def out(self, uc, port, size, v, _):
        if size == 2:
            self.out(uc, port, 1, v & 255, _)
            self.out(uc, port + 1, 1, v >> 8, _)
        elif port == 0x3c4:
            self.si = v
        elif port == 0x3c5:
            self.seq[self.si] = v
        elif port == 0x3ce:
            self.gi = v
        elif port == 0x3cf:
            self.gc[self.gi] = v
        elif port == 0x3c7:
            self.r = v * 3
        elif port == 0x3c8:
            self.w = v * 3
        elif port == 0x3c9:
            self.dac[self.w % 768] = v & 63
            self.w += 1


def original(img, name, code, parts):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    vga = Vga(parts[2], parts[3], code)
    uc.mem_map(img.code_base, 0x50000)
    uc.mem_write(img.code_base, bytes(img.code))
    for at, b in ((DATA, parts[0]), (HEAP, parts[1])):
        uc.mem_map(at, len(b))
        uc.mem_write(at, bytes(b))
    uc.mmio_map(0xa0000, 0x10000, vga.read, None, vga.write, None)
    uc.mem_map(0xb0000, 0x10000)                # what runs past the video memory
    uc.mem_map(STACK, 0x10000)
    uc.mem_map(RETURN, 0x1000)
    uc.hook_add(UC_HOOK_INSN, vga.inp, None, 1, 0, UC_X86_INS_IN)
    uc.hook_add(UC_HOOK_INSN, vga.out, None, 1, 0, UC_X86_INS_OUT)
    esp = STACK + 0x8000
    uc.mem_write(esp, struct.pack('<I', RETURN))
    uc.reg_write(UC_X86_REG_ESP, esp)
    start, stop = A[name], RETURN
    if name == 'kbd_isr':                       # without the prologue that loads DS, and without the iretd
        start, stop = 0x40912, 0x409e4
    try:
        if name == 'rand':                      # Watcom's srand and 2000 times rand, as rand_test in asmdriver.c
            seed, drawn = struct.unpack('<I', parts[1][:4])[0], []
            for i in range(2001):
                if i or seed:
                    uc.reg_write(UC_X86_REG_ESP, esp)
                    uc.reg_write(UC_X86_REG_EAX, seed)
                    uc.emu_start(start if i else SRAND, stop)
                    drawn.append(uc.reg_read(UC_X86_REG_EAX))
            uc.mem_write(HEAP, struct.pack('<2000I', *drawn[-2000:]))
        else:
            uc.emu_start(start, stop)
    except UcError as e:
        raise RuntimeError('the original at 0x%x: %s' % (uc.reg_read(UC_X86_REG_EIP), e)) from None
    return [bytes(uc.mem_read(DATA, DATA_MAP)), bytes(uc.mem_read(HEAP, HEAP_SIZE)), bytes(vga.m), bytes(vga.dac)]


def symbols():
    s = {}
    for line in open(os.path.join(ROOT, 'port', 'game.ld')):
        f = line.replace(';', '').split(' = ')
        if len(f) == 2 and f[1].startswith('0x'):
            s[f[0]] = int(f[1], 16)
    return s


def case(img, sym, name, rng, k):
    """random memory in which the routine's variables make sense"""
    data = bytearray(img.data.ljust(DATA_MAP, b'\0')[:DATA_MAP])
    heap = bytearray(rng.randbytes(HEAP_SIZE))
    put = lambda n, v, size=4: data.__setitem__(slice(sym[n] - DATA, sym[n] - DATA + size), (v & (1 << 8 * size) - 1).to_bytes(size, 'little'))
    fill = lambda at, words: heap.__setitem__(slice(at, at + 4 * len(words)), struct.pack('<%dI' % len(words), *[w & 0xffffffff for w in words]))
    ROWTAB, MAP, TILES, WAYS, FAR, SPRITE, STEPS = 0, 0x1000, 0x20000, 0x60000, 0x70000, 0xa0000, 0xc0000
    put('rowtab', HEAP + ROWTAB)
    if name != 'rowtab_init':
        fill(ROWTAB, [y * 80 for y in range(320)])
    put('tilemap', HEAP + MAP)
    put('tiles_base', HEAP + TILES)
    fill(MAP, [HEAP + TILES + 1024 * rng.randrange(108) for _ in range(0x4000)])
    put('sin_start', HEAP + 0xf0000)
    for i in range(0, 108 * 1024, 7):           # the ground's masks: some zeros
        heap[TILES + 0x1b000 + i] = 0
    put('vectors', HEAP + WAYS)
    put('v7d698', HEAP + WAYS + 8 * 0x77f)
    put('ndist', HEAP + FAR)
    # directions within a unit of 16.16 and distances that keep the view on the map, as in a race
    fill(WAYS, [rng.randrange(0x4000) for _ in range(2 * 0x780)])
    fill(FAR, [rng.randrange(0x3000) for _ in range(320 * 70)])
    put('facing', rng.choice([0, 159, 160, 0x77f, rng.randrange(0x780)]))
    for v in 'view_x', 'view_y':
        put(v, rng.randrange(0x400), 2)
    page = [0, 0x3e80, 0x7d00, 0xbb80][k % 4]   # the game's pages
    for v in 'page_draw', 'page_from', 'page_to':
        put(v, page if v == 'page_draw' else rng.choice([0, 0x3e80, 0x7d00, 0xbb80]), 2)
    put('detail_lvl', 1 + k % 3, 2)
    put('demo_state', (k // 3) % 4)
    put('sky_at', 0xa0000 + rng.choice([0x7d00, 0x7d50, 0x7da0, 0x7df0]))
    put('spr_x', rng.choice([0, 1, 2, 3, 319, rng.randrange(320)]), 2)
    # on the last page nothing goes past 64 KB: the original's EDI leaves the video memory there for good
    put('spr_y', rng.randrange(100) if page == 0xbb80 else rng.choice([0, 199, rng.randrange(200)]), 2)
    put('spr_h', 256 if k == 4 and name not in ('box_draw', 'rows_restore') else rng.randrange(3, 100), 2)
    put('spr_w', rng.randrange(1, 90), 2)
    put('sprptr', HEAP + SPRITE)
    for i in range(0, 0x10000, 3):
        heap[SPRITE + rng.randrange(0x18000)] = 0
    put('clipy', 4 * rng.randrange(4) if name == 'spr_draw_scaled' else rng.randrange(20))
    put('ink', heap[SPRITE + 5], 1)
    put('border', rng.randrange(256), 1)
    put('scalep', HEAP + STEPS)
    fill(STEPS, [rng.randrange(4) for _ in range(0xa000)])
    put('pcx_src', HEAP + SPRITE)
    if name.startswith('pcx'):
        pcx, n = bytearray(), 0
        while n < 64000:                        # runs that cross rows, and one past the end
            r = rng.randrange(1, 64) if rng.random() < .7 else 0
            pcx += bytes([0xc0 | r, rng.randrange(256)]) if r else bytes([rng.randrange(0xc0)])
            n += r or 1
        heap[SPRITE:SPRITE + len(pcx)] = pcx[:0x18000]
        heap[SPRITE + len(pcx):SPRITE + 0x20000] = b'\x07' * (0x20000 - len(pcx))
    put('road_from', HEAP + 0x20000)
    put('road_to', HEAP + 0x40000)
    put('page_src', HEAP + 0x30000)
    put('pcx_skip', 0, 2)
    put('palptr', HEAP + 0x50000)
    put('dac_src', HEAP + 0x51000)
    put('dac_first', rng.randrange(200), 2)
    put('dac_count', rng.randrange(1, 56), 2)
    put('swap_n', rng.randrange(1, 40))
    for i, v in enumerate(('swap_tmp', 'swap_a', 'swap_b')):
        put(v, HEAP + 0x52000 + 0x100 * i)
    for v in 'probe_x', 'probe_y':
        put(v, rng.choice([-5, 0, 0xfff, 0x1000, 0x7fffffff, rng.randrange(0x1000)]))
    for v in 'vec_x', 'vec_y', 'vec_k':
        put(v, rng.randrange(-0x200000, 0x200000))
    put('player_keys', HEAP + 0x53000)
    put('joyfound', 1 if name == 'buttons_poll' else 0, 2)      # the port has no joystick
    put('joy_skip', k % 2, 2)
    put('joy_bits', 3, 1)
    put('kbd_busy', 1 if k % 11 == 10 else 0, 2)
    code = [0x1c, 0x9c, 0x39, 0x44, 0xc4, 0x48, 0xd0, 0xe0, 0x53, 0x01, 0xff][k % 11]
    put('keytab', HEAP + 0x54000)
    heap[0x54000:0x54018] = bytes(x for _ in range(12) for x in (rng.choice([code, code & 0x7f, 0x1e, 0x48]), rng.randrange(2)))
    put('last_scan', rng.randrange(256), 1)
    if name == 'rand':                          # 0: no srand, the seed the game starts with
        heap[:4] = struct.pack('<I', [0, 1, 8, 600, 0x7fff, 0x8000, 0xffff, 0x10000, 0x7fffffff, 0x80000000, 0xffffffff, rng.randrange(1 << 32)][k % 12])
    return code, [bytes(data), bytes(heap), rng.randbytes(0x40000), bytes(rng.randrange(64) for _ in range(768))]


def run(name, cases, seed):
    img, sym = Image('ww'), symbols()
    p = subprocess.Popen(os.environ.get('PORT_DRIVER', os.path.join(ROOT, 'build', 'port', 'asmdriver')).split(), stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    changed = 0
    try:
        for k in range(cases):
            rng = random.Random('%s %d %d' % (name, seed, k))
            code, parts = case(img, sym, name, rng, k)
            p.stdin.write(name.encode().ljust(32, b'\0') + struct.pack('<I', code) + b''.join(parts))
            p.stdin.flush()
            ours = [p.stdout.read(len(b)) for b in parts]
            if len(ours[3]) != 768:
                return '%s: case %d: the driver stopped' % (name, k), False
            theirs = original(img, name, code, parts)
            for what, a, b, before in zip(('data', 'heap', 'vram', 'palette'), ours, theirs, parts):
                a, b = bytearray(a), bytearray(b)
                if what == 'data':
                    for at, n in SCRATCH:
                        a[at - DATA:at - DATA + n] = b[at - DATA:at - DATA + n]
                changed += b != before
                if a != b:
                    d = [i for i in range(len(a)) if a[i] != b[i]]
                    return '%s: case %d: %d bytes of the %s differ, the first at 0x%x: %02x, not %02x' % (
                        name, k, len(d), what, d[0], a[d[0]], b[d[0]]), False
    finally:
        p.kill()
    return '%s: %d cases the same%s' % (name, cases, '' if changed else ', but nothing was changed'), changed > 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('routine', nargs='*')
    ap.add_argument('--cases', type=int, default=12)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) - 2))
    o = ap.parse_args()
    names = o.routine or list(A)
    with ProcessPoolExecutor(o.jobs) as ex:
        res = list(ex.map(run, names, [o.cases if n in SLOW else 3 * o.cases for n in names], [o.seed] * len(names)))
    for text, ok in res:
        if not ok or o.routine:
            print(text)
    bad = sum(not ok for _, ok in res)
    print('ASMTEST FAIL: %d of %d routines' % (bad, len(res)) if bad else 'ASMTEST OK: %d routines' % len(res))
    return bad > 0


if __name__ == '__main__':
    sys.exit(main())
