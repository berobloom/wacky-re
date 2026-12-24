# STATUS

Short: where the project stands, and what is next. History is in git; no diary.

## State

- Executables: WW.EXE 1.1, bound DOS/4GW LE, Watcom C/C++32 **9.5b**, `-s -3r -oailrt` (`-oneatx`
  used); one C module, an asm block, libraries (findings/executables.md).
- **282 of 285 functions byte-identical** (2026-12-23/24 +59, findings/compiler.md "Levers of 2026-12-23"; iter 114-118 +4 pcx_load, drawsprite_clip, voices_reset, screenshot via wcperm.py) (`src/matched.baseline`, `src/check.sh`; iter 107 +2 self_project, fn_16d68 (astperm.py); 2026-11-27 +2 ents_show, fn_1be3c; iter 100 +1 line_draw;
  iter 97 +1 fade_in; iter 94 +1 shots_clear; iter 93s +3; iter 90 +2 with no C change (`difffn.py`/`fncov.py` behaviour work);
  iter 74 started counting `tools/link/extra.c`; objmatch compares rel32 branches between our own
  functions by target, `tools/wc/test_objmatch.py`). Iter 66 checked what a MATCH masks: all 4556
  linker-filled operands point where the game's do (`tools/wc/fixsites.py`, 0 disagreements). C
  covers all of 0x10260-0x36a4d (no gaps left, iter 56c); 0x36a4e on is the hand-written asm module.
- **Assembler module 0x36A4E-0x409EE rebuilt (iter 90)**: `src/wwasm.asm` (nasm, bootstrapped by
  `tools/asm/genasm.py`) assembles to the game's 40,865 bytes exactly; `tools/asm/asmcheck.py` (in
  `src/check.sh`; mutations in `test_asmcheck.py`) checks the bytes with -DBIN and the 1567 fixup sites
  of the OMF build. `tools/link/build.sh` links it instead of the game's bytes (`DELINK_ASM=0` = old
  way); RACETEST OK. Every routine named (iter 91, findings/video.md); branch targets `L_xxxxx`.
- **Second count, rewrites (2026-12-11/12): 7 near misses gated** by recorded, condition-checked
  rewrites of our compiled code (`src/rewrites.txt`, `tools/wc/rewrite.py check`, last line of
  `src/check.sh`; not MATCHes, ww.c unchanged; MATCHING.md, NEARMISS_STRATEGY.md). Watcom 9.5b has
  no hidden state across declarations (findings/compiler.md), so isle's donor compiles do not apply.
- **Next (2026-12-13, PAUSED 17:14):** allocation-order sweep (`tools/wcc95/tiesweep.py --all
  --jobs 6`, findings/compiler.md "tiesweep") SIGSTOPped to free the CPU with its in-flight functions
  intact; `.work/tiesweep/RESUME.md` has the `kill -CONT` line and the state. 9 of the 39 open lines
  landed: draw_status is the one ORDER TIE (17 -> 4, `4:37`), fn_1c0f4/credits_screen/showlines/
  enter_name/time_str are not order ties, fn_16f24 and players_ahead have probes that do not match
  in place (ALONE 25-2 vs in-place 26), fn_19db8 contradicts the 2026-12-12 run (QUESTIONS 32).
  A compile is 3-13 s (one wcc95emu start per spec), so it is an overnight batch. Then: a targeted
  C search for draw_status's conflict-4 tie (wcperm in place 1.2 h gave only a rejected no-op lever
  at 12 rows) and a C search on whatever else reaches 0.
- Near misses: `src/nearmiss.txt` is the work list (ranked by `tools/wc/nearmiss.sh`; status
  column MATCH / SKIP: cause / LAYOUT / empty = open). Each function's causes and tried spellings
  are in its `differs:` note in `src/ww.c`.
- **Stack-slot permutations have a model (iter 106)**: 9.5b's slot allocator traced inside WCC386 and
  simulated (findings/compiler.md "Stack slots", `tools/wcc95/slottrace.py` + `slotsim.py`). Before
  spelling a slot near miss, simulate it. enter_name and kartsets_load were
  out of reach of declaration-level changes and matched once the C made other compiler temporaries (2026-12-23).
- What works and what does not: GOTCHAS.md "This project's traps" - *Reading a near-miss diff*,
  *Levers that produced MATCHes*, *Dead ends*. Do not copy levers into this file.
- Findings, evidence at the links: serial (findings/serial.md) rings 0x84b00/0x80afa, wrap 0x4000;
  classes (findings/classes.md) `v88bb2` is 1 AMATEUR..5 KID MODE **signed**; car select
  (findings/car_select.md) `ents[8]` 0x73998 is the box; scores (findings/scores.md) `tbl77758`;
  disc files (findings/formats.md) WACKY.DAT = 577 records of 22 bytes, offsets from 2, 42 sets of
  per-track files.

