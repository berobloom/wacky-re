# Executables

## WW.EXE (the game)

| Fact | Value | Level, evidence |
|---|---|---|
| Release | Wacky Wheels 1.1, registered (CD, files dated 1996-12-24) | CONFIRMED: string `WACKY WHEELS VERSION 1.1`; `original/SHA256SUMS` (sha256 376260464dd60c1a...) |
| Format | MZ stub with DOS/4GW (Rational 1990-1994) bound in front of the program's own MZ at file 0x26654; its LE header at 0x290FC, page offsets relative to that inner MZ | CONFIRMED: `tools/mz.py`, `tools/le/leparse.py` (bound support added for this) |
| SETUP.EXE | Also a bound DOS/4GW LE (LE header at 0x290FC, Watcom C/C++32 run-time, "WACKY WHEELS VER 1.1 setup. Copyright BEAVIS-SOFT 1994"), not a 16-bit MZ program | CONFIRMED: `tools/mz.py`, `tools/le/leparse.py original/SETUP.EXE .work/le/setup`; what it writes: findings/formats.md "SETUP.EXE" |
| Objects | obj1 code at 0x10000, 0x4BE2E bytes; obj2 data at 0x60000, 0x33100 bytes (stack at its end); entry 0x411A8 | CONFIRMED: `.work/le/ww.json` |
| Compiler | Watcom C/C++32 | CONFIRMED: run-time strings `WATCOM C/C++32 Run-Time system. (c) Copyright by WATCOM International Corp. 1988-1993` |
| Version | **9.5b** (9.5 with patch levels A and B) | STRONGLY SUPPORTED: `tools/wc/libmatch.py ww` against CLIB3R.LIB of 9.5 / 9.5a / 9.5b: 72 / 84 / 93 modules found byte for byte (fixup bytes masked). 12 modules occur only from 9.5a on, 9 more only in 9.5b (`exit` 0x42C10, `fread` 0x42C68, `fseek` 0x42E91, `signal` 0x431FA, `scnf` 0x54651, `grownear`, `allocfp`, `grabfp87`, `sigsys`); none favours an older level. **9.5c ruled out** (iter 93o; os2site.com `c32_c.zip`, July 1994, applied to a copy of 9.5b): its CLIB3R.LIB finds 88 modules (13,813 bytes) against 9.5b's 93 (18,404), MATH387R 20 against 21, and its WCC386 builds `src/ww.c` with 2 fewer functions matching (`map_at` 0x1260C, `track_around` 0x0283a4 lose 4 bytes each) and none gained. **10.0 ruled out** (iter 105, `src/ww.c` + `tools/link/extra.c` with `-s -3r -oneatx`, MATCHes of 285 against 9.5b's 213): 10.0 prerelease 106, 10.0 release 102, 10.0a 80, 10.0b 80, 9.5 165, 9.5a 203; no compiler gains a single function over 9.5b, so its 72 near misses are not compiler-version misses. |
| Model | flat, register calling convention (`3r` library) | LIKELY: the 3R library matches; function prologues save registers (`push ebx/ecx/edx/esi/edi`). CONFIRMED order: arg1=EAX, arg2=EDX, arg3=EBX, arg4=ECX (faces_load fread call at 0x17405/0x17426: ptr/size/count/stream land in EAX/EDX/EBX/ECX; grid_place 3-arg probe agrees) |
| Options | **`-s -3r -oailrt`**, possibly with `-oe`, `-om`, `-on` (Watcom's documented fastest setting `-oneatx` = `-onea` + `-ox` + `-t`, and `-oatx`, give the same bytes; `-oneatx` is LIKELY the command line) | STRONGLY SUPPORTED: `analysis/optpin/check.sh` compiles probe C for 11 game functions, all match byte for byte at their addresses (fixup bytes masked), and `src/` CRC code adds 3 more. Each flag is needed: without `-s` 2/4 of T1; without `-r` 7/11 (`-r` changes scheduling, e.g. `movzx` pairs before the shift); without `-l` car_at 0x16A7C keeps a counter instead of a byte offset stepping by 12; without `-i` or `-t` sendstr 0x109D8 differs (153 instead of 188 bytes; `-t` keeps the hoisted constant 10 in `ebp`); without `-a` crchware 0x10260 stores its `static` loop counter every pass instead of keeping it in `esi`, and crcupdate 0x102CC allocates other registers. `-oi` also fits the whole program: 213 inline `repne scasb` (strlen) and 200 `rep movsd` in game code, and no game call to clib's `strlen`/`memcpy`/`strcpy`/`inp`/`outp`. `-5r`, `-os`, `-d2`, `-od` fail. Not yet told apart: `-om`, `-on`. `-oe` CONFIRMED needed (see Open). Struct packing: **pack(1) CONFIRMED** for game structs: `players` has a dword field at +0x5E (misaligned for natural alignment; store at 0x1720B `mov %edx,0x6aaee(%eax)`), struct size 0x68; port uses `#pragma pack(1)` |
| Code shape | 871 functions found, 282 KB of 310 KB decoded; 574 start with Watcom register saves, none with a stack check (`-s`); 12 large `pushad` routines (about 30 KB) in the asm block (Code layout below) | LIKELY: `tools/le/funcs.py ww`, prologue count. The 11 unaligned "functions" below 0x36A4E (0x1150B, 0x17126, ...) start mid-instruction: misdetections |

## Code layout (obj1)

| Range | What | Level, evidence |
|---|---|---|
| 0x10000-0x1000F | `BEGTEXT` (`int3; jmp $-1`, nops) | CONFIRMED: the same 16 bytes head our own WLINK 9.5b link (`.work/linktest`) |
| 0x10010-0x1025F | initialisers of **local arrays** of the game module (Watcom 9.5 keeps them at the start of the module's `_TEXT`, in function order, and copies them with `rep movsd`): 0x10010 (27 names x 12: drivers then sounds) for 0x12124, 0x10154 (months) for the function around 0x1C9A0, then class names, screen names, and so on. Contents: 12-byte driver names (UNO, SULTAN, MORRIS, PEGGLES, RAZER, RINGO, BLOMBO, TIGI), sound names, months, class names ("AMATEUR CLASS"), screen names | CONFIRMED: 0x12124 `mov ecx,0x51; mov esi,0x10010; rep movsd` to its stack frame; Watcom 9.5b also puts initialised `const` arrays there (probe `D.C`); string literals go to CONST in the data object (no `-zc`: "Press any key when ready.." is at 0x61E80) |
| 0x10260-0x36A4D | **the game's C: one module**, about 222 functions, all 4-aligned | STRONGLY SUPPORTED: WLINK starts every compiled module on 16 bytes (`_TEXT` SEGDEF align = paragraph) and fills the gap with zeros (seen in our link); the whole range has no `ret`-then-zeros gap, where separate modules would leave one in 15 of 16 cases. Also no duplicated string literal in the game's strings (Watcom pools literals per module). Probably one source file or a unity build (`#include` of the .c files); not told apart |
| 0x36A4E-0x409EE | **assembler**, about 40 KB, starts not 4-aligned, `xor ecx,ecx` as `33 c9` (the C compiler emits `31`); the 12 `pushad` routines (VGA port writes to 0x3C4/0x3CE, two unrolled routines of 11 and 18 KB), interrupt handlers (`iret`; the one at about 0x409C0 sets the abort flag 0x88CD0), `cli; ret` / `sti; ret` at 0x409EB / 0x409ED | LIKELY: alignment and encoding; directly after the C (0x36A49 `jmp exit` ends `main`?), no gap, so its segment is byte-aligned. Assembler (TASM, WASM, MASM) not known. **Rebuilt (iter 90): `src/wwasm.asm`** reassembles to these 40,865 bytes exactly and links in their place (below) |
| 0x409EF- | libraries, in WLINK's resolve order: clib modules (byte-aligned, no gaps: `int386` 0x409EF, `_dos_getvect`, `_dos_setvect`, `strncmp` 0x41450, ...) mixed with paragraph-aligned compiled modules (zero gaps at 0x40A80, 0x41510, 0x41F30, ...) | CONFIRMED for the 93 clib modules (`libmatch.py -l`); the paragraph modules include the **Apogee Sound System** (GUSWAVE, Multivoc strings at 0x62890 / 0x62A1B, used from 0x47726 / 0x48782) |

For the rebuild: one C file in address order (tables first), one asm file, then the libraries, which WLINK
places by itself if the same libraries are given in the same order.

## Data layout (obj2)

| Range | What | Level, evidence |
|---|---|---|
| 0x60000-0x60002 | three bytes `01 01 01`, then a NUL: before the game module's CONST group | CONFIRMED the bytes, UNKNOWN what they are: no dword in either object holds 0x60001/0x60002/0x60003, four hold 0x60000 (0x35580, 0x47692, 0x476c6, 0x4d636), so a pointer to the byte at 0x60000 exists but nothing reads the other two |
| 0x60004-0x6235A | **the game module's CONST group**: 9046 bytes of pooled string literals, ending with the `%d WWSW.BIN` / `WWREG.BIN` pair | CONFIRMED: `src/check.sh`'s fixup census puts all 327 of our references to it on one base, 0x60004, and `tools/wc/datamatch.py` derives the same base independently (1107 of its 16-byte anchors land there). **Byte-for-byte equal to our build's group at every byte something reads**: 25 of 9046 bytes differ and no dword in the image holds any of those 25 addresses, so they are dead space left by the linker's literal pooling - the game's pool runs `tlyMUSIC PAUSED` (0x60045), `nceCONNECTION TERMINATED` (0x60055), `CoWACK`/`ack` (0x600a2/0x600a9), `//BAD CRC  =` (0x6006e) where our build has NUL padding, the same sharing findings/menus.md saw for `""` at 0x600ac. Each shared literal's own bytes are identical at the same address, so this is not behaviour |
| 0x6235C-0x64F7E | 7869 initialized bytes in 43 regions our build emits no group for (`datamatch.py`, `-v` lists them) | CONFIRMED the census. Two owners: **the libraries** - the Apogee Sound System's error strings 0x6235C-0x631D1, DOS/4GW's math library 0x63004-0x63147 (`GF1PATCH110`, `acos`, `RATIONAL DOS/4G`), clib's `_iob` at 0x6400C - which is right, the real libraries are linked in; and **the game's own C data**: the credits table (`credits[][0x2c]`, `src/ww.c:8086`: `PROGRAMMING AND DESIGN` 0x632F0, `ANDREW EDWARDSON` 0x6331C, ~20 regions out to 0x63D5D) and the race-result praise strings 0x63D44 / 0x63E0C / 0x63ED4 (check.sh's `unnamed arr63d44/arr63e0c/arr63ed4`). Our C declares those `extern` and nothing defines them: the hybrid link keeps the game's obj2 so they are there at run time, and a pure-C link has to supply them (QUESTIONS 23). LIKELY that those are the whole game-C part of obj2 - the census is checked, no source-level list is |

## Toolchain on disk (not committed)

`.work/toolchains/inst/WC95`, `WC95A`, `WC95B`: Watcom C/C++ 9.5 from WinWorld's "Watcom CPP 9.5b (1993)"
floppy set (W9532 disks), installed with the original INSTALL.EXE under DOSBox, and patched with the set's
`Patch32.zip` (APPLYA.BAT, then APPLYB.BAT). How: `harness/TRAPS.md`, "Watcom 9.5 install".

`.work/toolchains/inst/WC100R`: the Watcom C/C++ 10.0 **release** (`WATCOM C32 Optimizing Compiler
Version 10.0`, files dated 1994-05-31), the Wacky Wheels sound library's compiler. Source: archive.org
item `watcom-c-cpp-compilers-collection`, file `watcom-10.0/discmaster/Sybase - Watcom C++ 10.0.zip`
(57,179,575 bytes, SHA-256 8e5869e78cda5c42b1fd5aa0675abe52ed03217b4f835bfe4a9dc133d26158aa; a
user upload, no reference checksum). BIN, BINB, BINNT, H and LIB386 unzipped as they are. The zip has
no DOS-hosted compiler: `BINB/wcc386.exe` is an OS/2 LX image and `BINNT/wcc386.exe` a 7 KB Win32
loader that runs it, so `tools/ass/build.sh` runs `BINNT/wcc386.exe` under Wine (prefix
`.work/toolchains/wineprefix`).

## Open

- **`-oe` is CONFIRMED** (2025 session): the full-build function set matches only with `e`
  (com_open 0x102F4 spill/frame pattern fails without it, 71 vs 82 identical). `e` inlines small
  user functions (usage string in WCC386.EXE: `e[=<num>] -> expand user functions inline. <num>
  controls max size`); every optinfo set that keeps com_open also inlines `readdat` into race_load,
  while the game keeps `call 0x1424C` at 24 sites (0x18215, 0x18232, 0x18525, 0x194DB, 0x27C3A,
  0x2CA3B, 0x345FB, ...). `-oae=N` with N<=4 stops readdat's inlining but loses com_open et al.
  No pragma, aux form, declaration style or address-taken use suppresses it (all probed; 9.5b has
  no inline-asm keyword). Open question: what in the game's source prevented it — race_load/cup_menu
  stay near-misses until found.
- Optinfo letters accepted by 9.5b (usage line in WCC386.EXE): `a,c,d,e,f[+],i,l,m,n,o,p,r,s,t,u,x`;
  `a`=relax aliasing, `d`=disable all, `c`=disable call-then-return->jump, `m` breaks com_open (never
  needed), `i/l/r` also break com_open — full-build evidence shows the optpin probes for `-oi/-ol/-or`
  were probe-context artifacts (sendstr/car_at/crchware match under `-oneatx` in the full build).
- `-om`, `-on` (floating point), `-zp` still open.
- The paragraph-aligned library modules after 0x409EF: **the Apogee Sound System and the Gravis UltraSound
  SDK it bundles.** Jim Dosé's released ASS source (github.com/jimdose/Apogee_Sound_System, GPL v2, cloned
  to `.work/ext/`, not committed) ships `AUDIO_WF.LIB`: `tools/wc/libmatch.py -l ww` finds 21 of its 59
  modules byte for byte - all the GUS SDK (`gf1*.c`, `gf1*.asm`, `os.c`, `timer.c`, `digital.c`) at
  0x4dd30-0x56f9x (CONFIRMED). Of ASS's own 386 functions only 25 are found whole (18 in `pas16.c`, one each
  in `task_man.c` 0x40ff0, `sndscape.c`, `gus.c`, `blaster.c` x3), so the game has an earlier release of
  the same code (STRONGLY SUPPORTED: same function names - `MUSIC_FadeVolume` 0x42488, `TS_*`, `FX_*` - and
  the strings). The shipped LIB was built `/omaxnet /zp4 /5r` (`AUDIO.MAK`); the game's build options are
  open. **Closest known release: ASS 1.04** (github.com/gamesrc-ver-recreation/audiolib, which
  reconstructs 1.04 / 1.09 / 1.1 / 1.12 from the ROTT, Shadow Warrior, Duke 3D and Blood EXEs and keeps
  their original LIBs in `origlibs/`): per-function search of each original LIB in WW.EXE finds 200 of 471
  functions for 1.04, 198 for 1.09, 181 for 1.1 and 1.12; ASS's own code (without the GUS SDK) 96 of 341
  for 1.04 - whole `mpu401.c`, `dpmi.c`, `ll_man.c`, most of `pcfx.c`, `sndsrc.c`, `blaster.c` 16/46,
  but `fx_man.c`, `guswave.c`, `multivoc.c` 2/33 and `music.c` 1/14 differ (CONFIRMED counts, iter 56c).
  LIKELY: the game has an ASS release before 1.04 (Wacky Wheels is 1994, ROTT 1.3 later).
  **Iter 92, function by function over all six original LIBs** (`tools/wc/assmatch.py`, which also
  writes the names): exact hits per version - 1.04 231 functions (37,365 bytes), 1.09 229, ROTTB 211,
  1.1/1.12 212, ROTTD 153 - so the two ROTT pre-release LIBs are *further* from the game than 1.04
  (CONFIRMED counts); the union over all six is 228 distinct addresses after resolving shared bodies
  (e.g. `BLASTER_ReadMixer` = `ga_read`, the module with more neighbours wins) plus 32 anchored near
  matches at `funcs.py` starts (LIKELY, score >= 0.6). All are in analysis/ww_names.txt's ASSMATCH
  block. `lib_40ff0` was `TS_SetTaskRate` (CONFIRMED, renamed in src/ww.c).
- **Watcom `MATH387R.LIB` 9.5b**: 21 modules, 4,745 bytes byte for byte (`libmatch.py`; pow387,
  exp387, strtod, ftos, log387, ...); the other 9.5b LIBs add nothing (GRAPH, CPLX*, PLIB*, MATH3*,
  EMU387 12 bytes, CLIB3S). CONFIRMED.
- **The 14 KB block at 0x57E2A is Watcom 9.5b's 387 emulator** (`EMU387.LIB` module `emu387`, 12,838
  bytes at 0x57E2C): CONFIRMED for the code - every byte from +0x77 equals the LIB; the 68 that
  differ (+0xa..+0x76) are zero in the LIB and filled in the game, a table. `libmatch.py` cannot see
  it because it needs every byte equal. The 9.5/9.5a EMU387 shares only 432 bytes, so this is one
  more pin on 9.5b.
