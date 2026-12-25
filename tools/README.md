# tools/

Python 3 with `capstone unicorn pillow` (`python3 -m venv .work/venv &&
.work/venv/bin/pip install capstone unicorn pillow`). Run with the venv's
python. Every tool prints its usage with no arguments.

| Tool | Does |
|---|---|
| `mz.py FILE...` | MZ header at the right offsets, entry, image size, relocs, bound LE/NE/PE, packer and compiler strings, sha256 |
| `dosrun.py` | drive the dos-re-suite DOSBox-X from scripts: start/stop on Xvfb, type, key (real hold), shot, mem, find, poke, regs, save/load, `locate` (LE deltas) |
| `dosrun.py runto 0xLIN out.bin [secs] [line]` | break at a linear address (a packed program's real entry), dump RAM 0..0xA0000 there |
| `real/disasm16.py DUMP CS START [END\|+N]` | 16-bit disassembly from a RAM dump or a `.state`, targets as `CS+xxxx` |
| `real/unlzexe.py PACKED.EXE OUT.EXE` | LZEXE 0.91 to a plain MZ (entry, stack, relocations) for Ghidra/REA; checked against RAM on Dave |
| `real/statedump.py STATE ...` | read RAM out of a DOSBox-X save state: `--get`, `--slurp`, `--find`, `--seg` |
| `real/raw2png.py RAW PAL OUT [w] [scale]` | indexed framebuffer to PNG (6-bit DAC palettes scaled ×4) |
| `le/leparse.py EXE OUT` | LE (DOS/4GW) loader: applies fixups, writes `OUT.elf` (for Ghidra/REA/objdump), `OUT.json`, `OUT.objN.bin` |
| `le/disasm.py PROG ADDR [N\|--func]` | 32-bit disassembly at image addresses, strings and names annotated |
| `le/funcs.py PROG` | function list by recursive descent + call seeding; Watcom `__FILE__` source names |
| `le/xref.py PROG 0xADDR\|'text'` | code references to an address or to strings containing text |
| `le/emu.py` | run single functions under Unicorn with Python stubs for callees (Watcom convention) |
| `ghidra/decomp.sh PROG` | Ghidra headless: apply `analysis/PROG_names.txt`, add `PROG_funcs.tsv` starts, dump all to `.work/ghidra/PROG.c` |
| `ghidra/fn.sh PROG 0xADDR...` | print one function from that dump |
| `tp/tpc.sh TPDIR SRCDIR FILE.PAS` | compile with Turbo Pascal under stock DOSBox, headless [SAM2] |
| `tp/rtlcmp.py TARGET.EXE REF[,REF..] [SEG..]` | classify target routines against reference builds of one compiler: `same` (layout bytes as wildcards), `layout` (only numbers differ), `differ`; with `tp/rtltest/*.PAS` (built by `tp/tpc.sh`) it pins the Turbo Pascal version [SAM2] |
| `tp/inventory.py UNPACKED.EXE OUT.json` | Turbo Pascal MZ: segments from the relocated words, routines by recursive descent, `frame_only` candidates; writes a matching-decomp recipe skeleton [SAM2] |
| `wc/libmatch.py PROG LIB [LIB..]` | Watcom/OMF: which library modules occur byte for byte (fixups masked) in an LE program; compares patch levels to pin the compiler version [wacky] |
| `wc/fndiff.py PROG OBJ FN` | Watcom near-miss function vs the game: aligned instruction-by-instruction diff (fixup bytes masked, addresses shown as `@`); use it instead of `wc/objdiff.py`, whose byte alignment marks everything after a 1-byte drift [wacky] |
| `wc/stackmap.py OBJ PROG FN [-v]` | a function's stack frame, ours and the game's: frame size, the 4-byte slots touched, the holes; `-v` the instructions per slot. For near misses whose rows are only `[esp+N]` displacements: same slot set = permutation, different set = different objects (GOTCHAS levers) [wacky, from redcat-rrr-re] |
| `wc/slotroles.py PROBE.C FN 0xADDR VARIANTS.py` | `wcc95/vbatch.py` for slot permutations: per variant the row count AND the slot each variable got (`ROLES` = a regex per variable over `stackmap.py -v`), with the game's line first [wacky] |
| `wcc95/slottrace.py FILE.C OUT` (+ `slotread.py`, `slotsim.py`) | Watcom 9.5b's stack-slot allocator traced inside the real WCC386 (dos-re-suite gdb stub): the temp list before/after RoughSortTemps and AssignOtherLocals' size sort, every location handed out; `slotsim.py` simulates the chain and searches which declaration order / savings / types give a wanted frame (findings/compiler.md "Stack slots") [wacky] |
| `grind run/submit src/ww.c:FUNC [--alone]` (../grind-machine, `grind.toml`) | The upstream decomp-permuter driver over the 9.5b emulator, here (`run`) or queued on the grind machine (`submit`, `status`, `pull`, `cancel`); replaced `wc/wcperm.py` (2026-12-13). Parallel workers, `--stop-on-zero`, candidates recounted with fndiff's count into `rows.txt`, the best 20 kept. In place in ww.c by default (~2.5 min/try), `--alone` scouts at ~0.7 s/try (verify winners in place; alone now carries ww.c's `#pragma aux` lines and its own prototypes of called functions). pcx_load 5 -> MATCH (iter 114, as wcperm.py). Where astperm reuses only the randomization passes in permlib's batched walk, this runs permuter.py itself [grind-machine, from redcat-rrr-re] |
| `wcc95/wcc95native.c` | runs WCC386 9.5b on the CPU itself (LDT segments, no emulator): ww.c in 2.5 s instead of 120; `WCC_EMU=1` uses it, `WCC_EMU=unicorn` the old way |
| `wc/vfast.py NAME [VARIANTS.py]` | scores spellings of one function in place, fast; `--search` (places together), `--oracle` (which value the allocator should serve earlier or later); `--sched SECONDS` tries every other choice of the instruction scheduler |
| `ass/stmtsearch.py MODULE FUNC [--helper NAME]` | statement-level search for a sound library function (Watcom 10.0 under Wine): moves, renames, splits, folds; an interpreter drops what behaves differently; starts from the text and from its plain form; `--helper` varies an inlined function first. Test: `ass/test_stmtsearch.py` finds both matches of 2026-12-25 again in 20 s |
| `wc/archive/` | the scratch scripts of the last matches, packed, as a record |
| `wc/vauto.py` | variants file for `vfast.py --search` that finds its own places: block cuts, extra uses, locals, declaration orders at every line |
| `wc/nmgrind.py [NAMES]` | grind (../grind-machine) over the near misses, one after the other; results in `.work/nmgrind.tsv` |
| `wcc95/wcc95slots.py FILE.C OUT` | slottrace's log under wcc95emu instead of DOSBox/GDB (redcat's wccslots ported): same PASS/PRE/POST/LOC format, `slotsim.py` consumes either; probed OBJ checked byte-identical to a plain compile [wacky, from redcat-rrr-re] |
| `wcc95/slotsearch.py LOG FN DECL [WANT]` | searches declaration orders and use weights in slotsim's simulation for a wanted stack frame; hits are predictions, compile them |
| `wc/astperm.py NAME 0xADDR 0xEND` (+ `wc/permlib.py`) | Syntax-tree permuter: decomp-permuter's randomization passes (temp for a subexpression, split/chained assignments, no-op blocks, ...) on one function of `src/ww.c` parsed with pycparser after `cpp` with the WC95B headers; body spliced under the original signature, scored and walked by `permlib.py` (shared with `wc/permute.py`). `--check LIST` proves the print round trip in place. MATCHING.md 7b [wacky] |
| `wc/jumpland.py PROG OBJ [NAME..]` | near-miss jumps whose target is not the game's (both followed through fndiff's alignment): missed `continue`/`break`/`goto`, merged tails; no names = every open nearmiss.txt line. fndiff prints targets as `@` and cannot show these [wacky] |

LE workflow:

```sh
tools/le/leparse.py original/GAME.EXE .work/le/game
tools/le/funcs.py game > analysis/game_funcs.tsv
tools/le/xref.py game 'some string'
tools/le/disasm.py game 0x15a14 --func
TMPDIR=<dir without dots> tools/ghidra/decomp.sh game   # GHIDRA_INSTALL_DIR
```

Real-mode workflow: boot under the harness, `dump_memory 0 0 655360` (or a
`save_state`), find CS/DS for this boot, then `real/disasm16.py`. For Ghidra on
a 16-bit MZ, import the EXE directly; Ghidra's `FUN_seg_off` uses its own
segment numbering: convert through the CS offset, never pass Ghidra's
addresses to gdb.

Name per-session one-off probes `tools/probes/<topic>.py`; promote a probe to
`tools/` when a check or a second session uses it.
