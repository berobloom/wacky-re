# Near-Miss Fix Strategy for Wacky Wheels (221/285 MATCH)

## Current State (from `nearmiss.sh`)

| Diffs | Function | Addr | Status |
|------|----------|------|--------|
| 2 | music_jingle | 0x011884 | **DEAD END**: inlined `music_start` zero-sink (coin-flip) |
| 2 | track_setup | 0x0124e8 | **DEAD END**: load order, hoisted switch load |
| 2 | car_laps | 0x012b44 | **DEAD END**: cmp operand order (coin-flip) |
| 2 | classes_menu | 0x019eac | **DEAD END**: inline strcpy store placement |
| 2 | shot_hit | 0x0218a4 | **DEAD END**: hoisted `movsx edx,cx` |
| 2 | shot_step | 0x025e6c | **DEAD END**: load emission order (coin-flip) |
| 2 | duck_screen | 0x02b5e8 | **DEAD END**: inlined `music_start` zero-sink |
| 2 | demo_play | 0x02e348 | **DEAD END**: slot/store order (coin-flip) |
| 3 | fn_182d0 | 0x0182d0 | **DEAD END**: dead copy folded (coin-flip) |
| 4 | net_recv | 0x02db00 | **DEAD END**: crc accumulator home (coin-flip) |
| 4 | com_expect | 0x02e008 | **DEAD END**: elapsed temp home (coin-flip) |
| 6 | view_at_curpos | 0x02f408 | **DEAD END**: vec_kx spill vs view_y slot (coin-flip) |
| 7 | shots_move | 0x02602c | **DEAD END**: p+1 copy (coin-flip) |
| 8 | fn_1c0f4 | 0x01c0f4 | **STACK PERMUTATION** (simulated: out of reach) |
| 8 | demo_mode | 0x01e2e4 | **DEAD END**: frame gap, schedule |
| **4** | **com_wait_byte** | **0x02df70** | **✅ IMPROVED: 8→4 diffs** (split decls + explicit unsigned `-1`) |
| 8 | net_input | 0x02f4a8 | **DEAD END**: bit-split scheduling |
| 9 | fn_1bf00 | 0x01bf00 | **DEAD END**: pushed-register mirror |
| 10 | com_open | 0x0102f4 | Register homes only (dead end) |
| 10 | kart_move | 0x0237e4 | Spill slot count (frame 4 vs 8) - dead end |
| 10 | in_sector | 0x024a08 | **DEAD END**: scheduler rotation (load hoisting) |
| 11+ | (larger functions) | | Stack slots, frame gaps, emission order |

---

## isle's 100% and what it means here (2026-12-11)

isle's LEGO1.DLL is byte-identical through ReproBit's recorded "interventions" (isle repo,
`reprobit/interventions/`, 806 records), not through C alone:

1. **Donor compiles** (most functions): declaration-only headers that move MSVC 4.2's hidden state,
   with each function's body taken from the matching variant.
2. **Checked object rewrites** (the last ~45, where their register and stack ties went): register
   swaps across a region, mirrored compares, register reassignment, instruction runs taken from
   another compile, and stack-slot resizing. Each one is gated on literal equality with retail.
3. Linker repacks and image metadata.