- Still unidentified: 38,489 bytes, mostly inside the ASS range (0x41504 3 KB before
  `MUSIC_SetVolume`, 0x49260 2 KB in multivoc, 0x4b47c 2 KB in midi.c): the ASS modules no released
  LIB matches exactly. By module (1.04 functions >= 24 bytes still unplaced; some may be unlinked):
  multivoc.c 8.4 KB, al_midi.c 5.7, sndscape.c 5.0, guswave.c 4.5, blaster.c 4.1, midi.c 3.9,
  fx_man.c 3.5; the GF1 modules only ~2.4 KB (gf1sound, gf1note1, digpos, gf1pat1, gf1mixer, gf1isr).
  LIKELY not Gravis's GUSDK 2.22 low-level toolkit (`Ultra*`, github RobertSundling/Annotated-GUSDK,
  checked iter 92): ASS's GUS code is its own `C:\PRG\NEWGF1\GF1NEW\gf1*.c` library (module names
  in the LIBs), already matched there, and the gaps are in ASS's own modules.
  **Compiler test (iter 92e):** the 1.04 recreation source rebuilt with *our* wcc386 9.5b and 1.04's
  production flags matches fewer functions than the original 10.0b LIB in most modules (task_man 1
  vs 3, dpmi 0/5, pcfx 5/10, mpu401 6/10, pas16 12/18, sndsrc 7/11; multivoc 3/3), and only four
  new ones (`PAS_SetMixMode`, `PAS_GetCardInfo`, `USER_CheckParameter`, `USER_GetText`, CONFIRMED
  in the names file). So LIKELY the game's ASS was not built with 9.5b and these flags: the gaps are
  source revisions before 1.04 (the recreation's earliest is ASSREV 19950518; Wacky Wheels is late
  1994), not the compiler. Gravis's GUSDK 2.01/2.22 are 16-bit `Ultra*` toolkits, not the 32-bit
  gf1 library ASS links (checked iter 92e). No ASS older than 1.04 is known online (searched).
  **GF1OS source (iter 92f):** `gf1os.exe` in `GUS_DRIVERS_SOURCE.7z` (dk.toastednet.org/GUS/SOURCE
  CODE/, the Utopia Sound Division release; password in its disclaimer; kept in .work only, not
  committed) is Gravis's 32-bit GF1 library, Sept-Nov 1993 (`NEWGF1.H`, gf1note.c, digpos.c, ...,
  `WATCOM.MAK`: `wcc386p -zq -DNOSEM -d2 -mf -oiaxt`). CONFIRMED the same source as the game's GF1
  code (gf1_error_str: identical body and string offsets; gf1_mem_avail: same statements, `NOSEM`'s
  `pushf; cli; call gf1_enter1`), but no build with WC 9.5/9.5a/9.5b and these flags matches a single
  function byte for byte, and an instruction-level match (prologue/epilogue and operands ignored)
  finds only 3: the game's GF1 code was built by a later compiler - `push ebp; mov ebp,esp` encoded
  `55 89 E5` (9.5 writes `55 8B EC`), `push ebp` before the saved registers, `mov esp,ebp` before each
  `pop ebp`, locals kept on the stack. LIKELY Watcom 10.0, like the original ASS LIBs it matches.
  **Iter 92g, with Watcom 10.0b** (`.work/toolchains/inst/WC100B` = WinWorld's 10.0a ISO tree + the
  Jan 1995 `.b` patch, os2site.com `c_b.zip`): it rebuilds ASS 1.04's task_man/pcfx/dpmi/mpu401 from
  the recreation source byte for byte against the original 1.04 LIB, so it is the ASS LIBs' compiler
  (CONFIRMED). Yet GF1OS 1993 built with it (`-d2`, `-of`, plain) still matches 0-1 game functions:
  the 1993 GF1OS is an older revision than ASS's `NEWGF1\GF1NEW` (CONFIRMED by the misses, the
  compiler being right). 10.0a matches 1, the 10.0 prerelease (3/1994) 3. Dead end for byte matching.
  **The game's ASS objects come from two compilers (iter 93):** src/ass (the recreation source at
  ASSREV 19941101) built per module with 10.0b / 10.0a / 9.5b and compared at the named addresses
  (`tools/ass/asscheck.py`): USER matches 2/2 only with 9.5b (0/2 with 10.0x: 9.5b loads a global
  with `mov eax,[x]`, 10.0 with `mov edx,[x]`); IRQ 3/3 only with 10.0a (10.0b 2/3); every other
  module scores the same with 10.0a and 10.0b, and lower with 9.5b (DPMI 5 vs 0, MPU401 10 vs 6).
  STRONGLY SUPPORTED: built mostly with Watcom 10.0a (the .b patch is January 1995, after the game),
  with objects a make never rebuilt left from an older compiler. Baseline: 90 of 144 named functions identical.
  **Correction (iter 93f): that older compiler is the Watcom 10.0 prerelease (`WC100`, 3/1994), not
  9.5b.** PITCH builds byte-identical only with it (9.5/9.5a/9.5b: `DPMI_LockMemoryRegion`'s
  arguments loaded start first, the game end first; 10.0a/10.0b: the FP constants of `PITCH_Init`'s
  loop kept in registers), and USER and GUS build identical with it as with 9.5b. Built with the
  prerelease throughout, every other identical module differs (IRQ 78 bytes, TASK_MAN 80, SNDSRC
  10, DMA 9, GUSWAVE 400), so they stay 10.0a. STRONGLY SUPPORTED: two compilers, 10.0a and the
  10.0 prerelease; no ASS object needs 9.5b (`tools/ass/build.sh` WW100P).
  **Correction (iter 105): one compiler, the Watcom 10.0 release (5/1994, `WC100R`, between the
  prerelease and 10.0a).** STRONGLY SUPPORTED: built with it, all 27 modules give every MATCH the
  10.0a/prerelease mix gave, plus BLASTER_GetEnv, BLASTER_Init, GUSMIDI_UnloadPatch, GUSMIDI_Init,
  MIDI_LoadTimbres, and PAS_SetSampleBufferCount in its 1.04 spelling: 283 of 285, 19 modules whole.
  The split looked like two compilers because the release shares some code generation with the
  prerelease and some with 10.0a: GUSMIDI matched UnloadPatch/Init only under 10.0a and GetPatchMap
  only under the prerelease, BLASTOLD Init only under 10.0a but ServiceInterrupt/WriteDSP only under
  the prerelease, PAS16 SetSampleBufferCount only under 10.0b. Its inline assembler also settles the
  `mov ax,ss` question below: the release emits `66 8c d0` for the 1.04 pragma as written, so the
  `db 66h` spelling was a prerelease workaround and is gone (the prerelease drops the prefix, the
  release with `db 66h` doubles it). (The two left then match since
  2026-12-25, see "The last two functions" below.) The per-module compiler notes below (iter 93f-93l) are superseded by this.
  **The last two functions (2026-12-25, CONFIRMED: `tools/ass/asscheck.py` 285 of 285, 21 modules
  identical as a whole; `--lib` still rebuilds all 25 modules of 1.04).**
  - **MIDI_PlaySong** (0x4b014): its own text was right. The helper it inlines five times was not:
    `_MIDI_ReadNumber` takes `void *from` and walks a separate `unsigned char *FromPtr`, declared before
    `value`, as the 1.04 text in the same file does. With `value` declared first it does not match. Our
    older-revision text had `*from++`; the function that is not inlined compiles to the same bytes both
    ways, so its own MATCH had hidden this.
  - **FM_SetChannelTimbre** (0x50478): no `volatile`. `slot` and `offset` are both loaded first, then
    `FM_SlotLevel[ slot ] = 63 - ( timbre[ 0 ] & 0x3f )` and the KSL line as plain expressions. The byte
    slot [ebp-0x14] and the int slot [ebp-0x1c] are temporaries the allocator spilled.
  **TASK_MAN is an older task manager (iter 93, CONFIRMED: src/ass TASK_MAN.C now builds the whole
  module 0x40A80-0x411AC byte for byte):** a `volatile tasklist TaskList` {start, end} kept with
  ll_man.h's `LL_AddToHead`/`LL_AddToTail`/`LL_Remove` (1.04: a circular list with a sentinel),
  `USESTACK` on with a 1 KB timer stack, the ISR calling a separate task loop, no `TS_InInterrupt`,
  `atexit(TS_Shutdown)` registered once from TS_Startup, and `TS_FreeTaskList(tasklist list)` taking
  the list by value (its NULL stores hit the copy). 1.04 still carries the unused `tasklist` typedef.
  `volatile` was found by its codegen: without it the loop's first load is scheduled earlier.
  PCFX (iter 93c, whole module identical): `PCFX_Service`'s sample `value` is an `int` (1.04:
  `unsigned`; `sar` vs `shr`), and `PCFX_VoiceAvailable` does not exist yet. SNDSRC (whole module):
  `SS_Init(void)` (1.04 takes the sound card number; Tandy only via the command line), the service
  task runs at 500 Hz (1.04: 510), and `SS_ServiceInterrupt` has no 14-samples-per-tick limit and
  calls the callback once after the loop when a buffer finished (`bufferdone == TRUE`).
  DMA (iter 93d, whole module): `DMA_SetupTransfer(channel, address, length)` always programs
  auto-init read (mode 0x58; 1.04 takes a mode), and `DMA_EndTransfer` does not exist yet. GUS:
  its object is from the older compiler like USER's (GUS_Init's stack slots do not come out right with 10.0a; iter 93f: the 10.0 prerelease), it has no
  `GUS_ErrorString`, and `GUS_Init` neither checks the IRQ nor sizes GUS memory; `GUSWAVE_Shutdown`
  frees every voice's GUS memory without checking it (whole module identical since iter 93e).
  GUSWAVE (iter 93e, whole module, 0x47650-0x47FD2) is an older GUSWAVE than any LIB:
  VOC playback only (no `PlayWAV`, demand feed, `VoiceAvailable`, `DEBUGGUS` output or reverse
  stereo); `GUSWAVE_Play` does not exist, `GUSWAVE_PlayVOC` calls `gf1_play_digital` itself and
  never checks the "Creative Voice File" header nor stores the priority (so `GUSWAVE_AllocVoice`,
  which steals the first playing voice whose priority is not above the request, compares stale
  values); 8 voices, each with 896 bytes of GUS memory, all of which must allocate; the VoiceNode
  is 0x54 bytes (no wavetype, GetSound, LoopEnd, LoopSize or DemandFeed); the VOC parser returns
  nothing, has no NULL-pointer stop, skips block 8 and does not take block 9's 12 header bytes off
  the length; the error enum ends at `GUSWAVE_VoiceNotFound` = 5; `GUSWAVE_Init` calls `PITCH_Init`.
  Kill, KillAllVoices, SetPitch and SetPan3D do not mask interrupts; the old code does so only
  in GetVoice, VoicesPlaying, AllocVoice and around the start of playback.
  PITCH (iter 93f, whole module, 10.0 prerelease): the code 1.04 comments out is live: the table is
  computed at run time (`PITCH_Init`, `pow( 2, n / 300.0 ) * 0x10000` into a BSS table, guarded by
  `PITCH_Installed`, which the lock functions cover), `PITCH_GetScale` calls `PITCH_Init` on first
  use, and it has no correction for a negative `detune` (it cannot happen: `noteshift` is made
  non-negative first).
  FX_MAN (iter 93g, whole module 0x41510-0x41F23, 10.0a) is an older FX_MAN, and with it the sound
  card list: **eight cards, `SoundBlaster` 0, `ProAudioSpectrum` 1, `Adlib` 2, `GenMidi` 3,
  `SoundCanvas` 4, `UltraSound` 5, `SoundSource` 6, `PC` 7** (CONFIRMED by FX_MAN's and MUSIC_Init's
  switch tables: 2 has music but no FX, 3-4 MIDI only, 5-7 no music). No SoundMan16, AWE32,
  WaveBlaster, SoundScape or Tandy Sound Source; the game links no SNDSCAPE code (the old
  `SOUNDSCAPE_Interrupts` LIKELY name at 0x43F11 lies in BLASTOLD's tables). Blaster, PAS and Sound
  Source are mixed by MULTIVOC, whose `MV_Init(card, rate, voices, mode)` takes a mix mode (bit 0
  stereo, bit 1 16-bit) that `FX_Init` builds from its channel and bit arguments; GUS and PC speaker
  are driven directly. `FX_SetupCard` gives 8 voices to Blaster, PAS and GUS, 4 to the Sound Source
  (`SS_SetPort( 0x378 )`, fixed LPT1), 1 to the PC speaker; it checks no ASSVER switch. Error codes:
  1 sound card, 2 invalid card, 3 MULTIVOC, 4 "Invalid VOC file.", 5 DPMI. Functions: ErrorString,
  SetupCard, Init, Shutdown (`#pragma aux frame`, as the other drivers' Shutdowns), SetCallBack,
  Set/GetVolume, SetPan (uncalled; 0x41AD8), SetPitch (tests the handle, not the status, after
  `GUSWAVE_SetPitch`), PlayVOC, PlayVOC3D, Pan3D, SoundActive, StopSound, StopAllSounds.
  MUSIC (iter 93h, whole module 0x41F30-0x4258E, 10.0a): Blaster, PAS and Adlib (cards 0-2) do not
  play MIDI through AL_MIDI: every MUSIC call switches between MIDI.C (cards 3-5) and an **FM song
  player that no released ASS has** (CONFIRMED by the identical build). MUSIC_InitFM fills no note
  functions, only the FM volume pair (BLASTER/PAS mixer when present), and calls no
  MIDI_SetMidiFuncs; MIDI_SetMidiFuncs returns MIDI_Ok, which InitMidi/InitGUS test. No ASSVER
  switch, no MIDI_PatchMap, no MPU_Reset or WaveBlaster/SoundScape/AWE32 paths; card 4
  (SoundCanvas) gets the Blaster MIDI volume; errors 1 sound card, 2 invalid card, 3 MIDI, 4
  TaskMan, 6 DPMI or FM init (no strings for 5 and 6). The player: module 0x4A490-0x4A886 (song
  task 0x4A4A4, StopSong 0x4A5FC, PlaySong 0x4A620, Init 0x4A7B0, Shutdown 0x4A710) over an FM
  chip layer at 0x50280-0x50A9C. Song format (LIKELY, from the task): word 0 = task rate (Hz),
  word at +3 = offset of the events, 11-byte instruments from +5; event bytes 0xFD n / 0xFE nn =
  delay, 0xFF = end (restart when looping), else high nibble = command 0-4 (3 with an 11-byte
  instrument index), low nibble = channel. The names 0x8B904 GUS_MemConfig / 0x8B908
  GUS_TotalMemory were wrong: they are this player's (task rate, song start).
  The format is **KLM** (ModdingWiki "KLM Format", reverse engineered by Malvineous; Camoto loads
  it). No source for the player is known (searched iter 93m: not in the GPL ASS release, its
  leftovers or the fan sites; Wacky Kart's leaked source is not public), so iter 93n rebuilt it from
  the binary as two modules, names SPECULATIVE (the reconstruction's own):
  **FMSONG.C** (0x4A490-0x4A886, whole module byte-identical, 10.0a, AUDIO.MAK flags): the song task
  `FMSONG_ServiceRoutine` (volatile song pointer, delay, active and loop flags), PlaySong (header word 0
  = task rate, word at +3 = event offset, timbres at +5; `TS_ScheduleTask( ..., rate, 1, NULL )`),
  StopSong, Continue (reprograms the timbres), Pause, SetLoopFlag, SongPlaying, Set/GetVolume, Init,
  Shutdown (unlocks only, does not stop the song). **FMCHIP.C** (0x50280-0x50A43, whole module
  byte-identical since 2026-12-25): an OPL2
  layer in AL_MIDI's style but its own code. Port 0x388 written with interrupts off, 6 `inp`s after
  the register byte and **35 written-out `inp`s** after the data (1.04's AL_MIDI loops 27); OPL rhythm
  mode; 11 channels: 0-5 melodic, 6 bass drum (two operators), 7 snare, 8 tom tom, 9 top cymbal, 10
  hi-hat. Corrections to ModdingWiki (CONFIRMED by the identical code): note-on (0x1n) takes **two**
  frequency bytes for channels 0-5 and 6, **four** for channel 8 (0xA8/0xB8, then 0xA7/0xB7 for the
  snare), none for 7, 9, 10; 0x4n re-keys the last frequency; volume (0x2n, 0-127) is scaled by the
  global 0-255 volume into the carrier level, and into the modulator too when the timbre's connection
  bit (byte 10 bit 0) is set; FM_Reset puts the rhythm instruments at fixed pitches (0xA8 0x57, 0xB8 9,
  0xA7 3, 0xB7 0x0A) and 0xBD = 0x20. **Bug** in both Inits (CONFIRMED, 0x4A7B0 and 0x50950): after
  `DPMI_LockMemoryRegion` they call `DPMI_UnlockMemory` on every variable instead of locking it.
  **Bug** in FM_SetChannelVolume (CONFIRMED: the rebuilt FMCHIP.C is byte-identical there, and the port
  faulted on it): it reads the connection bit at byte 10 of the channel's timbre without a NULL test,
  and `sound_init` calls MUSIC_SetVolume(250) before any song has given a channel a timbre
  (src/ww.c `sound_init` -> FMSONG_SetVolume -> FM_SetVolume -> FM_SetChannelVolume, port gdb
  backtrace). Under DOS/4GW linear 0 is mapped, so the game reads linear 0x0A (the interrupt table,
  int 2's segment) and goes on; the port reads it as 0.
  The rebuilt FMSONG + FMCHIP play the game's songs as the game does (STRONGLY SUPPORTED, 2026-11-22):
  compiled into the port over Nuked OPL3, the Apogee song correlates 0.945 with the original's
  recording under DOSBox-X (notes per 20 ms in semitone bands, port/tests/audiocmp.py; another song
  0.05, noise 0.01) and fades at the same point, 5.5 s after the Enter. The logo's voice,
  `voice_play(0xc)` in `intro` (an FX sample, ~1.5 s in), comes from FX_MAN + MULTIVOC, which the port
  also runs as rebuilt (over its own Sound Blaster): with it the recording scores 0.956.
  Sound effects at 16 bits (CONFIRMED from the original's memory under DOSBox-X: MV_MixMode 0x643a4 = 2,
  MV_Silence 0x643a8 = 0x80008000, BLASTER_Version 0x88e38 = 4.05): this revision's MULTIVOC mixes
  unsigned (MV_Mix16bitUnsignedMono), while BLASTOLD.C (the card driver the game links, module 0x43F20)
  asks the DSP for signed data; the reference recording plays as unsigned (QUESTIONS.md 30).
  The race (CONFIRMED, 2026-11-22, port/tests/check.sh race): with the same grid seed, the port's first
  race equals the original's frame for frame - all eight player records byte for byte for 1201
  frames (the computer karts racing, no player input), except `players[].f5e`, a pointer into a
  heap table that differs by one constant (0x7ed100c, the two heaps' bases). The race steps once
  per frame (`ticks2`, race_run 0x3114c); the start order comes from `srand(racetime)` in grid_shuffle,
  so it changes with how long the menus took (the original's run: seed 459, the port's 441).
  With player input too (CONFIRMED, 2026-11-22, port/tests/check.sh drive): captures/race_inputs.txt
  (accelerate, steer both ways, brake, hop, fire) written into player one's key-state bytes
  (0x7b6d9 ... 0x7b6e3, findings/input.md) at the frame's `ticks2++` in both - the original through
  `tools/dosrun.py watch --pokes`, the port through gdb - gives 800 equal frames; the input changes
  player 0 from frame 1 (against the undriven trace), and swapping left and right in the steering
  (src/ww.c, `steer_right = ctl_right != 0`) fails at frame 61, one frame after the first left press.
  The karts[] records (0x68410, 8 x 0x104) are equal too (CONFIRMED, same check, 800 frames). Only
  kart 0 is live in a one-player race: karts[] are the human players' karts (all 79 bytes that
  change are in kart 0). Four pointer fields differ by one constant each: f4e, f72, f76 by the
  original boot's data delta 0x1d9000 (they point into the data object, which the port maps at
  the game's 0x60000), f4a (sparkdata) by 0xf8003950 (game 0x94d80, past the data object).
  A mutation of a kart-only field (the bob toggle `curkart->f68 = 2`, src/ww.c kart_draw) fails at
  frame 35 while the player records still match.
  Trap: grid_shuffle (the grid seed) runs when the race is chosen, before the track overview; a
  breakpoint set at the overview misses it, and the race gets another grid.
  MV_Init keeps its DMA ring inside one 64 KB page with `(ptr & 0xff0000) + 0x10000`, a 24-bit ISA
  address rule.
  MIDI (iter 93i, 0x4A890-0x4B553, 3267 bytes, same length as the rebuild, 324 bytes differ in four
  functions' register choices): the Watcom 10.0 prerelease, **without `/zu`** (CONFIRMED: with it
  `_MIDI_SendControlChange` gets a frame the game's lacks), and `#pragma aux _MIDI_ServiceRoutine
  frame` (1.04 still has it, commented out). An older MIDI.C: the tracks (28 bytes: next, prev,
  delay, active, RunningStatus, start, pos) are an LL_MAN list (`_MIDI_TrackList` 0x8B958), tempo
  meta events call `TS_SetTaskRate( Task, tempo * division / 60 )`, no SysEx, no user channel
  volumes, no MIDI_PatchMap (program changes go out unmapped), no position functions, no EMIDI;
  MIDI_AllNotesOff sends only controller 0x7B and stops at the first failure, MIDI_Reset has no
  delay loop; song memory comes from USRHOOKS_GetMem without a DPMI lock; MIDI_SetMidiFuncs
  returns MIDI_Ok. Names in analysis/ww_names.txt (iter 93i).
  GUSMIDI (iter 93j, 0x4B560-0x4BC12, ours 4 bytes longer, 140 bytes differ in UnloadPatch's and
  Init's register choices): Watcom 10.0 prerelease, **optimised and without `/zp4`** (1.04 builds it
  with `/d2`, unoptimised): CONFIRMED by the 1-byte-packed GF1 structs, `struct patch` 28 bytes,
  `struct patchinfo` 0xC0, `wave_forms` at +0x55, 73-byte `wave_struct`. It holds GUS_ErrorString
  (0x4B58C; "Can't find ULTRASND.INI file."), reads the patch map from `ULTRADIR\midi\ULTRASND.INI`
  (ConfigFileName 0x6444C), sizes GUS memory itself (GUS_TotalMemory 0x8F3BC, GUS_MemConfig 0x8F3B8,
  not in GUS.C), has no GUSMIDI_Installed, and GUSMIDI_Init stops at the first patch that fails to
  load.
  BLASTOLD (iter 93k, 0x43F20-0x458A9, same length, 48 bytes differ: one `lea` scheduled later in
  GetEnv, one register in Init's inlined GetDSPVersion): **Watcom 10.0 prerelease** (CONFIRMED: 10.0a
  and 10.0b compile `isxdigit()` as `and cl,0x10; and ecx,0xff`, the prerelease and the game as
  `test byte ptr [_IsTable+c],0x10`). An older driver than 1.04: errors Ok..OutOfMemory without
  DMA16NotSet, MIDINotSet or the Unsupported* codes, other strings ("BLASTER evironment variable not
  set.", "Sound Blaster card not ready."); WriteDSP and ResetDSP set the error code themselves
  (CardNotReady = 7); no recording, no WaveBlaster, no GetCardSettings; SetCardSettings copies the
  config without a type check; SetupDMABuffer(ptr, size) uses DMA_SetupTransfer's three-argument
  form; the SB16 path plays unsigned data only and sets no recording rate; the interrupt handler
  keeps the mixer status in a register and restarts DSP 1.xx playback unconditionally; GetEnv skips
  unknown parameters with `sscanf( Blaster, "%*s" )`; a 1 KB interrupt stack; Init has no VALID_IRQ
  check. The prerelease assembles the pragma's `mov ax,ss` without the 0x66 prefix the game has;
  the port spelled it out with `db 66h` (iter 105: not needed with the 10.0 release, see the correction above). 0x43F11
  "SOUNDSCAPE_Interrupts" was BLASTER_Interrupts' identical table seen at a wrong offset: removed.
  PAS16 (iter 93l, 0x458B0-0x470B1, same length; whole module identical since iter 105 with the 10.0 release):
  **Watcom 10.0 prerelease** too
  (CheckForDriver, GetStateTable and GetFunctionTable match only with it), the same `db 66h` pragma
  spelling as BLASTOLD. Older than 1.04: no recording (BeginTransfer takes no mode and plays only;
  it sets no PAS_SoundPlaying), SetupDMABuffer(ptr, size), StopPlayback without DMA_EndTransfer;
  16-bit data is sent unsigned (PAS_SignedSampleMask 0xE3 and PAS_16BitSampleFlag |
  PAS_UnsignedSampleFlag 0x14); PAS_Irq is unsigned and there is no VALID_IRQ check; the interrupt
  status is a register local, not the locked global `irqstatus`; Shutdown calls PAS_RestoreState
  (commented out in 1.04); a 1 KB interrupt stack.
  MULTIVOC (iter 93m, whole module 0x4872E-0x4A28A, 7004 bytes, 10.0a, AUDIO.MAK's flags **without
  `/zu`**, `#pragma aux ... frame` on MV_Mix16bitUnsignedStereo, MV_Mix16bitSignedStereo and
  MV_PlayVOC): the older Multivoc the GPL release keeps as `MV1.C` (C mixers, VOC only), with
  `MV_Play`/`MV_Play3D` named PlayVOC/PlayVOC3D, plus signed 16-bit mono and stereo mixers (the
  unsigned ones without the `- 0x8000`, into a second clip table). CONFIRMED by the identical build:
  **16 volume levels** (`MV_MaxVolume` 15, `MIX_VOLUME(v)` = v >> 4, pan table 32 x 16), 16-bit
  silence 0x80008000, `MV_MaxLevel` 256, the 16-bit stereo buffer as unsigned shorts; the
  VoiceNode has `Active[16]` before `handle`/`priority` (callbackval at +0x88); VoiceList and
  VoicePool are not volatile; only cards 0, 1 and 6 are switched on (no AWE32, SoundMan16, Tandy);
  `MV_StartPlayback` returns nothing and ignores the drivers' status (the Sound Source rate is the
  constant `SS_SampleRate` 7000); no recording or demand feed; errors Ok..DPMI_Error (no
  SoundScapeError or later codes); `MV_Init(card, rate, voices, mode)`. The empty `MV_LockEnd`
  shares MV_StopPlayback's final `ret` (0x49438).
  The recreation project (gamesrc-ver-recreation/audiolib, src/ass/README.md) builds with Watcom C
  10.0b + TASM 3.1 and selects a version by `LIBVER_ASSREV`: the way to recreate the game's release.
- The assembler of 0x36A4E-0x409EE, and whether it is one module. What the rebuild (iter 90, `src/wwasm.asm`,
  `tools/asm/asmcheck.py`) settled: CONFIRMED that it is **self-contained code** - 14,700 instructions
  decode in one linear sweep with no undecodable byte; none of its calls or jumps leaves the range; its
  1567 LE fixups all point into the data object (1566 off32, one sel16 at 0x4090e: `mov bx, seg` for DS
  in kbd_isr 0x40907); nothing outside reaches it but the C module's 35 call targets and two off32s to
  kbd_isr (0x32b66/0x32b7d). STRONGLY SUPPORTED that the assembler was **MASM-compatible** (MASM, TASM or
  WASM, not nasm-style): all 3083 register-register ALU/mov ops use the direction-bit form (`8B C8`
  mov ecx,eax; `33 C9` xor ecx,ecx; `66 03 FA` add di,dx), and `cmp ax,1` is the accumulator form
  `66 3D 01 00`, never `83 /7`. Still open: which one, and how many source modules.

## Probe functions (the option evidence)

`analysis/optpin/*.C`, compiled by `check.sh`; the names are ours (LIKELY from what the code does).

| Address | Probe | What it does |
|---|---|---|
| 0x109D8 | sendstr (T6) | sends a string byte by byte through 0x105FC, waits 10 ticks of 0x7E720 after each, then CR and LF; stops with 0x7EBB0 = 1 when 0x88CD0 == 1 |
| 0x10B74 | xalloc (T2) | `malloc` (clib `nmalloc` 0x41475), -1 when it fails, else stores the block through a pointer |
| 0x12490 | fromscroll (T1) | `int` global minus the argument |
| 0x14218, 0x1422C, 0x1424C | seekdat, telldat, readdat | `fseek`/`ftell`/`fread` on the FILE* at 0x7D584 |
| 0x14238 | get22 | `long` at +0x12 of a 22-byte record, indexed by a `short` global |
| 0x16A7C | car_at | linear search of 8 12-byte records for (x, y), returns the record's first `short` or -1 |
| 0x248AC | setvmode | `int386(0x10)` with AH=0, AL=mode |
| 0x341D8 | waitkey | drains `kbhit`/`getch`, prints "Press any key when ready..", `getch` |
| 0x102CC | crcstep (crcupdate in `src/`) | CRC table step: `idx = (crc >> 8) ^ b; crc = (crc << 8) ^ table[idx]` (table 0x7D380, built by 0x10298 through 0x10260) |


## Traps

- Probe one function per file when the code is not yet matching: Watcom merges identical function bodies (two
  publics, one offset) and jumps into another function's identical tail, so variants in one file change each other.
- `objmatch.py` without an address finds only functions with a run of 4 bytes no fixup touches; a 10-byte
  `mov eax,[x]; jmp f` needs its address given.
- A data group's base has to be voted over **every** occurrence of each anchor: searching only the first hit
  of every 16-byte anchor put our CONST group 4 bytes early and made 8225 of its 9046 bytes look wrong
  (`datamatch.py`, and `test_datamatch.py` pins the base at 0x60004).
- A data byte that differs is not behaviour until something reads it: the linker shares pooled literals, so
  the game's pool keeps the text an earlier literal left behind where our build has NUL padding. Check that
  some dword in the image holds the byte's address before calling it a bug (25 such bytes in the CONST group).
