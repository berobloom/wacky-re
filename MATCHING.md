# MATCHING: rebuilding WW.EXE's C byte for byte

The pattern is the one fnv_decomp (github.com/momusdigital/fnv_decomp) used and
sam-re's `MATCHING.md` worked through for Turbo Pascal. Here it is adapted to a
1994 Watcom C game in a DOS/4GW LE executable:

1. pin one exact binary;
2. recover the exact toolchain;
3. match the libraries first (they are free matches);
4. keep one list of every function: the plan and the progress meter;
5. one check nobody can argue with: a function is byte-identical or it is not;
6. rewrite functions one at a time in C until each compiles to the same bytes;
7. name things with their evidence, and say what is known about every near miss.

This file is the workflow. The traps and levers it points at live in
`GOTCHAS.md` ("This project's traps"); the numbers live in `src/matched.baseline`,
`src/nearmiss.txt` and `PROGRESS.md`. Do not copy them here.

## 0. The target (CONFIRMED)

`original/WW.EXE` 1.1, checksum in `original/SHA256SUMS`: an MZ stub with
DOS/4GW bound in front of an LE program. Addresses are the LE image's own (code
object at 0x10000), as `tools/le/leparse.py` loads them into `.work/le/ww.*`.
Layout of the code object (`findings/executables.md`, "Code layout"):

| Range | What | Rebuilt from |
|---|---|---|
| 0x10000-0x1025F | `BEGTEXT`, then the initialisers of local arrays | the compiler, from `src/game` |
| 0x10260-0x36A4D | **the game's C: one module**, about 222 functions | `src/game` (this file's subject) |
| 0x36A4E-0x409EE | hand-written assembler, about 40 KB | `src/wwasm.asm` (nasm) reassembles to it byte for byte (`tools/asm/asmcheck.py`, run by `src/check.sh`) and is linked instead of the game's bytes; raw disassembly, names still to come |
| 0x409EF- | libraries: Watcom clib and other modules, in WLINK's order | the libraries themselves |

## 1. The toolchain

- **Compiler: Watcom C/C++32 9.5b** (9.5 plus patches A and B). CONFIRMED that
  it is Watcom C/C++32 (run-time copyright string); 9.5b is STRONGLY SUPPORTED by
  `tools/wc/libmatch.py ww` against CLIB3R.LIB of 9.5 / 9.5a / 9.5b: 72 / 84 / 93
  modules found byte for byte.
- **Options: `-s -3r -oneatx`.** `-s -3r -oailrt` is STRONGLY SUPPORTED (no
  stack check, register calling convention, the optimisations the code shows);
  `-oneatx` and `-oatx` give the same bytes, and `-oneatx` is LIKELY the actual
  command line (`findings/executables.md`, "Options").
- **Install:** `.work/toolchains/inst/WC95B` (also `WC95`, `WC95A` for
  comparisons). Where the floppies and patches come from and how to install
  them under DOSBox: `harness/TRAPS.md`, "Watcom 9.5 install".
- **Driver:** `tools/wc/wcc.sh WCDIR SRCDIR FILE.C [options]` runs WCC386 headless
  under the stock DOSBox (dummy video driver). It writes `FILE.OBJ` and the
  compiler's messages to `WCC.OUT` in SRCDIR, and exits 0 only when the object
  is newer than the start of the run. Every directory can compile in parallel;
  the permuter runs six at a time.
- There is **no per-function optimisation control** in WCC386: every function
  is compiled with the same options (GOTCHAS, dead ends).

## 2. Libraries first

`tools/wc/libmatch.py [-l] ww LIB...` rebuilds each module of an OMF library
with the fixup bytes masked and searches for it in the code object. The clib
modules after 0x409EF match as they are, so they need no source. Which of the
other paragraph-aligned modules after 0x409EF belong to the sound library is
open (`findings/executables.md`, open questions).

## 3. The list of work

- `analysis/ww_names.txt`: every function and global by address,
  `0xADDR name  # LEVEL: why`. `src/check.sh` takes each function's address
  from here by name, so a function without an entry is not compared.
- `src/nearmiss.txt`: every function that compiles but differs, ranked by
  instruction rows (`tools/wc/nearmiss.sh` regenerates the numbers; the status
  column is kept by hand). Status: empty = open, `MATCH`, `SKIP: <causes, what
  was tried>`, `LAYOUT: <why it is not fixable in C>`. The header has the rules.
- `PROGRESS.md`, `docs/WWPROGRESS.HTML` and `docs/WWSOUND.HTML` (the sound library): written by `tools/progress.py` from
  a fresh build, never by hand.

## 4. The check: `src/check.sh`