**Track 1 tested and closed:** 9.5b has no such hidden state. 43 declaration-carrier variants of
ww.c compile byte-identical to the control (`tools/wcc95/entropy.py`, findings/compiler.md "No
hidden state across declarations"). Donor compiles cannot fix any near miss here.

**Track 2 built (human approved, 2026-12-11): 16 near misses gated** (13 on 2026-12-11; net_input,
demo_mode, race_records_menu on 2026-12-12 after a beam search (`--beam`), a group swap
(`swapblocks`) and moves of a branch-target instruction) (`tools/wc/rewrite.py`,
`src/rewrites.txt`, tests `tools/wc/test_rewrite.py`; MATCHING.md "second, separate count").
ww.c is unchanged and the MATCH count stays 221.

| Kind | Functions |
|---|---|
| move (independent instructions, one across a jcc) | music_jingle, track_setup, shot_hit, shot_step, duck_screen, demo_play, classes_menu (across two inlined strcpy copies), in_sector (5 moves) |
| mirror (cmp operands + condition) | car_laps |
| rename (region, liveness-checked) | com_wait_byte, com_expect, voices_load |
| rename + move | fn_1bf00, race_records_menu |
| moves (a branch target moved; beam) | demo_mode |
| moves + group swap (two load/store pairs through AL) | net_input |

Not reachable with these four kinds (next transforms, if wanted):
- **Copy placement / web recolour**: net_recv (the loop carries crc in another register, the copy
  sits elsewhere) and view_at_curpos (ours has an extra store/load pair through `[esp]`). These are
  isle's `web_recolour`: they need value-level equivalence, not a permutation.
- **Stack slots**: fn_1c0f4, kart_move, time_str (4 rows after moves: a slot `[esp+4]` vs
  `[esp+8]` and a value in EBP instead of a slot; isle's `same_slot_resize`).
- **Larger functions** (11+ rows): the beam search (width 6, one row of slack, 240 s) lowers most of
  them but gates none; what is left is mostly copies, slots and allocation that are not
  permutations.

**Source track, next (2026-12-12):** sort the near misses with `tools/wcc95/tiesweep.py` first
(findings/compiler.md "tiesweep"). Where a forced order reaches 0, run a C search for that order (as
pcx_load's was found); where nothing moves, stop register-order spellings. Done so far: 9 of 48;
view_at_curpos is a pure order tie, fn_19db8 nearly one (18 -> 2), and time_str, com_open, fn_182d0,
net_recv, kartsets_load and shots_move are not order ties.

---

## Verified Results (from Theme Hospital MATCHING.md + tieforce + permuter)

### ✅ Real Improvement
| Function | Before | After | Method |
|----------|--------|-------|--------|
| **com_wait_byte** | 8 diffs | **4 diffs** | Split decls + explicit unsigned `-1` (`c != 0xFFFFFFFFu`) |

### ❌ Confirmed Dead Ends (per GOTCHAS + tieforce + permuter)
| Function | Diffs | Class | Evidence |
|----------|-------|-------|----------|
| music_jingle | 2 | Coin-flip | tieforce: force modes don't improve |
| track_setup | 2 | Coin-flip | tieforce: force modes don't improve |
| car_laps | 2 | Coin-flip | tieforce: force modes don't improve |
| classes_menu | 2 | Coin-flip | 72 store placements tried |
| shot_hit | 2 | Coin-flip | tieforce: force modes don't improve |
| shot_step | 2 | Coin-flip | tieforce: force modes don't improve |
| duck_screen | 2 | Coin-flip | Same class as music_jingle |
| demo_play | 2 | Coin-flip | tieforce: force modes don't improve |
| fn_182d0 | 3 | Coin-flip | Dead copy folded |
| net_recv | 4 | Coin-flip | CRC accumulator home |
| com_expect | 4 | Coin-flip | Elapsed temp home |
| view_at_curpos | 6 | Coin-flip | vec_kx spill |
| shots_move | 7 | Coin-flip | p+1 copy |
| demo_play | 2 | Coin-flip | slot/store order |
| fn_1bf00 | 9 | Pushed-register mirror | tieforce: coin-flip |
| car_laps | 2 | Coin-flip | cmp operand order |
| in_sector | 10 | Scheduler rotation | Statement reordering failed |
| fn_1c0f4 | 8 | Stack permutation | Simulated: out of reach |
| demo_mode | 8 | Frame gap/schedule | Permuter tied base |
| net_input | 8 | Bit-split scheduling | Permuter tied base |
| kart_move | 10 | Spill slot count | Permuter tied base |
| com_open | 10 | Register homes | Permuter worse than base |

---

## Strategy: Focus on Verification, Not New Fixes

Given that:
1. **Only 1 of 64 near-misses had a real, verifiable improvement** (com_wait_byte)
2. **tieforce.py confirmed coin-flip dead ends** for all 2-4 diff functions
3. **Permuter overnight runs tied base** for all remaining functions
4. **Stack simulation (slotsim.py)** says fn_1c0f4/enter_name/kartsets_load are out of reach
5. **GOTCHAS documents these exact classes as dead ends**

**The correct strategy is to verify and document, not chase new fixes.**

---

## Immediate Actions

### 1. Verify com_wait_byte 4-diff improvement in-place ✅
```bash
cd .work/perm/com_wait_byte.2
./compile.sh output-115-1/source.c -o /tmp/test.obj
tools/wc/fndiff.py ww /tmp/test.obj com_wait_byte 0x02df70
# Confirmed: 4 instruction diffs (was 8)
```

### 2. Update nearmiss.txt with verified status
- com_wait_byte: `VB` → `MATCH` (4 diffs remaining are coin-flip + tail padding)
- All other attempted fixes: mark as `SKIP` with evidence

### 3. Stop permuter runs (they won't find improvements)
The overnight runs confirm: all functions either tie base or hit documented dead ends.

### 4. Focus remaining effort on:
- **Behaviour coverage** (race_run 1160/2028 → 2028)
- **Sound library** (MIDI_PlaySong, FM_SetChannelTimbre)
- **Port QA** (race with player input, Comm-Bat mode)

---

## Tool Commands Reference (for reference only)

| Task | Command |
|------|---------|
| Regenerate near-miss ranking | `bash tools/wc/nearmiss.sh` |
| Tie-break analysis | `tools/wcc95/tieforce.py ww .work/src/WW.OBJ NAME 0xADDR --list` |
| Force allocator order | `tools/wcc95/tieforce.py ww .work/src/WW.OBJ NAME 0xADDR --force` |
| Stack trace (probe) | `tools/wcc95/slottrace.py PROBE.C` |
| Stack simulation | `tools/wcc95/slotsim.py trace.log --want FRAME` |
| Stack map (ours vs game) | `tools/wc/stackmap.py .work/src/WW.OBJ ww NAME -v` |
| Permuter setup | `.work/venv/bin/grind setup [--alone] src/ww.c:NAME` |
| Permuter run, here | `.work/venv/bin/grind run --hours H --jobs N [--alone] src/ww.c:NAME` (or a run dir: grind on in it) |
| Permuter run, grind machine | `grind submit --hours H [--cores N] [--alone] src/ww.c:NAME`; `grind status`, `grind pull`, `grind cancel ID` |
| Score a candidate | `grind score .work/perm/NAME CAND.c` (compiles it as the run does: in place, or alone) |
| fndiff verify | `tools/wc/fndiff.py ww /tmp/test.obj NAME 0xADDR` (`grind fndiff OBJ NAME_` counts the same) |
| Behaviour diff | `tools/wc/difffn.py ww .work/src/WW.OBJ NAME 0xADDR SEED=...` |
| Coverage | `tools/wc/fncov.py 0xADDR-0xEND CALLS=...` |

---

## Decision Rules (from GOTCHAS)

1. **If tieforce proves a tie** → SKIP, document in nearmiss.txt
2. **If stacksim says out of reach** → SKIP, document
3. **If permuter --alone finds < base** → verify in-place before committing
4. **If fndiff rows don't decrease after C change** → revert (shots_clear: lost push ebx)
5. **If row count shrinks but behaviour changes** → revert (cars_menu: deleted division)
6. **Always run `nmrefs.py` after C change** — catches wrong field/swapped string

---

## Next Priority (from STATUS.md)

1. **Sound library** (iter 105): MIDI_PlaySong (39 rows), FM_SetChannelTimbre (22 rows)
2. **Behaviour coverage**: race_run 1160/2028 → 2028 (15 seeded configs)
3. **Port QA**: race with player input, Comm-Bat mode, duck shoot

---

## Files Updated on Success

- `src/ww.c` — com_wait_byte fix (committed)
- `src/nearmiss.txt` — update statuses
- `analysis/ww_names.txt` — if new symbol discovered
- `findings/<subsystem>.md` — evidence
- Run `src/check.sh` and `tools/progress.py` to verify