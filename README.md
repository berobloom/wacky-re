# Wacky Wheels: reverse engineering and decompilation

<img src="docs/media/cover.jpg" align="right" width="200" alt="The CD manual's front cover: an elephant in kart 8, a panda in kart 1 and a lion in kart 2 cross the finish line under the Wacky Wheels title while a boy waves the chequered flag">

A study of the DOS kart racer **Wacky Wheels** (Beavis Soft, published by
Apogee Software; version 1.1, registered), and a rebuild of its program in C
that compiles back to the same machine code.

The research half is notes on how the original works, worked out from
`WW.EXE` (Watcom C 9.5b, DOS/4GW) and its data, and from experiments with it
running under DOSBox-X. Each finding records the code addresses it rests on
and how sure it is.

The decompilation is `src/game`. The game's own C was one source file; ours is split by subject, and joined again
(`tools/ww.py`) before Watcom compiles it.
Built with the compiler and options the game was built with, each function is
compared byte for byte with the original at the same address. A function
counts as done only when the bytes are the same.

<p>
  <img src="docs/media/menu.jpg" width="32%" alt="The main menu: Single Player Racing, Two Player Race, Two Player Shoot Out, Wacky Duck Shoot, Comm-Bat Play, Game Options, Wacky Wheels Info, Ordering Info and Leave Game">
  <img src="docs/media/carselect.jpg" width="32%" alt="Choose Vehicle: eight animals in their karts, Tigi the tiger selected with the line Vroom! Growl!">
  <img src="docs/media/race.jpg" width="32%" alt="Just after the start of a race: the place counter shows 8, the karts bunch up on the straight under a city skyline, the track map at the left">
</p>

All of these are the original `WW.EXE`, captured in DOSBox-X.

**The game itself is not included.** You need your own copy. Nothing here
changes or redistributes the original files.

## Multiplayer

The [port](port/README.md) for Linux and Windows plays over the local network, also with the two systems together:

- **Race for 2 to 8** is new, not in the 1994 game: a lobby where everybody picks an animal, any of the 15 tracks, and
  computer drivers in the empty places if you want them.
- **Comm-Bat for two** is the game's own two-player link, over the network and no longer a modem or a cable.

Choose COMM-BAT PLAY in the menu; [On the network](port/README.md#on-the-network) says how it goes from there. Both are
new and so far tested only with several copies on one computer, so reports from real networks are welcome.

## Progress

<a href="https://berobloom.github.io/wacky-re/WWPROGRESS.HTML"><img src="docs/WWPROGRESS.SVG" width="45%" alt="WW.EXE: the share of the game's C functions that compile to the original's bytes"></a>
<a href="https://berobloom.github.io/wacky-re/WWSOUND.HTML"><img src="docs/WWSOUND.SVG" width="45%" alt="Sound library: the share of its functions that compile to the original's bytes"></a>

**All 285 of the game's C functions compile to the original's exact bytes.**
The game's assembler module (`src/wwasm.asm`) reassembles
to the original's bytes exactly; the libraries are outside that count. The sound library
(`src/ass`) is counted on its own: all 285 of its functions match too.

[`docs/WWPROGRESS.HTML`](https://berobloom.github.io/wacky-re/WWPROGRESS.HTML) lists every function: search it,
filter it by status or subsystem, and click a near miss to see its instruction
diff against the game. [`PROGRESS.md`](PROGRESS.md) has the same numbers as
tables, part by part and by subsystem. The sound library has its own page,
[`docs/WWSOUND.HTML`](https://berobloom.github.io/wacky-re/WWSOUND.HTML). `tools/progress.py` writes them all from a fresh build of
the source, not from hand counts.

## Building and checking

The build needs Watcom C/C++ 9.5b, the version the game was built with. It is
not included: `findings/executables.md` names the floppy set and the patch,
and two entries in `harness/TRAPS.md` (the floppies and the 9.5a/9.5b
patches) show how to install it under DOSBox into
`.work/toolchains/inst/WC95B`. The Python tools run from `.work/venv`.

```sh
./setup.sh                      # checks the tools, makes .work/venv
src/check.sh                    # compile src/game, compare every function with WW.EXE
.work/venv/bin/python tools/wc/fndiff.py ww .work/src/WW.OBJ NAME 0xADDR   # the instructions where one function differs
.work/venv/bin/python tools/wc/nmrefs.py ww .work/src/WW.OBJ  # the globals, calls and strings each near miss uses
.work/venv/bin/python tools/progress.py   # rewrite PROGRESS.md
```

`WW.EXE` goes in `original/`, untouched; `original/SHA256SUMS` lists the
files the notes were made with. `src/game` is checked as an object file, function by
function; the port (`port/`) is the same source as a playable game for Linux and Windows, on SDL3 and SDL_GPU:
[port/README.md](port/README.md) has the build.

## Layout

| Path | Contents |
|---|---|
| `src/game` | The decompiled game; `files.txt` has the files in the order of the program |
| `src/nearmiss.txt` | The near misses, ranked, with what is known about each |
| `findings/` | What has been established about the game, by subsystem, with evidence |
| `analysis/` | Function names with their evidence, the subsystem grouping |
| `QUESTIONS.md` | Open questions and hypotheses |
| `MATCHING.md` | The matching workflow: toolchain, the check, one function, nmrefs, the permuter |
| `GOTCHAS.md` | Traps in the tools and in matching Watcom's output, and what worked |
| `tools/le/` | LE loader and function finder |
| `tools/wc/` | Compiler driver, function comparison, library matching, near-miss tools |
| `tools/dosrun.py` | Drives the original in DOSBox-X: keys, screenshots, memory, save states |
| `harness/` | DOSBox-X set-up for running the original |

## How the research works

Each finding carries a label: CONFIRMED, STRONGLY SUPPORTED, LIKELY or
SPECULATIVE. The notes never present an inference as fact. Evidence from the
binary and from runtime experiments comes before outside documentation. The
working rules are in [`METHOD.md`](METHOD.md) and [`AGENTS.md`](AGENTS.md).

A matching function proves the C means what the game's code does. A near miss
does not, so while there were any, `tools/wc/nmrefs.py` checked every near miss for the addresses it
uses: the globals, the functions it calls, the strings and the jump targets.
It found four near misses that behaved differently from the game, and
those are fixed.

The original runs in a patched DOSBox-X from
[dos-re-suite](https://github.com/berobloom/dos-re-suite), which
`tools/dosrun.py` drives on a hidden display. The pictures above come from
there.

## Status

The game's C is all written (fn_1c068 and fn_1c0ac stay out on purpose: the compiler would
inline them where the game calls them), and all 285 of its functions match (PROGRESS.md). The assembler module
(VGA drawing, interrupt handlers) is reassembled byte for byte from `src/wwasm.asm`, with every
routine and label named. The hybrid link (`tools/link/build.sh`) uses our C and our asm with the game's library
bytes and runs to the first race. The sound library is rebuilt from source in `src/ass`
(all 285 functions and all 21 modules byte-identical, `tools/ass/asscheck.py`). Not started: a link that reproduces
WW.EXE's layout.

## License

Copyright (C) 2026 Berobloom

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. It comes WITHOUT ANY WARRANTY. The full text is in [LICENSE](LICENSE).

It covers this project's own code and notes, not the game.

## Legal

Wacky Wheels, its program, its data and its cover art (Beavis Soft, 1994;
published by Apogee Software, Ltd.) are the property of their rights holders.
The cover image is the front page of the manual on the game's CD,
`FRNTCOVR.PCX`. This project contains no game data and is meant for people
who own the game.