```sh
src/check.sh            # join src/game (tools/ww.py) as .work/src/WW.C, compile, compare every function and reference
src/check.sh -v         # also the differing lines
src/check.sh 2>&1 | grep -cE ' MATCH at'    # the number that counts
```

It deletes the old object first (a compile error must not score the previous
one), compiles with the options above and runs `tools/wc/objmatch.py ww`: each
public's bytes, fixup bytes masked, against the game at its address from the
names file. Then it checks that the fixup targets agree with the names
("fixups: N named targets agree").

**One module, many files.** The compiler has to see the C as one text in the order of the program: `#include`d parts already
give other code in `chat`. `src/game/files.txt` has that order, and `tools/ww.py` joins the files and our own headers.
`tools/rename.py LIST` changes names in the C, the assembler, the port and the notes at once.
After a change of names, files or declarations `src/check.sh` must also say `REFERENCE SAME` (`tools/wc/refcheck.py`):
every code byte, and the address behind each reference, as in `src/match.ref`.

`src/game` is compared as one object file, function by
function. A playable build needs the asm module and a WLINK step that
reproduces the library order.

**The rule:** the MATCH count only goes up. `src/matched.baseline` holds it;
raise it in the same commit as the code that adds a MATCH, and only after
`src/check.sh` shows the count one higher. `overnight/check.sh` fails a run
whose count drops below the baseline. Run `tools/wc/nmrefs.py` after every
change (section 6).

