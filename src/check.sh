#!/bin/sh
# Compile the game's C (src/game, joined by tools/ww.py) with the game's options and compare every function with WW.EXE (addresses from
# analysis/ww_names.txt by name), then the fixup targets.   src/check.sh [-v]  (-v: also the diff lines)
# WWC=<install> (default WC95B, the game's compiler) builds with another Watcom from .work/toolchains/inst.
# tools/link/extra.c (fn_1c068 / fn_1c0ac, kept out of ww.c so -oe cannot inline them) is compiled
# and compared the same way after it. Last, tools/asm/asmcheck.py: src/wwasm.asm against 0x36A4E-0x409EE.
set -eu
cd "$(dirname "$0")/.."
w=.work/src; mkdir -p $w; rm -f $w/WW.OBJ $w/EXTRA.OBJ; python3 tools/ww.py $w/WW.C; cp tools/link/extra.c $w/EXTRA.C
for c in WW EXTRA; do
    tools/wc/wcc.sh .work/toolchains/inst/${WWC:-WC95B} $w $c.C -s -3r -oneatx | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' || true
    if [ "${1:-}" = -v ]; then .work/venv/bin/python tools/wc/objmatch.py ww $w/$c.OBJ
    else .work/venv/bin/python tools/wc/objmatch.py ww $w/$c.OBJ | grep -v '^      '; fi
done
[ -n "${WWC:-}" ] || .work/venv/bin/python tools/wc/refcheck.py     # and every reference, against src/match.ref
.work/venv/bin/python tools/asm/asmcheck.py     # src/wwasm.asm: the assembler module 0x36A4E-0x409EE
.work/venv/bin/python tools/ass/asscheck.py | tail -1
# the second, separate count: near misses gated by recorded rewrites (src/rewrites.txt; not MATCHes)
.work/venv/bin/python tools/wc/rewrite.py check | tail -1 || true
