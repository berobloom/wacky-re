#!/bin/sh
# Compile C with a Watcom C/C++32 install, headless under the stock DOSBox.
#
#   tools/wc/wcc.sh WCDIR SRCDIR FILE.C [wcc386 options]
#
# WCDIR is an install (e.g. .work/toolchains/inst/WC95B: BIN, H, LIB386); SRCDIR holds FILE.C and receives
# FILE.OBJ and WCC.OUT (the compiler's messages). Exit 0 when FILE.OBJ is newer than the start of this run.
# DOSBox runs on the dummy video driver, so nothing opens on screen. WCC=WPP386 picks another compiler in BIN.
#
# WCC_EMU=1 compiles with tools/wcc95/wcc95emu.py (the 9.5b image under unicorn) instead of DOSBox --
# no X server, no dosbox process; same contract (FILE.OBJ + WCC.OUT). WCC_EMU_SECONDS sets the compiler's
# own budget (default 600). Only for WCC386 (the emulator runs that image); WPP386 keeps the DOSBox path.
set -eu
[ $# -ge 3 ] || { sed -n 2,12p "$0"; exit 2; }
wc=$(cd "$1" && pwd); src=$(cd "$2" && pwd); file=$3; shift 3
base=${file%.*}
exe=${WCC:-WCC386}; bin=BIN
[ -f "$wc/BIN/$exe.EXE" ] || bin=BINB          # 10.0a keeps the DOS-hosted compilers in BINB only
stamp=$(mktemp); trap 'rm -f "$stamp"' EXIT
if [ -n "${WCC_EMU:-}" ] && [ "$exe" = WCC386 ]; then
    root=$(cd "$(dirname "$0")/../.." && pwd)
    py=${WCC_EMU_PY:-$root/.work/venv/bin/python}
    secs=${WCC_EMU_SECONDS:-600}
    # wcc95native.c runs the same image on the CPU itself (ww.c in 2.5 s instead of 120 s, the same OBJ);
    # WCC_EMU=unicorn, or a machine it does not run on, takes wcc95emu.py
    nat=$root/.work/wcc95native; ncsrc=$root/tools/wcc95/wcc95native.c
    if [ "$WCC_EMU" != unicorn ] && { [ "$nat" -nt "$ncsrc" ] ||
        { gcc -m32 -O2 -fno-stack-protector -fno-pic -no-pie -Wl,-Ttext-segment=0x60000000 "$ncsrc" -o "$nat.$$" &&
          mv -f "$nat.$$" "$nat"; } 2>/dev/null; } && "$nat" --probe 2>/dev/null; then
        "$nat" --exe "$wc/BIN/WCC386.EXE" --root "$src" --drive "C=$wc" --seconds "$secs" -- "$file" "$@" \
            > "$src/WCC.OUT" 2>&1 || true
    else
        timeout $((secs + 60)) "$py" "$root/tools/wcc95/wcc95emu.py" \
            --root "$src" --drive "C=$wc" --seconds "$secs" -- "$file" "$@" \
            > "$src/WCC.OUT" 2>&1 || true
    fi
    # the compiler passes the OBJ with a lower-case extension (PERM.obj); callers want $base.OBJ
    if [ ! -e "$src/$base.OBJ" ] && [ -e "$src/$base.obj" ]; then
        mv -f "$src/$base.obj" "$src/$base.OBJ"
    fi
    # a timed-out run leaves a truncated OBJ that is still newer than $stamp: drop it so we fail
    if grep -q 'did not exit' "$src/WCC.OUT"; then rm -f "$src/$base.OBJ" "$src/$base.obj"; fi
else
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 300 dosbox -noconsole -exit \
        -c "mount c \"$wc\"" -c "mount d \"$src\"" -c "set WATCOM=C:\\" -c "set INCLUDE=C:\\H" \
        -c "set PATH=C:\\BIN;C:\\BINB" -c "set DOS4G=QUIET" -c "d:" \
        -c "C:\\$bin\\$exe.EXE $* $file > WCC.OUT" -c exit >/dev/null 2>&1 || true
fi
tr -d '\r' < "$src/WCC.OUT" | grep -v '^$' | tail -8
[ "$src/$base.OBJ" -nt "$stamp" ] || [ "$src/$(echo "$base" | tr a-z A-Z).OBJ" -nt "$stamp" ]
