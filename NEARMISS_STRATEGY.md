# Near-Miss Fix Strategy for Wacky Wheels (221/285 MATCH)

## Current State (from `nearmiss.sh`)

| Diffs | Function | Addr | Status |
|------|----------|------|--------|
| 2 | music_jingle | 0x011884 | SKIP: inlined `music_start` zero-sink (coin-flip) |
| 2 | track_setup | 0x0124e8 | SKIP: load order, hoisted switch load |
| 2 | car_laps | 0x012b44 | SKIP: cmp operand order (coin-flip) |
| 2 | classes_menu | 0x019eac | SKIP: inline strcpy store placement |
| 2 | shot_hit | 0x0218a4 | SKIP: hoisted `movsx edx,cx` |
| 2 | shot_step | 0x025e6c | SKIP: load emission order (coin-flip) |
| 2 | duck_screen | 0x02b5e8 | SKIP: inlined `music_start` zero-sink |
| 2 | demo_play | 0x02e348 | SKIP: slot/store order (coin-flip) |
| 3 | fn_182d0 | 0x0182d0 | SKIP: dead copy folded (coin-flip) |
| 4 | net_recv | 0x02db00 | SKIP: crc accumulator home (coin-flip) |
| 4 | com_expect | 0x02e008 | SKIP: elapsed temp home (coin-flip) |
| 6 | view_at_curpos | 0x02f408 | SKIP: vec_kx spill vs view_y slot (coin-flip) |
| 7 | shots_move | 0x02602c | SKIP: p+1 copy (coin-flip) |
| 8 | fn_1c0f4 | 0x01c0f4 | **STACK SLOT PERMUTATION** (simulated: out of reach) |
| 8 | demo_mode | 0x01e2e4 | SKIP: frame gap, schedule |
| 8 | com_wait_byte | 0x02df70 | **IMPROVED: 8→4 diffs (115 vs 145)** |
| 8 | net_input | 0x02f4a8 | SKIP: bit-split scheduling |
| 9 | fn_1bf00 | 0x01bf00 | **PUSHED-REGISTER MIRROR** (coin-flip) |
| 10 | com_open | 0x0102f4 | Register homes only |
| 10 | kart_move | 0x0237e4 | Spill slot count (frame 4 vs 8) |
| 10 | in_sector | 0x024a08 | **SCHEDULER ROTATION** (load hoisting) |
| 11+ | (larger functions) | | Stack slots, frame gaps, emission order |

---

## Strategy by Category

### 1. Coin-Flip Register Allocation (2-4 diffs) — **Mostly Dead Ends**
These are allocator ties where 9.5b arbitrarily picks EAX/EDX or EDI/EBX. Documented in GOTCHAS as "Dead ends: SKIP at once".

**Fixes that DID work for this class:**
- `tieforce.py` — forces allocator's conflict order under wcc95emu (proved pcx_load's 5 rows = n/size order)
- Split declarations + temp variable (pcx_load: `new_var = datdir[datidx].size`)
- `volatile` alias on global (demo_play: `v88ccav` pinned store)
- Declaration order of loop variables (fade_in: `k = 0;` before `i = 0; do {...}`)

**Action:** Run `tieforce.py` on each 2-4 diff function. If it proves the flip is a tie, SKIP. If it finds a forceable order, apply the minimal spelling change.

```bash
# For each function:
tools/wcc95/tieforce.py ww .work/src/WW.OBJ FUNCTION 0xADDR --list   # list mode = sub-second
tools/wcc95/tieforce.py ww .work/src/WW.OBJ FUNCTION 0xADDR --force # force mode = prove cause
```

### 2. Stack-Slot Permutation (8+ diffs) — **Simulation Required**
The game's frame differs from ours in ways no declaration-level change reaches (enter_name, fn_1c0f4, kartsets_load simulated).

**Fixes that DID work:**
- Parameter-copy lever (ents_show: `int m = n; int a = animate;`)
- Block-scoped locals (kartsets_load: inner block reorders temps)
- `volatile int sl[N]` array for ONLY spilled locals (wtext, release_check)
- Frame-sized arrays (scores_screen `long sc[10]`, race_run `short placed[10]`)

**Action:** For each >6 diff function:
1. Run `tools/wc/stackmap.py .work/src/WW.OBJ ww NAME -v` — compare slot sets
2. Run `tools/wcc95/slottrace.py` on probe cut + `slotsim.py --want` — if no declaration order/savings change gives game's frame, SKIP
3. If sim succeeds, apply the lever (parameter copy, block scope, array sizing)

### 3. Scheduler Rotation / Load Hoisting (in_sector, track_setup, shot_hit) — **Statement-Level Only**
The game hoists loads above branches or keeps index/load pairs adjacent. 9.5b interleaves.

**Fixes that DID work:**
- Statement reordering (net_input: load order of 4 masks)
- Explicit temp for hoisted load (fn_16ca0: `i = v7ea58s;` before `v88c7a = v88c7c >> 1;`)
- `volatile` alias to pin load position (demo_play: `v88ccav`)

**Action:** For in_sector (10 diffs): try moving `dx = view_x - v88b20` and `dy = (view_y - v88b22) << 16` above the if/else as separate statements. Probe with `variants.py`.

