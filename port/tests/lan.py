#!/usr/bin/env python3
"""lan.py: two copies of the port play the link game over the network (port/src/lan.c), and must have the same race.

usage: [WINDOWS=join|host|both] .work/venv/bin/python port/tests/lan.py [head|cars|shoot|full|slow|next|menus|drop|quit ...]      (all of them: six minutes)

WINDOWS: which side is the Windows program (build/windows), under Wine.

Host and player two find each other, go through the menus and race with random keys, each with its own. gdb writes the
players' and the karts' records of every frame (at race_run's `ticks2++`), as port/tests/check.sh does.

    head   RACE HEAD TO HEAD, split screen      cars   RACE WITH ALL CARS, split screen
    shoot  SHOOT OUT GAME, split screen         full   RACE WITH ALL CARS, the whole screen for each
    slow   as head, by address (--join) and over a line that takes 8 ms each way and sometimes stops for 300
    next   as head, but gdb ends the race after 60 frames (nlaps to karts[0].fb2 - 1): the results, and the race after it
    menus  as cars, over the slow line; both play with the arrow keys in every menu, and player two last chose the other
           engines
    drop   player two is killed in the race: the host goes back to its menu by itself
    race2  the race for 2 to 8 (port/src/lan_race.c) with two, and the computer's drivers: a whole race of 3 laps, steered by
           PORT_LAN_PILOT. All computers must agree on the places, the times and the hits, and see each other's karts where
           their own computers have them
    race4  the same with four and no other drivers; one is killed during the race
    again  three players: the host ends the race from its menu, results, lobby, and a second race that player three
           leaves from the menu
    race8  the same with eight, all at once: at most a check for a computer with time
    end    the host is killed during a race of three: the others are back in the menu
    quit   something else connects first; then the host ends the link from the menu, and both are in their own again"""
