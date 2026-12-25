# The game's compiler: Watcom C 9.5b's WCC386 from the inside

Why: the near misses left in `src/ww.c` come down to the code generator's register and slot
choices (GOTCHAS "coin flip"). Open Watcom's source gives the rules but not 9.5b's tie-breaks
(Open Watcom 2.0 builds 19 of the 205 functions 9.5b matches), so this file reads and traces the
real 9.5b compiler binary. Tools: `tools/wcc95/` (setup.sh, sweep.py, ratrace.py, raread.py).

## The binary

| What | Value | Level, evidence |
|---|---|---|
| File | `.work/toolchains/inst/WC95B/BIN/WCC386.EXE`, 628,178 bytes, sha256 `5e6a7b26b2016eb9...` (9.5 + patches A, B) | CONFIRMED |
| Format | MZ stub (0x2C524 bytes, has DOS/4G and Phar Lap strings), then a Phar Lap **P3** flat image: level 1, header 0x180, load image at P3+0x200, 0x6CE96 bytes, no relocations, not packed | CONFIRMED: header fields |
| Addresses | image linear base 0x1000 (P3 "base load offset"); entry 0x5F5F0 = `jmp` over "WATCOM C 386 Run-Time system..." | CONFIRMED: the jump and string |
| At run time (this DOSBox-X, `memsize=16`) | linear = image address + **0x9A0000**, one flat base for code and data (cs 0x0C, ds/ss 0x14) | CONFIRMED: halted mid-compile, bytes at EIP equal the image's. A memory search also finds a stale copy of the file at 0x54387: not the running code |

## Register allocator: routines (image addresses; Open Watcom names where the code matches)

