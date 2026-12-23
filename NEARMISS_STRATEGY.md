# Near-Miss Fix Strategy for Wacky Wheels (221/285 MATCH)

> **"DEAD END" below is not proven (2026-12-23).** car_laps, fn_182d0, view_at_curpos, shots_move and com_open
> carried it (or "register homes only") and match now; time_str went 27 -> 2. Those verdicts came from trying one
> spelling at a time. What closed them is in findings/compiler.md "Levers of 2026-12-23". Read "DEAD END" as
> "single spellings tried", not as a reason to skip the function.

## Current State (from `nearmiss.sh`)

| Diffs | Function | Addr | Status |
|------|----------|------|--------|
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

### ❌ Confirmed Dead Ends (per GOTCHAS + tieforce + permuter)
| Function | Diffs | Class | Evidence |
|----------|-------|-------|----------|

---

## Strategy: Focus on Verification, Not New Fixes

Given that:
1. **Only 1 of 64 near-misses had a real, verifiable improvement** (com_wait_byte)
2. **tieforce.py confirmed coin-flip dead ends** for all 2-4 diff functions
3. **Permuter overnight runs tied base** for all remaining functions
4. **Stack simulation (slotsim.py)** says fn_1c0f4/enter_name/kartsets_load are out of reach
5. **GOTCHAS documents these exact classes as dead ends**

**Superseded (2026-12-23):** this advice is wrong. fn_1c0f4 and kartsets_load (point 4) match now, and so do 48 functions in
all since it was written off here. "Out of reach" held for declaration orders and weights only; the C needed a temporary
more or less. Current method: findings/compiler.md "Stack slots" and `tools/wcc95/slotsearch.py`.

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