**Changing the counting rule is the human's decision.** On 2026-11-19 comparing branches between our
own functions by target rather than distance (reccmp-style) was asked first and done after a yes (+3:
demo_rec, pic_show, fade_out; `test_objmatch.py` shifts one branch by 4 to prove the rule can fail).
On 2026-12-11 the human approved a **second, separate count**: near misses whose compiled code
becomes the game's under recorded, condition-checked rewrites (`src/rewrites.txt`,
`tools/wc/rewrite.py`, isle's ReproBit "retail_exact" class). A rewrite is not a MATCH, the
MATCH count and `src/matched.baseline` never include it, and `src/game` is not changed for it.
`src/check.sh` prints the second number last (`rewrites: N functions gated, M stale`). Since 2026-12-25 the progress
pages leave it out (the human's decision): every function matches from C, so it is 0. A line goes
STALE when the C changes under it: search it again (`rewrite.py search NAME 0xADDR --write`) or
delete it. A C change that turns a gated function into a MATCH removes its line in the same commit.
Two such changes are pending (QUESTIONS, "Undecided by the human"): asm stand-ins, a patched compiler.

## 5. Matching one function

1. **Write the C** in `src/game` at its address order (joined to one file, address
   order, tables first: the module's layout is the compiler's, so the order in
   the file is the order in the binary).
2. **Run `src/check.sh`.** MATCH: raise the baseline, set the `nearmiss.txt`
   status, commit.
3. **Otherwise read the diff before changing anything:**
   `tools/wc/fndiff.py ww .work/src/WW.OBJ NAME 0xADDR`. OURS is the LEFT
   column, the game the RIGHT. The last line is the row count. Subtract the fake
   rows first (masked fixups, stack displacements only): GOTCHAS, "Reading a
   near-miss diff".
   `tools/wc/fncompare.py` answers what fndiff cannot (instruction counts per
   side, same text but different encoding); `tools/wc/objdiff.py` shows the two
   full listings.
4. **Classify the rows** against GOTCHAS: a lever that produced MATCHes before
   ("Levers that produced MATCHes"), or a documented dead end ("Dead ends: SKIP
   at once"). A dead end gets `SKIP:` with the cause, not another evening.
5. **Probe spellings in bulk, decide in place.** `tools/wc/variants.py` scores
   many copies of the function in one compile. Copies appended to a probe file
   can score differently from the same code in `src/game` (shared epilogues,
   different scheduling), so score the unchanged control copy first, and
   compile the winner in place before believing it (GOTCHAS, "Probes").
6. **Write down what you learned.** A near miss keeps a `/* differs: ... */`
   note above it in `src/game` with the causes and the spellings tried; the
   `nearmiss.txt` line gets the count and the status. Commit after each
   function, MATCH or SKIP.

## 6. A near miss is not a proof: `tools/wc/nmrefs.py`

A matching function proves the C means what the game's code does. A near miss
does not: fndiff prints every absolute address as `@`, so a wrong global or a
wrong call can hide in a low row count. `nmrefs.py ww .work/src/WW.OBJ [-v]
[NAME=0xADDR ...]` reduces both sides to the addresses they use (globals,
strings, calls, jump targets), which survive register and slot differences.
With no names it checks every open line of `nearmiss.txt`. It has found four
near misses that behaved differently from the game.

After a change, compare its output with the previous commit's object:
- a new address on one side = a behaviour difference: fix it or do not keep
  the change;
- only counts moving (one more reload of a global, a block laid out
  differently) = the same behaviour, but write it down in `nearmiss.txt`.

## 7. The permuter: `tools/wc/permute.py`

For a near miss whose remaining rows are register or slot choices, a random
search over equivalent spellings can find what hand probes do not
(release_check MATCH, kart_bump 49 -> 36, chat 194 -> 122 in iter 56).

```sh
tools/wc/permute.py [--weighted] [--slack N] [--hill] NAME 0xADDR 0xEND [ROUNDS [COPIES [SEED]]]
tools/wc/permute_all.sh LIST [JOBS [ROUNDS [COPIES]]]   # LIST: "name ourbytes 0xADDR" lines
PERMUTE_FLAGS=--weighted tools/wc/permute_all.sh LIST   # options for every run
grep -H 'final best\|^control' .work/perm_all/*.log
```

Each round compiles `src/game` plus COPIES mutated copies of the function in
`.work/perm/NAME/`. Copies that do not compile are dropped by their `WCC.OUT`
error line, and a source text already scored is not compiled again.

Mutations (borrowed from decomp-permuter's random-mode passes, as regexes
over the source):
- compare operand swap, commuted operands;
- `if (x)` / `while (x)` / `x != 0` / `!x` / `x == 0`;
- `i++` / `++i` / `i += 1` / `i = i + 1`, and `x = x op y` <-> `x op= y`;
- `< N` / `<= N-1`;
- `x = a op b` -> `x = a; x op= b` (scalars only);
- `a = E; b = a;` <-> `b = a = E;`;
- declaration order;
- local types and an `(int)` cast on a compared operand (both `!`);
- an unused pad local;
- a no-op statement (`;`, `if (1) {}`, `do {} while (0);`);
- swapping two independent statements (`!`).

Search: decomp-permuter's random walk rather than pure hill climbing. A sixth
of each round's copies restart from the best; the rest mutate the walk's
current position, which follows the round's winner when it is no worse, and
with probability 0.3 when it is at most `--slack` worse. `--hill` is the old
rule. `--weighted` ranks candidates with decomp-permuter's scorer weights:
5 for a pair with the same mnemonic (register or slot), 60 for a row that only
moved, 100 for an inserted or missing row. The reported score stays in rows,
because rows are what `nearmiss.txt` counts.

A function defined under an alias (showlines is `showlines_def` with
`#pragma aux showlines_def "showlines_"`) is found through that pragma.

**A winner is a candidate, not a result.** Before keeping one:

1. **Put it in place** (replace the function in a copy of `src/game`), compile,
   and compare its fndiff count with the current in-place count. The
   permuter's score is an appended copy's score: ent_sprites_load scored 34 as a
   copy and 75 in place.
2. **Read its source diff, line by line, for behaviour.** A regex mutation can
   change the meaning: until iter 56 the commute and bound mutations broke
   expressions, and the statement swap moved a call before the call it
   depended on and a read before its write (faces_load, overlay_draw,
   players_project, netkeys_in, pic_at). The swap now refuses pairs that share
   an identifier or contain a call; still read every swap. A type change
   (`short` <-> `int`) must hold every value the variable takes.
3. **Undo the unsafe mutations and score again;** keep what is left only if it
   still gains.
4. **Apply all the kept winners together, run `src/check.sh` and nmrefs**
   against the previous commit, record each in `nearmiss.txt`
   (`iter N permute.py a -> b: <mutations>`), and commit. A winner with a
   1-row gain that moves nmrefs counts is not worth keeping.

**How often a probe winner loses in place (2026-11-18 batches):** 4 of 19 winners scored better as
appended copies than in place (demo_mode, grid_random, grid_shuffle, volume_menu), 3 more in batch 3
(zone_menu 84 -> 88, kart_move 10 -> 11, leaderboard 36 -> 39): about 1 in 4 to 1 in 3.

**Statement swaps changed behaviour in 6 winners before the `independent()` guard** (line_points,
netkeys_in read `c` before setting it, pic_at used `spr_w` before its store, overlay_draw,
players_project, faces_load moved `datfind()` after the `fread()` that needs it). Every regex mutation
is a behaviour risk; decomp-permuter mutates a parsed C tree (pycparser, `PERM_IGNORE`/`PERM_PRETEND`
for `#pragma aux`), the step to take if the permuter is extended again. LIKELY (done in iter 107:
`astperm.py`, below)

**A copy's score depends on the function after it** (iter 107, CONFIRMED on screenshot): the game's
836 bytes of screenshot end with `add esp,0x1c; pop edx; pop ebx; ret` (0x11806), which is not its
code (its frame is 0x514) but a piece the compiler put before the next function's label
(music_start jumps to that `ret`). A copy followed by another copy does not get it, the copy
followed by the real neighbour does: until iter 107 the last copy of every round scored 4 rows
better on screenshot, with any text. `permlib.compile_round` now appends one unscored copy after the
scored ones, so every scored copy has the same neighbour; the in-place check (point 1) is still
what counts.

### 7b. Tree mutations: `tools/wc/astperm.py`

```sh
tools/wc/astperm.py [--all] [--only P1,P2] [--weighted] [--slack N] [--hill] NAME 0xADDR 0xEND [ROUNDS [COPIES [SEED]]]
tools/wc/astperm.py --check LIST          # round trip of every LIST function, in place
PERMUTER=astperm tools/wc/permute_all.sh LIST [JOBS [ROUNDS [COPIES]]]
```

Runs decomp-permuter's own randomization passes (`.work/decomp-permuter`, MIT, clone of
simonlindholm/decomp-permuter at 860b6d9; its pycparser fork) on NAME's syntax tree: `cpp` with the
WC95B headers (lower-case symlinks in `.work/astperm/h`, the Watcom keywords defined away), the whole
of `src/game` parsed (it parses as it is: pragmas and all), NAME's body mutated, printed, and spliced
under NAME's signature as written. Scoring and the random walk are `tools/wc/permlib.py`, shared with
`permute.py` (same seed, same output as before the split: checked on showlines).

What it adds to the regex permuter: a temporary for a subexpression assigned at an earlier point
(`temp_for_expr`, decomp-permuter's main pass), a variable replaced by its value, split and chained
assignments, `if (v) {}` and other no-op blocks, struct reference forms, `x ^ 0` / `0, x` / `x * 0`,
self-assignments, condition and inequality forms. Left out unless `--all`: statement moves, deletions,
type changes, masks, narrowing casts, factored multiplies, duplicated assignments, split assignments
and a reused variable as a temporary (they change behaviour). **The first batch (iter 107, 43 near
misses) proved the last two unsafe:** net_recv's 4 -> 2 wrote `crc = buf[4];` over the live CRC
(decomp-permuter's reuse test goes by text position), overlay_draw's 29 -> 22 had
`spr_y -= 2` split into `spr_y = 2; spr_y = spr_y - spr_y;`. `--reduce FILE` shrinks a winner by
undoing its change hunks in place one at a time (repeated until stable); read what is left. `!` labels mark passes that move or copy an evaluation without checking calls in between
(`temp_for_expr`, `expand_expr`): read the diff (point 2 above).
**The second batch (iter 108, safe profile) found no clean match.** Two 0-row winners read a local
that is never assigned (duck_targets's `nplayers = n`; in_sector's reduced `slopes[new_var2]`, its
assignment lost with an undone hunk); `--reduce` now prints UNINITIALIZED for a permuter temp it
never sees assigned. Four winners need only an empty test: net_recv 4 -> 0 (`if (buf) {}` /
`if (&rcrc) {}` right after the crc loop), grid_random 26 -> 24 (`if (r && r) {}`), screenshot,
pcx_load. They show which value's live range decides the allocation, not what was written; none
has a natural spelling yet (SPECULATIVE: a debug macro compiled to an empty test).

The printed body is the preprocessed one (macros expanded, comments gone, every block braced).
**Round trip, 2026-11-27: all 70 near misses print back to the same code in place**
(`--check` on check.sh's "differs" list); a run also compiles the printed body next to the original
and says so if they differ. A winner is a candidate exactly as above, and it has to be written back
in the file's own style (macros, comments) before it goes in.

## 8. Names, after the match, with their evidence

Names go in `analysis/ww_names.txt` with an evidence level (CONFIRMED,
STRONGLY SUPPORTED, LIKELY, SPECULATIVE; `METHOD.md` section 2) and the reason.
A function's name in `src/game` is the one in the names file; `fn_XXXXX` and
`vXXXXX` stay until there is evidence for a better one. A match proves the
code, not the name.

## 9. What is left

- The near misses in `src/nearmiss.txt` (`STATUS.md`, "Next").
- The LAYOUT entries in `nearmiss.txt`: code that is instruction-identical but whose cross-region
  jumps or calls differ because the code between is not yet the game's size (fade_out's head at
  0x1bf94 and tail at 0x32cc1). They turn into MATCHes with a link that reproduces the layout.
- The assembler module 0x36A4E-0x409EE is reassembled (`src/wwasm.asm`, iter 90): what is left is
  reading it - routine boundaries, names, comments - while `tools/asm/asmcheck.py` keeps it exact.
- A WLINK link of C, asm and libraries that reproduces `WW.EXE`'s layout: the
  step that turns per-function matches into a shipped file.
