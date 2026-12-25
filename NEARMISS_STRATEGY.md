# Closing a near miss: what worked for Wacky Wheels (285 of 285)

A near miss is a function that does the same as the game's but compiles to other bytes. There are none left: the game's C
is 285 of 285 (2026-12-24) and the sound library 285 of 285 (2026-12-25). This file is the method, for the next project
or for a function that stops matching. The evidence per function is in `findings/compiler.md` and
`findings/executables.md`; the single levers are in `GOTCHAS.md` and `../DREA/harness/TRAPS.md`.

> **Do not believe "dead end".** An earlier version of this file listed confirmed dead ends and said to stop the
> permuter runs at 221 of 285. Every function on that list matches now. "Dead end" had meant "single spellings
> tried", or "out of reach for declaration orders", with the C still wrong.

## Order of work

1. **Is it the same program?** `tools/wc/nmrefs.py` (wrong field, swapped string), `tools/wc/nmaddr.py`, `tools/wc/jumpland.py`
   (a jump that lands elsewhere), `tools/wc/difffn.py` (behaviour). Fix these before any register.
2. **Read the diff** (`tools/wc/fndiff.py`) and sort it:

   | What differs | Look for | Tool |
   |---|---|---|
   | another register, same instructions | which values share a variable; where a value is first stored; its number of uses | `vfast.py --oracle`, `vevo.py`, `wcc95/regtrace.py` |
   | only `[esp+N]` | declaration order, a temporary more or less | `wcc95/slotsearch.py`, `frevo.py`, `wc/stackmap.py` |
   | one instruction in another place | an empty `if (v) ;` that ends the block, the order of the statements | `vfast.py --sched`, grind `cut` |
   | a value stored and reloaded at once | a spill the compiler made itself, or a `volatile` (see below) | `ass/stmtsearch.py`, grind `plain` |
   | a tie inside inlined code | the helper, not the caller | `ass/stmtsearch.py --helper` |

3. **Search**, a minute at a time, from two starts: the best near miss **and** the plainest text that does the same.
4. **Check** with `src/check.sh` or `tools/ass/asscheck.py`. 0 rows in a search is not a match: addresses and stack slots count too.
5. **Undo each change once** and see that the function differs again. What is not needed goes out.
6. Write the lever down (findings, `GOTCHAS.md`, `../DREA`), and make it a grind edit if a program can do it.

## What closed the last ones

| Function | Rows | What it was |
|---|---|---|
| kart_bump | - | two values shared a variable in the game and not in ours; frame and registers came right together |
| trial_book | - | two shared loop counters; exact frame first, then the registers |
| cars_menu | 5 | `blink = 0` stands in front of calls, not behind them, and the loop's `i` is also the player number |
| MIDI_PlaySong | 39 | nothing in the function: the inlined `_MIDI_ReadNumber` copies its parameter first |
| FM_SetChannelTimbre | 22 | our two `volatile` locals were the mistake; the source is a plain expression with one load earlier |

What they have in common:

- **The cause is often not where the rows are.** A register is busy because of a call far above, or a helper that matches on its own.
- **An exact frame proves little.** The `volatile` text had the game's frame to the byte and could never match: a store to a
  `volatile` stops the scheduler, and the game had moved instructions across it.
- **Fewer variables, more often than more.** Merge two that do not live together before adding a temporary.
- **Count wrong instructions and wrong places apart.** With one row count for both, a search prefers a shorter wrong
  instruction to the right ones in another order.

## The searches

| Search | For | Needs |
|---|---|---|
| `tools/wc/vfast.py NAME VARIANTS.py --search S` | places you name yourself, with their alternatives | src/game, 9.5b |
| `tools/wc/vevo.py`, `frevo.py` | how uses are grouped into variables; frame and registers together | a small model file |
| `tools/ass/stmtsearch.py MODULE FUNC` | moves, renames, splits and folds whole statements; drops what behaves differently | src/ass, 10.0 under Wine |
| `grind run\|submit src/game:FUNC` | 48 kinds of edit that closed near misses, then decomp-permuter | 9.5b or 10.5; not the sound library's 10.0 |

`grind submit` queues it on the grind machine, `grind status` and `grind pull` bring it back. `--alone` is faster but can start from
another number of rows (cars_menu: 388 alone, 25 in place), so compare the first line with `fndiff.py` before trusting it.

The scratch scripts of the last matches are in `tools/wc/archive/near-miss-scripts.tar.xz` (see the README there). They are a
record, not tools: many hold one function's text and paths under `.work`.

## Tried and closed

- **Hidden compiler state** (isle's lever): 9.5b has none. 43 declaration variants gave identical bytes (`tools/wcc95/entropy.py`).
- **Recorded rewrites** (`tools/wc/rewrite.py`, `src/rewrites.txt`): object code changed under proof, counted apart from
  matches. Sixteen near misses were gated that way; all of them match from C now, so none is in use.
