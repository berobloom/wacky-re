# Open questions and hypotheses

Numbered; never renumber. When one is answered, mark it **RESOLVED** with a
pointer to the finding, and leave it here so the number stays valid.

## Questions

1. **RESOLVED** (findings/executables.md, Options): `-oa` was missing; `crc = (crc << 8) ^ table[idx]; return crc;`
   matches with `-s -3r -oailrt`. The question was: crcstep 0x102CC (`(crc >> 8) ^ b` stored to the `short` at 0x88CFA, then `(crc << 8) ^ table[idx]`): the
   game keeps `crc` in `eax` and copies `b` to `ebx` (with a dead `mov ebx,edx` after the xor); every C form tried
   (about 30: operand orders, casts, temporaries, parameter types, C++, 9.5/9.5a/9.5b, every `-o` letter) keeps
   `crc` in `ebx`. What would settle it: find the source form (perhaps a macro or an `unsigned char`/`int` mix
   not tried yet), or the compiler state that flips the register choice; the CRC module's other two functions
   (0x10260, 0x10298) compiled with it in one file may change the allocation.
2. com_open 0x102F4: src/ww.c has the game's 520 bytes except that the parameters `port`, `irq`, `comnum` sit in
   stack slots +4/0/+8 (game +8/+4/0), and the stores around them are scheduled to match. The slots change with
   the order the locals are declared in and with the parameter names (`p, q, baud, r` gives 0/+4/..), not with
   statement order or parameter types. What would settle it: learn Watcom 9.5's slot order (a symbol-table
   order: hash or declaration list?) from small probes, then pick names or declarations that give +8/+4/0.
   Same open question in sounds_load, wtext, ents_show, voices_load (registers). Data point (chat 0x14D00,
   session 2026-08?): arrays `mine,theirs,blank,buf,ch` all `char[80]` got slots (low..high) ch@0, buf@0x50,
   mine@0xa0, theirs@0xf0, blank@0x140; the game's same-named buffers sit mine@0, blank@0x50, theirs@0xa0,
   buf@0xf0, ch@0x140. Neither declaration order nor reverse-of-first-use explains ours. Counter-evidence on types:
   print_at 0x148F4 got its slots (x +4, mode 0) only with `short x` instead of `int x`, while names did
   nothing there. So types of parameters do move slots in some functions; try `short` for each parameter
   that is only stored to a 16-bit global. Data point (com_open 0x102F4, iter 33): its three parameter
   slots (+4/0/+8) became the game's +8/+4/0 when an unrelated register-allocated `char mcr` temp was
   added in the middle of the body, and went back when the temp was removed - the parameter permutation
   follows the whole allocation state, not the parameter list, so com_open is no longer an example
   of this question (13 rows left, all register homes).
   Data point (ents_show 0x14380, iter 103): renaming two `int` parameters four ways moves nothing (7 rows,
   848 bytes unchanged), and the `volatile int sl[]` slot lever fails there because the frame's fourth slot
   is a parameter spill - the array is allocated above the existing slots instead of at [esp] (+12 bytes,
   20-24 rows). 2026-11-27: what does move them there is reading the two spilled parameters through local
   copies `int m = n; int a = animate;` (CONFIRMED, ents_show MATCH; GOTCHAS levers) - a parameter spilled in
   place and a local are placed by different rules, so "which slot" is partly a parameter-vs-local question.
   Data point (engines_menu 0x167D8): the game keeps a multi-assigned int local in EDX (xor edx / mov $1,edx /
   movsx edx / mov edx,[esp]) while our compile spills it to slot 8 with identical C; `register` and declaration
   order did not change it. Data point (view_at_curpos 0x2F408, iter 20): the same shape with NO
   locals at all - the game does `movsx edx,[vec_kx]` for the first operand of a `short + short` sum,
   ours `movsx eax,[vec_kx]; mov [esp],eax; mov edx,[esp]` in the slot the next sum reuses; 30
   spellings (both operand orders, statement order, casts, temps for the sum and for each first
   operand) leave it, and every local grows the frame to `sub esp,8` where the game has one slot, so
   no C form is left there. Data point (screenshot 0x114C8, iter 102): with two explicit pointer
   locals on adjacent slots neither order helps at all - swapping their declarations leaves the whole
   function byte-identical and swapping their two assignments only swaps the order in which the two
   addresses are stored (6 -> 8 rows), so our pal [esp+0x508] / lineptr [esp+0x50c] binding (the game
   has the reverse, findings/formats.md) never moves. Data point (fade_in 0x32CF8, iter 97): a swapped counter PAIR does move
   with the FORM of the loop - `for (i = 0, k = 0; i <= 0x2ff; i++)` keeps i EBX / k EDX, while
   `k = 0; i = 0; do { ... i++; } while (i <= 0x2ff);` gives the game's i EDX / k EBX and fade_in is
   byte-identical (13 rows -> 0); the order of the two initial assignments alone only swaps the two
   zeroing `xor`s. details_menu 0x16984 MATCHED only when the loop result got a second single-block
   variable (`m = menu(...); sel = m;` then switch on m) — switching on the loop-carried variable made Watcom
   reload from the slot instead of using EAX. Tree shape: `if (m == 3) break;` before `switch (m)` with two
   cases gives cmp3/je + cmp1/jb/jbe; a 3-case switch probes 2 first (game probes 3 first, so 3 is NOT a case).
   Also: functions the callers never read eax from are `void` (no xor eax at returns; zones/engines).
   Data point (engine_set 0x16CA0): every statement matches; the game's scheduler defers `sar eax,1` and
   the turn_slow store across the independent movw $0x78, and homes the race_engine_s copy in DX (reused later as
   the loop counter) while ours uses AX. Same flavor as engines_menu's EDX. Loop bodies byte-identical.
   SOLVED for drivers_reset (MATCH 2026-12-23: plain fields, drv as every index; findings/compiler.md). The old notes:
   Data points (drivers_reset 0x16F90, near-miss 1020/1075): (a) the game CSEs the immediate 0 into %cx and
   stores it 8x as word (`mov %cx,0x6aaf2(%eax)` ...) while our -oneatx build emits `movw $0,disp` per
   store; no C form found that makes Watcom keep a zero register. (b) The game's zeroing do-while keeps a
   byte counter in EDX and indexes [edx+ebx+0x6aab6]; ours strength-reduces to [eax+disp]. (c) Loads of
   order_a[k]/order_b[k] are interleaved between stores in the game, before the f1c store. Struct player
   is now offset-complete (pack(1), size 0x68; an extra 2-byte field showed up as imul $0x6a in the
   listing - the struct size is checkable via any imul $0x68 in matched callers).   Data points (faces_load 0x173C4, near-miss 1080/1183): Watcom sinks `mp = myplayer; q = (int *)setp;`
   below two later constant stores (game emits them first, both in declaration form and assignment form);
   the game also keeps the local short `mp` homed in DI across calls while our build reloads [myplayer]
   after every call (same for `q` = EBP loaded at entry, written back at exit). fread argument registers
   EAX=ptr, EDX=size, EBX=count, ECX=stream CONFIRM the Watcom order arg1=EAX arg2=EDX arg3=EBX arg4=ECX
   (findings/executables.md corrected).