- **Port (port/, iter 105)**: `port/build.sh` builds `.work/port/wacky` (32-bit, SDL2) from src/ww.c
  unchanged (port/tools/prep.py), src/wwasm.asm translated by port/tools/asm2c.py, and a runtime that
  maps WW.EXE's data object at 0x60000 and emulates the VGA, timer tasks, keyboard and DOS services
  (port/README.md). Check: `port/check.sh` -> `PORTCHECK OK` (title screen pixel-identical to the
  original's; iter 106: racetest's key path reaches ENGINES and the track overview as the original does,
  QUEUE Q2); mutations: `plane[x & 3]` -> `plane[(x + 1) & 3]` in vga.c's render, and `io_cost` returning
  at once, each make it FAIL. Music runs through the game's own FM song player into Nuked OPL3, and the
  sound effects through FX_MAN + MULTIVOC (`port/check.sh` step 3; see Next). Timing model: port/README.md "Timing".

## Next

History of the items below is in git (`git log --grep 'iter 10[4-6]'`) and in the findings files.

1. Sound library (src/ass, ASS at Wacky Wheels' revision, built with the **Watcom 10.0 release**,
   iter 105): `tools/ass/asscheck.py` 283 of 285 functions, 19 modules whole. Left: MIDI_PlaySong
   (39 rows) and FMCHIP's FM_SetChannelTimbre (22 rows, DL/EDX vs AL/EAX), both register allocation.
   The game's own C is 9.5b beyond doubt (iter 105 built it with every Watcom here).
2. C near misses: the offline list is closed (iter 104: the 15 register-home functions are each
   `MATCH` or `VB:`; the eight 2-row lines are the emission-order class, GOTCHAS). Untested leads from
   other Watcom projects: QUESTIONS "Leads from other Watcom matching projects" - the tie-order lead
   is now tested (iter 111): `tools/wcc95/tieforce.py` forces the allocator's conflict order inside
   the real compiler under wcc95emu, and pcx_load's 5 rows are byte-for-byte the n/size allocation
   order (findings/compiler.md "tieforce"). The hand search that followed was negative (23 more
   spellings, the whole-file list, the `char **p6a978s` lever that breaks the addressing), but
   iter 114 ported redcat's wcperm.py driver onto wcc95emu (item 6) and it found the winning
   spelling in 108 s: split declarations + a `new_var` temp for `datdir[datidx].size` — pcx_load
   is MATCH, 218/285. The coin-flip class is a permuter search, not a dead end. The tooling
   outlives the row: tieforce's list mode is the sub-second vtrace
   replacement, and its force mode proves cause for any coin-flip line. Both named successors are
   now closed: net_recv's crc home (iter 108/109 - the 0-row lever is a late-folded branch on a
   local's address, forbidden as a source by MATCHING.md 7b), and drawsprite_clip's EAX/EBX
   pairing (iter 112 - a savings-ordered tie; iter 115 wcperm.py bypassed it by changing the IR:
   `last`/`k` declared but never stored, `new_var` temp — MATCH, findings/compiler.md "tieforce on
   drawsprite_clip"). What is left for the class is the full permuter of item 6.
3. `src/wwasm.asm`: every routine and branch target named (iters 91, 104, 105), except the
   compare-chain arms of `rect_overlap` 0x36d69 and `surface_at_7c` 0x37a6c (`.L<address>` on purpose).
4. Behaviour coverage (`tools/wc/difffn.py`, iter 105): trial_book 1006/1034 starts, kart_bump
   603/606, demo_mode 189/221 (second-race path out of reach), all SAME; of the 72 non-matching
   functions 68 are SAME with the default env (`BUCKET=1` buckets a DIFF; findings/game-loop.md).
   Open: `race_run` (784 of 2028). Closed iter 110: `net_input` - 132 of 132 instruction starts
   over eight seeded runs (the rx ring is seedable: two 'D' packets with CRC 0,0 - `crctbl` is
   zero in a fresh image - take `net_key` to its `return 0`; findings/game-loop.md). The sweep
   found a harness artifact on the way: a function-local `static` gets private storage in the
   hybrid and `diff_bytes` IndexError'd on it (`crcupdate`'s `comb_val`; GOTCHAS, difffn fixed).
   `race_run` 784 -> **1160 of 2028** (iter 110): `nlaps = -1`
   (`0x88b9c=0xffff:w`) fires the finish block without a lap and the time-trial config returns
   through `trial_book`; the 15-config recipe and command are in findings/game-loop.md.