| Address | Open Watcom | What | Level |
|---|---|---|---|
| 0x3D387 | `SortList(list, next_off, before)` | counts, then 0x3D3C5 `DoSortList` | CONFIRMED by disasm |
| 0x3D51F | `ShellSort` | gap = gap/2 + adjust, adjust alternating from 1; swaps when `before(a[i+gap], a[i])`; repeats a pass while it swapped; until gap 1. **Not stable**: ties end up where the gaps leave them | CONFIRMED: same as OW `cgsrtlst.c` |
| 0x3D4C2 / 0x3D48D | `MergeList` / `BuildList` | (MergeList only when the array alloc fails) | CONFIRMED |
| 0x2DEC2 | `AllocBefore` | sorts the temp list 0x6FF56: const temps last, then conflict savings (**unsigned**, `seta`), then temp id (+0x24) | CONFIRMED |
| 0x2DFA4 | (`RoughSortTemps`' SortList call) | | CONFIRMED |
| 0x44AAB | `ConfBefore` | conflict savings, **unsigned** (`seta`; OW compares signed) | CONFIRMED |
| 0x44AB5 | `SortConflicts` | sorts `ConfList` 0x6FEE4 | CONFIRMED |
| 0x44A29.. | `AssignConflicts` (second loop at 0x44A57) | per conflict in sorted order: on hold (+0x54 & 4) skipped; savings 0 -> `InMemory` 0x44621, else `GiveRegister` 0x444AA | CONFIRMED |
| 0x444AA | `GiveRegister` | calls `GiveBestReg` 0x440B4; its result (EAX) at 0x444DD | CONFIRMED |
| 0x46208, 0x3E716, 0x57A28 | other SortList users (temps by id; temps by flags/+8/+0x24/+0x10; a list at 0x7072C) | | LIKELY |

| 0x440B4 | `GiveBestReg` | candidate loop 0x44169: for each register in the type's list (int: EAX, EDX, EBX, ECX, ESI, EDI, EBP; 16-bit: AX, DX, BX, CX, SI, DI) not in the conflict's interference set (+0x20) nor the except set: `TooGreedy` 0x4478A (result 0x441A3), then `CountRegMoves` 0x44277 (score at 0x441BB); best = higher score, on a tie a register already handed out (set 0x6FF14) beats one not; else the first in list order | CONFIRMED by disasm, traced |
| 0x2C3D5 | (`AddConflictNode`'s end) | a new conflict goes to the FRONT of `ConfList` | CONFIRMED |
| 0x32A28 | (unnamed) | moves the conflicts whose name has +0x18 bit 1 set to the front of `ConfList`, keeping their order | CONFIRMED by disasm |

## Data structures (9.5b offsets)

- **conflict node**: +0 next, +4 next for name, +8 name, +0xC start block, +0x10 reg tree,
  +0x14 savings (unsigned), +0x54 state (bit 2 = on hold). CONFIRMED (code reads, traces).
- **name**: +4 class (1 memory, 2 temp), +0xC conflict, +0x14 front-end symbol handle (0 for
  compiler temps), +0x24 temp id, +0x2D temp flags (bit 0 = const temp). CONFIRMED.
- **block** +4 -> its first instruction; **instruction** +0x20 = source line (with `-d1`).
  CONFIRMED (probe T2: 274 = the first statement line).
- **register sets** (GiveBestReg's result): `01000003` EAX, `0200000C` EBX, `04000030` ECX,
  `080000C0` EDX (CONFIRMED against the probe's code); `00000003` AX, `000000C0` DX,
  `10000100` ESI, `20000200` EDI, `00000000` none (LIKELY: the pattern; 16-bit variables get them).
- **front-end symbols** (the C front end, not the code generator): 0x2E-byte records in handle
  order, name pointer at +0, the symbol's own handle at +0xC for locals (0 for parameters,
  whose handle is their position). CONFIRMED: probe T3 (`qqgamma` 0x18, `qqdelta` 0x19) and
  `net_recv` in the full build (`buf` 0xA56 .. `k` 0xA5D in declaration order).

## Facts this settles

- `-d1` changes no code: the full build gives the same 205 matches and identical differences
  (iter 93q), so traces use `-d1` to map events to source lines.
- The order of equal-savings conflicts is decided by the unstable Shell sort over the list's
  order before the sort. A "coin flip" is reproducible: given the pre-sort order and the
  savings, the outcome is computed, not random.
- A conflict's savings is a weighted use count (uses in loops weigh much more): `net_recv`'s
  nodes run from 168 to 10,408.

## The allocation order is computed, not chosen (iter 93s)

`tools/wcc95/shellsort.py` simulates 9.5b's sort over a trace's pre-sort list: in all 15 passes
of the ten traced near misses (net_recv, pcx_load, netkeys_out/pack/in, shots_clear,
drawsprite_clip, self_project, voices_reset, duck_targets) the simulated order equals the traced
allocation order. CONFIRMED. So a "coin flip" between two locals is: equal savings, and the
Shell sort over their pre-sort positions puts one first; the first takes the first free register
in list order when every candidate scores 0.

**pcx_load 0x27060** (n and size swap ESI/EDI): `size` (handle 0x8BB) and `n` (0x8B8) both have
savings 24 and score 0 everywhere; `size` (pre-sort position 9 of 15) is sorted before `n` (13)
and takes ESI. The game's order needs one of: n's savings >= 25, size's <= 23, or n at a
pre-sort position 0-6, 8, 10 or 12 (simulated). The probe `.work/wcc/probe/PL.C` (pcx_load alone)
gives the same 5 rows and the same trace in 8 s; ten more spellings (`tools/wcc95/vbatch.py`)
changed nothing. Open: what in the source sets the pre-sort position (the order conflicts are
created) and the savings (IR references, weighted by loop depth).

**net_recv 0x2DB00**: not a tie. `crc` (temp id6) scores AX 8, CX 0 (DX, BX interfere), so AX
wins; our build also keeps a second 16-bit temp (id25, DX) as crc's copy for the compare after
the loop, which the game does not have (its crc is CX from the zeroing to the compare). The
difference is the split, so the source shape around the loop, not the register order.

**netkeys_out/pack/in (fixed, iter 93s)**: the one-local functions (`unsigned char c` in AL, the
game DL with `push edx`) were no tie of locals: the trace has a single temp (`c`, savings 18). The
game's DL is the code generator's temp for a global used in place: writing the body on `keys_out`
(and `keys_in & N` per statement in netkeys_in) builds all three byte-identical (208 matches).
CONFIRMED by the full check.

**shots_clear 0x2D4FC (fixed, iter 94)**: the same lever one step further - a global that is a
POINTER walked in place. `curshot = shots; ... (curshot++)->f04 = 0;` with no `struct shot *p` local
MATCHes: the game's EBX is the cached global (`mov ebx,0x7f2b0` 0x2d4fe, one store 0x2d53c) and the
local had handed EBX to the loop counter. CONFIRMED by the full check (211).

**voices_reset 0x11ADC**: not source order. The -1 and 0 of the unrolled voices loop are two constant
pseudos; ours gives EBX to -1 and EDX to 0 whichever store is written first - the `swap-stores`
whole-file variant (`.work/vbatch/V.OBJ`) leaves the rows at 0x11b1e/0x11b23 unchanged. So the
pre-sort position of a materialised constant is not the source order of its stores. CONFIRMED for our
build (that one experiment); the game's EDX/EBX stays unexplained, and no spelling of the two loops
(7 tried) moves it.

**shots_move 0x2602C**: the *form* of the use does move a walked global's home. `*vecp++` keeps the
pointer in EDX and loads through `[edx]`/`[edx+4]`; the indexed pair `vec_x = vecp[0];
vec_y = vecp[1]; vecp++;` puts it in EBX like the game (12 -> 7 rows, whole check unchanged) and
leaves only the p+1 copy, `lea eax,[ebx+4]` 0x26136 vs the game's `mov edx,ebx` + `add edx,4`
0x2612e/0x26136. CONFIRMED that the form changes the home; STRONGLY SUPPORTED that the game's C used
the indexed pair (its two loads go through two registers, 0x26139/0x26141).

CONFIRMED (iter 95, three probe compiles in `.work/vbatch/`, sha256 over each whole function's masked
bytes): the operand
order and parentheses of a flat sum never reach 9.5b's codegen. `(spr_h - 1) + spr_y`,
`spr_h - 1 + spr_y` and `spr_y + (spr_h - 1)` in self_project 0x26a3c give the same 1160 bytes
(sha `693313ad...`) and the same 3 rows, so which addend the allocator gives EAX cannot be steered by
spelling the expression differently - only by changing what the temporaries ARE (widths, locals vs
globals, how many are live). Equally negative: the game's `mov [0x7d690],ebx` 0x26130 +
`mov edx,ebx`/`add edx,4` 0x2612e/0x26136 + `mov edx,[edx]` 0x26141 (shots_move) was not produced by
any of the eight spellings tried in `.work/vbatch/shots_move.py`, including the four that read the pair through the incremented pointer like the
machine code does - they score 13 rows against the indexed pair's 7 (`.work/vbatch/shots_move.py`).

### iter 96: deleting the local shows whether a register is a home or 9.5b's temp (CONFIRMED, two deletes)

The cheapest test of "is this differing register a declared local's home, or the compiler's own
temporary" is one compile with the local declared nowhere and the global used in place; the row
survives only in the second case.

- `com_wait_byte` 0x2df70, `d` gone (`if (ticks - t0 >= 0x110)`): still `mov eax,[0x7e720]` +
  `sub eax,edx` + `cmp eax,0x110`, same 152 bytes, same 8 rows, and esc/t0 keep EBX/EDX through
  11 spellings (`.work/vbatch/com_wait_byte.py`, `cwb_nod.py`). That EAX/ECX row is a tie-break,
  not a home.
- `duck_targets` 0x1bf00, `val` gone (`players[i].face = duck_face_alias;` in both arms): a fifth `push edi`,
  128 -> 136 bytes, `n` displaced into EDI, 9 rows -> 15 (`.work/vbatch/duck_targets.py`). The face
  value's register is a declared local in the game as well.
- One more fused form (STRONGLY SUPPORTED: 7 spellings, `.work/vbatch/net_input.py`): 9.5b
  compiles `t = g & m` as one load plus one `and` in one register, so the game's four grouped
  `mov dh/bl/dl/ah,[0x88cef]` (0x2f60b-0x2f61d) above four `and`s (0x2f623-0x2f62c) are not four
  `t = g;` statements - the split form makes every copy a live value of its own, +20 bytes of
  spills and 8 rows -> 31. Loads grouped above their masks are scheduling.

### iter 97: the form of the loop, and a merged local, both move homes (CONFIRMED, two whole-file experiments)

- `fade_in` 0x32cf8: `for (i = 0, k = 0; i <= 0x2ff; i++) { cur[i] = 0; if (++k > 2) k = 0; }` gives
  i EBX / k EDX; `k = 0; i = 0; do { cur[i] = 0; if (++k > 2) k = 0; i++; } while (i <= 0x2ff);` gives
  the game's i EDX (`movsx eax,dx` 0x32d20) and k EBX (`inc ebx` 0x32d23) - 13 -> 2 rows - and writing
  `k = 0;` before `i = 0;` fixes the last pair (`xor ebx,ebx` before `xor edx,edx`, 0x32d1c/0x32d1e):
  0 rows. The same initialisers in a `while` loop score 13/14, so it is the `do` form and not the
  order of the two assignments alone (`.work/vbatch/fade_in.py`, `fade_in2.py`).
- `fade_in` again, scheduling (CONFIRMED): `palptr = (char *)cur;` written above `dac_count = 0x100;`
  puts the frame-address load `mov eax,esp` at 0x32d38, above the two global stores, as the game has
  it (2 rows of the 13; 13 -> 12 on its own).
- `com_expect` 0x2e008: ONE local for the `com_getc` result and the return code (no `r`) flips two
  other homes - want ESI -> EBX (0x2e00b `mov ebx,eax`) and t0 EBX -> ESI (0x2e016) - 8 -> 4 rows,
  whole check unchanged at 211. `t0` deleted in favour of the global `com_start` it is stored into
  scores the same 4 (so t0 is a real local), and an added `d` for `ticks - t0` in four types and
  three declaration positions never moves the last 4 rows (`ticks - t0` in EAX here, the game's
  ECX at 0x2e08e).

### iter 98: delete-test on a tie, and the written order of switch arms is compiled (CONFIRMED, three vbatch runs)

- `pcx_load` 0x27060 (5 rows, `n`/`size` swap ESI/EDI): deleting either local costs rows - `t` gone
  (`fseek(datfile, ftell(datfile), SEEK_SET)`) 5 -> 11, the size expression inline in the `fread`
  argument 14, both gone 14, `t` reused as size 12, size computed before `ftell` 11, a
  `char *dst = screen0_s[n]` above `datfind` 9, `int t` and `unsigned long size` tie at 5
  (`.work/vbatch/pcx_load.py`). Both are homes, not 9.5b temps, so iter 96's delete test says
  "real local" here too; the ESI/EDI colouring stands.
- `net_recv` 0x2db00 (4 rows, `crc` EAX vs the game's ECX): `p` declared with its initialiser,
  `unsigned char *p`, an explicit `got = crc` before the compare, `int n, t, c, k;` split into four
  declarations, and `crc` declared before `rcrc` all tie at 4; `p` assigned late (before the byte
  stores) 15, `short crc` 13, `unsigned crc` 9 (`.work/vbatch/net_recv.py`). Declaration position
  does not reach this home either - consistent with the iter 93 trace reading (crc is not in a tie).
- `class_set` 0x19db8 (18 rows): the written ORDER of a switch's case arms is compiled, not
  canonical. Moving the `case 4:` arm of `switch (race_class)` to the end costs 18 -> 32 rows, moving it
  second 32, and moving `case 3:` first 49, same body, same jump table
  (the table is indexed by case value, so only the emitted arm order moves).
  `.work/vbatch/class_set.py`. So arm order is a real lever on switch-shaped near misses, and the
  written 4,1,2,3 is the closest of the four tried - do not "tidy" case labels into numeric order.
  Caching `engine` in a local above the switch: 26 rows; `switch ((unsigned short)race_class)`: 18.

### iter 99: the compare-destination rule survives the whole file; `register` is not a lever (CONFIRMED, two vbatch runs)

- `car_laps` 0x12ee0 (2 rows: ours `cmp eax,edi; jle`, the game `cmp edi,eax; jge`, same two loads and
  the same `add eax,edx`): the rule was previously read off probe compiles, which GOTCHAS says do not
  rank every function, so iter 99 re-ran it whole-file (`.work/vbatch/car_laps.py`). The probe's count
  reproduces exactly: `players[i].lap < nlaps + 1`, `players[i].lap < (nlaps + 1)` and
  `!(players[i].lap >= nlaps + 1)` all emit the game's `cmp edi,eax` + `jge` and cost 4 rows (the two
  `movsx` homes and the `add` move), every sum-left form keeps the game's homes and emits our own
  `cmp`/`jle` (2). A `short cap = nlaps + 1` local compared on the left 17, a `short lp` copy of the
  lap 21, `while (nlaps + 1 > lap)` 80. CONFIRMED: with two loaded operands, 9.5b's choice of `cmp`
  destination and of the first-loaded home are one decision tied to the source comparison's left side,
  so a 2-row compare-direction pair is unreachable by spelling (DREA harness/TRAPS.md "Watcom gives a
  comparison's source-LEFT operand both the `cmp` destination and the first register home").
- `net_recv` 0x2db00 (4 rows, `crc` home EAX vs the game's ECX; `.work/vbatch/net_recv2.py`):
  `register unsigned short crc` 4 and `crc` declared after `int n, t, c, k;` 4 - neither the keyword
  nor the declaration position biases a home (as iter 98 found for the split declarations);
  `rcrc != crc` is **byte-identical** to `crc != rcrc` - when one side of an `!=` is a stack slot,
  9.5b compares register-with-memory whichever way the C is written, so operand order there is not
  even a lever; `register int crc` 9; `unsigned short crc = 0;` in the declaration with the
  statement deleted 21; a hand-unrolled `for (k = 0; k < 4; k += 2)` with both calls written out 8,
  i.e. the game's x2 unroll of the crc loop (0x2dbb4-0x2dbd5: two calls, `add ebx,8`,
  `cmp ebx,0x10`, `jne`) is 9.5b's own expansion of a `k++` loop and a source-level unroll of the
  same two calls does not reproduce it.

### iter 100: a local nobody reads can still move the scheduler (CONFIRMED, one vbatch run, 15 spellings, one byte-identical)

- `line_draw` 0x21f04 (2 rows: the game reads err's initial value above the register rotation,
  `movsx edx,cx` 0x21fad then `mov eax,ebx; mov ebx,ecx; mov ecx,eax` 0x21fb0-0x21fb4; we read it
  below, `movsx edx,bx` 0x21fb3, `sar edx,1` at the same relative late slot 0x21fc2). Fifteen
  whole-file spellings (`.work/vbatch/line_draw.py`, `.work/vbatch/line_draw2.py`, control 2):
  `err = dy >> 1;` first with the current single rotation temp 9, with comma-form rotations 9, read
  between the rotation moves 19, with the two rotations in the other order 13, `err = dy; ... err >>=
  1;` 17, `short err` declared first 17, `short dy` first 2 (no code change - declaration order is
  not a lever here, as iter 99 found) and a second rotation temp alone 7. Only the combination
  **`err = dy >> 1;` first AND a second temp `u` for the sx/sy rotation** is byte-identical (0).
  CONFIRMED: with one temp shared by both rotations 9.5b sinks the load below the rotation, where the
  same value sits in the post-rotation register; the extra temp (never read afterwards) is what puts
  the load back above it. So "delete the local and see whether the row survives" (iter 96) answers
  *whose temp the register is*, not whether the original source declared it - a local that only
  changes the schedule of another instruction is real (GOTCHAS "Which of two locals gets EAX", DREA
  harness/TRAPS.md "Score a candidate only after checking which value it reads").
- The other side of that, same iteration (`.work/vbatch/music_jingle.py`, control 2 rows): the sunk
  zero argument of an inlined call is 9.5b's own def and cannot be pulled up by what the caller
  writes - `music_start(song, 0)`, `int loop = 0; music_start(song, loop);`, `music_start(song, song &&
  0)` and `music_start(song, 2 - 2)` compile byte-identical (116 bytes, `xor edx,edx` at 0x11893 in
  all four), so the game's early `xor edx,edx` 0x11885 is not evidence of a non-constant in its
  source. CONFIRMED: constant folding happens before that scheduling decision, so "make the constant
  non-constant" is not a lever.

### iter 101: three one-instruction schedule diffs are closed classes (CONFIRMED, three vbatch runs, 27 spellings)

The register-home list of iters 95-100 is exhausted (every name on it is MATCH or VB-marked), so the
same whole-file method went to the next 2-3 row lines of `src/nearmiss.txt`, none of which had had a
vbatch run:

- `track_setup` 0x124e8 (2 rows: the game loads `mov edx,[boost_to]` 0x124ea, `mov ebx,[boost_from]`
  0x124f0, `mov eax,[track]` 0x124f6; ours puts the `[track]` load in the middle). 9 spellings: 7 are
  byte-identical to the control (the comma statement, `int x = boost_from, y = boost_to;`, two-step
  copies through a third local, an unused third local, two case-label orders); the two that change
  anything (`int y, x;` with the statements reversed, `int y = boost_to, x = boost_from;`) are worse at
  12 rows, and what they change is the **home** - which of EBX/EDX carries x - not the order.
  CONFIRMED with iter 99 (`car_laps`, `net_recv`): the emission order of independent global loads in
  one straight-line block is not a source property in 9.5b; declaration order is a source property of
  the register home only.
- `pal_flash` 0x182d0 (3 rows, 1 real: the game's dead `mov esi,ebx` 0x182d4 immediately before
  `imul esi,ebx,3` 0x182d6 - a copy of the argument in EBX into the short local's home ESI whose
  multiply is emitted from EBX anyway). 9 whole-file spellings (`lim = a3; lim *= 3;`,
  `lim = lim * 3;`, `(short)(a3 * 3)`, three declaration orders, `int a3`, `register short lim`,
  `long t = a3; short lim = t * 3;`) all give 88 bytes / 3 rows. CONFIRMED: 9.5b re-materialises the
  `imul r,r,imm` from the argument register and deletes the copy any copy-then-multiply spelling
  produces, in the full build exactly as in a probe - so the iter 21 "probes do not rank this
  function" caveat does not explain iter 16's probe, and a dead register copy in the game's bytes is
  evidence of a local the port does not model, not of a spelling (QUESTIONS 28).
- `shot_hit` 0x218a4 (2 rows: the game hoists the karts index conversion `movsx edx,cx` to 0x21be1,
  above the `f02 = 2` store 0x21be4; ours emits it inside the `soundon` arm at 0x21bf0). Every
  register/array lever costs: `struct kart *k = &karts[i]` at the game's slot, after the call, or for
  the whole arm = 52 / 57 / 79 rows, because a shared pointer deletes the game's *second*
  `movsx edx,cx` at 0x21c16; `(char *)karts + i * 0x104` byte arithmetic 25; store order 4-16;
  `int flag` 6 (cause 1's home). An `int` local for the sign-extended index is byte-identical to the
  control, so no local owns that `movsx` and there is no home to give it. CONFIRMED (negative).
- Side product, `duck_screen` 0x2b5e8 (2 rows, no vbatch run): dumping both sides shows the *other*
  inlined `music_start` in the same function (0x2badc-0x2baf3, second argument 1) byte-identical, so
  iter 100's arg-def/store sink is specific to the `0` argument's fold. CONFIRMED by the bytes.

### iter 105: pcx_load's list is fixed by the front end; the aim is known, the C is not (CONFIRMED, 25 traced variants)

`tools/wcc95/flipsim.py LOG A B` (new) says what change to a traced pre-sort list would let conflict A
be allocated before B. For pcx_load 0x27060 (`n` id2 at position 13, `size` id3 at 9, both s24) it
reproduces the hand result above and adds the rest: n's savings +1 or more, or size's -1 or less; one
extra conflict at positions 2..9 (s24 or more) or 3..4/6..7/9 (any savings); or id27 (position 10, the
last `fread`'s temp), id41 or id33 removed. The parameters' conflicts are created first (both in the
global-bits phase) and every later one is pushed in front, so `n` and `name` are always the last two
(OW `dataflo.c` AssignGlobalBits, `conflict.c` AddConflictNode).
Traced with `vtrace.py` (9 s each): 25 spellings - casts on every argument, `*(p + n)`, `fseek(.., 0)`
/ `0L`, `&hdr`, `&hdr[0]`, `128`, `896L`, `(long)` / `+ -0x380`, `(int)datidx`, `(void)datfind`,
`return;`, K&R parameters in both orders, `size` in an inner block, the whole body in an inner block
and in `do { } while (0)`, `hdr` declared last - all give the **same 15 conflicts, positions and
savings**; only `size = ...; size -= 0x380;` (size s40, 9 rows) and size computed after the fseek
(12 rows) move anything, both the wrong way. So 9.5b's front end folds every spelling of this body to
one IR, and the game's must differ in something that is not a spelling of these statements (an
operation the optimizer removes only after allocation, other types in the externs, or other compile
options). The guided search works as a filter - one trace says whether a variant reaches the list at
all - but it cannot produce the variant.

Callee knowledge, tried after other Watcom decomp projects reported it (iter 105, 51 probe compiles,
CONFIRMED for 9.5b): `datfind`'s body defined before pcx_load, after it, or only declared gives the same
5 rows, and so do `short datfind();`, `int`/`void`/`char`/`long` returns and no declaration at all - 9.5b
uses nothing it knows about a callee in the same file (KKND-Decomp and ReverseApoc see that effect with
10.x/Open Watcom). A `#pragma aux <callee> modify ...` does reach the allocator (on `datfind`, `fread`,
`fseek`, `ftell`: 5 -> 8..17 rows, never fewer), so callee clobber sets are an input, but the game's are
the defaults: no clobber set tried gives the game's pairing.

### tieforce: the allocator's order forced inside the real compiler — pcx_load's coin flip IS the allocation order (CONFIRMED, iter 111)

`tools/wcc95/tieforce.py` runs wcc95emu with `int3` patched over SortConflicts' `call SortList`
(linear 0x44AC3 — the findings' addresses are linear in the 0x1000 layout, file = address +
0x2B724; ratrace's DELTA applies only to DOSBox-X's second copy. Verified bytes at the site:
`e8 bf 88 ff ff` = call 0x3D387, then `a3 e4 fe 06 00` = `mov [0x6FEE4],eax`, the sorted
ConfList). On the hit it rewrites the pre-sort conflict chain (EAX = head) — pulling the target
temp's conflict out and re-inserting it at the position flipsim.py names — sets EAX to the new
head, single-steps the original call and re-arms. The compiler then sorts and allocates the list
it is handed, so only the input order is forced.

Result on PL.C (pcx_load alone, the 5-row near miss; id2 = `n` sym113, id3 = `size` sym116, as
in pl.txt):

| Force | Rows |
|---|---|
| none (baseline) | 5, OBJ byte-identical to the plain emulator run (the patch is transparent) |
| id2 to position 0, 8, 10 or 12 (flipsim's win positions) | **0 — byte-identical to the game** (n=ESI, size=EDI) |
| id2 to position 7 or 9 (flipsim's loss positions) | 5 |

So the 5 rows are exactly the n/size allocation order, and flipsim's SortConflicts model is
verified against the real compiler, not only simulated. The open question narrows to: which C
reaches a winning list — flipsim's conditions (n's savings +1, size's -1, an extra conflict of
savings >= 24 at positions 2..9, or id27/id41/id33 removed) — which none of iter 105's 57
spellings did. The emulator makes compile+fndiff sub-second (vbatch under DOSBox was 35 s a
variant), so that search is a permuter's job now, not a night's.

**The search ran the same session (iter 111, negative, 23 more spellings + the whole file):**

- The whole-file pre-sort list (ww.c, line-filtered dump) is structurally identical to PL.C's
  (same 15 conflicts, savings and order; only the FE handles differ) - the probe is the search
  space.
- 23 new natural spellings through `WCC_EMU=1 vbatch` (`.work/vbatch/pcx{2,3,4,5}.py`): dst
  local, FILE local, size after the freads, datidx/hdr locals, `screen0_s[8]`/`[1]`/`[6][4]`,
  decimal size, no aux pragma, declaration orders, `&screen0_s[n]`, `char[4]` elements, 2-D
  array, typedef element, redeclared, rename-through-pragma - every `[]`-shaped spelling gives
  the control's 5 rows and the same 122 bytes; the struct-changers cost 7..22.
- **One lever found and it is not the game's shape**: `extern char **screen0_s` (instead of
  `char *screen0_s[]`) changes the list (18 conflicts: the indirect base makes screen0_s itself a
  conflict, sym110, plus four more temps) and flips the pairing - n lands in ESI as the game
  has it - but the addressing becomes `mov eax,[@]; mov eax,[eax+esi*4]` where the game's bytes
  are the direct `mov eax,[esi*4+@]`: 2 rows at 123 bytes, not 0. The displacement shape pins
  the declaration to `[]`, and `[]` pins the list.
- Removing id27/id33/id41 from the list is not testable: a deleted conflict never lets the
  compile finish (tieforce `del`, pos -1; >200 s where the baseline takes seconds) - the list is
  load-bearing beyond SortConflicts.

So pcx_load stayed a dead end at C level with the cause proven — as far as hand spellings went:
every IR those produced left the list fixed. **Iter 114 reversed the verdict**: with the
decomp-permuter driver ported to wcc95emu (`tools/wc/wcperm.py`, redcat's wcperm adapted; alone
compiles ~0.7 s), its randomizer found in 108 s the spelling the hand searches missed — split
declarations (`long new_var; long t; long size;`) *and* a temp for the size load
(`new_var = datdir[datidx].size; size = new_var - 0x380;`), flipsim's extra conflict at a winning
position. Verified in place in ww.c (0 rows, full `src/check.sh` MATCH, 218/285). The lesson is
in GOTCHAS: a coin-flip line with the cause proven is a permuter search, not a dead end —
the search space includes declaration splits hand variants rarely combine. tieforce's list mode
is the sub-second vtrace replacement, and the force mode proves cause for any coin-flip line.

Traps on the way, for anyone hooking wcc95emu: unicorn's `hook_add(UC_HOOK_CODE, cb, user_data,
begin, end)` takes user_data third — passing the range positionally makes the hook fire on every
instruction (6.3 M callbacks for one small compile); range hooks fire only at basic-block starts,
so a mid-block site like 0x44AC3 needs int3; and a nested `emu_start` from inside a hook does not
work — park with `emu_stop()` and single-step from the outer loop.

### tieforce on drawsprite_clip: a savings-ordered tie, no clean lever (CONFIRMED negative, iter 112)

The same method on the 3-row EAX/EBX near miss (the `volatile int last` slot reload
`mov eax,[esp]` 0x11416 and the `movsx ebx,[spr_y]` load 0x11419) shows a different, harder
coin-flip class than pcx_load's.

The pre-sort list (10 conflicts, line-filtered dump) and the ratrace trace (`.work/wcc/nm10.txt`,
structurally identical: same ids, savings and order) allocate in savings order
id4(DX) id6(EAX) id2(EAX) id5(-) id1(AX) id8(AX) id7(AX) id33(-) id20(-) id89(EAX/EBX/...). The
only conflict handed EBX is id89 (cls1, sym19c, **savings 0**) = spr_y; `last` (the 32-bit slot
reload) is one of the EAX-takers id6/id2 (**savings 16**). The pairing is decided between id89
(s0) and id6/id2 (s16).

flipsim.py classifies this as a **savings-ordered** tie, not a position tie: "id89 moved to
position: none" - the savings differ (0 vs 16), so ShellSort orders them deterministically and no
position move puts id89 first; only a savings change does (id89 +17..64). The opposite of pcx_load,
where n/size were both s24 (a true position tie) and tieforce's position move flipped the pairing
to 0 rows.

tieforce grew the lever this needs - `id!SAV` rewrites a conflict's savings (+0x14) before the sort
- plus a trailing `LO-HI` line filter, because temp ids repeat across functions: without the filter
`89!0` patched id 89 in *every* function's list and the compile faulted (a memory access at a
string address), with it only drawsprite_clip's list is touched. But the lever does not reproduce
the game: `89!17` moves spr_y to ECX (not EAX), leaves `last` in EAX and restructures the whole
clip computation - 3 rows -> 23. Raising id89 from s0 to s17 jumps it from position 9 to position 1,
shifting every conflict in between, so no savings value swaps just the pair (id6 and id2 are both
s16, so anything above 16 shifts both).

So drawsprite_clip stays a dead end at C level, and a harder one than pcx_load: pcx_load's cause
was a position tie one list move reaches; this is a savings tie whose only lever disrupts the whole
allocation. The game's pairing needs a list the original source's savings produced (spr_y's conflict
allocated ahead of `last` without shifting the rest), and neither the 16 spellings (iter 95) nor any
list change here reaches it.

**Iter 115 reversed this too** (`tools/wc/wcperm.py`, the permuter ported in iter 114): the
winning source never stores `last` at all — `volatile int last; int k;` are declared but unused
(the volatile declaration alone yields the game's `sub esp,4` frame), the compare is
`(spr_y + (h - 1)) > 199` inline, and the clip amount goes through a `short new_var` temp
(`c = (new_var = (short)(((h - 1) + spr_y) - 199))`). With no `last = h` store there is no slot
reload competing for EAX, so the savings tie never arises. 0 rows alone in under 15 min, verified
in place and by the full check (219/285). As with pcx_load: the coin-flip verdicts were about the
spellings tried, and a permuter changing the IR beats forcing the allocation.

### wcperm: the decomp-permuter driver on wcc95emu — four coin flips MATCH (iters 114-119)

`tools/wc/wcperm.py` (redcat's wcperm ported) runs the upstream permuter over the 9.5b emulator:
`--alone` compiles a candidate with just its extracted externs/structs (~0.7 s), in-place splices
the body into a ww.c copy (~2.4 min). Before trusting an alone run, its base score must equal the
in-place row count (fndiff on the setup's base.c): pcx_load (5), drawsprite_clip (3), voices_reset
(4), screenshot (6), pal_flash (2 alone / 3 in place) qualify; **com_expect (22 vs 4), com_wait_byte
(23 vs 8) and net_recv (43 vs 4) do not — their callees (com_getc, crcupdate) inline in ww.c**, so
alone compiles a different function. Those three need astperm/permlib's batched in-place search.

MATCHES (each verified in place: 0 rows in a whole-ww.c compile, then full `src/check.sh`;
218 -> 221/285):

- **pcx_load** (iter 114): split declarations + `new_var = datdir[datidx].size; size = new_var - 0x380;`
  — flipsim's extra conflict. See "tieforce" above.
- **drawsprite_clip** (iter 115): `volatile int last; int k;` declared but never stored;
  `(spr_y + (h - 1)) > 199` inline; `c = (new_var = (short)(((h - 1) + spr_y) - 199))`. The
  savings tie is bypassed by removing the reload, not by forcing the allocation.
- **voices_reset** (iter 116): `new_var = -1;` as a separate assignment *before* the `if`
  (iter 94's `int m = -1` initializer propagated and kept the swapped EBX/EDX constant homes).
- **screenshot** (iter 118): the whole declaration order — line, hdr, name, lineptr, pal, digits,
  q, n, len, j, i, v, x, run, palbuf (late), y, hp, f, with len/j and x/run split — binds
  pal/lineptr to the game's slots. Iter 102's pair-only decl-swap tied (bytes identical):
  slot binding follows the full declaration sequence here, a combination hand variants missed.

Negatives: **pal_flash** — 2864 alone iterations, nothing better than base (the dead a3 copy stays
folded). **shots_move** — no candidate under base 7 in fndiff rows; the permuter's weight score
improved while rows worsened (12 kept): its weights (5/60/100) are not row counts, which is why
`run` recounts every kept candidate with fndiff.

Rejected leads (0 or better rows only via a no-op lever, per the iter 108/109 precedent —
net_recv's empty test stayed a lead, not a source): **view_at_curpos** reaches 0 alone *and in
place* only via `vec_kx + ((0, view_x))`; natural probes (`+ 0`, `^ 0`, `0 +`, a temp) all stay
6 rows. **in_sector** improves 10 -> 8 alone only with an empty `if ((!thing_y) && (!thing_y)) {}`
plus `return r & 0xFFFF;`. Both recorded on their nearmiss lines as leads: they prove which
value's live range decides the allocation, not what the original source said.

Tool traps hit on the way (all fixed in wcperm.py): the permuter needs `toml` in the venv;
`typedef_names` captured C keywords after `}` (`typedef int break;`) and killed the parse;
struct extraction by regex was swallowed by an earlier definition (`struct shot` missing) —
now brace-matched, with `#pragma pack(1)` preserved around the three packed regions in ww.c
(extracted structs otherwise shift member offsets and alone scores lie).

**2026-12-13: wcperm.py is replaced by grind** (../grind-machine, `grind.toml`; tools/README.md). Parity
with wcperm (grind-machine app/tests/parity_wacky.py): src/ww.c compiled by grind's watcom-9.5b backend
(this repo's wcc95emu, paths taken out) gives the same bytes as .work/src/WW.OBJ (real compiler, DOSBox)
for all 283 functions, and the same fndiff rows. Alone mode differs on purpose, on 16 near misses:
grind's alone header also carries ww.c's `#pragma aux` lines and its own prototypes of the called
functions (wcperm's had neither): classes_menu alone 0 -> 2 (= in place; the 0 was a false match),
car_laps 53 -> 2 (= in place), duck_screen, demo_play and track_pics_load now compile alone (wcperm's
did not); net_recv 43 -> 45 (in place 4: its callees inline, alone stays invalid). anim_tick, songs_load,
msgbox, date_text, pal_shift and track_pics_load score 0 alone AND in place (.work/src/WW.OBJ): their
nearmiss.txt counts (3-6) are stale. CONFIRMED (2026-12-13)

## Stack slots (iter 106): how 9.5b orders a frame (CONFIRMED, traces of the real compiler)

Tools: `tools/wcc95/slottrace.py` (breaks below, about 6 min for a probe cut after the target),
`tools/wcc95/slotread.py` (the locations handed out), `tools/wcc95/slotsim.py` (the chain simulated,
and searches for a wanted order).

| Address | Open Watcom | What | Level |
|---|---|---|---|
| 0x2df17 / SortList at 0x2dfa4 | `RoughSortTemps` (dataflo.c) | adds `Weight(1, blk)` per IR operand/result to each temp's conflict savings (1 outside loops, x20 per loop level, `LOOP_FACTOR`), then sorts Names[N_TEMP] with 0x2dec2 | CONFIRMED |
| 0x2dec2 | `AllocBefore` | const temps (+0x2d bit 0) last; names with a conflict (+0xc) first, higher savings first (unsigned `seta`); the rest higher temp id first (`setg`) | CONFIRMED by disasm, simulated = traced |
| 0x3e64f, SortList at 0x3e674 | `AssignOtherLocals` | sorts Names[N_TEMP] with 0x3e716, then calls `AllocNewLocal` 0x3e7f3 for every NEEDS_MEMORY (+0x18 & 0x80), not HAS_MEMORY (& 0x40), not ALIAS (+0x2c & 2) temp in sorted order | CONFIRMED |
| 0x3e716 | `TempAllocBefore` (x86temps.c) | +0x2d bit 1 first, then **smaller size first**, then same id with the larger offset first; nothing else - equal sizes keep the order the unstable Shell sort leaves | CONFIRMED, simulated = traced in 217 of 218 functions (the 218th: a list longer than the 300 entries logged) |
| 0x4580a | `SetTempLocation` | `CurrProc` [0x6ff10] +0x2c `locals.size` += size; location (+0x20) = -locals.size - locals.base (+0x30). The first temp allocated gets the highest slot: esp offset = frame + location | CONFIRMED (enter_name: 116 bytes = `sub esp,0x74`) |
| 0x456d6 | `PushLocals`/`AssignPushLocals` | leading `mov reg -> temp` of the first block become prologue pushes (counter `CurrProc+0xc`) - but it returns at once under `-oneatx` (store cost <= push cost): zero hits in 60 functions | CONFIRMED |
| 0x46212 | (sort by id, 0x46208) | not called before AssignOtherLocals in the traced functions | CONFIRMED (enter_name) |

Name record (9.5b): +0 next, +8 size, +0xc conflict, +0x10 v.offset, +0x14 FE symbol, +0x18 usage,
+0x20 t.location, +0x24 id, +0x28 blk_id (word), +0x2c/+0x2d temp flags.

**The chain**, CONFIRMED end to end for enter_name 0x1cb44 (`slotsim.py`: both sorts simulated =
traced, and the simulated frame = our frame):
1. Names[N_TEMP] holds the locals **in declaration order**, then the parameters in reverse, then
   compiler temps (front-end handles also follow declaration order: enter_name heading 0x648 ..
   lim 0x654).
2. RoughSortTemps orders them by rough savings (IR reference counts, loop-weighted); ties keep what
   the Shell sort leaves of step 1. enter_name: ch 180, i 141, cx 123, name 63, heading 23, n 23,
   y 22, x 22, lim/cy/nx/xc 21.
3. Temps created after that (14 in enter_name, sizes 2,2,2,4,2,2,2,2,2,2,4,4,2,2) are pushed in front.
4. TempAllocBefore sorts by size; the mix of sizes is what scrambles equal-size locals.

Facts this settles:
- **Variable names do not reach the frame**: swapping the names cx<->lim and y<->xc in enter_name
  (code unchanged) gives byte-identical output (vbatch, 3 variants).
- **Stack slots are a second, separate allocator** from the register allocator's conflict sort
  (SortConflicts 0x44ac3): the same savings feed both, but through different sorts and tie orders.
- **enter_name's frame is out of reach of single source changes** (WRONG as a verdict on the function: it MATCHES since
  2026-12-23, see "A whole frame in the wrong order"; what follows holds for that C only. Simulation
  over the traced lists): the game's top-down cx, y, lim, nx, x, cy, xc is given by no declaration
  order of the shorts (40,320), no savings change of -2..+2 each (78,125), no subset declared `int`,
  no single temp inserted (any size, any position) or deleted, and no prefix of 10..16 compiler temps
  of sizes 2/4 (130,048 patterns). Within the fixed positions of our list exactly one arrangement works
  (two pair swaps, cx/lim and y/xc), and the savings that give it need cx at 21..23 - one reference in
  the loop where the game's code has six. So the game's function reached the slot sort with a list
  that differs in more than one of these inputs at once.
- **kartsets_load 0x28038 likewise** (iter 106; true of that C only, the function MATCHES since 2026-12-23 with one
  compiler temporary less, see "A whole frame in the wrong order"): its address-taken `w`, `h`
  (`fread(&w, ..)`) have no conflict, so RoughSortTemps orders them by temp id behind every name
  that has one (`one`, savings 22), and the size sort leaves ours one, id62, w, h, id59, id56 top
  down against the game's h, w, one, id62, id59, id56. Of the 720 orders of those six in the rough
  output only one gives the game's frame, and it needs w and h among the high-savings conflicts.
- **showlines 0x2a268 likewise** (STRONGLY SUPPORTED, iter 106): the game's two 4-byte parameter
  spills (n 0xc, wait 8) sit above its two shorts (y 4, x 0); the size sort puts smaller first, so
  that frame needs y and x 4 bytes wide. The game's 32-bit `movsx` + `add eax,4` for both (0x2a332,
  0x2a340) agrees, but `int x, y` in ours hands y a register (EDI) that the game gives to i, keeping
  y in memory - so the register contest differs too (src/nearmiss.txt showlines).
  The ratrace of `int x, y` shows why: y (savings 976) ties with the netstats pointer temp for the
  first pick and takes EDI, i (816) EBP, t (512) memory; the game's i EDI / t EBP / y memory needs y
  allocated after t or not a candidate at all, and `volatile` or a taken address of y does not give it.

## First trace: net_recv 0x2DB00 (near miss, `crc` in EAX, the game ECX)

`ratrace.py WW.C out 15668-15719` (the whole file compiles, events of these lines are logged;
about 10 minutes): three allocation passes (41, 23, 20 conflicts). `crc` (`unsigned short`,
handle 0xA59, temp id 6, savings 4332) is given AX, 12th in order, after `n` took ECX. Open:
why AX scores best for it (GiveBestReg's per-register move counts, `CountRegMoves`), and what
in the game's source made CX win. Next probe: the scores inside GiveBestReg 0x440B4.

### No hidden state across declarations: isle's "entropy" lever does not exist in 9.5b (CONFIRMED, 2026-12-11)

Why: isle (LEGO Island, MSVC 4.2) reached byte identity for ~350 functions by compiling each file
with generated declaration-only headers that emit nothing but move MSVC's hidden bookkeeping state,
then taking each function's body from the variant that matches retail (isle's
`reprobit/interventions/`: `forward_declaration_run`, `declaration_shape`, `pad_shape`, then
`equal_body_strict`). The test: does 9.5b have such state?

`tools/wcc95/entropy.py` inserts declaration-only carriers into a copy of `src/ww.c` and compiles
each variant whole in wcc95emu with the game's options (`-s -3r -oneatx`). 43 variants plus 2
controls: extern ints, prototypes, struct tags, typedefs, enums, a mix (counts 1, 3, 13, 100, 1000)
and macros (100), after the includes. Also 31-character names (externs and prototypes, 13 and 100),
and 3 or 100 carriers at top level before `shot_hit` (line ~9575, the middle of the file).

**Result: every variant's OBJ is byte-identical to the controls**. That covers code, data, fixups,
publics and externs: all records except THEADR and COMENT, which hold only the file name and path.
Every OBJ is 293,050 bytes. So whatever 9.5b breaks ties on (the pre-sort conflict order, savings
and temp ids above), it is not changed by declarations it does not use. Front-end handle numbers
shift, but only by a constant, so their order within a function stays the same. With iter 111
(pcx_load's whole-file pre-sort list = the probe's) and iter 109 (functions inserted before
music_jingle changed nothing), the near misses are decided by the function's own source. No outside
condition left to search: neither "donor" compiles nor reconstructing the original headers can move
them. Not tested: declarations a function actually uses (a used extern's type, prototypes of its
callees), which is ordinary source shape and the permuter's ground.

### 16 near misses are scheduling or register choice only (CONFIRMED, 2026-12-11/12, rewrite gate)

`tools/wc/rewrite.py` turns our compiled code into the game's for 16 near misses (the three added
on 12-12: net_input with moves and a swap of two load/store pairs, demo_mode with moves,
race_records_menu with a rename and moves). Its transforms
each carry a checked condition (src/rewrites.txt; isle's "retail_exact" class). The gate is
instruction-level equality, with branch and table targets by index, calls by callee name and
every absolute operand by address (CONST through the link base 0x60004). So for these functions the
C in ww.c has the game's instructions, and only these differ:
- the order of independent instructions: music_jingle, track_setup, shot_step, duck_screen,
  demo_play; shot_hit (one lifted across a jcc); classes_menu (a store across two inlined strcpy
  copies); in_sector (5 moves);
- a mirrored compare: car_laps;
- a register over a region: com_wait_byte, com_expect, voices_load; duck_targets (plus one move).

This confirms GOTCHAS' "coin flip" verdicts for these lines: no transform changed what is computed.
Still open, because they are not permutations: net_recv and view_at_curpos (where a copy sits),
and help_screen and kart_move (stack slots).

### tiesweep: which near misses are an allocation-ORDER tie (2026-12-12/13, partial: 15 lines)

`tools/wcc95/tiesweep.py` forces, inside the real 9.5b compiler (tieforce), each conflict of the
function to each pre-sort position and each conflict's savings to s-1 / s+1 / 0. It keeps the best
combination over up to 3 rounds and compiles only moves whose simulated sort outcome is new
(shellsort.py). The probe is src/ww.c with every function body except the target's and its
callees' cut to a prototype, and moves are filtered to the target's source lines. Its baseline
equals the in-place row count on most functions tried (com_expect and net_recv included, which the
old alone probes could not do) - **not all**: grid_random (ALONE 2 vs in-place 26) and players_ahead
(25 vs 26) fail it, so a line whose `alone` column is not flagged `alone=in-place` is no verdict.
A forced order is not C: it says whether a C search for an order can succeed at all.

| Function | Rows | Best forced | Verdict |
|---|---|---|---|
| view_at_curpos | 6 | **0** (`1:9`: temp id1, a compiler temp, to position 9) | pure order tie. The C that reaches it is still unknown (30+ spellings; the permuter's only 0 is the no-op `(0, view_x)`) |
| class_set | 18 | 2 (`4!33,1:1`) under the 2026-12-12 probe | CONTRADICTED 2026-12-13: the same tool on the module probe gives 18 (`baseline`, 13 conflicts, 102 compiles). Two probes, two answers - one of them is not class_set's allocation (QUESTIONS 32) |
| time_str | 29 | 19 (`1!0,2:0,34!0`); no position move alone changes it | not an order tie: t's EBX/EBP comes from GiveBestReg's scoring, not the sort |
| com_open, pal_flash, net_recv, kartsets_load, shots_move | 10, 3, 4, 12, 7 | unchanged | not the allocation order; register-order spellings are wasted here |
| help_screen | 8 | 8 (`baseline`; 14 conflicts, 196 compiles) | not an order tie |
| credits_screen | 11 | 11 (`baseline`; 92 conflicts, 3276 compiles) | not an order tie |
| showlines | 13 | 13 (`baseline`; 35 conflicts, 1254 compiles) | not an order tie |
| enter_name | 19 | 19 (`baseline`; 58 conflicts, 1805 compiles) | not an order tie (as slottrace/slotsim predicted for its frame) |
| draw_status | 17 | **4** (`4:37`: conflict 4 to pre-sort position 37; 54 conflicts, 5731 compiles) | an ORDER TIE - the C search is live: wcperm in place (1.2 h, 2 jobs) kept 1 candidate at 12 rows, a no-op local passed as print_at's 0 argument; no MATCH |
| grid_random | 26 | 2, but the probe is invalid (`ALONE 2 != in-place 26`) | callees inline in ww.c, so alone is another function (like com_expect/net_recv); needs wcperm in-place |
| time_str (re-run) | 29 | 19 (`1!0,2:0,34!0`; 13 conflicts, 322 compiles) | confirms the first run: savings nudges, no position move; not an order tie |
| players_ahead | 26 | 17 (`2!0,37!1,34!0`; 57 conflicts, 6829 compiles) | probe suspect (`ALONE 25 != in-place 26`) - a lead, not a verdict |

PAUSED (2026-12-13 17:14, 9 of the 39 open lines): `tools/wcc95/tiesweep.py --all --jobs 6` is
SIGSTOPped with its in-flight functions' rounds intact; `.work/tiesweep/RESUME.md` has the resume
line, the state and the verdicts. Landed: help_screen, credits_screen, showlines, enter_name, time_str
and players_ahead, plus the older view_at_curpos/com_open/pal_flash/net_recv/kartsets_load/shots_move;
one ORDER TIE so far (**draw_status**) and two probes that do not match in place (grid_random,
players_ahead). A compile is 3-13 s (one wcc95emu start per spec) and the big functions need hours
each, so the rest is an overnight batch; it keeps finished lines in `.work/tiesweep/results.tsv`
and redoes errors. The verdict only decides where a C search is worth it: `best == baseline` =
register-order spellings are wasted, `best == 0` (or a clear drop, draw_status 17 -> 4) = order tie.

## Defaults of 9.5b that another compiler must copy (CONFIRMED, iter 105, the port)

Probe `struct { char a; int b; short c; char d; double e; }` and `int f(char *p) { return *p; }`
compiled with the game's flags (`tools/wc/wcc.sh .work/toolchains/inst/WC95B ... -s -3r -oneatx`):
`b` at +1, `c` at +5, `e` at +8, `sizeof` 16, and `movzx eax, byte [eax]`. So 9.5b's default struct
packing is **1** (no `/zp`), and plain `char` is **unsigned**. The port compiles src/ww.c with
`-fpack-struct=1 -funsigned-char` (port/CMakeLists.txt).


## wcc95emu: running the 9.5b compiler under unicorn (CONFIRMED, this session)

`tools/wcc95/wcc95emu.py` runs `WCC386.EXE` (Watcom C 9.5b, the game's compiler) directly under
unicorn — no DOSBox, no Wine. It compiles a source to a Watcom OBJ and exits with the compiler's
code. **Verified byte-identical** (`cmp`) against real-compiler OBJs captured earlier: `MJ.C`
(54 lines, 1216 bytes) and `KL.C` (13,003 lines, 232,899 bytes), both `-s -3r -oneatx -d1`.
`EN.C` (7,154 lines) and `T.C` likewise compile clean. This is the tool that can enumerate
register/slot choices offline, attacking the "order equal, homes permuted" dead end.

Usage:
```
python tools/wcc95/wcc95emu.py --root .work/wcc/probe \
    --drive C=.work/toolchains/inst/WC95B -- T.C -s -3r -oneatx
```
`--drive C=<dir>` maps the `C:` the env advertises (WATCOM/INCLUDE) to the toolchain install so
system headers resolve; without it, `dos.h`-style includes fail with E1055.

**Drop-in for the whole compile pipeline**: `tools/wc/wcc.sh` grows a `WCC_EMU=1` backend that calls
the emulator instead of DOSBox (same contract: `FILE.OBJ` + `WCC.OUT`, exit 0 when the OBJ is fresh;
it renames the compiler's lower-case `FILE.obj` to the `FILE.OBJ` callers expect). Everything that
compiles through wcc.sh — `src/check.sh`, `tools/wc/astperm.py`, `permlib.py`, `slotroles.py`,
`tools/wcc95/vbatch.py`, `tools/link/build.sh` — switches by setting `WCC_EMU=1` (budget
`WCC_EMU_SECONDS`, default 600). Verified end to end: `WCC_EMU=1 src/check.sh` reproduces the
established state exactly — **217 of 285 functions MATCH, 68 differ** (the known near misses),
wwasm.asm byte-identical, ASS 283/285 — compiling the whole 20,107-line ww.c in ~2 min with no
DOSBox and no X server.

### The 9.5b image is a Phar Lap P3 flat image loaded at 0x1000 (CONFIRMED)

`WCC386.EXE` is an MZ stub with a P3 header at file `0x2C524` (`P3 01 00`), image at `+0x200`
(`0x6CE96` bytes). The image's own load base is **0x1000** — the P3 header's base-load word — not
the 0x9A1000 DOSBox-X chooses. Proof: the init table at file `0x6CE84` holds three code pointers
(`0x5FD6B`, `0x61A18`, `0x60BAC`) that decode to real code only as `file offset = value - 0x1000`
(e.g. `0x61A18` -> file `0x60A18`, the env-table builder), and every runtime data reference
(`0x6Dxxx`-`0x70xxx`) and the sentinel table at `0x6D9B4` are absolute linear addresses in this
layout. The real extender additionally maps a second copy at 0x9A0000 and executes from there, but
a single copy at 0x1000 is self-consistent. Entry: P3 entry offset `0x5F5F0` -> linear `0x5F5F0`
(file `0x5E5F0`, the `eb 69 jmp` before the banner). No relocation table is needed for the 0x1000
layout.

### Emulator memory map (flat, all extender descriptors base 0)

image `0x1000..0x6DE96`; pseudo-PSP at linear 0 (tail at 0x80, env-segment pointer at 0x2C);
env block `0x400` (single GDT entry `ENV_SEG=0x100` based there — the one descriptor whose base is
not 0, because the runtime walks the env as `es:[ptr]`); heap bump-allocates `0x710000..0x1E00000`;
stack top `0x1EF0000` growing down; GDT `0x1F00000`, LDT `0x1F10000`; total memory reported to the
runtime `0x00F00000` bytes. Entry segments DS/ES/FS/GS = 0x14, SS = 0x10 (a DPL0 descriptor — see
traps). The extender passes nothing in registers; the runtime discovers everything via int 21h/31h.

### DPMI 0501 semantics (CONFIRMED — an earlier reading had CF=1 as success, which was wrong)

The extender's own alloc API takes size in **BX:CX in bytes** (not paragraphs) and returns the
linear address in **BX:CX** (not DX:AX); success = **CF clear**. The runtime's alloc wrapper at
`0x5EC09` does `int 31 / sbb eax,eax / not eax / jne`: `not` does not touch flags, so the `jne`
tests the `sbb`'s ZF — CF clear -> ZF=1 -> falls through to rebuilding the address from BX:CX;
CF set -> error path returns -1. (0500 also reads the size back from the pointer in ES:DI, so the
handler writes the byte count to linear `EDI`, flat — no `ES<<4`.) Answering int 21h AH=FF (DX=78h)
with AL=1 puts the runtime in DPMI-host mode (`[0x6dce6]=1`), routing all memory calls through
int 31.

### DOS call gaps that had to be filled (each was a stall or a wrong result)

- **AH=35** (get interrupt vector) during init: answer with a dummy `iret` stub in scratch
  (linear 0xF00, below the image); the runtime only stores/compares vectors.
- **AH=37** (swap-area query, AX=3700): BX=0 = no swap area.
- **AH=43 AL=0** (get file attributes): a missing file must come back **CF=1 / AX=2**, not a CF-cleared
  stub. The 9.5b temp-file generator (function at `0x7A15`) builds a candidate name (getenv `TMP`,
  default `.tmp`, via the path helper at `0x7989`), tests it with `int 21h AH=43` (`0x5CC3B`) and
  **retries while the answer says unavailable**, bumping a character counter at `[0x688E5]` (wrapping
  `'9'`->`'@'`). A stub that clears CF with garbage in AX never resolves, so the loop spins forever:
  this was the whole of the "big files hang" symptom. With a correct AH=43, KL.C (13,003 lines) and
  EN.C (7,154 lines) compile clean in ~75 s / ~39 s and the OBJs are **byte-identical** to the real
  compiler's (`-s -3r -oneatx -d1`). Small files never call AH=43, which is why MJ.C/T.C looked fine
  while every large file hung.
- **AH=1A/4E/4F DTA convention**: this runtime passes the DTA as a flat pointer in DX to AH=1A and
  then calls 4E/4F *without* re-passing it — 4E/4F must use the remembered DTA, not EBX/EDX. Getting
  this wrong made the compiler parse a garbage DTA and spin.
- **AH=47** (get current directory): the buffer is the flat EBX, not ESI; return "." (our cwd is the
  compile root).
- **AH=19** (default drive): return D (3) — the probe dir is mounted as D: in the real harness and
  the OBJ module name embeds the drive letter (`D:\MJ.C`).
- **PSP command tail**: DOS convention is *no program name*, only the arguments, because the
  compiler otherwise treats `WCC386` as a source file.

### Unicorn traps (also in GOTCHAS.md)

- Unicorn refuses writes to CS (`UC_ERR_EXCEPTION`); leave CS at default, set data segments only.
- **SS needs a DPL0 descriptor** — SS = a DPL3 selector raises `UcError: Unhandled CPU exception`.
- Segment loads require an **LDT** for selectors with the TI bit set (the PSP selector 0x24).
- Unicorn enforces `DPL >= max(CPL, RPL)`; the runtime passes RPL-3 selectors (e.g. 0x17), so the
  extender GDT/LDT entries use DPL3 (0xF2).
- Unicorn validates the full 32-bit source of `mov sreg, r32` and #GPs on garbage high bits —
  handled by an int 0xD hook that fixes the segment load.
- Unicorn already advances EIP past `int`; do not add +2. `mem_map` size must be page-aligned.
  `x86_const` names are uppercase. `x86 not` does not affect flags — critical when decoding the
  0501 success test.

### Performance note

With AH=43 correct, compile time scales with the source: KL.C (13,003 lines) ~75 s, EN.C (7,154
lines) ~39 s, MJ.C/T.C well under a second (a loaded host runs unicorn at ~0.5-2 M instr/s). The
compiler is string-heavy — the 128-byte fixed record copy at `0x5C7D2` and the env/strlen walk at
`0x5CBF0` dominate a big compile — but that is legitimate work, not a stall: the earlier "big files
hang forever" was the AH=43 temp-name loop above, not speed. Before blaming the emulator for a
hang, check that every int 21h the runtime issues has a correct answer (a CF-cleared or garbage
return can park the compiler in a retry loop that looks like infinite work). The per-instruction
Python hook costs ~100x — profile with `UC_HOOK_BLOCK`, not `UC_HOOK_CODE`.

## Levers of 2026-12-23 (CONFIRMED: five MATCHes, `src/check.sh`)

`tools/wc/vfast.py` scores a spelling in place in about 0.05 s with the native compiler (`tools/wcc95/wcc95native.c`;
its OBJ equals the emulator's except the header's time and checksum), so combinations can be searched, not only
single spellings.

- **Search places together.** com_open was 10 rows, with every single change equal or worse in the older notes; a joint
  search over 9 places reached 0 in 565 tries. time_str: 27 -> 2 in about 730.
- **Ask the allocator oracle which value is wrong** (`vfast.py NAME --oracle SECONDS`: it changes one value's savings
  before the sort at image 0x44AC3 and scores the result). shots_move: 0 rows when one of several values moved, among
  them the index of `players[curshot->owner].f12--`; `n = owner; players[n].f12--;` was the match. When no nudge helps,
  the C has another structure (shots_move before `x = *p++; y = *p;`).
- **One variable instead of two** (`sec = t / 10; min = sec / 60; sec %= 60;`; pal_flash `a3 = a3 * 3;`), or a value
  through a block local (com_open's divisor and mask: at function level the same locals cost 16 rows).
- **`& ~0x1b` is not `& 0xe4`** to 9.5b, and `x = e; x &= k;` is not `x = e & k;` (com_open).
- **A self-copy** `{ int k = v; v = k; }` emits nothing and adds a use (car_laps). It reproduces the bytes; that the
  original had it is SPECULATIVE.
- **0 rows is not a match:** rows mask addresses. A 0-row view_at_curpos loaded the wrong variables; vfast compares the
  references too.
- **Start the next search from the best version of the last one** (CONFIRMED: kart_draw 12 -> 6 -> 2 -> 0, credits_screen
  11 -> 6 -> 2 -> 0, intro 9 -> 7 -> 2 -> 0, race_load 18 -> 5 -> 0). A version with fewer rows shows the next cause clearly;
  `tools/wc/vauto.py` finds the first step on its own, then variants written for the rows left close it.
- **An argument loaded before the others** (`mov eax,[race_song]` before `mov ecx,[datfile]`): `void *buf = race_song;
  fread(buf, n, 1, datfile);` (race_load 0x182b2, intro 0x3499a, kartsets_load 0x2806a).
- **A pointer sum in two steps** `p = voicedata; p += offs[..];` weighs more than `voicedata + offs[..]` (voices_load,
  once a "register-home dead end").
- **`ticks - t` in EDX, t in EAX:** a self-copy of t inside the wait loop's empty body (help_screen 0x1c826, intro 0x35162).
- **A value computed above a branch that only the code after it uses** (kart_state `lea edx,[edx*4]` 0x225ab, before
  `if (f20 == 1)`): the statement stood in both arms, and 9.5b merged the two tails (18 -> 13 rows; the note from
  iter 57 had the other half). grind: `botharms`.
- **A value that stays in memory although a register is free, and is reused later in the same slot:** one variable for
  both (kart_state's t, kart_move's t).
- **A table index `t + row*A + col*B` with the wrong registers for the two products:** each product in an int of its own,
  row first, and the same form in every sibling loop (scores_screen: one loop alone 3 rows, all three 0). A compare with an
  extra `inc` (0x1d023) is `k >= j + 1`, not `k > j`; it moved registers elsewhere until the sibling loops had the form.
- **A global kept in a register over a whole function, with dead reloads before the exits** (kart_fire's shot_heading in ECX):
  not a compiler difference. One loop used the global as its working value: `g = base; if (..) g += n; else g -= n;`
  instead of `g = base + n` in each arm. That one edit took kart_fire from 254 against 229 instructions to a near match.
- **Slot order of locals follows weight** (leaderboard, volume_menu; STRONGLY SUPPORTED by weight series): of several
  same-size locals in memory the lighter ones get the lower slots, so a self-copy moves a local's slot upwards too.
- **A matched small function can still have the wrong line order; its inlined copies show it** (setvmode: `ah = 0` before
  `al = mode` in main's five copies, while its own body matches either way). Read the inlined copies of a small function
  before searching the caller.
- **Suspect any C that looks like the listing** (byte cursors `eax += 4; *(int *)(t + eax)`, `q += 10` with negative
  offsets, locals named after registers). It scores middling and stays there. Written as plain indexing faces_load went
  97 -> 53 -> 9 -> 0 without a stand-in; the strength-reduced cursors are the compiler's.
- **A dead load of a global at the entry and one store of it at the end** (faces_load setp, kart_fire shot_heading, pic_at
  spr_y): the source has no local; it steps the global itself.
- **Load and store in an order the scheduler would swap** (`vfast --sched` names it): the two are in the same array. The
  "save area" 0x74190 was faces[9] (0x73c08 + 9 * 0x98 + 0x30).
- **One counter for two unrelated loops** changes registers in both; try a variable per loop (faces_load 7 -> 0).
- **`imul r,r,4` or `imul r,r,8` instead of a `lea`/shift is a doubled index** (STRONGLY SUPPORTED: Open Watcom's
  `FoldTimes`, bld/cg/c/treefold.c, and 25 forms tried on drivers_reset). `x * 4` becomes a shift at once, but
  `(x << a) * b` is folded to `x * (b << a)` and never looked at again. So the source is `shorts + x * 2` (imul 4) or
  `dwords[x * 2]` (imul 8, scores_show's `cup_pics[(row - n) * 2]`; race_run's path walk 0x3066d, 0x30aa6, 0x30bc9). It has
  to be pointer arithmetic: the C front end folds `x * 2 * 2` between ints itself.
- **A loop counter in the register where a global lives in the other loops** (drivers_reset, ESI = drv): the counter is that
  global. 9.5b drops its stores when the next loop sets it again, so the listing shows no trace of it. 40 -> 32 rows,
  and an `if (v) ;` that had looked necessary went away.
- **`mov ecx,60; xor eax,eax; add ecx,eax`** (drivers_reset): a term that is 0 in a variable that was used before in the
  function (j, the inner loops' counter). In a variable of its own it is folded away.
- **`cmp ax,1; jb; ja` around one case** (lights_project 0x266c9): the switch has another case that does nothing.
- **One working variable** (lights_project 83 -> 0): `t = sum >> 16; d = t; a = t * k >> 16;` and again `t = isqrt(..);
  r = t; if (m) { t *= m; r = t >> 14; .. }`. The sign is a copy (`mov esi,edx`) of a value that is worked on afterwards.
- **A global loop pointer kept in a register, with stores before calls and reloads after them** (shots_project curshot):
  the pointer is the global itself, and the skips step it themselves (`curshot++; continue;`, as anim_tick does); with the
  step in the `for` the pointer has too few uses and stays in memory.
- **A `test`/`cmp` far above its jump, or one that seems to do nothing: a dead store under an `if`** (in_sector 0x24a31,
  CONFIRMED). `if (dx == 0) q = dy;` with q set again on every path: 9.5b drops the store and keeps the compare.
- **A short-lived value in ECX/EDX where 9.5b gives EAX: another variable is still live in EAX** (com_expect,
  com_wait_byte, net_recv; CONFIRMED that it fixes the register). No weight moves it. `c ^= c;` in place of `c = 0;` keeps c live and
  compiles to the same `xor eax,eax`; `crc ^= crc; crc ^= o;` does it for a copy. What kept it live in 1994 is open.
- **No `movsx` where our code has one: the variable, or the return value, is short** (line_points: `mov eax,[n]` before
  `ret` is `short f(void)`; `mov edi,esi` is a short temporary). Two swaps want two temporaries.
- **A `movsx idx` above an `if` it is only used under** is a named int assigned there (shot_hit `n = i;`).
- **Several loads of one global grouped, then their masks:** the reads are plain, not `volatile` (net_input). When both
  branches then share `g & 1` and 9.5b hoists it, only one branch reads through the volatile alias.
- **Stack slots of one size** come in the order the locals first turn up, not in declaration order (LIKELY; showlines:
  only a mention of x before all else puts it at esp+0). In Open Watcom two values share a slot only when each lives
  in one basic block and is a variable of its own (bld/cg/c/temps.c ReUsableStack).
- **`movsx eax,X; mov [esp],eax; mov ebx,[esp]` is the compiler's own spill in a plain sum** (kart_move, CONFIRMED: 4 -> 0
  rows). `probe_x = view_x + vec_kx; probe_y = view_y + vec_ky;` spills at the game's places and all spills share one slot; a
  named temporary in one of them takes a second slot. **Before the next search from a best version, score the version with
  every stand-in and temporary taken out:** here it was at 2 rows, below everything the searches had reached from 4.
- **Two causes can hide each other** (players_project, CONFIRMED: 5 -> 8 -> 0 rows). One store stood too early in our source;
  moving it gave more rows, because another value then lost its register. Registers are given out before the scheduler
  runs, so the order of plain stores in the listing is close to the source order: put that right first, accept the worse
  count, then run `--oracle` and `vauto.py` from there. When the oracle names one value among several of equal savings,
  the cause is the order of a tie, and an unrelated neutral change (a self-copy elsewhere) can turn it.
- **A register stored to a slot in mid-function and read from the slot afterwards** (scores_show 0x1d7b5, CONFIRMED: 14 -> 0
  rows) is a second variable assigned there. If the two come out the wrong way round (the first in memory, the second in
  the register), the C is right and only the weights are not: one self-copy of the first turned it.
- **Order of two equal-size locals in the frame:** `wcc95native --slot-out FILE` writes the list the slot sort gets (id, size,
  symbol, usage, flags) in the time of a compile, and `tools/wcc95/wcc95slots.py` on a module cut down to one body takes
  seconds. slotsim.py's two sorts on that list then say which weights or extra names would turn the pair (ents_project).
- **A whole frame in the wrong order** (volume_menu, CONFIRMED: 38 rows of slot numbers -> 0): start from the plainest C with
  the game's instructions. `tools/wcc95/slotsearch.py` tries declaration orders and weights in simulation, a few hundred a
  second, and its predictions held against real compiles. When it finds nothing (56,000 tries here) the C lacks a name: put
  single assignments through an `int` or `short` temporary, trace each one that keeps the code, and search again (one
  temporary: about 180 hits). What can still go wrong with a hit: a copy where the value is dead is deleted and adds no
  weight, and an added weight can move registers (`changed` took EAX until the switch value got weight too).
  The recipe again, enter_name (CONFIRMED, 19 -> 0): first the rows that are not slots (stack numbers masked), then every
  single change that keeps that code exact (51 of 99), each traced and searched for 5 s. Four of the 51 had solutions, and
  only `<< 3` written as `* 8` compiled to 0. So `x * 8` and `x << 3` are the same code but not the same list.
- **Entries that must go, not come** (kartsets_load, CONFIRMED: 10 -> 0): on a short list, simulate every single insertion and
  removal. Here any one of ten entries less gave the game's order and no single insertion did, which pointed at a
  chained store (`p = kartfr[k][i] = scalep`) and a value read back through a pointer.
- **ents_project's last 2 rows** (MATCH 2026-12-24, see the end of this entry; before: frame exact, one `dec` misplaced at 0x25d82): the stack list and the register list each
  have ties, and one name decides both (CONFIRMED by traces of both texts). `sy = thing_y;` plain plus
  `{ short w_ = curent->f2; <self-copy> CR->f1c = w_; }` gives the game's frame, but then the four equal values (savings
  2248) of `if (spr_y + (spr_h - 1) > 0xc7)` come out of the sort in another order and take each other's registers. In
  simulation, one entry less among those of `sx`, `side` and `c = 0xa0 - side * 0xa0 / (short)a` turns the tie back
  (tools: `--ra-out` list, tie.py). No C with one less was found: 889 spellings of that block, 938 type changes, 1,250
  weights and orders, 900 further temporaries, 1,018 pairs of neutral spellings, 1,600 pairs and triples of temporaries.
  **What closed it (CONFIRMED, src/ww.c compiles to MATCH):** the two sides were reached one at a time before, with one declaration order
  each. Texts with 0 rows and only `id` and `sy` in each other's slot are common once the condition is `spr_y + (spr_h - 1) > 0xc7`;
  for 24 of them no declaration order corrects the pair (simulated, 44 of 45 pairs at best), so the set of temporaries had to change. The search
  then changed temporaries and copies, tried up to 24 shuffled orders for each, and kept a set when 0 rows and the exact frame both
  occurred, even under different orders: 648 sets in five runs without a match, a sixth run found one. Shrunk afterwards, every self-copy went, also the older ones.
- **Which uses share a variable is a lever of its own** (main, CONFIRMED: 26 -> 0): two register ties no spelling or weight
  moved turned with one list entry more or less in simulation (tie3.py). So give every separate use of a local its own
  name, group those that do not overlap at random, shuffle the declarations, and class the results by which rows are
  left: 1 in 14 groupings cleared the tie. Then weights around the best, single changes, and one was exact at once.
  An index order inside one store was separate: `j * 2 + i * 16` where `[i][j]` loads i first.
  `tools/wc/vevo.py` does this by evolution (grouping, order, weights and spellings together, from a small model file):
  kart_bump went from 36 rows to 2 and its frame came out exact without a slot search (CONFIRMED). The search
  settles in local bests: start a second seed from the merged results, and cross the last statement by hand.
- **kart_bump's last 2 rows** (history; MATCH since 2026-12-24, see its own section) (0x22cdf, 0x22ce5): two texts each miss one half (CONFIRMED). The committed one has the exact
  frame and the ox sum in EDX. The other (`.work/vfast/evo/kart_bump_regs_exact.c`, not committed) has every register and
  only `sy`, `oy` and `i` in each other's slots (8 rows): ox as `z + ((CR->f00 >> 1) - 1)` with `int z = CR->f04`, the
  faces index with f34 before face, the first f38 test as `((short *)curdriver)[28 + cur_player]`. Order and weights decide both
  lists: 2 of 120 orders kept the registers, and slotsearch.py's 48 hits for the frame all broke them. Tried around
  both: about 9,000 evolved texts, 2,100 single changes, 2,240 crossings. More in "The register trace of kart_bump".
- **race_run, 48 -> 3 rows, then 0: MATCH 2026-12-24** (CONFIRMED by compiling; `tools/wc/vdesc.py`, then the last item here).
  - An empty `if (i) ;` (or any change of the value list) can swap EAX/EDX in all the repeated path-walk and camera blocks at
    once, so a spelling that is right in its own place may raise the total (31 -> 75). Hold such spellings fixed together
    and descend over the other sites. Class results by which 64-byte blocks are left, not by the total.
  - Only about 24 of 400 places for an empty `if` change anything; a scan of all takes a minute.
  - A register that differs because another value is still live means another statement order: `surf_start = surf_class` before
    `f72 = sp` (6 rows). `cmp ax` right after a copy to DX: the call's result has a variable of its own
    (`short r_ = menu(...); sel = r_; ... if (r_ == 3)`).
  - The last 3 rows (0x30b0c, 0x3161d) are ties between values of equal priority: +8 on one value mends each. The compare is
    then `fb2 == nlaps + 1`, although `nlaps + 1 == fb2` has fewer rows now. No single empty `if`, 436 pairs of them, or
    single neutral change tried so far mends both and keeps the rest.
  - **What closed it:** first the spelling the game's code asks for, `curkart->fb2 == nlaps + 1` (`cmp edx,eax` with fb2 in EDX), although it
    costs 4 rows more (3 -> 7): with the reversed one no register choice can give the game's bytes. Then all changes the function allows, made by a script (operands
    swapped, a temporary for an assignment, `++` or `+= 1`, an empty `if`; 1,455 listed, some 1,250 compiled): 632 leave the bytes alone. One of
    them mends the compare. Climbing over sets of these found 0 rows with 42 changes (about 1,900 texts); three of them are needed, all empty `if`s.
  - Declaration order is no lever here: 500 random orders give 6 results, none below 3 rows.
  - The module cut to what the function needs, in-lined callees included, compiles in 0.15 to 0.3 s instead of 2.5: without the callees that are expanded
    in line the count is wrong (116 rows).
- **A global the game keeps in a register over whole blocks, and we do not** (zone_menu 61 -> 0, CONFIRMED by the match):
  look for what holds that register in ours. There it was the constant 20 of a wait loop in EBP, because one block of the
  source stood before an `if` where the game has it twice, once in each branch. Code that the game has twice is written
  twice; the compiler does not copy it. `mov edi,1` before a call is a statement before that call.
- **A guessed `#pragma aux` can bar a register from every variable near the call** (cup_menu, CONFIRMED by compiling):
  `showlines` was declared to take and return ECX, to explain one `mov ecx,1` before a call. The function itself takes three
  arguments and saves ECX (0x2a268). Without the pragma all 274 matches hold and ECX holds the caller's flag and its loop
  counters, as in the game. Check a callee's own code before giving it a pragma.
- **After a `push`, [esp+N] names the slot at N-4.** Reading a diff without that had three flags of cup_menu mixed up.
- **Compare with the slots renamed** (`tools/wc/frevo.py`, cup_menu: 33 rows -> 0, CONFIRMED). With several slots wrong the
  row diff misaligns: a text with the right store order scored worse than the wrong one, and one store looked like a different
  flag. Map our slots to the game's one to one by votes (offsets corrected for pushes since the last call or jump), then
  count wrong instructions and inverted slot pairs apart, and search self-copies and declaration order on their sum.
  The order of the frame needed weights of thousands: slotsearch.py `--steps` of 2 and 40 gave no hit in 39,000 tries,
  steps of 40 to 16000 gave 107 in 48,000. Those hits take registers from other variables unless these get weight too.
- **Stores to locals are moved up across a call.** `s364 = 0; s354 = 0;` stand after `dac_count = 1` in cup_menu's source and
  before the call in its code (0x18f37, 0x18f67). If two stores will not come in the game's order, try them below the call.
- **An empty `if (x) ;` ends a block, and that alone does four things** (main_menu, CONFIRMED, each needed): a constant kept in
  a variable is no longer folded (`mov edx,9` 0x1f950 and `movsx eax,dx` at each use); two equal tails stay apart
  (0x1ff96 and 0x20096); a load and store in the middle of constant stores stay where they stand (0x20105: 18 rows); a
  `switch` works on its variable in place (`dec esi` 0x1fa6b). What the original had there is not known.
- **The order of the game's blocks shows where a label stands.** `out:` followed the failed-sync code and the success path
  came after it, so the label is inside that branch. With the label at the end the masked rows were 0, but one `jne` was
  long instead of short and every later address was 4 off: after 0 masked rows, compare the addresses too.
- **Byte-identical is not yet the same variables** (main, CONFIRMED): two stores of 1 at 0x36803/0x36812 stood in the wrong
  order in the C, and check.sh, which masks fixups, said MATCH. `vfast.py` at 0 rows and `tools/link/build.sh`
  (symmap.py's DISAGREE lines) do compare the addresses: run one of them before calling a function done.
- **A constant set before a call in the listing is set before it in the C** (main 0x3656f): `k = 6;` after sprites_load needed
  three weight copies to look right.
- **trial_book: the frame** (MATCH 2026-12-24, last item; the history: 0x2e4b8, 86 -> 85 rows, but 28 of the 86 were real and none of the 85 is; CONFIRMED by vfast.py:
  same size, `without slots 0`). What gave the instructions: `y - 10` written plainly (the compiler makes the stepped copies
  itself, no second variable in the C), `oy = ox = ...`, and MUSIC_ONCE at 0x2e728. Left: the order of 22 scalar slots.
  - The counters of the five loops can be shared in many ways. With one `i` for all of them only the insertion at 0x2e91a
    (EAX and EDX swapped) and the frame size differ; every text found with the insertion right has that loop's counter on its own.
    Which one the original had is not known.
  - Closest found: 19 of 231 slot pairs inverted with all instructions right (frevo.py, many self-copies, 82 rows). In
    simulation 226 of 231 with weights and 223 without (about 70 groupings with 0 masked rows), no hit.
  - Five of the 22 are step variables the compiler made: two in the lap list (0x2e9da, 0x2e9e5), three in the hall of fame
    (0x2ec79, 0x2ec8e, 0x2ec95). The game has the first two near the top of the frame and the other three low; here all five
    come out near the top. As real variables in the C they cost 42 rows or more, so they are the compiler's (CONFIRMED).
  - 1,111 neutral respellings (casts, temporaries, operand order, empty tests) left the slot sort's list the same: only the
    grouping of the variables and their weights change it (CONFIRMED for this function).
  - 2026-12-24, second look (CONFIRMED by compiling unless marked):
    - Most stand-ins are not needed: without the three self-copies of pos, `if (idx) ;`, `row = row + 1`, `2 + spr_x`, `-10 + y` and with plain `= -1` the
      instructions are the same. `if (at != 3)` and `oy + ny` are needed.
    - The declaration order decides registers as well: 3.5% of random orders keep them (6.7% with one shared counter). first, at, pos, idx, mx, my, nx, ny, rx, ry can
      be exchanged freely, and so can the four arrays, and bestlap, newlap, newrace.
    - A silent self-copy adds exactly 2 to the weight outside a loop and 40 in one, and no list entry. mx, my, nx, ny, rx, ry, ox, oy and y are in the list twice (size 4 and
      size 2); both entries get the weight. A simulation that changes one of them predicts wrong frames.
    - Every loop with its own counter: 207 of 231 pairs without a stand-in, 220 with self-copies of pos (in a loop) and nx (outside), registers right. Then k is too high: its slot
      is where a split-off piece would land.
    - **MATCH** (283; CONFIRMED: check.sh, link build, nmaddr 0, 109 jumps 0 elsewhere). Two shared counters: one for the lap search, the place search and the blink flag, one
      for the shift loop, the lap list and the hall of fame; `at` alone. LIKELY the original's sharing: of all 877 ways to share the seven counters 727 were tried, 243 kept the
      registers, and only this one gave an exact frame in compiled code (the 60 best went through the chains). Six self-copies are left of 22 (i once, pos once in a loop, nx four times).
    - The way there: chains of trace, weights and order, compile, trace again (207 -> 222 -> 226 -> 231 pairs), then a walk over orders that keep the exact frame until the
      registers were right too (10 -> 4 -> 0 rows; the 10 were one tie, ECX and EBX in the shift loop, which 3,840 spellings did not turn). Last the order of the arrays: num and
      buf had to change places; the pair count covers scalars only.
    - Each start order has a ceiling of its own (the split-off values are recorded from that compile): many short searches from many starts, not one long one.
    - Scripts: .work/vfast/keep/trial_book/ (x1.py, x2.py, x4.py, x9.py, y1.py, slotrev8.c, slotrev8k.c).
- **A truncated trace makes the simulation lie** (CONFIRMED): wcc95slots.py stopped each list at 300 entries, and trial_book has
  345. slotsim.py did not reproduce its frame until the limit was 4000. Check that `start` equals the traced `frame:`
  before searching.
- `slotsearch.py --fast` runs the same search in C (`slotfast.c`, about 6,500 tries a second against 70 to 140), and
  `vevo.py --frame` searches grouping and frame together on frevo.py's score.
- **Look for the small helpers first** (CONFIRMED for `since`, `delay`, `center_x`, `input_clear1`). -oe inlines short functions,
  and several of the game's had no caller in our C: where the game uses them they had been written out by hand.
  `while (since(frame_start) < 8)` loads the start time before the loop (`mov eax,[frame_start]`, then `mov edx,[ticks]; sub edx,eax`,
  0x16047, 0x1a767 and six more in cars_menu); `while (ticks - frame_start < 8)` never does. A hand-placed `if (x) ;` in front
  of such a block often stands for the inlined call. Functions of the file without a caller: `since`, `center_y`, `map_cell`,
  `swap16`, `wait_ticks3`.
- **A constant stored through a register can be an inlined helper with a constant argument** (STRONGLY SUPPORTED): cars_menu stores
  capy with `mov eax,0x60; mov [S],eax` (0x1a43c), `capy = 0x60` gives `mov [S],0x60`; `capy = center_y(8)` ((200 - 8) / 2) gives
  the game's code. menu's `mov edx,0xb4; movsx edx,dx` (0x15acc) may be of the same kind (SPECULATIVE).
- **A variable used in several separate loops** (cars_menu, the three name rows): one `short` for all of them and one local to each
  loop give different registers in the whole function; the local ones fit the game.
- **A global kept in a register over a whole function** (CONFIRMED that this C gives it, the original spelling is not known):
  the game holds `curkart` in EDX in kart_frame and stores it back before calls. `{ struct kart *c = curkart; curkart = c; }`
  at several places makes 9.5b do the same (527 -> 168 aligned rows); at any single place, or as `curkart = curkart`, it does
  nothing. The rest (168 -> 31) was the order of the if arms, since2, and the spelling of the table lookups, which influence
  each other over the whole function: annealing over equivalent spellings per site, judged by the aligned count.
- **kart_frame MATCHES** (2026-12-24, 31 -> 0; CONFIRMED: check.sh, nmaddr 0, 128 jumps 0 elsewhere). In order of what it took:
  1. The operands first, though the rows went up (31 -> 85): the negated steps are added under their own names (`view_x += vec_kx_alias`, 0x2911f), `f06` is one
     expression, `(steer_right != 0) + 1` (0x29746 `setne bl` ... `inc ebx`).
  2. The game copies curkart into EAX at 20 places (`mov eax,edx`). At 0x29736 the copy is alive over three statements (hence BL, not AL): a local copy that
     *spans* statements, `{ struct kart *c = curkart; ...; curkart = c; }`. The same around the f1c/f18 lines after a left turn at a standstill was the last step.
  3. Cases 3 and 4 end in the same C line but in different registers. If a build gives them the same registers the compiler merges the two tails, which
     reads as 13-16 rows and is one tie.
  4. That tie, computed instead of searched: the trace's list (334 values, regtrace.py), shellsort.py, and a small model of the registers of the 19
     `f4e` lines (first free of EAX, EBX; +2 for each operand or result already in it). It equals the trace on all 19. Asked in reverse (which single change to
     the list gives the game's registers?) it named the spot: one value fewer among the curkart loads of the steering part.
  About 97 small changes in the first match, 19 after shrinking. Stand-ins without code that stay: the self-copy of f18 before the switch, a double copy
  before `f3c = 1`, an empty `if`. What the original had there is not known. Scripts: .work/vfast/keep/kart_frame/ (kmodel.py, q47.py, q73.py, q74.py).
- **Masked counts hide wrong struct fields** (CONFIRMED): menu wrote `ents[i].y` where the game writes `ents[i].frame` (0x1614c) and
  counted as equal. After each near-miss edit and link run `tools/wc/nmaddr.py`: it compares the data addresses of the paired
  instructions in both images. On 2026-12-24 the other near misses show only operands loaded in swapped order.
- **menu, 166 -> 9 aligned rows by reading the listing once** (CONFIRMED): slot widths give the types (`cmp dword` / `inc dword` on a
  loop counter is an int, `cmp word` a short), a value subtracted again right after it was added is an int temporary, a dead
  `repne scasb` is an assigned strlen nobody reads. Not solved: a constant kept as a short (`mov edx,0xb4; cwde; movsx edx,dx`,
  0x15ac6) - nine shapes of locals and an inlined wrapper all fold it.
- **chat, 121 -> 0 rows in one sitting** (CONFIRMED). In the order it was done, which is the order to try elsewhere:
  1. align the two listings as sequences before counting. Rows by address count shifted code as wrong (a buffer at [esp]
     makes every access shorter); aligned, 121 rows were some 20 differences;
  2. read those off the listing: statement order, `n2 > 0`, net_key's result in a short of its own;
  3. a `movsx` moved out of the loop that the game keeps inside: it came and went with changes elsewhere in the function.
     `n1 = 0` before the redraw (instead of after) settled that and the register of x1;
  4. the frame: slotsearch.py `--size 4,80,28,12` (scalars, buffers and structs in one search: moving a buffer moves scalars
     too), `--free t_` for a dead variable without a slot, `--heat 1` (annealing). Climbing with restarts stopped at 298 of 300
     pairs in a minute; annealing found all 300 in seconds.
  - Masked rows do not see names: four references were wrong (page_from_kept/page_to_kept and spr_h/spr_w stored in the other order) until
    check.sh's fixup check could run. 0 masked rows is not a match.
- On trial_book annealing stops at 211 of 231 for three groupings, like the climb: those groupings cannot give the frame
  (STRONGLY SUPPORTED), the search is not what is missing.
- **A shared variable comes out of the frame at a fixed place** (race_results, 106 -> 0 rows, CONFIRMED). When two uses share
  a variable, the compiler splits one off as a value of its own. The slot sort is a fixed shuffle for a given list: a named
  variable reaches any slot by its place among the declarations, a split-off piece always comes out at the same rank. The steps:
  1. all instructions and registers right with the slots masked (`vevo.py`; here from 42 rows by spellings read off the listing);
  2. several other groupings that also give 0 masked rows (136 found by moving one loop's counter at a time or merging two);
  3. each one through `slotsearch.py --fast`: most stop at 227 to 230 of 231 pairs, one gave 231;
  4. that one again with `--move` and only the frame's variables, so that the register variables keep their places and with
     them their ties: 7 of 15 hits were 0 rows. Without `--move` one hit in 53 kept its registers nearly right.
- **slotsearch.py was wrong for functions with split variables** (CONFIRMED, fixed): the compiler frees list nodes and uses them
  again, and a piece keeps the variable's symbol under another id. Both were renumbered like the variable.
- **A constant that stays in a register was assigned twice** (`w = 0xc` in race_results, 0x2c311): with one assignment it is
  folded into the compare. A tie that no declaration order turns was turned by one variable more or less in the list.
- **Know the target order before searching a frame** (ents_project): `slotsearch.py` leaves out a local without an entry of
  its own, and a temporary (`t23`) can stand for it. Get WANT from the trace of a text whose frame is right, if there is one.
- **A global loop pointer that will not go into a register** (players_ahead, CONFIRMED: 22 -> 0 rows): write the step in every
  skip (`curdriver++; continue;`), not once behind a shared label. The merged tails look like one step in the listing, but
  each copy counts as uses when the registers are given out. Self-copies of the global do not have that effect.
- **A value spilled to the stack while a register looks free** (ent_sprites_load, CONFIRMED: 11 -> 0 rows): the register is not
  free, a variable that the listing seems to be done with is still live. After `id == i` the compiler may use either name
  for the other, so `attrs[id].w` prints as an index by i, and only the occupied ESI tells which one the C wrote.
- **One loop of several identical ones has its counter and steps in each other's registers** (overlay_draw, CONFIRMED: 15 -> 0
  rows): equal savings, so the unstable sort decides, and changes that keep the code (temporaries on assignments, 2,400
  combinations) do not even reach the allocator's list. Counting one or more of the loops with another variable does:
  0.3% of random loop/declaration mixes were right in every register. Score those with stack slots masked, then let
  slotsearch.py order the frame and compile all its hits: 2 of 2,200 had frame and registers right together. The
  solution is not unique, so such a match says nothing about which variable the original used.
- **Order of functions matters for the counts:** a function's jump table stands before it, so it is counted with
  whatever function comes before. grid_random had 24 rows of race_load's table until drivers_reset, faces_load and shadow_text stood
  in the game's order (still out of order: music_start, save_ctl, help_screen, file_pal, fade_out).
- From redcat-rrr-re (its MATCHING.md): the self-copies, the oracle and "question the structure" carry over to 9.5b.
  Not tried here yet: an empty second `case`, merged `return K;`, unreferenced labels.

### The scheduler's rule, and the empty `if` that cuts a block (CONFIRMED, 2026-12-23)

ScheduleIns is at image 0x318A8 of WCC386 9.5b (its stall cost at 0x315E8), the same algorithm as Open Watcom's
`bld/cg/c/inssched.c`. It fills one basic block from the end; at each step it takes, of the instructions that are ready:

1. the least stall cost against what is already placed below;
2. then the greatest height (the longest chain above it);
3. then the most "stallable": 3 for each indexed operand, 2 for a register, 1 for memory, 0 for a constant;
4. then the highest id, the last in the source order.

A block of one or two instructions is not scheduled. `vfast.py NAME --sched SECONDS` prints, for each choice that would
lower the rows, both instructions with these numbers.

So "one instruction in another place" is not a coin flip, and when the game has a block in plain source order, the
block was shorter there. **`if (v) ;` leaves no code but ends the block** (`if (1) ;`, a label, `do {} while (0)` and `{}`
do not). That closed track_setup, time_str, music_jingle, shot_step and demo_play, all 2 rows with "DEAD END" notes,
and took out two `volatile` stand-ins. The `if` reproduces the block's end; what stood there in 1994 (a test whose
body was compiled out, an inlined call) is SPECULATIVE. This replaces iter 101's "closed classes" above and
GOTCHAS' "Scheduling the game does differently".

## The register trace of cars_menu (2026-12-24, CONFIRMED unless marked)

Tool: `tools/wcc95/regtrace.py` (every value's savings, the registers in use in its range, the reason per register, the
intermediate code by source line, forced savings). 18 -> 5 aligned rows and every stack slot in one day, after spelling
searches had stalled.

- **Order of the passes**: variables first, highest savings first; then the constants, twice. In the first constants' pass
  nothing in the loops was worth a register; in the second one a constant takes any register that is free.
- **When a constant gets a register** (`WorthProlog` 0x463f1): savings / 20 against a cost times the weight of the block its
  range *starts* in. A constant used in a loop is loaded in front of it and starts there at weight 1, so it wins as soon as
  one register is free in the whole loop. If the game's loop has a register that looks free and repeats an immediate, that
  register was in use when the constants were tried.
- **What takes a register and leaves no code**: at the top of the loop 0x1a637, before `done = 1`, EBX and ECX are in use in
  the game. There `blink` is live and `done` is not, so `blink` (first in line, 34336) cannot have EBX and takes EDI, `done`
  gets EBX, and no constant fits into ECX. An empty in-line function declared to change both, put there, gives 0 rows and a
  MATCH; one row further down it does not. What did it in the original is OPEN (tried without effect: 48 unused intrinsics,
  copies and helpers, 945 forms of a debug print behind a zero flag; a real `print_at` there comes nearest: four arguments
  use EAX, EDX, EBX, ECX). An earlier guess, ents_draw changing ECX, was the wrong place.
- **The frame tells the types**: slots are handed out by size, shorts on top, ints below. Name the game's slots through the
  paired instructions (`(our slot, game slot)` counted), and a variable on the wrong side of the border has the wrong type:
  boxx, boxy and the three yrow variables were shorts, x2e an int. After that slotsearch.py found declaration orders for
  all 27 slots in under a minute, where before no order existed. Loads of 4 bytes say nothing about the type.
- **Two operands of a sum** (`a[flip + pbase]`) show in a masked count as slots that map to two game slots each.
- **Identical statements in both arms of an `if`** (cars_menu 0x1ac8c): the compiler lifts the common expressions over the
  test, last first, and joins the arms. The listing then shows reads into five byte registers in reverse order, a test, and
  one block of stores: it looks like five byte variables, and there are none. `jne X; jmp Y` around the second test is
  the mark of the joined arms. An expression that one arm takes through a temporary (`t = v; t &= 1; k = t;`) is not lifted,
  but still joined.
- **A cut (`if (x) ;`) does not change savings**; a use in a loop counts 160 per loop level for an int (x20 per level), half
  of that for a short.
- **Force before searching**: rewriting one savings value in the running compiler said in 4 s that `done` before `blink` was
  the whole cause of eight rows, and which range of savings (34337 to about 35000) a source has to reach.

### cars_menu: why the empty in-line function works, and what replaces it (2026-12-24, no MATCH; CONFIRMED by compiling unless marked)

- **The rule** (GiveBestReg, table above): on equal scores a register already handed out wins. A 16-bit value that got DI does not make EDI count
  as handed out. An int `blink` (weight 34336) gets EDI only if a 32-bit value was given EDI before it; else it takes EBX. The three `ry` counters are
  shorts in DI, so they do not help. The empty function reaches the same result by another way: it keeps EBX and ECX from `blink`.
- **The constant 3 (0x1a783) and the 0 of the loop** stay immediates once there are one or two variables fewer (a merge of two). In the traces the two
  constants are then tried in the first constants' pass and refused; with more variables they come in the second pass and get a register. LIKELY: values
  are handled in batches of a fixed size, heaviest first. The size was not read from the code.
- **All instructions right without the function** (0 rows): `ry` an int passed as `(short)ry`, `yrow138` and `boxy` ints, two or three merges. It cannot
  be the original: in 1,500 declaration orders, partly with self-copies, an int `boxy` or `yrow138` never got the game's slot (0x154, 0x138; they stay
  at 0x110..0x128).
- **With the types the frame asks for** (`ry`, `yrow*`, `boxx`, `boxy` short, `blink` int) the closest has the loop 0x1a637 all right and 3 rows elsewhere:
  a copy of the second `ry` through an int in the slide loop, plus two merges. One row is the copy's own `movsx edi, di`, two come from `cd15c` as
  an int. The slots are not solved for it. src/ww.c keeps the text with 5 rows, whose slots are exact.
- **Tried for a free 32-bit value in EDI, none works**: a copy through an int of every short at every spot (14,355), of every int at every spot (5,445), a
  new int copied 1 to 8 times in every loop, `n8` as an int (takes ESI), 460 spellings of the row loop, silent uses of `blink` and `done` at every spot.
- Answered the same day, next section: the print_at calls before the loop kept EBX and ECX busy. Scripts: .work/vfast/keep/cars_menu/n/.

### cars_menu: the MATCH (2026-12-24, 5 -> 0, no stand-in; CONFIRMED by src/check.sh unless marked)

- **What kept EBX and ECX from `blink`**: `blink = 0` stands in front of the last print_at calls, not behind them. The calls take EBX and ECX for
  their arguments, `blink` is live across them, ESI is taken by the loop's i, so an int `blink` gets EDI. The store itself still comes out behind the
  calls (0x1a61c `xor edi,edi`), so the listing gives no hint. Any of the five places from before the first print_at to before the third gives the same
  bytes; behind the third gives 25 rows. src/ww.c has it after `boxx = 0xec`. The original's place is not known.
- **The 3 of 0x1a783** (kept in ECX by ours): one variable too many. Of 695 merges and moves of variables of the same type only `i` + `n`
  (the player number of the two input blocks, 0x1ab3x and 0x1b272) gave 0 rows. LIKELY the original's: `i` is the natural name to reuse there.
- **The frame**: slotsearch.py from many random orders, arrays included (`--size 2,4,80`: buf1 and buf2 were swapped without it), 1 exact frame in
  66 searches of 5 s; then the place of `i` among the declarations, 789 small changes in 24 s, settled the tie of the three byte registers at 0x1ac92.
- The section above looked for a value inside the loop. The conflict lay before it: a register can be busy anywhere in a value's life.
  Scripts: .work/vfast/keep/cars_menu/match/.

## menu: the frame (MATCH 2026-12-24, CONFIRMED unless marked)

- **The nearest spelling was a local minimum.** `&menu_text[(i - 1) * 0x3c]` gave 6 rows, `menu_rows[i]` 19, but only `menu_rows[i]` has the game's
  `mov esi,0x3c; add esi,base`. Its other rows were registers, and went with a row variable of the loop's own (y2 for len).
  Read the instructions at the site, not the count of the whole function.
- **A constant in a register over a block boundary** (0x15784 `mov edx,0x140` before the store of w11, 0x15acc `movsx edx,dx` on 0xb4):
  a variable set to the constant, then a cut or a self-copy, then the use.
- **`rows` in ECX or EBX is a tie** among equal savings; the number of temporaries in the whole function turns it. Changing the
  spelling of two far places together (540 combinations) found it, one at a time did not.
- **A slot after a push is 4 lower**: `movsx ecx,[esp+0xc4]` 0x15edb is slot 0xc0 (mow), not mode. The masked count cannot see it;
  a slot of ours that pairs with two of the game's does.
- **The frame**: slotsearch.py stops at 202 to 207 of 253 pairs for 4 forms with 0 rows and 24 neutral respellings of them.
  The savings leave few ties, so declaration order has little to say. Annealing on the list the slot sort gets (extra, missing
  and exchanged entries) found no near list: 17 to 20 changes still leave 15 inversions, 42 leave 6. The original's
  variables are shared or split differently (LIKELY). The groupings below raise this.
- **Groupings** (every web of a register variable renamed to another variable, kept when 0 rows remain; pairs in order, of 253):
  the counter of the ents loop (state 4) sharing the variable that holds the chat line's y: 207 -> 232; that y sharing the
  temporary of `sy` too: 236. Then four searches over some 270 more forms with 0 rows stay at 236.
- **Weights** (self-copies of int slots, no code): x0, tk and ybase in the main loop, 236 -> 247; six more searches over some 450
  forms stay at 247. Wrong in the best form: anim must come before quit and cnt, and state, n, c, mode come out as c, n, mode, state.
  `if (v) ;` and `{ int k = v; }` emit nothing and did not help. (This said that a self-copy of a short always emits code. WRONG: only through an int;
  `{ short k = v; v = k; }` emits nothing, 0 rows at 122 places in the main loop.)
- **The chat line's y shares the variable of the ents loop counter** (2026-12-24; CONFIRMED that this C gives the bytes, STRONGLY SUPPORTED that the original
  had it): `x = center_x(...); y = 0xb4; stext((short)x, (short)y, cbuf);` with `y` also counting the loop of state 4 gives
  `mov edx,0xb4; movsx edx,dx` (0x15ac6) with 0 rows and no self-copy; of some 45 other variables tried none does. It is the rule
  "a constant that stays in a register was assigned twice", and the same sharing had raised the frame from 207 to 232.
- **0x15784 is not solved the same way**: `x0 = (320 - w11) / 2` is right but for `sub edx,[w11]`, a read from memory just after the store. Address
  taken, volatile, array, struct, union, in-line helpers and shared variables do not give it (3 rows or more); a cut before the use does.
- **The searches before this one were blind in three ways** (CONFIRMED): the wrong base above; the weights of two split-off values trade places when the
  declaration order changes, so a frame predicted from another order's trace can be off by 10 pairs or more (compile the order found and
  count again, by instructions, as such a value has only a number for a name); and a variable in the wrong slot (0x1582e as `anim`) still
  counts as 0 rows and even raised the pair count.
- **menu MATCHES** (2026-12-24, 282; CONFIRMED: check.sh, link build, nmaddr 0, 129 jumps 0 elsewhere). What it took after the shared counter:
  1. The type of a register variable is a choice of its own: `len` and the saved page_draw in one *short* gave 241 of 253 pairs in plain C, no other single
     choice more than 236 (375 tried, 43 of them with 0 rows). The match has the chat line's x in that short as well.
  2. Every distinct grouping once: a variable of its own under another name is the same C, and the earlier chains spent most of their time on those.
  3. The reverse question with steps that exist in C: which weights, +2 (a self-copy outside the loop) or +40 (inside), complete the frame? c, state, anim (twice),
     show13 and tk +40, quit +2. A constant has one weight for all its sizes; a search that changes one size finds solutions that cannot be built.
  4. Each copy adds a value of its own to the list, so the solution was built in C, compiled and the declaration order searched again on the new list.
  Four wins with one grouping, one of them with 0 rows; 10 copies, 7 after shrinking, six of those together at the top of the main loop. How x++ or a constant is written
  does change the list but not the result (324 combinations). Scripts: .work/vfast/keep/menu/ (p1.py, p7.py, p9.py, p10.py, slotrev2.c).

## The register trace of kart_bump (MATCH 2026-12-24, last item; the rest is the history, CONFIRMED unless marked)

- **The sum at 0x22cdf is a tie.** The values of the line `ox = CR->f04 + ((CR->f00 >> 1) - 1)` all have savings 40168. The game's EBX
  needs the sum to be a value of its own (`ox = y + z` computes it straight into ox: EDX, the committed text) and handled after
  f04 and before the other operand. The spelling without a helper variable gives the game's code.
- **Two families, not joined.** Committed: the exact frame, 2 rows. The other: 0 rows, with only `sy` and `hit` in each other's slot at best
  (rough savings 121 and 120). 716 spellings and copy counts for the line inside the first family give no 0.
- **What changes the frame**: only a self-copy (+40 in the main loop, 1 or 2 before it), and it moves one temporary from the front of
  the list to the back. `v = v;`, `if (v) ;`, `v += 0;`, a read into an unused temporary: no weight, same list. So orders and
  weights found by simulating weights alone (53) did not hold in the compiler.
- **oy or ox in DI** is a tie as well (40088 both), decided by the declaration order; every order with the exact frame gave it to ox (12 rows
  and up). A self-copy of ox at the top of the main loop gives DI to oy in 59 of 59 orders. With it the frame orders reach 2 rows.
- **Four local ties are left there**: 0x22cd0 (the sum), 0x22d08, 0x22e7d, 0x230af (the table address in EBX or folded). Each is right in some
  text; 44,000 samples over some 850 frame orders gave 90 with 2 rows, none with 0; the ones looked at all miss the sum.
  Whether the four can be right together with this frame is OPEN. Scripts and states: .work/vfast/keep/kart_bump/ (b33.py, b34.py).
- **The search that closed ents_project does not close this one** (2026-12-24, k5.py): from six texts with 0 rows and only `sy`/`hit` swapped,
  4,435 sets of temporaries, groupings and copies, up to 24 orders each (74,600 texts): 3 sets showed both 0 rows and the exact frame, under different
  orders, with 17 to 30 rows where the frame was exact. Best text: 0 rows, 5 slot instructions wrong (was 6).
- **In that family the frame is the hard side** (one text measured): 392 single changes, 50 keep 0 rows, none gives the frame; combining the 50,
  some 97% of 3,483 texts keep 0 rows. For 384 sets with 0 rows (k9.py) slotsearch.py found no declaration order with the exact frame, 27 of 28
  pairs at best, in 1 to 2 seconds a set. LIKELY: a value is missing or one too many in this family, not only the order. Not tried: another shape of
  the big branches (the voice blocks, the two kart loops), which none of the spelling groups touch.
- **race_run's method, from the sum in the game's order** (2026-12-24, s12.py; some 800 generated changes, 300 of them neutral, climbed in sets with the
  declaration order; no MATCH). `ox = z + y` with both halves named (17 rows, 6 slot instructions at the start): about 49,800 texts, best 2 rows and
  9 slot instructions, or the exact frame with 8 rows (one order and two small changes). The trace there: the sum goes straight into y, EDX, so this
  spelling is a dead end (LIKELY). The sum as a value of its own (`int s = f04 + (...)`, or the plain expression): about 54,500 texts, best 2 rows
  and 10 slot instructions; the exact frame does occur, 57 times, with 18 rows or more. So neither side is ruled out for that spelling. Scripts: .work/vfast/keep/kart_bump/ (s*.py).
- The public scratch https://decomp.retrodecomps.nl/scratch/WFagB still shows the older text with 2 rows.
- **MATCH** (284; CONFIRMED: vfast 0 rows and 0 wrong slots, check.sh, link build 0 disagreements, nmaddr 0, 132 jumps 0 elsewhere).
  - What was missing was the sharing of the variables, not a value. `oy` is also the counter of the first loop and of the loop over the two
    karts; `k` (kind of the entity) is also the last frame of the face animation; the first frame and the main loop's counter are
    variables of their own. So the LIKELY note above ("a value is missing or one too many") was wrong.
  - Whether this is the author's sharing is not shown: not all sharings were tried, and one other (the last face frame in `oy`
    instead of `k`) also reached the exact frame with 2 rows.
  - The steps: 0 rows and 5 to 8 wrong slots -> weights and order from the simulation, compiled again: exact frame, 12 rows -> 2 rows, always the
    sum at 0x22cdf -> the sum put first in the score: exact frame, sum right, 14 -> 8 rows with the new sharing -> 0.
  - The picture index (0x23129) wants f34 through an int of its own: `{ int q = f34[m]; ... img[8 + q]; }`; the plainer spellings tried
    did not hold with this text.
  - Six self-copies are left (n, sx, four of sy), all in one spot. They emit nothing and are stand-ins; what the original had is not known.
  - Scripts and states: .work/vfast/keep/kart_bump/m/ (kb.py template, kc.py annealing over sharing, types, spellings, copies and order; kd.py
    chains from the simulation; ky.py shrinks).