### 4. Pushed-Register Mirror (fn_1bf00, car_laps) — **Unreachable**
Game keeps nplayers in SI, face value in ECX; ours mirror. 9.5b ties cmp destination to source LEFT operand.

**Fixes that DID work:** None at C level. GOTCHAS: "Which pseudo gets EAX is a coin flip".

**Action:** SKIP unless `tieforce.py --force` reveals a non-tie cause.

### 5. Frame Gap (com_expect, fn_1c0f4, scores_screen) — **Parameter Copy / Array Sizing**
Our frame is 4-12 bytes off. The game's parameter spills sit above locals; size sort can't do this.

**Fixes that DID work:**
- Parameter copy (ents_show: `int m = n; int a = animate;` → game's slots)
- Frame-sized array (scores_screen `long sc[10]`)
- `short` locals for 16-bit comparisons (msgbox `short iir`)

**Action:** For com_expect (4 diffs): try merging `c` and `r` into one local (levers note: "one local for com_getc result AND return code gives want EBX/t0 ESI"). For fn_1c0f4: already simulated out of reach → SKIP.

---

## Execution Plan

### Phase 1: Quick Wins (tieforce + probe verification) — 1-2 hours
```bash
# For each 2-4 diff function:
for f in music_jingle track_setup car_laps shot_hit shot_step demo_play; do
  tools/wcc95/tieforce.py ww .work/src/WW.OBJ $f 0xADDR --list
done
# If any shows non-tie order, apply spelling and verify in-place
```

### Phase 2: com_wait_byte Verification — 30 min
The permuter found 115 score (4 diffs vs 8). Verify in-place:
```bash
cd .work/perm/com_wait_byte.2
./compile.sh output-115-1/source.c -o /tmp/test.obj
tools/wc/fndiff.py ww /tmp/test.obj com_wait_byte 0x02df70
# If 4 diffs confirmed: merge the spelling into src/ww.c
```

### Phase 3: Stack-Slot Simulation — 2-4 hours
```bash
for f in fn_1c0f4 kartsets_load enter_name scores_screen showlines; do
  # Create probe cut after function
  tools/wcc95/slottrace.py PROBE.C > trace.log
  tools/wcc95/slotsim.py trace.log --want GAME_FRAME
done
# If any simulable: apply lever (param copy, block scope, array size)
```

### Phase 4: In-Place Permuter on Remaining Small Functions — Overnight
```bash
# Functions with 6-10 diffs that aren't dead ends:
# view_at_curpos (6), shots_move (7), net_input (8), com_expect (4), com_open (10), kart_move (10), in_sector (10)

# Run permuter with --alone for fast scouting (1-2 hrs each), then verify in-place
for f in view_at_curpos shots_move net_input com_expect; do
  tools/wc/wcperm.py setup src/ww.c $f 0xADDR 0xEND --alone
  tools/wc/wcperm.py run --hours 2 --jobs 2 src/ww.c:$f:0xADDR:0xEND --alone
done
```

### Phase 5: Large Functions (behaviour coverage) — Ongoing
Race_run now 1160/2028 covered (15 seeded configs). Continue expanding seeds per findings/game-loop.md.

---

## Tool Commands Reference

| Task | Command |
|------|---------|
| Regenerate near-miss ranking | `bash tools/wc/nearmiss.sh` |
| Tie-break analysis | `tools/wcc95/tieforce.py ww .work/src/WW.OBJ NAME 0xADDR --list` |
| Force allocator order | `tools/wcc95/tieforce.py ww .work/src/WW.OBJ NAME 0xADDR --force` |
| Stack trace (probe) | `tools/wcc95/slottrace.py PROBE.C` |
| Stack simulation | `tools/wcc95/slotsim.py trace.log --want FRAME` |
| Stack map (ours vs game) | `tools/wc/stackmap.py .work/src/WW.OBJ ww NAME -v` |
| Permuter setup | `tools/wc/wcperm.py setup src/ww.c NAME 0xADDR 0xEND [--alone]` |
| Permuter run | `tools/wc/wcperm.py run --hours H --jobs N [--alone] SRC:NAME:0xADDR:0xEND` |
| In-place compile test | `.work/perm/NAME/compile.sh CAND.c -o /tmp/test.obj` |
| fndiff verify | `tools/wc/fndiff.py ww /tmp/test.obj NAME 0xADDR` |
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

## Current Permuter Runs (as of last check)

| Function | Base | Best | Iterations | Status |
|----------|------|------|------------|--------|
| com_wait_byte | 145 | **115** | 15 | **Improved** (4 diffs) |
| com_expect | 20115 | 20105 | 15 | Tied base |
| fn_1c0f4 | 265 | 265 | 15 | Tied base |
| kart_move | 22190 | 22190 | 16 | Tied base |
| fn_1bf00 | 240 | 240 | 14 | Tied base, permuter errors |
| com_open | 580 | 1100 | 18 | Worse |

Let permuters run overnight on `-j 1`. Check logs with `for f in .work/perm/*_run4.log; do echo "=== $f ==="; tail -3 "$f"; done`

---

## Files to Update on Success

- `src/ww.c` — the spelling change
- `src/nearmiss.txt` — change status to `MATCH`
- `analysis/ww_names.txt` — if new symbol discovered
- `findings/<subsystem>.md` — evidence
- Run `src/check.sh` and `tools/progress.py` to verify