5. Port (iter 106; QUEUE Q1, Q2 ready for review): title, menus, race (600 frames, step 4) and race
   with player input (800 frames, step 5) equal the original's; music (Nuked OPL3, corr 0.945) and
   effects (FX_MAN + MULTIVOC, 0.956); rand equals WW.EXE's under Unicorn; every menu, cup, time trial,
   two-player modes, duck shoot and kid mode driven without a crash (findings/game-loop.md "Reads
   through NULL"). Not driven: Comm-Bat. Next candidate: a QUEUE item from the human.
6. **wcc95emu** (`tools/wcc95/wcc95emu.py`): the 9.5b compiler now runs under unicorn, no DOSBox/Wine.
   `MJ.C` (54 lines) and `KL.C` (13,003 lines) both compile to **byte-identical** OBJs (`cmp`);
   EN.C/T.C compile clean (findings/compiler.md "wcc95emu"). `tools/wc/wcc.sh` grows a `WCC_EMU=1`
   backend, so the whole compile pipeline (`src/check.sh`, astperm, permlib, slotroles, vbatch,
   build.sh) runs on the emulator: `WCC_EMU=1 src/check.sh` reproduces the established 221/285 MATCH,
   64 differ, asm byte-identical, ASS 283/285, compiling all of ww.c in ~2 min with no DOSBox/X.
   `tieforce.py` landed iter 111 (force the allocator's order; findings/compiler.md "tieforce").
   Iter 114 landed the rest: `tools/wc/wcperm.py` (redcat's wcperm: upstream decomp-permuter driver
over wcc95emu, in-place by default at ~2.5 min/try or --alone at ~0.7 s) found pcx_load's MATCH
in 108 s alone, verified in place; and `tools/wcc95/wcc95slots.py` (redcat's wccslots under
wcc95emu, slottrace's log format, slotsim-verified) replaces the DOSBox slottrace. Results (iters 114-119, 217 -> 221/285): pcx_load, drawsprite_clip, voices_reset and
screenshot MATCH via wcperm (mechanisms in findings/compiler.md "wcperm"); fn_182d0 (2864
iterations) and shots_move negative; view_at_curpos (comma lever) and in_sector (empty test)
0-row/better only via rejected no-op levers - leads recorded on their nearmiss lines.
com_expect, com_wait_byte and net_recv cannot use --alone (their callees inline in ww.c:
alone bases 22/23/43 vs in-place 4/8/4) - they are astperm/permlib's batched in-place search.
Next candidates: fn_1bf00 (9); com_open (10) and fn_1c0f4 (8) are off it - tiesweep
shows neither is an allocation-order tie.

## BLOCKED

- The dead-end classes in GOTCHAS ("Dead ends: SKIP at once"): stack-slot permutation (except where
  the spilled locals are the whole frame - see the `volatile` array lever), the
  EAX/pushed-register coin flip, straight-line scheduling, folded
  address constants. QUESTIONS.md 1, 2, 3, 9, 10.

## Left off 2026-12-24 (near misses; search scripts in `.work/vfast/keep/`, not committed)

- 5 near misses left, rows in `src/nearmiss.txt`. Closest: kart_bump 2 (one sum in
  EDX for EBX, a tie; ents_project's and race_run's searches tried, no match; scratch https://decomp.retrodecomps.nl/scratch/WFagB; findings/compiler.md "The register trace of kart_bump"). fn_1832c, main_menu, race_results (106 -> 0), ents_project and race_run matched. Next:
  menu is a MATCH since 2026-12-24 (findings/compiler.md "menu"), cars_menu (5; a MATCH with an empty in-line function that changes EBX and ECX, left out for now by the human, QUESTIONS.md), kart_frame is a MATCH since 2026-12-24 (findings/compiler.md "Levers"), the way race_results was closed (findings/compiler.md "A shared variable").
- trial_book 85 (2026-12-24): every instruction and the four arrays right, only the scalar slots out of order
  (findings/compiler.md "trial_book: only the frame"). Not found: a declaration order that gives the game's frame.
- `tools/link/build.sh` works again: `symmap.py` no longer lets a near miss contradict a known address. `difffn.py` on the
  new image: every function rewritten today SAME (com_expect, com_wait_byte, volume_menu, race_run only up to its caps).
- ents_project: MATCH, by searching the set of temporaries with shuffled declaration orders (findings/compiler.md "ents_project's last 2 rows"). A frame with only slot numbers wrong: `tools/wcc95/slotsearch.py`
  (findings/compiler.md "Order of two equal-size locals"), as volume_menu was closed.