import os
import random
import re
import shutil
import signal
import socket
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GAME = os.environ.get('PORT_GAME') or os.path.join(ROOT, 'build', 'port', 'wackywheels')
WINDOWS = os.environ.get('WINDOWS', '')
OUT = os.path.join(ROOT, '.work', 'port-check', 'lan' + (WINDOWS and '-windows-' + WINDOWS))
WINE = dict(WINEPREFIX=os.path.join(ROOT, '.work', 'wine'), WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree=;mshtml=')
RANGES = [(0x7ec64, 4), (0x6aa90, 0x340), (0x70720, 0x10), (0x68410, 0x208),
          (0x7ee5a, 2), (0x88b9c, 2)]       # ticks2, players, grid, karts 0 and 1; engines, laps
SIZE = sum(n for _, n in RANGES)
KART = 4 + 0x340 + 0x10
ENTER, ESC, UP, DOWN, LEFT, RIGHT, ALT, CTRL, SPACE = 0x1c, 1, 0x48, 0x50, 0x4b, 0x4d, 0x38, 0x1d, 0x39
MODES = ['head', 'cars', 'shoot', 'full', 'slow', 'next', 'menus', 'drop', 'quit', 'race2', 'race4', 'end', 'again']
SLOW = 'slow', 'menus'
RACE, END, NEXT = 66000, 88000, 120000


class Keys:
    def __init__(self):
        self.items = []

    def press(self, at, code, ms=80):
        self.items += [(at, code), (at + ms, code | 0x80)]

    def __str__(self):
        return ','.join('%d:%x' % i for i in sorted(self.items))


def script(mode, host):
    k = Keys()
    k.press(8000, ENTER)
    for t in 14000, 16500, 19000:
        k.press(t, ESC)
    for i in range(4):                          # COMM-BAT PLAY
        k.press(21500 + 500 * i, DOWN)
    k.press(24000, ENTER)
    if host:
        k.press(26000, ENTER)                   # HOST GAME
        k.press(28000, ENTER)                   # COMM-BAT FOR TWO
        t = 37500
        for _ in range({'cars': 1, 'menus': 1, 'full': 1, 'drop': 1, 'shoot': 2, 'quit': 3}.get(mode, 0)):
            k.press(t, DOWN)
            t += 700
        k.press(t, ENTER)
        if mode == 'quit':
            return k
        if mode == 'full':
            k.press(41500, DOWN)
        for t in range(42500, RACE - 1000, 2500):
            k.press(t, ENTER)
            if mode == 'menus':
                k.press(t + 1100, DOWN)
                k.press(t + 1800, UP)
    else:
        k.press(26500, DOWN)                    # JOIN GAME
        k.press(27500, ENTER)
        k.press(31500, ENTER)                   # the first on the list
        if mode == 'quit':
            return k
        for t in range(45000, 60000, 1500):     # another animal than player one's
            k.press(t, LEFT)
            k.press(t + 700, ENTER)
        if mode == 'menus':
            for i, t in enumerate(range(36000, RACE - 1000, 330)):
                k.press(t, (DOWN, DOWN, UP)[i % 3], 60)
    rng = random.Random(mode + str(host))
    t = RACE
    if mode == 'next' and host:
        for t in range(76000, NEXT, 2500):
            k.press(t, ENTER)
        t = RACE
    while t < (NEXT - 2000 if mode == 'next' else END):                              # drive: the same keys for every player on a computer of their own
        k.press(t, ALT, 900)
        k.press(t + rng.randrange(500), rng.choice([LEFT, RIGHT]), rng.randrange(80, 500))
        k.press(t + 600, rng.choice([CTRL, SPACE]))
        t += 1000
    return k


def pump(a, b, rng):
    """passes on what comes from a, later"""
    try:
        while True:
            d = a.recv(4096)
            time.sleep(.3 if rng.random() < .002 else .008)
            if not d:
                break
            b.sendall(d)
    except OSError:
        pass
    for s in a, b:
        try:
            s.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass


def slow_line(port, to):
    server = socket.create_server(('127.0.0.1', port))
    a, _ = server.accept()
    b = socket.create_connection(('127.0.0.1', to))
    for s in a, b:
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    for x, y in (a, b), (b, a):
        threading.Thread(target=pump, args=(x, y, random.Random(1)), daemon=True).start()


def play(mode, host, port):
    name = '%s-%s' % (mode, 'host' if host else 'join')
    path = os.path.join(OUT, name)
    shutil.rmtree(path, ignore_errors=True)
    os.makedirs(path)
    env = dict(os.environ, PORT_HEADLESS='1', PORT_LAN=str(port), PORT_KEYS=str(script(mode, host)),
               PORT_EXIT=str({'quit': 50000, 'next': NEXT}.get(mode, END + 6000)),
               PORT_SHOTS=','.join('%d:%s/%d.png' % (t * 1000, path, t) for t in ((60, 72, 78, 84, 92, 100, 118) if mode == 'next' else (35, 45, 55, 64, 70, 80, 93))))
    windows = WINDOWS in ('both', 'host' if host else 'join')
    if windows:
        env.update(WINE)
        env.pop('DISPLAY', None)
        env.pop('WAYLAND_DISPLAY', None)
    args = ['build/windows/wackywheels.exe' if windows else GAME, '--game', os.path.join(ROOT, 'original'), '--save', os.path.join(path, 'save'),
            '--name', 'host' if host else 'player-2']
    if mode in SLOW and not host:
        args += ['--join', '127.0.0.1']
    if mode not in ('drop', 'quit'):
        source = open(os.path.join(ROOT, 'src', 'game', 'race.c'), encoding='latin-1').read()
        at = re.compile(r'^    ticks2\+\+;$', re.M).search(source, source.index('\nvoid race_run(void)\n')).start()
        lines = ['set pagination off', 'set confirm off', 'set breakpoint pending on', 'set $ended = 0',
                 'break race.c:%d' % (source.count('\n', 0, at) + 1), 'commands', 'silent']
        lines += ['append binary memory %s/trace %#x %#x' % (path, a, a + n) for a, n in RANGES]
        if mode == 'next':
            lines += ['if ticks2 == 0', 'set var *(short *)0x88b9c = 6', 'end',
                      'if ticks2 == 60 && !$ended', 'set var *(short *)0x88b9c = *(short *)0x684c2 - 1', 'set $ended = 1', 'end']
        lines += ['cont', 'end']
        if mode == 'menus' and not host:
            lines += ['break lan_connect', 'commands', 'silent', 'set var *(short *)0x7ee5a = 2', 'cont', 'end']
        lines += ['run']
        with open(path + '/gdb', 'w') as f:
            f.write('\n'.join(lines) + '\n')
        args = (['port/tests/winegdb.sh'] if windows else ['gdb', '-q', '-batch']) + ['-x', path + '/gdb', '--args'] + args
    elif windows:
        args = ['wine'] + args
    log = open(path + '/log', 'w')
    return path, subprocess.Popen(args, env=env, cwd=ROOT, stdin=subprocess.DEVNULL, stdout=log, stderr=log)


def frames(path):
    try:
        d = open(path + '/trace', 'rb').read()
    except FileNotFoundError:
        return []
    return [d[i:i + SIZE] for i in range(0, len(d) - SIZE + 1, SIZE)]


def masked(f, mode=''):
    """without the pointers into each process's heap, and what belongs to the own screen or sound"""
    b = bytearray(f)
    if mode == 'shoot':     # six drivers who aren't there: grid_shuffle draws them from the computer's own clock
        for i in range(2, 8):
            b[4 + i * 0x68 + 0x26:4 + i * 0x68 + 0x28] = b[0x344 + i * 2:0x346 + i * 2] = bytes(2)
    for i in range(8):
        b[4 + i * 0x68 + 0x5e:4 + i * 0x68 + 0x62] = bytes(4)
    for i in range(2):
        for at in 0x4a, 0x4e, 0x60, 0x64, 0x72, 0x76, 0xd4, 0xd8:
            b[KART + i * 0x104 + at:KART + i * 0x104 + at + 4] = bytes(4)
    return bytes(b)


RACES = {'race2': 2, 'race4': 4, 'race8': 8, 'end': 3, 'again': 3}
RACE_EXIT = 170000


def race_script(mode, seat):
    k = Keys()
    k.press(8000, ENTER)
    for t in 14000, 16500, 19000:
        k.press(t, ESC)
    for i in range(4):                          # COMM-BAT PLAY
        k.press(21500 + 500 * i, DOWN)
    k.press(24000, ENTER)
    if seat:
        t = 29000 + 1500 * seat                 # one after the other: the seats are known
        k.press(t, DOWN)                        # JOIN GAME
        k.press(t + 1000, ENTER)
        k.press(t + 4000, ENTER)
        k.press(t + 7000, RIGHT)                # another animal
        if mode == 'again':
            k.press(72000, ENTER)               # seen the results
            if seat == 2:
                for i, code in enumerate((ESC, DOWN, ENTER)):
                    k.press(92000 + 700 * i, code)      # LEAVE GAME
        return k
    k.press(26000, ENTER)                       # HOST GAME
    k.press(28000, DOWN)                        # RACE FOR 2 TO 8
    k.press(28700, ENTER)
    keys = [DOWN, DOWN, LEFT, DOWN, DOWN] + [LEFT] * (mode != 'race2') + [DOWN]      # 3 laps; NONE
    for i, code in enumerate(keys):
        k.press(31000 + 500 * i, code)
    t = 39000 + 1500 * RACES[mode]              # START THE RACE, when everybody is there
    k.press(t, ENTER)
    if mode == 'again':
        for at in 65000, 97000:
            for i, code in enumerate((ESC, DOWN, ENTER)):
                k.press(at + 700 * i, code)     # END THE RACE
        k.press(72000, ENTER)
        k.press(76000, ENTER)                   # the second race
    return k


def race(mode):
    n, port = RACES[mode], 19980 + 8 * bool(WINDOWS) + list(RACES).index(mode)
    victim = {'race4': 3, 'end': 0}.get(mode)
    games, paths = [], []
    for seat in range(n):
        path = os.path.join(OUT, '%s-%d' % (mode, seat))
        shutil.rmtree(path, ignore_errors=True)
        os.makedirs(path)
        windows = WINDOWS == 'both' or WINDOWS == ('join' if seat else 'host')
        env = dict(os.environ, PORT_HEADLESS='1', PORT_LAN=str(port), PORT_KEYS=str(race_script(mode, seat)), PORT_LAN_PILOT='1',
                   PORT_LAN_TRACE=os.path.join(path, 'trace') if not windows else 'Z:' + os.path.join(path, 'trace'),
                   PORT_EXIT=str({'end': 100000, 'again': 104000}.get(mode, RACE_EXIT)),
                   PORT_SHOTS=','.join('%d:%s/%d.png' % (t * 1000, path, t) for t in (38, 50, 60, 66, 70, 74, 80, 90, 94, 102, 110, 120, 135, 150)))
        if windows:
            env.update(WINE)
            env.pop('DISPLAY', None)
            env.pop('WAYLAND_DISPLAY', None)
        args = (['wine', 'build/windows/wackywheels.exe'] if windows else [GAME]) + [
            '--game', os.path.join(ROOT, 'original'), '--save', os.path.join(path, 'save'), '--name', 'PLAYER %d' % (seat + 1)]
        log = open(path + '/log', 'w')
        games.append(subprocess.Popen(args, env=env, cwd=ROOT, stdin=subprocess.DEVNULL, stdout=log, stderr=log))
        paths.append(path)

    def text(i):
        try:
            return open(paths[i] + '/trace').read()
        except FileNotFoundError:
            return ''

    begun = time.time()
    stop, killed, over_at = time.time() + RACE_EXIT / 1000 + 20, victim is None, 0
    while time.time() < stop and any(g.poll() is None for g in games):
        time.sleep(.5)
        if time.time() > begun + 90 and not all('\nframe' in text(i) for i in range(n)):
            break
        if not killed and text(victim).count('\nframe') > 150:
            games[victim].kill()
            killed = True
        if mode not in ('end', 'again') and not over_at and all('\nover' in text(i) for i in range(n) if i != victim):
            over_at = time.time()
        if over_at and time.time() > over_at + 5:       # a picture of the results
            break
    for g in games:
        if g.poll() is None:
            g.kill()
        g.wait()
    left = [i for i in range(n) if i != victim]
    codes = [games[i].returncode for i in left]
    traces = [text(i) for i in range(n)]
    if mode == 'end':
        good = killed and all('\nover' in traces[i] and codes[k] == 0 for k, i in enumerate(left))
        return 'end: ' + ('the others left the race' if good else 'FAIL, codes %s' % codes), good
    if mode == 'again':
        want = [2, 2, 2], [2, 2, 2], [0, 0, 0], True
        got = [t.count('race ') for t in traces], [t.count('\nover') for t in traces], codes, all('gone 2\n' in t for t in traces[:2])
        overs = [[x for x in t.split('\n') if x.startswith('over')] for t in traces]
        good = got == want and overs[0] == overs[1] and overs[0][0] == overs[2][0]
        return 'again: ' + ('two races, the same results, one player left' if good else 'FAIL, %s %s' % (got, overs)), good
    faults = []
    if not over_at:
        return '%s: FAIL, the race did not end for all; frames %s' % (mode, [t.count('\nframe') for t in traces]), False
    lines = lambda i, word: [x for x in traces[i].split('\n') if x.startswith(word + ' ')]
    results = {lines(i, 'over')[0] for i in left}
    if len(results) != 1:
        faults.append('results differ: %s' % results)
    rows = [tuple(map(int, x.split(':'))) for x in results.pop().split()[1:]]
    drivers = 8 if mode == 'race2' else n
    if sorted(s for s, _ in rows) != list(range(drivers)):
        faults.append('results: %s' % rows)
    ran = [s for s, t in rows if t and s < n]
    if len(ran) < 2:
        faults.append('only %d players over the line' % len(ran))
    if victim is not None and any('gone %d\n' % victim not in traces[i] for i in left):
        faults.append('the one who left was not missed')
    for word in 'hit', 'place':
        sets = {tuple(sorted(lines(i, word))) for i in left}
        if len(sets) != 1:
            faults.append('%s differ: %s' % (word, sorted(map(len, sets))))
    # one computer decides on a hit: if all did, each would report it, and the lists would be the same too
    if any(len(set(lines(i, 'hit'))) != len(lines(i, 'hit')) for i in left):
        faults.append('a hit was reported more than once')
    # each kart is seen where its own computer had it, at most some frames ago
    at = [[x.split()[2:] for x in lines(i, 'frame')] for i in range(n)]
    seen = worst = 0
    for i in left:
        for j in left:
            if i == j:
                continue
            own = {}
            for f, p in enumerate(at[j]):
                own.setdefault(p[j], []).append(f)
            for f, p in enumerate(at[i]):
                if f < 5:
                    continue
                seen += 1
                late = min((abs(f - g) for g in own.get(p[j], [])), default=999)
                worst = max(worst, late)
    if worst > 12:
        faults.append('a kart was seen %s frames from where it was' % worst)
    shots, hits = sum(len(lines(i, 'shot')) for i in left), len(lines(left[0], 'hit'))
    if not hits:
        faults.append('nobody was hit')
    return ('%s: %s, %d players and %d drivers, %d over the line, %d shots, %d hits, %d positions seen, at most %d frames apart'
            % (mode, '; '.join(['FAIL'] + faults) if faults else 'SAME', n, drivers, len(ran), shots, hits, seen, worst), not faults)


def run(mode):
    if mode in RACES:
        return race(mode)
    port = 19950 + MODES.index(mode)
    if mode in SLOW:
        threading.Thread(target=slow_line, args=(port + 20, port), daemon=True).start()
    (hp, h), (jp, j) = play(mode, True, port), play(mode, False, port + 20 * (mode in SLOW))
    if mode == 'quit':
        time.sleep(30)
        with socket.create_connection(('127.0.0.1', port)) as s:
            s.sendall(b'GET / HTTP/1.0\r\n\r\n' + bytes(40))
    if mode == 'drop':
        time.sleep(76)
        j.send_signal(signal.SIGKILL)
    for p in h, j:
        try:
            p.wait(120)
        except subprocess.TimeoutExpired:
            p.kill()
    if mode in ('drop', 'quit'):
        said = [open(p + '/log').read() for p in (hp, jp)]
        good = h.returncode == 0 and 'Link with PLAYER 2' in said[0] and 'Link with HOST' in said[1]
        if mode == 'drop':
            good = good and 'Link closed: the other player is gone' in said[0]
        else:
            good = good and j.returncode == 0 and all('Link closed' in s for s in said)
        return '%s: %s' % (mode, 'the link was made and closed' if good else 'FAIL, see %s/log' % hp), good
    a, b = frames(hp), frames(jp)
    n = min(len(a), len(b))
    if n < 100:
        return '%s: only %d and %d frames of a race' % (mode, len(a), len(b)), False
    moved = len({f[4 + 0x16:4 + 0x1a] for f in a}), len({f[4 + 0x68 + 0x16:4 + 0x68 + 0x1a] for f in a})
    for i in range(n):
        x, y = masked(a[i], mode), masked(b[i], mode)
        if x != y:
            d = [k for k in range(SIZE) if x[k] != y[k]]
            where = ['engines' if k in (SIZE - 4, SIZE - 3) else 'laps' if k >= SIZE - 2 else
                     'player %d +%#x' % divmod(k - 4, 0x68) if 4 <= k < 0x344 else
                     'kart %d +%#x' % divmod(k - KART, 0x104) if k >= KART else '%#x' % k for k in d[:12]]
            return '%s: DIFF at frame %d of %d: %s' % (mode, i, n, ', '.join(where)), False
    ticks = [int.from_bytes(f[:4], 'little') for f in a[:n]]
    races = 1 + sum(y < x for x, y in zip(ticks, ticks[1:]))
    return ('%s: SAME, %d frames, races: %d, places of player one and two: %d and %d' % ((mode, n, races) + moved),
            min(moved) > 20 and races >= 1 + (mode == 'next'))


def main():
    if WINDOWS:
        subprocess.run(['wineboot'], env=dict(os.environ, **WINE), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    modes = sys.argv[1:] or MODES
    with ThreadPoolExecutor(3) as ex:           # each game keeps two processors busy
        res = list(ex.map(run, modes))
    for text, _ in res:
        print(text)
    ok = all(good for _, good in res)
    print('LANTEST OK' if ok else 'LANTEST FAIL')
    return not ok


if __name__ == '__main__':
    sys.exit(main())
