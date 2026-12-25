#!/bin/sh
# Compares the port with the original: port/tests/check.sh [asm] [title] [menus] [music] [race] [drive]
#
# Without a name all six, side by side: about two minutes. It needs the built port, the game's files in original/ and
# the captures of the original under DOSBox-X (captures/MANIFEST.md). Each game here runs without a window
# (PORT_HEADLESS) and has its own save folder; original/ is only read. The results stay in .work/port-check/.
#
#   asm     the C of the assembler routines and the game's bytes leave the same memory (asmtest.py)
#   title   the title screen, 4 s after the start: every pixel
#   menus   Enter ten times, 3 s apart, then once more: the ENGINES menu after the 8th and the track's overview after
#           the last, but for the parts that move. It only gets there with the original's timing (video.c).
#   music   the Apogee song and its voice, from a recording: notes and their time (audiocmp.py)
#   race    600 frames of the first race: the records of the eight players, byte for byte (racecmp.py)
#   drive   800 frames with the keys of captures/race_inputs.txt, and the records of the karts
#
# WINDOWS=1 port/tests/check.sh ...: the same with the Windows program (build/windows), under Wine.
#
# race and drive run in gdb, which writes the records at each `ticks2++` of race_run. The starting grid
# depends on the time spent in the menus, so gdb gives grid_shuffle the original run's: 459.
set -u
cd "$(dirname "$0")/../.."
out=$PWD/.work/port-check
game=$PWD/build/port/wackywheels
python=.work/venv/bin/python
run= debugger="gdb -q -batch"
if [ -n "${WINDOWS:-}" ]; then
    out=$PWD/.work/port-check/windows
    game=build/windows/wackywheels.exe
    run=wine debugger=port/tests/winegdb.sh
    export PORT_DRIVER="wine build/windows/asmdriver.exe" WINEPREFIX="$PWD/.work/wine" WINEDEBUG=-all
    export WINEDLLOVERRIDES="mscoree=;mshtml="     # no questions about Mono and Gecko
    unset DISPLAY WAYLAND_DISPLAY
    wineboot > /dev/null 2>&1
fi
[ -x "$game" ] || { echo "PORTCHECK: build the port first (port/README.md)"; exit 2; }
mkdir -p "$out"

fail() { echo "FAIL $*"; exit 1; }

play() {                                # play NAME [VARIABLE=value]...
    name=$1; shift
    rm -rf "$out/save-$name"
    env PORT_HEADLESS=1 "$@" timeout 120 $run "$game" --game original --save "$out/save-$name" > "$out/$name.log" 2>&1
}

keys=""; t=8000                         # the way to the first race
for i in 1 2 3 4 5 6 7 8 9 10; do
    keys="$keys$t:1c,$((t + 80)):9c,"
    [ $i = 8 ] && engines=$((t + 2900))
    t=$((t + 3000))
done
t=$((t + 6000))
keys="$keys$t:1c,$((t + 80)):9c"

check_asm() { $python port/tests/asmtest.py; }

check_title() {
    rm -f "$out/title.png"
    play title PORT_SHOTS=4000:"$out/title.png" PORT_EXIT=4200
    r=$($python port/tests/shotcmp.py "$out/title.png" captures/title_ww.png "$out/title-diff.png")
    case "$r" in SAME*) echo "$r";; *) fail "$r";; esac
}

check_menus() {
    rm -f "$out/engines.png" "$out/overview.png"
    play menus PORT_KEYS="$keys" PORT_SHOTS="$engines:$out/engines.png,$((t + 8000)):$out/overview.png" PORT_EXIT=$((t + 8300))
    for pair in engines:engines_menu_ww overview:race_overview_ww; do
        r=$($python port/tests/shotcmp.py "$out/${pair%%:*}.png" "captures/${pair#*:}.png" "$out/${pair%%:*}-diff.png")
        echo "${pair%%:*} $r"
        echo "$r" | awk '{ p = $7; gsub(/[(%)]/, "", p); exit !($3 < 20 && p < 3) }' || fail "${pair%%:*}"
    done
}

check_music() {
    rm -f "$out/music.wav"
    play music PORT_WAV="$out/music.wav" PORT_KEYS=8000:1c,8080:9c PORT_EXIT=17000
    python3 port/tests/audiocmp.py "$out/music.wav" captures/apogee_ww.wav
}

trace() {                               # trace NAME FRAMES CAPTURE [INPUTS]
    line=$(awk '/^void race_run\(void\)$/ { f = 1 } f && /^    ticks2\+\+;$/ { print NR; exit }' src/game/race.c)
    bin=$out/$1.bin
    rm -rf "$bin" "$out/save-$1"
    {
        echo "set pagination off"
        echo "set confirm off"
        echo "set breakpoint pending on"
        printf 'break grid_shuffle\ncommands\nsilent\nset var racetime = 459\ncont\nend\n'
        printf 'break race.c:%s\ncommands\nsilent\n' "$line"
        for range in 0x7ec64:0x7ec68 0x6aa90:0x6add0 0x70720:0x70730; do
            echo "append binary memory $bin ${range%:*} ${range#*:}"
        done
        if [ -n "${4:-}" ]; then
            echo "append binary memory $bin 0x68410 0x68c30"
            python3 port/tests/raceinput.py gdb "$4"
        fi
        printf 'if ticks2 >= %s\nkill\nquit\nend\ncont\nend\nrun\n' "$2"
    } > "$out/$1.gdb"
    [ -n "${4:-}" ] && printf RCK1 > "$bin"
    env PORT_HEADLESS=1 PORT_KEYS="$keys,$((t + 8500)):39,$((t + 8580)):b9" PORT_EXIT=$((t + 200000)) timeout 300 \
        $debugger -x "$out/$1.gdb" --args "$game" --game original --save "$out/save-$1" > "$out/$1.log" 2>&1 < /dev/null
    [ -f "$bin" ] || fail "no race ($out/$1.log)"
    python3 port/tests/racecmp.py "$3" "$bin" "$2"
}

check_race() { trace race 600 captures/race_trace_ww.bin; }
check_drive() { trace drive 800 captures/race_drive_ww.bin captures/race_inputs.txt; }

[ $# -gt 0 ] || set -- title menus music race drive asm
for c; do
    case $c in asm|title|menus|music|race|drive) ;; *) echo "no check called $c"; exit 2;; esac
    (check_$c > "$out/$c.result" 2>&1; echo $? > "$out/$c.status") &
done
wait
bad=0
for c; do
    [ "$(cat "$out/$c.status")" = 0 ] || bad=1
    sed "s/^/$c: /" "$out/$c.result"
done
[ $bad = 0 ] && echo "PORTCHECK OK" || echo "PORTCHECK FAIL"
exit $bad