Data points (zone_menu 0x193A8, near-miss 2072/2240 bytes): (a) the game keeps the global v7ebc0 in
   EBP across the menu's loops (10 `mov 0x7ebc0,%ebp` at loop entries, 5 `mov %ebp,0x7ebc0` at exits;
   wait_or_key 0x14c7c does the same in EDX and matches) while our 9.5b build of the same C emits
   plain memory reads there - the promotion depends on the whole function, and no local-copy C form
   reproduces it. (b) frame 0x32c vs our 0x310 with no [esp+0x30c..0x327] reference in the game's
   code; an unused array we declare is dropped from the frame, so the 28 bytes are not filler.
   (c) the game homes the loop counter in SI and the selection index in DI; ours puts them in EDI
   and a stack slot, changing every [esp+disp] encoding around the pal_flash flash calls.
   (d) `telldat() + datsize() - 0x300` accumulates in EDX for us, in EAX for the game (0x194c8).
   Blocks that do match byte for byte (modulo the 6-byte shift): every input block, both nav blocks,
   the net_key/error blocks, the message copies and the palette copy loops.
   (e) ctl_label 0x19d0e: the game zero-extends a `== 0` comparison defined in a jump-target block
   straight into EAX (`sete al; movzx eax,al`); our build uses EBX and adds `mov ebx,eax` (+2 bytes,
   and every jump after it then differs). Probed without change: `x == 0`, `!x`, `?:`, `short`/`char`
   /`register` on the variable, an `int radix` local, an unused third parameter, `!(X && Y)`, the
   condition re-written with `||`, and the 9.5 / 9.5a compilers (9.5 is worse: 328 vs 321 bytes;
   9.5a identical to 9.5b). What would settle it: the same register-choice rule as question 1.
   Data points (class_set 0x19DB8, near-miss 45/153 bytes, 241 bytes = the game's length): the function
   matches instruction for instruction except that the game homes the local that ends in cpu_top in EDX
   (`mov dx,[0x88b84]` 0x19dbb, `mov edx,0x54` 0x19ded, `mov [0x88b84],dx`) and uses EAX as a temp for
   the switch value (`mov ax,[0x88bb2]` 0x19dc2, `dec eax`, `cmp ax,3`, `movzx eax,ax`, table jump),
   while our 9.5b homes that local in EAX and puts the switch value in EDX (`movzwl [0x88bb2],edx`,
   `cmp dx,3`); the entry loads are also in the opposite order. Probed without change (probe files
   under .work/probe19db8/, ~30 shapes): init before/after the switch, `switch (race_class)` on an
   `unsigned short` global vs `switch ((unsigned short)(race_class - 1))` (only the cast and the unsigned
   global give the game's 16-bit `cmp ax,3`; a `short` global gives `movswl` + `cmp edx,3`), short /
   unsigned short / int / long / char local, `register`, a comma expression inside the switch, an extra
   unused local, an explicit empty default, per-case stores to the global instead of the local (then no
   entry load at all and `movw $imm,disp`), both statement orders in the cases (only `catch_up; value;
   strcpy` gives the game's instruction order), ternary vs if/else (the game uses the arithmetic form
   for 0x59 + (engine != 1) and the branch form for the other two), and every -o<letter> on top of
   -oneatx. Same rule as question 1 and ctl_label: which pseudo gets the accumulator.
   New data point (classes_menu 0x19eac, this session): the home follows the *position of the first
   definition*. `short nrows` assigned before the fourth row's strcpy gets EDX like the game
   (0x19f22 `mov edx,4`, 0x19f43 `mov edx,5`, 0x19f75 `movsx eax,dx`); the same variable assigned at
   its use gets ECX, and `menu(nrows,0,0,0)`'s `xor ebx/xor ecx/xor edx` order changes with it.
   Declaration order, `unsigned short` and `register` do nothing there.
   Data point (ent_sprites_load 0x21310): the game recomputes `imul ebp,edi,0x28` for `sprattr[i]` inside
   the inner loop; ours strength-reduces it to an EBP pointer stepped in the outer loop. Eleven C forms
   tried, none keeps the imul. Same kind as drivers_reset (b): is the game built without loop SR here?
   Data point (line_points 0x21554): the game keeps a short dx in ESI and the int count n on the stack;
   ours swaps them (n in EAX, dx spilled). Declaration orders, `register`, initializers do not move it.
   Data point (players_project 0x255d4, near miss ~130 instrdiffs): the game promotes the global loop
   pointer curdriver (`for (curdriver = players, drv = 0; ...; curdriver++, drv++)`) into EBX, storing it
   before the in_sector/isqrt calls and at the exit; kart_draw 0x24bcc gets the same promotion of setp
   in our build, players_project does not, even cut down to the bounds test and the in_sector call, and
   not with a local short counter (`drv = i;` in the body) like kart_draw's either. Same in
   ents_project 0x25a78 (curent/ECX) and shots_project 0x2632c (curshot/ECX), while shots_move 0x2602c,
   anim_tick 0x261fc (curent, curdriver and even shoot_out) do get it. Common to the three that fail (LIKELY
   the cause, untested): they are the
   ones that call in_sector and isqrt with the pointer live across the calls.
   Ruled out as levers (iter 25, .work/probe_nkp, .work/probe_fi, .work/probe_is): explicit register
   variables - WCC386 9.5b has none in any scope (function scope E1009, file scope E1059 "Invalid
   storage class for non-local variable", and without `register` E1009 + E1011); the order of the
   initializers in a comma `for` (only the two zeroing `xor`s change order, fade_in 0x32cf8 keeps
   i=EBX/k=EDX both ways); and source position relative to a branch (a statement written below a
   branch sinks past the whole branch, so the four slopes loads sitting in in_sector's branch shadow
   at 0x24a33-0x24a46 are not reachable that way). What would settle it is unchanged: the allocator's
   own order, not the C.
3. classes_menu 0x19EAC, the last remaining byte difference (one instruction of 149): the game emits
   `mov dword [0x7edb0],1` at 0x1a05d - between the eighth KID MODE help line's `mov esi` (0x1a04f)
   and its `rep movsd` (0x1a067) - while 9.5b puts it at 0x1a080, right before the `call showlines`;
   the other store of the pair, `race_class = 1`, does land at 0x1a054 like the game's. What was
   probed without change (72 placements, four probe compiles, `.work/probe5`, `probe6`, `probe8`,
   `probe9`; score the variants with `tools/wc/variants.py`): the pair before each of the last six help strcpy's
   and after all nine, both statement orders; the second store wrapped in `if (race_class)`, `if (1)`, a
   folded `if/else` and plain braces (a branch the optimizer deletes, in case a block boundary pins
   it); and `kid_mode = race_class` to make the store depend on the first store. In every case exactly one
   of the two stores slides into the copy's unit and the other stays where the C puts it, and which
   one follows the source order. What would settle it: what the scheduler stops a sink at (a use?
   a block boundary? a second string-op unit in the same window?) - or accept the 1-instruction near
   miss (the game's `mov dword` at 0x1a05d needs no register, so no register-pressure story explains
   it).
   Data point (laps_menu 0x1A148, matched this session): the pair `menu_kind = 0xd; menu_choice = 1;` lands
   inside the third strcpy's string-op unit (0x1a1bb, 0x1a1c4, between its `mov esi` and its
   `rep movsd`) from ALL THREE source placements - before the first copy, between the second and the
   third, and after the third (`.work/probe11`, 30 shapes) - so the pair slides as far up as it can go
   and its source placement is not a lever; the classes_menu pair stops one unit earlier.
4. **PARTIALLY ANSWERED** (findings/car_select.md): the eight ints at `car_locked` are a
   **per-car lock** (car id 0..7). Evidence: `cars_menu` blocks the confirm control when
   `car_locked[car under the cursor] != 0` (0x1ac0e-0x1ac3f, 0x1b461-0x1b491) and plays voice
   `0x1a` plus the three `" PLEASE READ ORDERING INFO "` lines (0x1b493-0x1b4dc);
   `ents_show` draws the 9x0x36 `locked_pic` sprite over an ent whose flag is set
   (0x1462d-0x14659). The only writer is `cars_lock` (clears 0..7, sets [0],[1],[5],[6]) when
   `netgame && link_edition == 1` or, off-net, when `upgrade_lock` - and `upgrade_lock` is CONFIRMED the
   shareware flag (1 when neither `42.GAM` nor `20.GAM` is in WACKY.DAT, 0x34463-0x344d4),
   so the shareware release locks four cars and the registered one locks none off-net.
   Open: why `link_edition == 1` locks cars 0/1/5/6 in net play (what `link_edition` counts), and why
   `sprptr += 0x10a0` for the icons whose per-car state is not 1 (0x1a6ad-0x1a6b8).
   More (iter 14): shots_clear 0x2d4fc (curshot/EBX, one store at the end) and shot_fire 0x2d548
   (curshot/EDX, stored before shot_step, reloaded after, stored at both exits) walk shots[] with the
   global itself; written with a local pointer they differ in registers only (near misses).

24. **RESOLVED** (iter 70, `tools/wc/difffn.py`, src/nearmiss.txt engines_menu + menu): running
    `engines_menu` 0x167d8 in the original and in the hybrid build left different memory - the game
    ended with `spr_y` (0x88b34) = 0x52, our build 0x40; stable from a 1M to a 6M instruction cap.
    The writer was `menu` 0x155c0, not `engines_menu`: of the C module's 53 `msgbox` 0x2a414 call
    sites (31 pass y = 0, 4 a literal) this one alone loads it - 0x15f98 `cmp word [esp+0xc8],0` tests menu's 4th argument
    (`c`, ECX by the calling convention of findings/executables.md) and 0x15fad `movsx edx, word
    [esp+0xc8]` passes that same slot as the y, so the 'LEE & JACKSON LAWNMOWERS' banner sits at the
    y the caller gave the menu (engines_menu passes 0x4e, 0x168cd). Our C passed the literal 0x3c.
    Fixed (src/ww.c menu): `msgbox("LEE & JACKSON LAWNMOWERS", c)`; difffn engines_menu and menu now
    both SAME, engines_menu's 32 rows unchanged, menu 228 -> 266 rows (correctness first).
    Still untriaged: scores_screen 0x1ce14 ends with 0x7d760 = 0xe8 (game) / 0xe4 (ours) - not the
    same cause, that DIFF survived the menu fix. TRIAGED (iter 85): 0x7d760 is `palptr` and
    `fade_in` 0x32cf8 stores the **address of its local** `cur[0x300]` there (`mov dword [0x7d760],
    eax`, game 0x32d4c / ours 0x57d68, prologues byte-identical), so the value is a stack address and
    every delta is a caller's frame gap - the same class as `menu`'s 0xeffaf0/0xeffafc
    (findings/menus.md iter 85). No C change wanted.

28. **OPEN** (iter 88, `kart_bump` 0x22bf4, findings/game-loop.md): which `arr79a28` record is live
    at a given gate? The function rewrites `currec` 0x7d86c itself - 0x231d5 sees record 2 (0x79a78)
    on one pass of its record loop and record 3 (0x79aa0) on the next - so the last nine starts at
    0x2374c-0x2376c (`cmp bx,4; jb 0x23756` 0x23746, bx = that record's `f20`) stayed unwalked:
    seeding `0x79ac0`/`0x79a98` to 4 changed the flow upstream instead of carrying `f20` = 4 to the
    gate. Next pass: print `[0x7d86c]` at the gate (a `UC_HOOK_CODE` probe, `.work/kbprobe.py`) and
    seed only that record.

29. **OPEN** (iter 91, `floor_draw` 0x37e94, findings/video.md): why do the `demo_state` arms differ
    per detail level? High skips the horizon copy when `demo_state` == 1 (record mode?); Medium copies
    130 rows from VRAM 0x7d00 over the top of the page when `demo_state` == 2 (playback?); Low has
    neither, and `floor_draw_upper` has neither at any level. Test: record and play back a race at
    each detail level in the original and screenshot the horizon band (rows 0-129).
30. **OPEN** (port FX, findings/executables.md): **the original's 16-bit sound effects: unsigned data, "signed" to the DSP, played clean** (2026-11-22, port FX).
    Wacky Wheels' MULTIVOC mixes 16-bit as unsigned (MV_Mix16bitUnsignedMono, MV_Silence 0x80008000;
    read from the original under DOSBox-X: MV_MixMode 2, MV_Silence 0x80008000, DSP 4.05), and BLASTOLD.C's
    DSP4xx_BeginPlayback sends DSP_SignedMonoData (0x10), which DOSBox-X's sblaster.cpp turns into
    `dma.sign` (`dsp.in.data[0] & 0x10`). Played as signed, silence would be a constant -32768 and every
    effect sign-flipped. Yet captures/apogee_ww.wav is exactly 0 on the title and the logo's voice is clean
    with a +1000 offset, which is what the unsigned reading gives (port: audiocmp 0.958 unsigned vs 0.837
    signed). Also seen: with `tools/dosrun.py mem` reads 0.3-0.5 s apart, MV_PlayPage 0x643c8 stood still on the
    title and advanced by one per read on the Apogee screen, where 11 kHz playback makes ~43 parts per 0.5 s;
    and the ring at 0x10240 held 0x5000-0x6700 values, not silence. What would settle it: trace the DSP
    bytes the original writes to 0x22C (a port-write breakpoint) and DOSBox-X's dma.sign and IRQ state, in a
    run without halting reads; and whether the stall is the reads' doing. The port plays the ring as unsigned
    (port/src/audio.c), matching the reference. Ruled out (2026-11-22): a bad interrupt-status
    ack - BLASTOLD's ISR acks 0x22F on `MIXER_16BITDMA_INT` and 0x22E on `MIXER_8BITDMA_INT`, which
    `src/ass/_BLASTER.H:58-59` define as 0x2 and 0x1, the bits DOSBox-X returns from mixer register 0x82
    (LIKELY: DOSBox-X's values read from its source in that session).

32. **The tiesweep probe decides its own answer (2026-12-13).** class_set forced an order to 2 rows in the first sweep (2026-12-12) and to nothing at all in the 2026-12-13 `--all` run (best = baseline 18, 13 conflicts, 102 compiles), with the tool unchanged in between. Both runs report `alone=in-place` (baseline equal to the in-place row count), so a wrong baseline does not explain it: the probes' bodies/callee sets must differ, and a forced order that is reachable in one is not in the other. `sweep()` always builds a module probe (`module_probe`, src/ww.c with other bodies cut to prototypes), so the 2026-12-12 number came from a path that no longer exists or from a different class_set text. What would settle it: rebuild both probes for class_set on today's src/ww.c and diff their function body and callee set, then force `4!33,1:1` in each. Until then treat `best = baseline` from tiesweep as a module-probe verdict only, and the earlier 'mostly an order tie' as unverified.

## Hypotheses

- LIKELY: <claim>. For: <evidence>. Against / gap: <what is missing>.
  Test: <the experiment that decides it>.
5. **ANSWERED 2026-12-24** (cars_menu is a MATCH; the slots follow size, use weights and declaration order, findings/compiler.md "Stack slots"
   and "cars_menu: the MATCH"). Was: which rule gives `cars_menu`'s 27 scalar
   slots their order? The rebuild has the right frame size, the right statements in the right
   order (71 % of the disassembly rows agree once `disp(%esp)` and the relocation bytes are
   masked) and the same 26 spilled locals, but in a different permutation: ours 0x16c = the game's
   0x114, ours 0x160 = 0x140, ours 0x140 = 0x110, ours 0x174 = 0x150. Declaration order is not the
   lever (reversing it permutes the arrays only). Candidate levers not yet tried: the *order of
   first assignment in the source* (the game's first store is its 0x114 local, but its 0x110 local
   is stored first in phase 4), and locals that must stay live across calls (the game spills what
   the rebuild keeps in ECX/EDI/ESI).
   Test: a probe function with the game's 27 stores in the game's store order, then flip one pair
   at a time and diff the frame.
6. **WORKAROUND FOUND, cause still open** (iter 14): declaring the function a second time under
   another C name with `#pragma aux alias "real_"` and calling the alias reproduces the game's
   `call` (the inliner never sees the alias's body; the fixup names the real symbol). This matched
   `dial`, `link_open` (com_getc), `modem` (com_getc) and `kart_state`'s kart_anim2 calls, and with
   `#define readdat readdat_x` (plus seekdat/telldat/datsize) after the definitions it fixed
   race_load's readdat cause and the telldat trap at 0x194c8. Still open: why the game's build
   calls them at all (a second module stays the likeliest original). Original question:
   what makes the game's build *call* its small
   user functions - `readdat` (0x1424c, called at 24+ sites, 11 bytes of body) and
   `screen_keep`/`screen_back` (68/69 bytes, 11 sites each) - when Watcom 9.5b `-oe` inlines every
   user function of that size in our build? Data this session: adding `-oe=<N>` to the pinned
   option set gives 73 / 76 / 84 / 84 / 84 / 78 byte-identical functions at N = 4 / 8 / 16 / 24 /
   32 / 48 (bare `-oe`: 84), and **no level keeps `screen_keep` a call** - so the threshold is not
   the lever. A bare `#pragma aux name modify [...]` on the definition and a `volatile` function
   pointer to it also do not stop it. Not yet tried: the module boundary (the game's program
   clearly holds several OMF modules - objmatch's `_TEXT` base groups - and the helpers may live
   in another one, where a call is forced), and `#pragma on(off)/inlining`.
   Test: compile `src/ww.c` as two modules (the palette pair in its own) and see whether the 11
   call sites come back without losing the 84.
   **2026-11-27 (iter 106): the second module is ruled out as the cause** (CONFIRMED by the call sites).
   A module boundary can only sit at one of 15 places (a 16-aligned function start with no filler
   before it, `0x12490` .. `0x343a0`; WLINK starts modules on 16 bytes), and the game calls com_getc
   from inside its smallest possible module (0x10ee6, 0x1100a in modem), kart_anim2 three times from
   kart_state (0x22609..) and cursor_at once (0x35c93); and effects_load 0x2754c INLINES seekdat/
   readdat while every other site calls them. So the game decided per call site, inside one module:
   LIKELY a macro at the inlined sites and the function at the others (as wait_connect, above).
   9.5b probes (.work/inl/INL*.C, CONFIRMED): it inlines a helper defined AFTER its callers too;
   K&R definitions, `return;`, a used return value change nothing; `#pragma off (inline)` around
   the definition or the callers has no effect; **an unused local `static` in the helper stops all
   inlining at no code cost** (OW cfe csym.c: a local static clears FUNC_OK_TO_INLINE) - a cleaner
   stand-in than the alias declarations wherever a helper is never inlined, but not for readdat,
   which effects_load inlines.
   New evidence (iter 14), LIKELY: the pair is not inlined by the compiler at all. `wait_connect`
   0x1dca0 (byte-identical) has the pair's body five times and calls it twice, the calls only in
   the escape branch (0x1de6b/0x1dea6), and `modem` has the same mix. Both rebuild byte-identical
   with the bodies written out and `screen_keep`/`screen_back` kept `extern`. That reads as a source-level
   copy (a macro or pasted code) next to real calls, not an inline budget. If so, the question is
   only why our `-oe` inlines a *defined* `screen_keep`, and the two-module test settles it.
   `com_getc` 0x105b0 is the same case: called at `link_open` 0x1dc7f and `dial` 0x1dfc2 (the only difference left
   in either) and at the `net_end` family, while `com_waitfor` inlines it.

7. **OPEN** (findings/scores.md): what are the 46-byte records of `scores`
   (0x77758, row 1 at 0x77ba8), who fills them, and are the two strings at +6 and
   +0x1a a name and the stamp `date_text` builds? Evidence so far: `score_row` picks
   `row = race_cup + cup_offset` and groups of 8 records (0, +0x170, +0x2e0); 0x1cfb4-0x1d01d
   copies words at +0/+2/+4 and strings from +6/+0x1a; nothing in the image takes the
   address of 0x77758 except four reads. Test: boot the original, dump 0x77758..0x77ff8
   before and after a race (STATUS Next 7), and compare the +0x1a field with the string
   `date_text` builds - which also decides whether the month index (seconds - 1, 0x1ca08)
   is a real bug in the shipping game.

8. **OPEN** (findings/menus.md): who writes the control names at `ctl_names` (0x77432,
   `cfg_setup` + 0x30a: eight 84-byte records of six 14-byte strings), and where do the strings
   come from? Evidence: all zero in the image; only two reads reference the address directly
   (`tools/le/xref.py ww 0x77432` -> `add edx,0x77432` at 0x1c43d and 0x1c52c, both in
   `help_screen`), and `help_screen` replaces them with "BUTTON3"/"BUTTON4" for a device-2 side
   (0x1c592) - so keyboard/joystick players must see per-action names. The neighbouring config
   fields are named (`musicvol` 0x7742c, `saved1_on` 0x774e4), so the writer addresses the region
   through a computed base. Test: diff every write into `cfg_setup` in the matched
   `save_config`/`save_ctl`/`ctl_setup` 0x14b00 for a +0x30a form, and boot the original and
   dump 0x77432..0x77584 at the car-select screen (STATUS Next item).

9. **OPEN** (src/ww.c `enter_name`, findings/scores.md): which C shape puts the seven locals of
   `enter_name` in the game's slots - xc 0x58, cy 0x5c, x 0x60, nx 0x64, lim 0x68, y 0x6c,
   cx 0x70 (ours: y 0x58, xc 0x5c, x 0x60, cx/lim 0x64, cy 0x6c, nx 0x70)? Evidence: the frame
   (0x74), the parameter spills (`n` 0x50, `heading` 0x54) and `x` 0x60 already match; 43
   declaration orders probed with `tools/wc/variants.py` permute but never match, so 9.5b
   assigns local slots from something other than declaration or first-touch order (GOTCHAS).
   Test: keep the statements fixed and vary one thing at a time (a variable that only ever
   appears as an argument, a `short` vs `int`, an extra unused local); a match is 21 diffs gone
   and `enter_name` byte-identical at 0x1cb44.
   **2026-11-27, iter 106 - the rule is now known** (findings/compiler.md "Stack slots", CONFIRMED by
   traces of WCC386): declaration order -> RoughSortTemps by IR reference counts (x20 per loop level)
   -> 14 newer compiler temps in front -> size sort; both sorts unstable. Our slots (top down, traced):
   lim 0x70, xc 0x6c, cx 0x68, nx 0x64, x 0x60, cy 0x5c, y 0x58 (the slot list above came from
   slotroles' regexes and was partly wrong: 0x58 is y, the 0x60 constant). The game's: cx, y, lim,
   nx, x, cy, xc. `slotsim.py` (STRONGLY SUPPORTED): no declaration order, no savings change of
   -2..+2 per short, no `int` subset, no single extra or missing temp and no compiler-temp prefix of
   10..16 gives it. So the game's function differs in more than one of these at once - the
   statements, not the declarations, are where to look (a reference more or fewer to several locals,
   another temp mix). Still OPEN.

   Iter 73 (GOTCHAS "9.5b frame and evaluation-order rules"): the slot order is the Open Watcom cg's
   temp-list order at AssignTemps (savings sort of the last MakeConflicts, unstable ShellSort, plus
   SplitVars' new temps), measured chaotic in credits_screen probes; no source-level rule exists.
   Remaining routes: simulate the allocator, or keep searching (permute.py; --sweep found depth 1 flat).
10. **OPEN** (src/ww.c `scores_screen`, findings/scores.md): which C shape puts the two spilled
    scalars in the game's slots - the game has `j` at esp+0x50 and `which` at esp+0x54, ours the
    other way round (6 sites of the 97 diffs)? Evidence: the frame (0x58), all three array slots,
    `i` in BX, `k` in ECX and each variable's own access shape (`mov dword [slot],0` / `movsx` /
    `inc dword` / `cmp word`) already match; three declaration positions for `which` (before the
    arrays, between arrays, after the scalars) all give the same permutation. The rest of the 97
    are EAX/EDX role swaps in the shift and insert blocks (0x1cfb4, 0x1d03b) and the rotated
    `k` loop (0x1cf8c-0x1cf91 `mov ecx,3; jmp` to the tail test). Test: 97 diffs gone and the
    function byte-identical at 0x1ce14 (793 -> 807 bytes).
    Iter 113 update: the shape has moved on since this was written - it is now 44 diffs (fndiff),
    and `k` is *no longer* in ECX. Our inner-loop `k` takes [esp+0x50] and pushes `j` out to
    [esp+0x58] (frame 0x5c); the game keeps `k` in ECX (`mov ecx,3` 0x1cf8c / `dec ecx` 0x1cfff,
    frame 0x58) with `j` at [esp+0x50]. Put `k` back in a register and the whole tail matches -
    that one slot is the entire diff. astperm tree passes (cast_simple / randomize_internal_type /
    reorder_decls, 3 rounds x 16, seed 11) came back FLAT (control 42 -> best 42): only
    reorder_decls fires and never changes the permutation, the type/cast passes never apply. The
    source-level type/cast/declaration lever (the NHL95PC ReassignCtlPlayer angle) is exhausted
    here; the only remaining route is allocator simulation.

11. **OPEN** (src/ww.c `race_records_menu`, findings/scores.md): what makes Watcom keep the pooled
    "" byte (0x600ac) of the 0x1d16f if/else in EDX in the game and in EAX in ours? That single
    register decides everything left in this function: with AL the four `mov [menu_text slot],al` stores
    are 5 bytes and -oe tail-merges the arm's fourth `strcpy(&menu_text[0xb4], "")` into the else arm's
    identical store (ours 504 bytes vs the game's 516, one block at 0x1d178-0x1d196); with DL the
    stores are 6 bytes and both arms keep a copy. Evidence: the two sibling functions differ here -
    the game's 0x1d340 shows the merged form (its if arm stores three, 0x1d386-0x1d390, the fourth at
    the join 0x1d3c6 in AL), its 0x1d13c does not. Tried and failed: six spellings in `.work/rrmv.c`
    (pointer temp for the fourth row, a 4-iteration loop, two separate ifs, an unused second
    parameter, plain assignments after the declarations, flipped condition - the last changes the
    branch to `je` as well). Test: the function byte-identical at 0x1d13c (504 -> 516 bytes).
12. **OPEN** (src/ww.c `scores_show`, findings/scores.md): what makes 9.5b spill the `short which`
    parameter of 0x1d704 to a stack slot after `f278c4` (0x1d7b5) when ours keeps it in BX? EBX
    still holds it at 0x1d7df/0x1d7fe, yet msgbox's row (0x1d843) and the switch (0x1d875-0x1d88f)
    read the slot. `msgbox` saves EBX (0x2a414), so no call clobbers it. Tried and failed (17 diffs
    is the best): K&R definitions with `short which` / `int which` in either order, a short local
    copy before the strcat and before the switch, `(short)which` casts on an int, `int sx`, local
    declaration orders. Same family as 9 and 10. Test: 0x1d704 byte-identical (930 -> 955 bytes).

13. **OPEN** (src/ww.c `main_menu`): why does the game's build keep a constant in a register
    instead of folding it? 0x1f950 `mov edx,9` before `call ents_init`, then `movsx eax,dx` as
    menu's first argument at 0x1f9b2, 0x1fa89 and 0x1fadf. The same DX saves page_draw around every
    pcx_blit fade (0x1fb6f, 0x1fc43, ...). Our 9.5b build folds the 9 (`mov eax,9`) and saves page_draw in
    BX. PART ANSWERED (iter 36): pcx_blit 0x375cd is pushal..popal, so `void pcx_blit(void)` lets DX hold
    the save across the call (main_menu 379 -> 341 rows); the `mov edx,9` part is still open. Tried and failed: one shared short local for both uses, separate locals, `int sel`, six
    declaration orders. Possibly the same build difference as QUESTIONS 6 (calls the game keeps that
    our `-oe` inlines). Test: 8 fade blocks and the three menu(9) calls in 0x1f858 match.

14. **OPEN** (src/ww.c `pal_flash`, findings/menus.md): what makes the game's build keep a dead copy
    of an incoming register? 0x182d4 `mov esi,ebx` is overwritten two bytes later by
    `imul esi,ebx,3` (0x182d6) and ESI is only ever read as the word `si` (0x182f4 `cmp si,bx`), so the
    copy feeds nothing. CONFIRMED: the two instructions and their addresses (WW.EXE code object,
    `.work/le/ww.obj1.bin`); SPECULATIVE: that it is the same build difference as the
    `xor edx,edx` of music_jingle 0x11884, the two hoisted loads of track_setup 0x124e8 and
    QUESTIONS 13. Tried and byte-identical: 12 spellings over two sessions (`t = a3`, comma,
    `register`, the expression in both loops, `lim = a3;` then `lim *= 3;`, `lim = lim * 3`,
    `lim = (short)(a3*3)`, a `long n = a3` read by `if (n == a3)`, a `long t = a3` as both loop
    bounds, an `int` counter, two limit locals). Test that would settle it: any build option or
    front-end (WPP386 vs WCC386, `-ox`?) that makes one of these copies appear.
    Iter 93p: Watcom **9.5c** ruled out (findings/executables.md: fewer library modules, 2 fewer
    functions). **WPP386** (9.5b's C++ front end) unlikely: the game links no C++ runtime (PLIB3R.LIB:
    1 module of 15 bytes, noise), `src/ww.c` does not compile as C++ (21 type errors in the first
    2,649 lines), and a `net_recv` probe as C++ (`extern "C"`) changes the frame (`push ebp`) and the
    loop registers, not just the crc home. Not conclusive: the same probe as C is already 45 rows off
    (4 in the full file), so a one-function probe cannot judge a front end.

15. **OPEN** (src/ww.c `pal_shift`, findings/video.md): who calls `pal_shift` 0x114a8, and what is
    in the 768 bytes it scales? CONFIRMED: the function is byte-identical to `v = *p; v <<= 2;
    *p++ = v;` over `for (i = 1; i <= 768; i++)` (0x114a8-0x114c5, `cmp bx,0x300` + `jle`); no
    `call rel32` names it and no dword 0x114a8 appears in either code object (scan of
    `.work/le/ww.obj1.bin`, `.work/le/ww.obj2.bin`). SPECULATIVE: it is dead code kept by the link.
    Test that would settle it: scan the LE fixups/relocation records (not the applied bytes) for
    0x114a8, and search for a far-pointer table whose offset field is 0x114a8 with a nonzero
    selector.

16. **ANSWERED as far as the shipped files go** (iter 56, findings/formats.md "SETUP.EXE"):
    SETUP.EXE never reads or writes the record area either (field census empty), so no shipped
    program explains the order; it stays SPECULATIVE authoring data. Original question: why do the 24 default records of `WACKY.ING` start their class
    groups at slot 0 / 4 / 7? CONFIRMED (byte dump of the DAT entry `WACKY.ING`, decoded with the
    `scores` record shape): the block is a 0x42 header + 24 records of 0x2e = 0x492 exactly; every
    record is ("MAR 1994", "KNOCK ME OFF!", f04 = 0) and (f00, f02) runs 1/0-7, 2/4-7+0-3, 3/7+0-6.
    Also CONFIRMED (`tools/le/rangexref.py ww 0x7ee1c 0x7f2ae`): nothing in WW.EXE touches the
    record area, so this table is data the game carries but never reads. SPECULATIVE: the rotated
    start slot is an artifact of whatever wrote the file, not a game rule. Test that would settle
    it: `SETUP.EXE` (a bound DOS/4GW LE, not 16-bit) - if it rewrites `WACKY.CFG`'s record area, its
    writer shows the intended order.

17. **ANSWERED** (iter 56, from SETUP.EXE statically; findings/formats.md "SETUP.EXE"):
    `ctl_keys` = 2 players x 6 key slots (steer left, steer right, accelerate, fire, brake,
    hand-brake turn), scancode in the low byte; `cfg_setup` holds the six 14-byte key names per
    player at +0x30a, the baud rates, the modem strings and the joystick flags. The live
    test below is no longer needed for the slot order. Original question: what are `ctl_keys` 0x18 (12 words) and
    `cfg_setup` 0x630 for? CONFIRMED: the CFG's 12 words are BIOS scancodes `4b 4d 38 1d 50 39 20
    21 1e 1f 22 23`; `main` puts the block's address into `keys_one`/`keys_two`(+0xc)/`player_keys`/`keytab`
    (0x35d39-0x35d57) and `cars_menu` 0x1a380 tests its bytes indexed (0x1abc2, 0x1b3db);
    `ctl_setup` 0x14b00 reads `cfg_setup` +0x08..+0x12 (0x14ba6-0x14bf4) and `main` requires
    `cfg_check == 0xfa` (0x36072); control names ("LEFT CURSOR", "ALT", "SPACE", ...) sit inside
    `cfg_setup` at 0x77432. LIKELY: the per-player key map and its names. Test that would settle
    it: run `SETUP.EXE`, change two keys, diff `WACKY.CFG` against this copy (the diff offsets name
    the slots).
18. **OPEN** (findings/formats.md ".SIN"): why does every `.SIN` record start with four bytes the
   engine throws away, and what are they? CONFIRMED: `track_load` reads 4 bytes then 8 per record
   over 108 iterations (0x27d7b-0x27dbc), the only reader of the table is `surface_at` (0x37b80), and it
   uses only the two kept dwords; the dropped leading value is 0x1, 0x10000 or 0x10001 (two 0/1
   shorts; 1544 / 476 / 2516 records over all 42 tracks), so it is inert in the shipped engine and
   must come from whatever wrote the tracks. Also CONFIRMED inert: `quarter_cells = ncells / 4` -
   `tools/le/xref.py ww 0x88ba0` finds one store (0x27d09) and no read.
   Test that would settle the first: a track editor's file, or the same fields in another Apogee
   title's data; nothing in WW.EXE can read them.
19. **CLOSED** (iter 56c; findings/formats.md "The twelve zone-less slots"): what are the 12
   track slots 16-21 and 37-42? Six duplicate art pairs with an all-zero `.POS` map, and **never
   loaded**: `race_load`'s arms give tracks 1..15 (regular) and 22..36 (bonus pack, `cup_race` +
   0x15/0x1a/0x1f), exactly the 30 slots with zones. CONFIRMED live: `cup_offset` = 3 (zones_menu's
   BONUS PACK value) and pick 1 load track 22 with BONUSB.SP. Iter 53's "only 1..30, 16..21 from
   the bonus arms" added 0x15 as 15. Only `release_check` touches 42/20 by name.
   SPECULATIVE: which release each copy was shipped for.
20. **CLOSED** (iter 56c; findings/formats.md ".PAR"): the 25600-byte `.PAR` is a 1280x20 8-bit
   horizon panorama, row-major. CONFIRMED live: the four writes per address are planes 0..3 (a
   plane read equals `22.PAR[1::4]` in all 6400 bytes); the asm copier 0x395dd sends a 20-row,
   320-pixel window from `sky_at` to screen rows 110..129 each frame, and the screenshot matches
   that window (93.9%, the rest karts and HUD). The earlier LIKELY 320x20 at 4 bytes a pixel was
   wrong.
21. **ANSWERED** (2026-11-18, findings/game-loop.md "Pickups, weapons and shot kinds": kinds 3..7 are
   a weapon, `f16 = kind`, taken only when the kart holds no weapon). Was (findings/formats.md
   "SPRITE.ATR"): what do `kind` 3..7 do in the race? CONFIRMED: the
   record field at +0x00 partitions the 36 sets - kind 0 the twelve one-frame OB sets, kind 1 OB1.SP
   alone, kind 2 the eighteen animated H sets, and kinds 3,4,5,6,7 exactly one set each: H1.SP (id 0,
   the only set in all 42 `.SPW` lists, 69 instances), H15.SP, H12.SP, H16.SP, H20.SP; the game reads
   the field only at 0x2139d (`weapon_ent` = first kind-2 id), 0x21439/0x21454 (`ents_flags` 0x213f0:
   `kind >= 2` clears `ents[].f2` in an off-line KID MODE race, `kind > 2` is rewritten to `weapon_ent`
   under `duck_shoot`) and in the hit tests (`src/ww.c:9038,9043,10121`, `kart_state`'s `k != 1` /
   `k == 2` arms). Also CONFIRMED unused: +0x02 (10 in all 36), +0x08/+0x0a (copies of w,h) and
   +0x18..+0x23 (zero) - no read of those offsets exists in 0x10260-0x36a60. Test: read the `kind`
   branches per function offline and state, per kind, what the player notices (shootable? score?
   blocks the kart?).
22. **RESOLVED** iter 67 (six switch tables that sit inside MATCHed functions; `tools/wc/fixsites.py
    --arms NAME`, iters 66-67): all 54 entries decided - 14 `kart_frame` by hand (iter 62), 4
    `class_set` (iter 66), and the last 36 (`cars_menu` 8, `kart_fire` 9, `main_menu` 13, `trial_book` 6)
    by comparing the two blocks an entry points at: each side's 4-byte fields resolved to the address
    that side means, jump targets and fields pointing into a near-miss body masked, the numbers in the
    op_str masked (the game folds a base into a displacement), 1- and 2-byte immediates included. One
    BUG came out of it: `cars_menu`'s carstat==0 slide arm lost the store `ents[i].frame = 2`
    (game 0x1b7de, findings/car_select.md) - no row count and no address-set census saw it, the global
    `ents` is read by both sides either way. The other 35 pairs are same-shape: the game keeps values in
    registers we re-read or reload (shot_heading in ECX, facing hoisted 0x24613), uses another register (the
    voice number ESI vs CX), and schedules independent stores differently - in the four `main_menu`
    order-only blocks the read-before-write order of every touched address is kept.
    The 36 entries and how they were decided, per function, are in `src/nearmiss.txt`'s `BEHAV:` cells.
    Old text follows.
22b. (iter 66, open then) six switch tables that sit inside MATCHed functions:
   Watcom emits a switch's table *in front of* its function, so those dwords are inside the preceding
   function's bytes and MATCH there while their targets are arms of a near miss: `cpu_drive_` 14 ->
   `kart_frame` (the table at 0x29068), `ctl_label_` 4 -> `class_set` (0x19da8), `cars_lock_` 8 ->
   `cars_menu` (0x1a360), `kart_boost_` 9 -> `kart_fire` (0x24340), `main_menu_names_` 13 ->
   `main_menu` (0x1f824) and `rows_pad_` 6 -> `trial_book` (0x2e4a0) - 54 entries in all; the tables'
   each table lies in the code between the preceding named function and the switch function. The byte census cannot decide
   them: a near miss's blocks are laid out differently, so its intra-function offsets mean nothing
   (`kart_frame` arm 0: our +0x853 against the game's +0x84b). The one entry that left its function is
   resolved, not open: the game's 0x1f844 holds 0x16978 = `engines_menu`'s epilogue, which
   `main_menu`'s case 9 shares (src/ww.c's main_menu header, GOTCHAS "copies in one probe share
   their identical tail"); fixsites adds that our entry for the same case lands on `main_menu`'s own
   copy of those nine bytes, `add esp,8` + `pop ebp/edi/esi/edx/ecx/ebx` + `ret` (our +0x1a74), so it
   is same-shape.
   `ctl_label_`'s 4 entries into `class_set` are resolved same-shape (iter 66, `fixsites.py --arms`:
   the game's arms 0x19dde/0x19e02/0x19e37/0x19e6f open with `mov dword [catch_up], 0x14/8/4/1` and ours
   - our +0x26/+0x4b/+0x81/+0xb8 - set the same four constants in the same order; only the intra-block
   offsets differ, by 0-2 bytes).
   What would settle the rest: arm by arm against the disassembly, as iter 62 did for `kart_frame`'s
   14 (same animation table per case, `findings/game-loop.md`); `cars_menu` (8 entries, table 0x1a360),
   `kart_fire` (9, 0x24340), `main_menu` (the other 12, 0x1f824) and `trial_book` (6, 0x2e4a0) are
   unchecked - 35 entries.

23. **OPEN** (iter 68, `tools/wc/datamatch.py`, findings/executables.md "Data layout (obj2)"): the
    initialized data our build does not emit. CONFIRMED census: obj2 holds 7869 initialized bytes in 43
    regions no group of ours covers, and our one group (0x60004-0x6235A) equals the game's at every byte
    something reads. Most of the 43 are library data that comes in with the real libraries (the Apogee
    Sound System's error strings 0x6235C-0x631D1, DOS/4GW's math strings 0x63004-0x63147, clib's `_iob`
    0x6400C); two sets are the game's own C: the credits table (`extern char credits[][0x2c]`,
    src/ww.c:8086, 0x632F0-0x63D5D) and the race-result praise strings at 0x63D44 / 0x63E0C / 0x63ED4
    (check.sh's `unnamed arr63d44`, `arr63e0c`, `arr63ed4`). Nothing is wrong today: `tools/link/delink.py`
    writes those bytes into BLOB.OBJ, whose data segment opens DGROUP at 0x60000 (tools/link/build.sh), so
    the hybrid and racetest see the game's own values. What would settle it: for a link without BLOB.OBJ,
    define them in their own object the way tools/link/extra.c does the two page-flip functions - not in
    `ww.c`, where adding literals moves every later literal of its CONST group and breaks the
    327-references base check. Unknown neighbour: the three `01` bytes at 0x60000-0x60002 (four dwords in
    the image hold 0x60000: 0x35580, 0x47692, 0x476c6, 0x4d636; none of the other three addresses).
26. **RESOLVED** (iter 89, findings/game-loop.md: the 123 DIFF bytes are all stub-harness garbage, not
    our C; src/nearmiss.txt intro SEEDED; reproduced by iter 105's `BUCKET=1`). Was (iter 84, `intro`
    0x348f4): is intro clean? Its run now returns on both sides with
    `TICK=8 TICKREAD=8 SEED=0x88cce=1:b,0x88cd0=1:b,0x88c46=4:w,0x7d858=0x8000:d RESEED=0x88cd0=0:b`
    and the control is SAME, but 123 DIFF bytes remain and **all of them are inside the harness's
    0x0-0x10000 scratch page**, written through the palette/picture pointers `main` takes from
    `malloc` (src/ww.c 18540-18700) and the stub allocator leaves 0. Close it: seed every one of those
    pointer globals at a distinct scratch-page block (`SEED=0x7d85c=0x8400:d,...`) and re-run
    `difffn.py intro`. If the DIFF disappears, the fade-step wall was the whole story; if it survives,
    the writes that remain name a real bug. (The 11-call gap in between was `fade_in` stepping a
    garbage palette 19 vs 6 times - `difffn.py fade_in SEED=0x88c46=4:w ARGS=0x8000` is SAME.)

27. **RESOLVED** iter 86 (findings/game-loop.md `## Traps`, src/nearmiss.txt): the gates are read off
    and all four closed. `track_around` 0x283a4 is MATCH, so it dropped out. `kart_bump` 0x22bf4 has no
    single global - its first branch is the record count `ncrecs` 0x88b78 (`cmp dx,[0x88b78]` 0x22c2b),
    then the per-record `f24` 0x22d5a, `players[CR->f18].f30[cur_player]` 0x22d88, `curkart->f7e`/`race_over`
    0x22c81/0x22c8c, the pickup gate CR->f1c + `curkart->f7c` 0x231db/0x231eb and the entity kind word
    `sprattr[...]+0` 0x2322d: with the eight-value seed its run is 336 insns at 276 addrs and SAME
    (control SAME), 0x2334d and the `curkart->f6a >= 0x63` block 0x23503+ stay unwalked. `line_points`
    0x21554 is gated only by its four inputs and `linep` (`test si,si` 0x21590, `cmp word [esp+0xc],0`
    0x215a6, `cmp si,[esp+0xc]; jle 0x2160d` 0x215c4): two seeds walk both loops (37 and 55 passes,
    495/721 insns) and both are SAME with the emitted point pairs compared in scratch. `netkeys_in`
    0x2d94c was on the list wrongly - its span 0x2d94c-0x2da7 is 29 branch-free instructions, so the
    29-insn run is the whole body; `SEED=0x88cef=0x7f:b` makes the seven stores write non-zero masks and
    both builds agree. Lesson recorded in the trap: compare the run's insn count with the function's own
    span before calling a run thin.

25. **RESOLVED** iter 73 (unrelocated literals in `race_load`; see the end of this entry) (iter 71, `tools/link/racetest.sh` race-grid screen, findings/video.md "The race HUD box
    loses its bright-yellow figure"): inside the race HUD box (`weapon_panel`, drawn by `draw_status`
    0x12f80 at 0x1313a-0x13168, 41x38 at `spr_x` 0x11 / `spr_y` 6) the game paints a figure of
    ~1380 shot px of full-bright yellow (255,255,0) at shot px x50-95, y26-82 and our build paints
    black there - the box frame itself matches ((239,195,0): 536 px vs 540 px). Not a fade or
    animation phase: the block is identical at 3 s and at 9 s after the start key in both builds, and
    the same region on the track overview is pixel-identical.
    Iter 72 (findings/video.md "The HUD box's figure is the `place` icon"): the figure is the race
    place icon - `overlay_draw` 0x2aec8-0x2af50 draws `[cars[i].place*4 + 0x6e6ec]` as a 22x29 cell
    at game px (25,12), the table's slots 1..8 hold `lapdata + 0x27e*k` (`race_load` 0x17a35-0x17a69,
    slot 0 is never written = NULL), and rendering `LAP.SP` cell 8 from WACKY.DAT reproduces the
    game's 278 yellow game px exactly, so the original shows `place == 8`. Our build paints the same
    rect from something that is not a `LAP.SP` cell (45-69 % index 0; the cells contain none), with
    the reader, the filler and every writer of `place` all byte-identical: a state difference, most
    likely a variable-index write into the adjacent frameset/countdown tables clobbering the place
    slots (`kartsets_load` 0x280e2 `mov [ebp+eax*4+0x6e470], edx`, 0x6e6ec = 0x6e470 + 4*159).
    Next step, no new tooling: `ORIG=kartsets_load tools/link/racetest.sh`, then
    `ORIG=race_load`, then `ORIG=overlay_draw`, and after each run re-run the box census on
    `.work/link/racetest_race.png` looking for 278 px of (255,255,0).
    Iter 73, CONFIRMED by the bisect: `ORIG=kartsets_load` and `ORIG=overlay_draw` still paint 4
    yellow / 1288 black shot px in the box, `ORIG=race_load` paints 1112 / 88, the original's exact
    count. Cause: our `WI(0x6e6e0 + edx)` .. `WI(0x6e6ec + edx)` are the game's bytes but carry no
    fixup (the game has four, at 0x17a3c/0x17a47/0x17a52/0x17a5d -> 0x6e6e0..0x6e6ec), so under DOS/4GW,
    which loads DGROUP away from its 0x60000 link base, the stores hit the raw link address and the
    relocated table `overlay_draw` reads (fixup 0x2af1b) stayed NULL. The kartsets_load hypothesis
    was wrong (its highest index is 5*20+9 = 109, not 159). Fixed with linker symbols, plus the same
    class at 0x7c530/0x6508e (same function), 0x70660/0x6e728 (`faces_load`), 0x6aab6/0x6aabe
    (`drivers_reset` area) and 0x7cbe8 (main): 202 MATCH unchanged, every verdict line unchanged, RACETEST
    race mean 2.3 -> 1.1. `tools/link/fixcensus.py` finds the class (0 unexplained now).

31. **OPEN, same as 14** (renumbered from a second "28"; iter 101, `pal_flash` 0x182d0): why does the game's 9.5b keep a dead register copy -
   `mov esi,ebx` 0x182d4 immediately followed by `imul esi,ebx,3` 0x182d6 - when every copy-then-multiply
   spelling in the whole file (17 in all, iters 16 and 101) folds it? `ESI` is `lim`'s home and `EBX`
   carries the incoming `a3`, so the copy is a def for something: an unmodelled local that shares ESI, or
   an IR temp whose use the multiply replaced. What would settle it: `tools/wcc95/ratrace.py WW.C out
   <pal_flash lines>` and read the temp list plus the RegAlloc decision for ESI, or find any C shape that
   keeps the copy (it is worth 2 rows and the +2 bytes that shift every address after 0x182d4).

## Leads from other Watcom matching projects (2026-11-25; none tested on 9.5b)

In redcat (Watcom 10.5/10.6) the cheap probes moved nothing; that says nothing about 9.5b.

- SPECULATIVE: **late register picks rotate across the whole module.** NHL95PC (Watcom 10.0 GA,
  `docs/WCC_INTERNALS.md` "Late register picks"): constants turned into registers after allocation
  take registers round-robin from a fixed list per size, never reset in a compile. `src/ww.c` is one
  module, so a function's constant register would depend on the late picks before it. Candidates:
  music_jingle 0x11884 `xor edx,edx`, duck_screen 0x2b5e8. Test: insert functions with byte stores
  of 0 before it and see whether its register moves. **iter 109 ran the test: four pad functions
  before music_jingle (two shapes) change nothing (2 rows, 116 bytes, .work/mjtry/WW.C); -oneatx
  emits by size, not source order, so source position may not control compile order at all.**
- SPECULATIVE: **compiler state carries between functions or runs.** NHL95PC: `BlkTooBig` reads an
  uninitialised instruction id, so warm and fresh compiles can split blocks differently; Daggerfall
  (10.0a) fixed one ECX/EDX swap by padding headers. Test: compile a probe fresh and after a warm-up
  compile in the same run; look at cup_menu, cars_menu, menu. **iter 110 ran the test (negative):
  one dosbox session compiling PAD.C then WW.C, and WW.C then WW2.C, both give byte-identical
  code for cup_menu (545), cars_menu (444) and menu (266) - fndiff row counts vs the fresh
  baseline; the only OBJ difference is the module-name string.**
- LIKELY informative: **force the tie order inside the real compiler before spending spellings**
  (NHL95PC `tieorder.py`, reordering only within runs of equal savings). `flipsim.py` simulates it;
  forcing it in 9.5b under the tracer would prove it (pcx_load is a known tie). Reach the order
  afterwards by a natural edit, never a dead tie-breaker. **iter 111 tested it on pcx_load
  (CONFIRMED): `tools/wcc95/tieforce.py` forces the order inside the real compiler under wcc95emu
  (int3 at SortConflicts' call, rewrite the pre-sort list) - the game's bytes come out at every
  flipsim win position, 5 rows at the loss positions. The model is verified; what remains is which
  C reaches a winning list, now a sub-second-oracle search (findings/compiler.md "tieforce").**
- SPECULATIVE: **run WCC386 9.5b under Unicorn** (NHL95PC `wccemu.py`, ~1.3 s a file, byte-identical to
  DOSBox on 711 files; `vbatch.py` takes ~35 s a variant). Not checked: whether 9.5b's P3-format
  WCC386 loads that way.
- SPECULATIVE: **Theme Hospital's source shapes (10.5/10.6):** `if (!A && !B) {} else {...}` gives
  `jmp` stubs; an inline `#pragma aux ... modify [ebx]` after a call gives a value-copy `mov` plain
  C does not - iter 110 tested the `pal_flash` dead `mov esi,ebx` candidate (.work/vbatch/P18*.C):
  every empty-body aux spelling folds or costs 8..37 rows, and an empty aux is a real call in 9.5b,
  never inlined. Closed (negative).
- SPECULATIVE: **Daggerfall's operand rules (10.0a):** "Watcom 10 never folds a pointer load into an
  add"; the left operand goes first when its tree has at least as many nodes. (Its slot-order rule
  failed on 9.5b, iter 73.)

Undecided by the human (raised 2026-11-19 and 11-25): whether generated asm stand-ins may count as
matched (Theme Hospital does), and whether a patched compiler with register-choice pragmas may be used
(Daggerfall did). Both would change what PROGRESS.md's "byte-identical" means.
A concrete case since 2026-12-24: cars_menu is a MATCH (279) with one C-level stand-in, an empty in-line function declared
`#pragma aux f = "" modify exact [ebx ecx]` and called at the top of its first loop. It emits no byte and changes nothing at run time, but
it is there only to steer the register choice. Text ready: .work/vfast/keep/cars_menu/ww_exact.c. src/ww.c has the
version without it (5 rows). The human, 2026-12-24: "leave it out for now".
Settled the same day: cars_menu is a MATCH (285) without the function (findings/compiler.md "cars_menu: the MATCH"), so this case needs no decision.
