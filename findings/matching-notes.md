# Why the source is written as it is

Notes on getting the same bytes out of Watcom 9.5b, moved here from the source when it got readable names (from 2026-12-25).
The functions are MATCH: what is described here must stay in the code, however odd it looks. Names as in `src/game`; addresses
are WW.EXE's.

## Declarations (src/game/globals.h)

- `p2offset` (engine_sound.c): dword stores at 0x1799c/0x179ba
- `race_class` (places.c): signed: the game's loads are movsx (0x1ce7d, 0x1d120)
- `ents` (sprites.c): 0x73938; the 9th slot is the car-select box (cars_menu)
- `menu_text` (menu.c): menu item names, 0x3c apart, from 0x7bc3c
- `race_engine_s` (menu.c): race_engine seen as short in another game source file
- `duck_level` (menu.c): pointer_left declared above
- `arr16` (race_setup.c): 0x6AA90: per-vehicle state shorts (0x68 stride)
- `order_a`, `order_b` (race_setup.c): 0x7D7CC / 0x7D7E0: start order tables
- `grid` (race_setup.c): 0x70720 (indexed table)
- `face_files` (race_setup.c): per-player 12-byte DAT file names
- `link_edition`, `upgrade_lock` (car_select.c): car_locked[] is declared at 2536
- `scales_text` (car_select.c): 0x6e5b0: scalep's source, one entry per countdown step (0x1a8c5)
- `hits_target` (car_select.c): 0x7eda0: the deathmatch hit target (0x1bcfb, 0x1bd03)
- `v7b6df` (car_select.c): 0x7b6df: byte 3 of the 12-byte cfg control records (0x1b392)
- `no_joy2` (car_select.c): 0x7712c = cfg_setup + 4
- `fade_pal` (car_select.c): 0x7d854 (main_pal is declared at 3095)
- `duck_face_alias`, `digger_face_alias` (car_select.c): 0x7ec6c / 0x7ec70: read as words here; elsewhere they * are dwords multiplied by 0x98 (0x2b912, 0x2b950, 0x328a3)
- `scores` (car_select.c): 0x77758: two rows of 0x450 bytes = 24 records of 0x2e * (the second row 0x77ba8 is +0x450)
- `cur_score` (car_select.c): 0x7d8a8: record pointer, set here and at 0x1d8a8
- `ctl_names` (car_select.c): 0x77432, inside cfg_setup (0x77128 + 0x30a)
- `pad_one`, `pad_two` (car_select.c): 0x77128, 0x7712a: shorts inside cfg_setup
- `my_points` (scores.c): 0x7ed5c: the score of the run just finished
- `menu_rows` (scores.c): 0x7bc00: the menu rows indexed from 1, menu_rows[1] == menu_text (0x1d579: * mov ebp,0x3c + add ebp,0x7bc00 is i*0x3c + &menu_rows[0]; spelling it * &menu_text[(i-1)*0x3c] gives mov ebp,menu_text and 38 diffs)
- `com_port` (link.c): the COM port number: index of comports, com_open's ECX arg (0x1dc2e: WCC's 4th parameter)
- `modemdial` (link.c): 0x771bc, between modeminit and modemhangup (0x40 apart)
- `phone` (link.c): 0x7ebdc: the number to dial
- `frame_began` (main_menu.c): 0x7e724: ticks at the start of a frame (0x1eadf)
- `credits` (main_menu.c): 0x632f0: "PROGRAMMING AND DESIGN", ...
- `cboxes` (main_menu.c): 0x7b198, used from [1]
- `shots` (karts.c): 0x7F2B0, 0x22 bytes each
- `scalep_add` (files.c): scalep as an int: `add [scalep],eax` (0x2814f)
- `ctl_left_v`, `ctl_right_v`, `ctl_up_v`, `ctl_down_v` (results.c): written by the keyboard handler;
- `savedir` (startup.c): 0x7c158: directory prefix of the save files

## serial.c

**`crcupdate`**: `comb_val` must stay `static`: Watcom's -oe puts the function inside `net_send` only while its body has a store of its own, and the game's
`net_send` 0x2dc38 calls it.

**`com_open`**: the divisor's low byte and the IRQ mask are locals of a block; `mcr &= ~0x1b` is on an unsigned short (the `cwde` 0x1045d); `iir` is used again for
`mcr | 0x0b`; and the two `_dos_setvect` calls are an if/else (the vector is loaded after the choice, 0x104ae).

**`com_getc_x`**: `com_getc` under another name, for the places where the game calls it: -oe cannot put a function inside that it does not see.

## screen.c

**`drawsprite_clip`**: `last` and `k` are never used, but the declaration of the volatile gives the game's `sub esp,4`; a store in it would be too much. The compare has `(h - 1)`
written out and the clipped part goes through `new_var`.

**`screenshot`**: the order of the declarations puts `pal` and `lineptr` in the game's stack slots: `palbuf` late, `line, hdr, name, lineptr, pal, digits, q, n, len, j, i, v, x, run,
palbuf, y, hp, f`. `n` is an int that itoa gets as a short; `hp` is set with the other pointers; the palette is shifted through `q`, so `pal` does not move; `fputc(line[x++], f)`
counts before the call.

## menu.c

**`menu` 0x155c0** (names from before in brackets). The counters are ints. `pointer_y` (sy) is computed twice. The loop over the rows runs from 1 over
`menu_rows` and has a variable of its own, `line_y` (y2). All exits but the two for errors break to one end. The third `strlen(ROW(1))`, into `tmp`, is
never used (0x158d3). After "down" the game goes on to test "up" (0x1637d falls into 0x1638a). `ents_show` gets `mowers`, not `place` (0x15edb, one push
down), and `msgbox` of the sponsor the y from the caller (0x15fad `movsx edx, word [esp+0xc8]`; `engines_menu` gives 0x4e, 0x168cd). Two variables are
shared: `j` is the y of the chat line (0x15ac6 keeps 0xb4 in a register because of it) and the counter of step 4; `tmp`, a short, is a length,
the saved `page_draw` and an x. `half_w` is `center_x(width)` written out: the 320 is loaded before a block boundary (0x15784). `two_karts` is at slot 0xb4.
`MATCH_CUT` ends a basic block, and `MATCH_KEEP` gives a variable the weight that puts it in the game's stack slot; what the original had there is not known.

**`engines_menu` 0x167d8**: the last choice between `chosen` (edxv) and `kept` (t) is made in a local of its own, so `chosen` stays in EDX and needs no
stack slot (0x16915); the `MATCH_CUT` after it is a stand-in, and the stores to the controls stay below it (0x16933).

## The kart records

`karts[]` (0x68410) was in the source three times: as `cars[]` (0x68420) and `carv[]` (0x68400) too, each with its own idea of the fields. One structure
gives the same code (2026-12-25) but for two places: `race_run` reads the bits of `fe0` as a byte, and `players_project` reads `f64` as a pointer
(`self_project` wants a cast there). So `cars[i].fXX` in older notes is `karts[i]` at XX + 0x10, and `carv[i].fXX` is `karts[i]` at XX - 0x10.

## Names of the fields

`structs.h` has the offset of each field, so `f3c` of a kart in the findings is the field at 0x3c there: `skid`. `tools/fields.py STRUCT` lists where the
fields without a name are used, `tools/fields.py -r LIST` gives them one.

# The notes as they stood in the source

Moved on 2026-12-25, word for word; field names like f5e are the offsets.

## sound.c

**`music_jingle`**: no code; cuts the block, see the note

**`music_jingle`**: MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE.  Here it keeps the inlined loop argument, a zero, ahead of the stores (`xor edx,edx` 0x11885). Inside music_start itself the cut breaks the callers that pass 1.

**`music_jingle`**: music_start(s, 0) as the game has it at its four sites (0x11885, 0x2b697, 0x2cad8, 0x2e728): both arguments are ready before the first store, so a block ends there, and it does not at the sites that pass 1. The `if` leaves no code. A macro or a second function in 1994 is SPECULATIVE.

**`save_config`**: called, not inlined: the game calls 0x341d8

**`voices_reset`**: MATCH (iter 116, wcperm.py): the -1 constant goes through a local assigned before the `if` (`new_var = -1;`, not an initializer - iter 94's `int m = -1` propagated and kept EBX/EDX swapped; the separate earlier assignment gives the game's EDX/EBX at 0x11b1e). Was differs: 4 rows (iter 94 vbatch 7 spellings, all 4; store order does not move a constant's home).

**`voices_load`**: MATCH (2026-12-23), no stand-ins: the sample pointer is built in a local in two steps (`p = voicedata; p += offs[..]`), which gives it more savings than the priority counter, so it gets EBX (0x1202c) and the counter ECX.

**`sounds_load`**: The second loop's name pointer is the explicit `nm`, declared before i/pri and set after the MOTOR.VOC read: with `names[i]` the compiler's own pointer took pri's slot (0x168/0x16C swapped).


## places.c

**`track_setup`**: no code; cuts the block, see the note

**`track_setup`**: MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE.  Here the loads of y, x and track then keep the source's order (0x124ea-0x124f6).

**`car_laps`**: no code: one more use of the sum, which puts it in the register the game's cmp has first (redcat's lever)

**`car_laps`**: MATCH (2026-12-23): the lap cap goes through a local, `last = nlaps + 1`, copied once more (`k = last; last = k;`: no code, one more use), so the allocator serves it before the lap: the game's `cmp edi,eax; jge` 0x12ee0 with both loads in place. The 21 one-line spellings tried before could not reach it. The laptimes index is a block-local `int k` (0x12c0f), the backward score2 is `(lap - 1) * ncells` (the shared imul tail 0x12e1e takes lap-1 in EDI).


## race_screen.c

**`draw_status`**: no code; cuts the block, see the note

**`draw_status`**: MATCH (2026-12-23): sprptr through a local (9 rows -> 4), and after the one-player name's strcpy a block cut and buf through a local, so print_at's arguments are set up after the copy (0x13123, 0x13133). Findings/compiler.md "The scheduler's rule"; the cut reproduces a block's end, not a known source.

**`frame_draw`**: asm 0x375cd: pushal..popal, no arguments, reads pcx_src; every register survives


## sprites.c

**`datopen`**: the data file (readdat, datsize and seekdat are inlined into callers before and after them)

**`ents_init`**: the menu pointers (0x73938)

**`ents_init`**: The game CALLS readdat (24 sites), seekdat, telldat and datsize (11-12 each) everywhere; defined above, -oe would inline their bodies. Later sites call them under another name (same symbol), which -oe cannot inline.

**`ents_show`**: MATCH (2026-11-27, 7 rows -> 0). Three things did it: - `int m = n; int a = animate;` - the two spilled parameters read through local copies, in that declaration order. Parameters spilled in place sat n [esp+8], animate [esp], w temp [esp+4]; the copies get the game's n [esp+4], animate [esp+8], temp [esp]. `int a ..; int m ..;` is 5 rows, one copy alone grows the frame 12 bytes (.work/vbatch/ents_show3.py). - `continue;` after spr_draw_scaled(): the game's `jmp 0x146bd` 0x145c3 to the loop tail. It was read as the compiler skipping two dead `sel == -1` blocks; it is a statement (9.5b never derived it - the else arm stays, the game re-tests sel at 0x14623/0x1468d). - `w * h * frame`, not `frame * (w * h)`: with the continue in, the product's operand order picks `imul ebx,edi` 0x14409 (.work/vbatch/ents_show4.py; `(w * h) * frame` is the same bytes). Whether the game's source had the two copies or something else that orders the slots, the bytes cannot say. What did not move the slots: declaration order, `volatile int sl[]` (frame +12), an explicit local for the temp, parameter renames, dead early references to n/animate. The braced `if (..) { two = 1; } else { two = 0; }` gives `mov ebx,1`/`xor ebx,ebx` and the loop shape (jmp to the bottom test, one epilogue).


## input.c

**`chat`**: MATCH (2026-12-24). Each of these was needed: strcpy(blank, mine) before the four start values, in the order x1, y1, x2, y2; spr_y = 10 after center_x in the first line only; net_key's result in a short of its own (q), compared after keys_in is read; n2 > 0; n1 = 0 before the redraw after Enter. The declaration order is one of several that give the game's frame (found by tools/wcc95/slotsearch.py --heat), not evidence of the original's order.


## race_setup.c

**`grid_place`**: through i, loaded before the count (iter 107 astperm: 4 -> 0)

**`grid_place`**: differs (4 rows, 324 bytes = the game's length; 22 rows are the masked-fixup artefact [reg - @]/[reg + @]): the a <= 1 arm loads pts first, the game f06 and n first and pts last (0x16d8b-0x16d9a). Iter 102 vbatch 8 variants (.work/vbatch/grid_place.py): the other five orders of the three stores cost 5, 5, 7, 12 and 12 rows, so the written f1a / f10 / f5e is the closest of all six, and dropping the `(int)` cast, moving the f1c store last or an explicit `short nn` for curline->n emit the same bytes as this - the pair swap is 9.5b's schedule, not the source's. All 6 orders of the three stores, f1c stored first, f1c re-read as the index, *(int *)curline and permute.py (20 rounds) leave it. Iter 37 rewrite (58 -> 26): named fields instead of WS/WI absolute addresses (the game addresses players[] through fixups), curline itself as the trkline pointer (the game caches it in ESI and stores it once at the exit), and the inner refresh works on players[a] (0x16e0b `mov edx,eax`) - the old C used players[a - 1] there.

**`duck_check`**: cnt is 32-bit: `cmp ebx,ecx` 0x16eec against the cached nplayers

**`duck_check`**: MATCH (iter 36): nplayers is the working variable (no local copy); the game caches it in SI across the function, which is what the old `n` local imitated.

**`grid_random`**: no code; ends the block, see the note

**`grid_random`**: MATCH (2026-12-23): 24 of the 26 rows were race_load's switch table behind our function, because drivers_reset, faces_load and shadow_text stood elsewhere in this file; they are now in the game's order. The other 2 were instruction order (0x16f2f); the block cut before the compare is a stand-in for whatever ended the block there.

**`drivers_reset`**: stand-in, no code: dx weighs two uses more in 1994

**`drivers_reset`**: 0x16f90, 1076 bytes: pre-race player reset (net branch first). MATCH 2026-12-23. `dy * 2` on a short pointer (STRONGLY SUPPORTED): only `(x << 1) * 2` gives the game's `imul edx,edx,4` (findings/compiler.md). `j = 0` is added to the eight f0e values and to the first f0a: the loop variable of f28/f30, reused. f14 = |finish_x - x| is read back in the race: f00 (3 or 4) picks the direction, and f14 counts down by 4.

**`faces_load`**: MATCH (2026-12-23), from 97 rows, no stand-ins. The earlier versions had the compiler's output written into the C (byte cursors, `q += 10`, a local q). What the source says: the global setp is the cursor itself over 8-byte entries (EBP, with its dead load 0x173d1 and the store at the end); the save area at 0x74190 is faces[9], the spare tenth record (only the same array keeps the store 0x1749f before the load 0x174a5); the tables are plain indexing, and the 0x7b448 loop has a frame counter of its own (m). The old notes on three wrong data addresses (iter 59) and on the win frames that a restarted n left 0 (2026-11-22) still hold: the two 0x7b378 loops share n.

**`shadow_text`**: centered double-print (0x17888)

**`race_load`**: no code; ends the block, see the note

**`race_load`**: asm 0x36f55: 0x6400 bytes from page_src to A000:7D00, four writes per video byte with the map mask rotated 1,2,4,8 (0x36f6c-0x36f88, findings/video.md)

**`race_load`**: Data addresses through linker symbols, never bare numbers: the hybrid links DGROUP at 0x60000 but DOS/4GW loads it elsewhere and moves only what carries a fixup, so `WI(0x6e6e0 + edx)` wrote the place-icon table at the raw link address while overlay_draw read the relocated one (QUESTIONS 25).

**`race_load`**: Race-start setup (0x17928). MATCH (2026-12-23): numbuf (declared first, esp+0) goes to itoa directly, race_song is read into a local before fread's other arguments (0x182b2), and a block cut stands before `myplayer = mp`; the cut is a stand-in.


## race_menus.c

**`pal_flash`**: the parameter itself: a local for it lost the game's `mov esi,ebx`

**`pal_flash`**: palette entry copier (0x182d0), used by the bonus menus: when a4 != 0 copy 3*a3 bytes at dst + 3*a2 from palbase + a5 + 3*a2, else self-copy from dst + 3*a2 (the callers "flash" entries); callers pass a5 = cup_pal base. CORRECTION: the earlier "dead code, no reference anywhere" note was WRONG, xref.py finds ~22 calls inside cup_menu/zone_menu; it is a real call in the game's bytes (-oe does not inline it). MATCH (2026-12-23): a3 is a short and is multiplied in place, `a3 = a3 * 3`. That is the game's `mov esi,ebx` 0x182d4 before `imul esi,ebx,3`; a local for the product (about 30 spellings, iter 16-110) folds the copy away. a4 is a WORD in the game (`test cx,cx` 0x182e9), which is why the prototype says short a4: all ~24 callers pass 0/1 literals.

**`cup_menu`**: the bonus-races menu (0x1832c), called from 0x1bdd9 / 0x20063. Shows " PLEASE SEE MAIN MENU TO / FIND OUT HOW TO ORDER / THESE EXTRA RACES. " over the intro screen, loads SBn.PCX (B-prefixed when cup_offset != 0) and puts each PCX's palette tail (offset size-0x300) into cup_pal; race_cup picks the race (1..3), cup_race the sound card (1..5); netgame 1/2 exchange keys via net_key. Returns with next_pal = the worked palette and escaped set when the player enters (btn_go) or navigates out. MATCH (2026-12-23): rewritten from the game's code. The input block stands in both netgame branches, net_key and its error box once after them. After a push the offsets are 4 higher, which had hidden which flag is which: a remembered cup (cup_race_kept) sets s350 (0x187b7), so the menu goes straight on to the cup choice; the cup's highlight blinks with s360 and s358 (0x18f8a). s364 and s354 are cleared after `dac_count = 1`; the compiler moves the stores up to 0x18f37. The `{ short c = x; x = c; }` self-copies make no code: they are stand-ins for the use weights that order the frame, like the declaration order.

**`zone_menu`**: esp+0x300: "(B)SBCS.PCX"; 0x28 = the game's frame (flash at esp+0x328)

**`zone_menu`**: the bonus-zones menu (0x193a8), called twice from fn_1f858 (0x20286, 0x2049e). Same shape as cup_menu but the selection is a zone number zone_choice (6..0xb, wrapped at 0x19aa5/0x19b23) and the PCX is one file, "BSBCS.PCX" when cup_offset != 0 else "SBCS.PCX", read from the dat at size-0x300 into the palette zone_pal points at. Navigation is through ctl_left/ctl_right (also fed from the cfg bytes left_key_down/right_key_down and from the peer's keys_in bits when netgame == 2) instead of ctl_down/ctl_up; the entry voice for a bonus zone is 0x1a plus showlines(3) when upgrade_lock and zone_choice > 7. Exits set next_pal = the worked palette and escaped = 1, except the btn_go entry path, which returns without them. The wait at 0x199c7 is wait_or_key's body, which the game has inline here (no call to 0x14c7c anywhere in this function). MATCH (2026-12-23). The input block (player_keys to the go_key_down test) stands in both netgame branches, as the game has it: with it once in front, the constant 20 took EBP, where the game keeps v7ebc0. zone_pal is read into a local before datfind; pal_6bit is called through its alias.

**`ctl_label`**: the car-select screen's control label (called from 0x1a437)

**`class_set`**: no code; ends the block

**`class_set`**: self-copies: weight for `sel` in the allocator, see the note

**`class_set`**: The game's jump table is at 0x19da8 (index race_class-1) and reads [0x19e02, 0x19e37, 0x19e6f, 0x19dde], i.e. the case bodies are emitted for race_class = 4,1,2,3 - which pins the labels (findings/classes.md). MATCH (2026-12-23): the allocator oracle asked for a heavier switch value: race_class in a local with three self-copies and a block cut gets EAX (0x19dc2), and the AMATEUR line number goes through a short. Self-copies and cut are stand-ins.

**`class_set`**: the class line, score bonus and 0x7e730 index for the race (called from 0x3039e)


## car_select.c

**`classes_menu`**: no code; cuts the block, see the note

**`classes_menu`**: Five rows into menu_text with menu_kind = 6 (menu()'s cursor style); KID MODE is not a row in a net game and the count passed to menu() drops to 4 with it; a two-player or net-voice game goes straight to TIME TRIAL; two_race 2 offers only the first three rows; the KID MODE help goes into the msg1_alias line array, 9 lines 0x3c apart (findings/classes.md, findings/menus.md). MATCH (2026-12-23): two block cuts, `if (v) ;` (findings/compiler.md "The scheduler's rule"): the stores to race_class and kid_mode stay above the eighth string's copy (0x1a054-0x1a05d) and showlines' 9, held in the dead `two`, above the ninth's (0x1a06b). They reproduce the block ends, not a known source.

**`classes_menu`**: the class / game-mode menu (called from 0x1bd3c, cars_menu)

**`laps_menu`**: Three rows into menu_text with menu_kind = 0xd and the cursor on row 1 (menu_choice = 1); menu() returns a 1-based row and rows 1/2/3 are SIX / EIGHT / TEN laps. A two-player or net-voice game does nothing here; with the KID MODE engines locked (kid_mode != 0) the race is 3 laps with no menu, and so is a TIME TRIAL (race_class == 4) outside two_race (there nlaps = 6); in two_race only the player-index-1 pass shows the menu, and it drops out in a net game with net_error set.

**`laps_menu`**: the lap-count menu (0x1a148), called from cars_menu at 0x1bd4b

**`cars_lock`**: the setup call made just before cars_menu (0x1a2f8; called from fn_1f858 at 0x1fd7a, 0x201fa and 0x20478, each immediately followed by a call to cars_menu). It clears the eight ints at car_locked through the clib filler and, when the net/local condition holds, sets slots 0, 1, 5 and 6 of that array to 1 (0x1a334, 0x1a33e, 0x1a348, 0x1a352). fill_ints is not a module start: the clib module `__stos` is at 0x430be (libmatch, 165 bytes) and this is its dword path 0x39 bytes in, taking eax = destination, edx = value, ecx = dword count - the game loads those three at 0x1a2fa-0x1a306 and leaves ebx alone.

**`cars_menu`**: --- phase 4 (0x1b9b5): the confirm animation, a four-stage machine in `stage` (0x1be13).

**`cars_menu`**: 0x1b7de, unconditional at the arm head (cx = 2, loaded once at 0x1b7b5; the arm's only entry is table slot 0 of jt_1a360, nothing jumps to it)

**`cars_menu`**: left turns the karts first (move 1) only after a right (f144), right only after a left (f120): 0x1b5a0 `cmp [esp+0x144],0; je` and 0x1b629 `cmp [esp+0x120],0; je` skip the move when the flag is 0. Written `== 0` until 2026-11-22: the first right counted frame 2 down past 0, and img[-1] (0 at 0x73c04) crashed the port's PLAYER TWO screen.

**`cars_menu`**: 0x1ae5d: the selection box (iter 60, found by nmrefs' spr_draw/spr_h count)

**`cars_menu`**: 0x1ac8c: both arms unpack the other machine's keys. The compiler lifts what the two have in common over the test (0x40 .. 4, last first) and joins the arms; & 1 and & 2 stay below it because one arm takes them through a byte.

**`cars_menu`**: --- phase 3 (0x1aae0): the input frame loop. The cursor moves only while nothing is sliding; a locked car clears the confirm control (0x1ac0e, 0x1b461).

**`cars_menu`**: --- phase 2 (0x1a85f): the name and description of the car under the cursor, while the bottom row's frames run up to 6; car_at turns the cursor's grid point into a car id.

**`cars_menu`**: --- phase 1 (0x1a637): the ten frames of each icon alternate until every ent slot of the nine has a frame past 3 (0x1a783, 0x1a7a0); the two box sprites are the pbase / pbase+1 pair.

**`cars_menu`**: differs (431 rows, was 499: `cd15c` and `slide_up`/`slide_dn` are shorts - the game compares them `cmp word ptr [esp+0x15c],9` / `cmp word ptr [esp+0x130],8`; `short slide_up, slide_dn` on their own is 521, with cd15c 476). Near miss at +8 (6684 vs 6861). The statements are in the game's order - with the `disp(%esp)` and the relocation bytes masked, 72 % of the disassembly rows agree - but Watcom gave our 26 spilled scalars a permutation of the game's 27 slots and kept one local the game spills in a register, so the frame was 4 bytes short. Probe recipe: QUESTIONS.md 5. Frame: 3 char[0x50] at esp+0/0x50/0xa0, short[8] iconx/carstat at 0xf0/0x100, scalars 0x110-. Not reachable (the byte-mask block 0x1aca4-0x1ad1d, listed here before, matches since 2026-12-24): the game's `test ax,ax` after its own word store (store->load forwarding), and `short stage` for the `switch (stage - 1)` subject (game `cmp ax,3` 0x1bba6): 476 -> 483. iter 60 nmrefs pass - two BUGs, both invisible to every row count: (1) the block at 0x1adf0-0x1ae5d draws the selection box - `spr_h = 0x1c` (0x1ae4f) and `call spr_draw` (0x1ae5d) after the sprptr store, which our C never had (nmrefs' `game more spr_draw / spr_h`); (2) the caption goes to print_at(capx, capy, buf1, 0): 0x1a5c6 `movsx eax,cx`, cx = the centred (0x140 - 8*strlen(buf1))/2 computed at 0x1a456-0x1a46b and kept live by `mov ecx,eax` 0x1a4a9 - our C passed x2e, so WCC dropped the whole division. Rows 476 -> 433 (6732 vs the game's 6861), and our frame is now the game's 0x17c because capx is spilled. Same-shape items: the six `game only menu_rows` against our three menu_text are the game's row-pointer base (`mov esi,0x3c; add esi,0x7bc00` 0x1a8de, `add ebp,0xb4` 0x1a8e4 = menu_text + 2 rows, findings/scores.md; `#0xb4` is that end); `#0x24` (game) and `#0x54` (ours) are the ents byte-offset bounds of the same 4- and 7-iteration loops (0x1aa70 `cmp eax,0x24` jg -> 4 records, 0x1af8a `cmp eax,0x60` jne -> 7); the one extra `in ents` is the game's `cmp` after its `inc` (0x1aa59) where 9.5b reuses the flags of its own add; the two extra btn_hop are the dead zero store 0x1ab34 (buttons_poll 0x377e0 writes it, then 0x1ab55 overwrites it) and the store->load re-read 0x1ad23; our extra cur_player/shoot_out touches and the missing keys_in touches are the documented byte-mask block (0x1ac8c-0x1ad1d). iter 67 hand-checked the 8 switch-table arms of jt_1a360 (0x1a360, arms at 0x1b7d7..0x1bc55) with `tools/wc/fixsites.py ww .work/src/WW.OBJ --arms cars_menu`, which now prints the two blocks side by side: ONE BUG - `case 0` of the carstat slide switch must store `ents[i].frame = 2` at the arm head (0x1b7de, unconditional: the arm's only entry is that table slot, and cx = 2 is loaded once at 0x1b7b5 and reused for the arm's `carstat[i] = 2` at 0x1b80f; `case 1`'s `frame = 6` was already there). The other 7 arms are same-shape: every one differs only in the `[disp(%esp)]` number, and the slots pair on the same variable (col0x game 0x16c / ours 0x168 written 0x2e at 0x1a46d / 0x1a46b and 0xec at 0x1a605 / 0x1a90c; curgx 0x174 / 0x160 written 0x1a574 / 0x1a572; curgy 0x170 / 0x15c written 0x72 at 0x1a513 / 0x1a511; row0y 0x12c / 0x148 written 0x3a at 0x1a478 / 0x1a476), the documented slot-permutation dead end. Rows 433 -> 431; RACETEST OK. MATCH (2026-12-24), rewritten from the listing (256 -> 5 -> 0; the row counts above are from before). The last five rows were two things: `blink` is an int whose reset stands in front of the print_at calls (they use EBX and ECX, so it gets EDI), and i is also the player number of the two input blocks (one variable fewer, and the 3 of 0x1a783 stays an immediate). The order of the declarations gives the stack slots; it is one that fits, not known to be the original's (findings/compiler.md "cars_menu: the MATCH"). A fifth behaviour error went with it: a net game does not come to the locked-car nag and the taken-car check (0x1b27a jumps to 0x1b52e). The three name-row loops have their own short row variable. Four behaviour errors were in it: the slide animates all eight icons (0x1af8a, not seven as said above); F1 in a net game shows the help to the player whose turn it is (0x1b05b `jne 0x1b2dd`), it was the wrong way round; the wait after that is delay(0x46) (0x1b1a5 keeps the first `ticks`), ours compared ticks with itself and never ended; the net input block clears all eight controls (input_clear1, 0x1ab34). The helpers since, delay, center_x, frame_wait, input_clear1/2 are inlined.

**`cars_menu`**: 0x1c0f4: the F1 controls screen, arg1 = a caller buffer

**`cars_menu`**: the "CHOOSE VEHICLE" screen (0x1a380-0x1be3b, 6861 bytes: the module's largest function). Frame, phases, globals and the two jump tables that sit in the gap before the function (0x1a360, 0x1a370) are in findings/car_select.md.  The 9th struct ent slot (0x73998) is the selection box: the words the notes called carbox_x / carbox_y are its x and y (0x73998 + 0x64 / + 0x66 = 0x7399c / 0x7399e, set to 0xec and 0x8e at 0x1a58f, 0x1a598), and the neighbours 0x739a0 / 0x739a2 are its f8 and frame, cleared at 0x1a5a1 and 0x1a5aa (CONFIRMED: the 0x73938 base and 0xc stride with the field displacements every other ent write uses). The walks that run past the eight cars - 0x1a792 `cmp eax,0x6c` and the f2 latch at 0x1b96f - cover that ninth record.

**`grid_shuffle`**: differs: near miss, 196 bytes (the game's size exactly), 10 instructions off (13 before fndiff folded the masked-fixup rows, GOTCHAS iter 16/39), all but two of them one same Watcom choice: it keeps a constant 0 in edi across the loop (`push edi`, `xor edi,edi`, `cmp two_race,di`, `mov edi,ebx`, `mov edi,edx`) where the game materialises each zero (`cmpw $0,two_race`, `xor ebx,ebx`, `xor edx,edx`). Every statement, jump and loop bound otherwise agrees byte for byte; 13 C shapes (declaration orders, `register`, goto vs break vs continue, do/while vs while; k1-k4 in analysis/shapes/SHAPES.C) all give the same 13. Same family as QUESTIONS.md 2 and 3, and as iter 23's netkeys_out (ours homes a long-lived value in a pushed register where the game rematerialises the constant: here 0 in EDI with `push/pop edi`, the game `cmp word [two_race],0`, `xor ebx,ebx`, `xor edx,edx` and no EDI in its prologue). The 10 rows today (fndiff, iter 63) are that class - `push edi` 0x1be3f, `xor edi,edi` 0x1bead, `cmp di,[two_race]` 0x1beaf, `mov ebx,edi` 0x1bed1, `mov edx,edi` 0x1bed3, `pop edi` 0x1befb - the one EAX/EDX choice at 0x1be6a (`mov ax,[myplayer]` + our store 0x1be70 vs the game's `mov dx` and its store at 0x1be75) and the game's `nop` 0x1beff. The masked-fixup rows (`[eax*2 - @]` vs `[eax*2 + @]`, GOTCHAS iter 16) were 3 of the 13 before fndiff folded them (iter 39). Behaviour pass (iter 63), 1 item: the one-sided jump-target block is SAME-shape - the game runs the two retry loops on ONE head, 0x1beae, so all three of its retry jumps re-read `two_race` first (the rand range retries 0x1bec2 `jl 0x1beae` / 0x1bec8 `jg 0x1beae`, and the duplicate found in the grid scan 0x1bee0 `je 0x1beae`, which skips the store 0x1beed and the post-increment 0x1beec, so the same seat cd is drawn again); our build jumps back to the rand call 0x1beb8 or to the bottom test 0x1bef5 `cmp cx,7; jle 0x1beaf` and also leaves cx alone, so every retry is the same. The only extra effect in the game is re-reading two_race 0x1beae, dead: nothing between the test and the call writes it and 0x43088 is the clib rand. refs 13/13 same, no one-sided const. MATCH 2026-11-27 (10 -> 0, .work/vbatch/fn_1be3c2-3.py): that "same-shape" verdict was the source. The three retries are `goto retry` to a label at the top of the while body (the two_race test 0x1beae) - no do-while around rand, no `goto again` past the store (4 rows: the EDI zero register and the second loop head go with it). `continue` would land on the bottom test (9 rows, 200 bytes). Last 2 rows: `seat = 1;` written before `grid[0] = myplayer;` (the game's `mov eax,1` 0x1be70 between the load into DX and the store).

**`grid_shuffle`**: the start-seat shuffle (0x1be3c-0x1beff), called from fn_1e2e4 at 0x1e5b9 and from fn_1f858 at 0x1ffee and 0x202c9. grid[0..7] (short) is filled with eight distinct seat numbers: [0] = myplayer, [1] = player_two when a second player takes part, the rest from rand() (single-player) or counting up with wrap (two_race). LIKELY: the calls and the stores.

**`duck_targets`**: no code: one more use of cnt

**`duck_targets`**: no code; cuts the block, see the note

**`duck_targets`**: MATCH (2026-12-23): a block cut after `n = nplayers` puts that load first (0x1bf04), and one more use of cnt and of val (a self-copy, no code) gives n SI and both of them CX. Found by a search over 8 places, 78 tries.

**`duck_targets`**: per-player setup (0x1bf00-0x1bf7d), called from drivers_reset at 0x17098. The stores are CONFIRMED (players[i].f64 = 1 and players[i].face = duck_face_alias for the first duck_level + 1 rows, max 0x15, and digger_face_alias for the rest, i = 1..nplayers); what the two values mean is SPECULATIVE.

**`fade_out_screen`**: 0x1bf80, 20 bytes: the palette now on screen into screen_pal, then fade it out (callers 0x1ffa9, 0x200a9 in main_menu). No `jmp` at the end: the tail call is a jump to fade_out, whose entry block the compiler emits right here (fade_out is defined after pic_show, see there), so the jump goes to the next instruction and is dropped.

**`date_text`**: The loop's destination pointer is a second local (EDX/EDI) that the game re-arms from `s` (EBP) after the strcat and on the back edge; with one local both loads fold into the loop head.

**`date_text`**: 0x1c994: today's date as the record stamp "DD MON YYYY" (the defaults read "01 SEP 1994"). The month table (mth) is the game's 48-byte const at 0x10154 ("JAN\0FEB\0..."), indexed by the month minus one; every address step below is CONFIRMED from the listing. The loop tail (0x1ca83-0x1cac1) is entered twice, first with the itoa buffer in esi.

**`date_text`**: 0x43164

**`date_text`**: Watcom's _dos_getdate 0x43164: INT 21h/2Ah (DOS Get Date; 0x43169 `mov ah,0x2a`) into a 5-byte struct dosdate_t (stores at 0x4316d-0x43179: word [p+2] = cx, [p+1] = dh, [p] = dl, [p+4] = al). Its sibling 0x4317f is _dos_gettime (AH=2Ch).

**`score_row`**: 0x1cad0: points cur_score at record `rec` of table group `which` (1, 2, 3) for the current row race_cup + cup_offset; group 2 starts +0x170 = 8 records in, group 3 at +0x2e0 = 16.

**`help_screen`**: 0x1c532: the game recomputes the record (0x1c524-0x1c52c) into ESI and puts this +0x46 name in EDX, then makes ESI the +0x38 name (q)

**`help_screen`**: 0x27920: called with 0 wherever f278c4 is

**`help_screen`**: the F1 / controls help screen (0x1c0f4-0x1c88b, 0x798 bytes), called from cars_menu at 0x1b2df and 0x1b415. Frame: sub esp,0x3d4 = twelve 80-byte slots (esp+0x000..0x3bf) plus five dwords (esp+0x3c0..0x3d3); rows[0] and rows[9] are never touched, rows[10] is the two-line centred buffer and rows[11] the itoa target. `0x1c66c`, reached only by the jbe at 0x1c660, is a jump target inside it (findings/scores.md).  The six control names come from 84-byte records at 0x77432, six 14-byte strings per player (+0, +0xe, +0x1c, +0x2a, +0x38, +0x46), which is empty in the image and filled at runtime (ctl_setup 0x14b00). `vals[3]` (esp+0x3cc) is the player index, 0 in a net game (0x1c102); `vals[0]`/`vals[1]` hold 0, 1 or 2 picked from ctl_device, pad_one and pad_two/no_joy2 (0x1c183-0x1c1ea), and `vals[vals[3]]` picks which of the two applies to this side (0x1c57a, 0x1c64f). findings/menus.md has the levels and the screen's layout.  differs: 8 instructions, size now the game's 1944. iter 38: both control-name chains are `switch`es with `case 0: case 1:` (the game's unsigned `cmp eax,1; jbe` + `cmp eax,2; je` + `jmp`), and the two-player one sits in the else of `if (netgame == 0)` with the name pair written twice: the compiler cross-jumps the copy, which is the game's shared block before the netgame test with the `jbe` back into it (0x1c542, 0x1c58b): 67 -> 18 -> 14. iter 46 (14 -> 8): the third centred line is `t = (int)strlen(rows[10]) * 8; x = (0x140 - t) / 2;` - the temp puts `lea edx,[ecx*8]` before `mov eax,0x140` AND sinks `xor ecx,ecx` before the spr_y load like the game (0x1c35c, 0x1c37a; the same expression inline at the other three sites already matches); MATCH (2026-12-23), from 8 rows: the print loop's row is `q + 80 + (i - 1) * 80` with q set in the body, which gives `mov edi,esp; add edi,0x50` after the loop's entry test (0x1c715); and the wait loop has a self-copy of t (a stand-in: t gets EAX and the difference EDX, 0x1c826, the same as intro's 0x35162).

**`wait_box`**: 0x1c88c: the same palette-page flip and tick wait as modem(), around msgbox. Nothing in the image refers to it: no E8/E9 rel32 target in the code object and no absolute dword for it in either object (scan, see findings/menus.md), so it is dead code the linker kept. Rebuild byte-identical, fixups included.

**`pal_out`**: 0x1c968: saves the palette over screen_pal and calls fade_out, setting 0x88bda. Also unreferenced in the image (same scan as wait_box). Rebuild byte-identical.

**`enter_name`**: 0x1cb44 (enter_name): the name-entry screen. arg1 = the name buffer (EBP), arg2 = the heading printed centred at y 0xa (its slot 0x54), arg3 = the last index a character may go at (its slot 0x50; 0xb at the score-table caller 0x1ce78, which passes the pooled empty string 0x600ac as the heading and a 0x28-byte local buffer as the name). The caret sprite caret_pic (0xd x 0xf) starts at x 0xaa + 8i, y 0x5b, and moves one step per accepted key: A-Z, space, 0-9, plus backspace. Enter (0xd) and Esc (0x1b) leave through kbd_on. DOS 2509h puts the keyboard vector back (0x1cc2f-0x1cc5b) before kbd_off. Called from 0x1ce78, 0x2b6d7 and 0x2e769.  MATCH (2026-12-23). All the rows but five were stack slots, called out of reach since iter 106: true for declaration orders and weights of the C as it stood. `(n + 1) * 8` in place of `(n + 1) << 3` changes the compiler's list of temporaries enough, and tools/wcc95/slotsearch.py then found the order below. y reaches print_at through an int; the three self-copies are weight stand-ins without code. The order is one of several that match.


## scores.c

**`scores_screen`**: 0x1ce87-0x1ce9e: the compare chain 2 / <2 / 3; the other cases jump straight to 0x1cf2f with sc[] untouched

**`scores_screen`**: the source and the new entry are cur_score itself: the game re-reads it for each strcpy (0x1cff3, 0x1d08c; nmrefs)

**`scores_screen`**: esp+0x00-0x27: only sc[0..3] are read or written (0x1cebc-0x1cf57), but the game's frame puts the next array at esp+0x28, so its array is 40 bytes wide

**`scores_screen`**: MATCH (2026-12-23), from 36 rows (chained searches). What the source says: k is an int and its loop ends at `k >= j + 1` (the inc at 0x1d023), name before stamp, and each sc[] loop takes the record's row and column offsets apart (row * 0x450 in EDX, i * 0x2e in ECX, 0x1ceb3-0x1cebf). Stand-ins for the allocator: the self-copies `{ T c = v; v = c; }`, the short temps for row and player, and the two `if (dst) ;` block cuts.

**`scores_screen`**: 0x1d704: (short which = eax, int row = edx); no parameter list, like the game's callers (see the differs: note at 0x1d704)

**`scores_screen`**: 0x3542c: builds a "WACKY" file name (strcat of 0x7c158, itoa(n) and "WACKY"); called with engine at 0x1d0d0

**`scores_screen`**: 0x1ce14: the record book. Loads the LEAD.PCX leader board behind the name entry, asks for a name, and if the run's score (my_points) beats an entry of this mode's group it shifts the records down and writes the new one; then scores_show draws the table. Called once, at 0x2d227 in the end-of-race screen 0x2bff0.  The record fields, from the insert at 0x1d03b-0x1d0b6: +0 = the row index race_cup + cup_offset, +2 = myplayer, +4 = the score, +6 = the date_text stamp string and +0x1a = the enter_name name - the opposite way round from the guess in findings/scores.md, which read the two 20-byte strings by their order in the record. Higher scores are better: the table is scanned best-first and the insert slot is the first j with my_points >= sc[j] (0x1cf77); when the run beats none of the four entries 0x1cf51-0x1cf57 lowers sc[3] to score-1, which puts the run in the last slot.

**`race_records_menu`**: MATCH (2026-12-23), from 10 rows: the "" arm keeps the empty string's byte in one char (DL), so its last store does not merge with the BONUS arm's (AL), which can then stand last; the allocator oracle named the value. The self-copy is a stand-in.

**`race_records_menu`**: 0x1d13c, 516 bytes. Called from fn_1f858 at 0x2108f with the "class drivers" menu choice (menu_choice 1 AMATEUR / 2 PRO / 3 CHAMP, 0x21074-0x2108f; choice 4 goes to 0x1d340). Each row shows that class's record table: scores_show(class, cup_offset + choice), so cup_offset (0 regular, 3 bonus pack, zones_menu) selects the group of scores. cup_offset != 0 prefixes the item names with " BONUS" (the names are built by strcat on top of that prefix).

**`trial_records_menu`**: 0x1d340, 0x3c4 bytes: the TIME TRIAL record books. Called from fn_1f858 at 0x2107e (the drivers-by-class menu's choice 4). The metal menu is race_records_menu's with TRIALS rows; a metal choice opens a second menu of five "<metal> TRACK n" rows plus LEAVE, and a track choice runs trial_book(metal + cup_offset, track, 0) between two esc_now = 0, then reloads CHECK.PCX.

**`scores_show`**: edi, esi, esp+0x98, esp+0x90: i first keeps the game's register order (21 -> 17 diffs)

**`scores_show`**: MATCH (2026-12-23): the class goes into a second short after wait_release (0x1d7b5, esp+0x94), which msgbox and the switch read; the parameter keeps EBX and serves the two strcats. Without the self-copy (a weight stand-in, no code) the two change places: iter 32 found that mirror image and called it a dead end. The prototype above is unprototyped (`void scores_show();`): with a `short which` prototype both callers sign-extend, and the game's do not.

**`scores_show`**: 0x1d704, 955 bytes: the record table. Draws LEAD.PCX, titles the box "<CLASS> 12 HP" or "<CLASS> 6 HP" (records_engine == 1) with msgbox, then the four records of group `row`, class `which` (its 0x170-byte third of the scores row): name at y, face sprite, stamp, metal sprite cup_pics[(row - cup_offset - 1) * 2] and the two-digit score; "POINTS" over the first score. Waits for last_scan to drop after the fade. Callers: race_records_menu 0x1d321, scores_screen 0x1d12d.


## link.c

**`karts_clear`**: 0x1dac0, 39 bytes: clears the two words of cup_menu's 0x1839c loop for both 0x104-byte cars (.f5a at 0x6847a, .face at 0x68426). No caller in the image (no call, no stored address): dead code kept by the linker, like wait_box. Defined after cup_menu, so -oe cannot inline it there.

**`link_open`**: 0x1dc3c: WCC passes arg3 in EBX (baud = link_baud) and arg4 in ECX (0x1dc2e/0x1dc35)

**`link_open`**: port esp+0x54, irq esp+0x58 (this order gives that): dword loads and stores (0x1db52-0x1db69), the movsx word at 0x1dc24 is com_open's short parameters

**`link_open`**: 0x1dae8, 437 bytes: opens the serial link (caller 0x20943 in fn_1f858). Pauses the music with a "MUSIC PAUSED" box, shows "INTERBYTE DELAY IS SET TO n" when comdelay is set (then TS_SetTaskRate(comtask, 1000)), opens COM com_port with the port/IRQ of its comports[] record and the baud link_baud, waits 0x88 ticks (wait_or_key, inlined), drains the receiver and sets comopen.

**`link_open`**: The game calls com_getc at 0x1dc7f (not inlined): com_getc_x.

**`wait_connect`**: 0x1dca0, 527 bytes: waits for the modem's CONNECT (callers 0x1e0e5 in 0x1deb0, 0x1e22d in 0x1e0f4). Returns 1 after a "CONNECTED" box, 0 with "ESCAPE CANCELLED WAIT" when the wait was aborted. Like modem() above, the game has the screen_keep/screen_back pair inline five times here (0x1dca1, 0x1dd03, 0x1dd47, 0x1ddc9, 0x1de25) and calls it at 0x1de6b and 0x1dea6.

**`dial`**: The game calls com_getc at 0x1dfc2 (not inlined): com_getc_x.

**`dial`**: 0x1deb0, 578 bytes: dials (caller 0x209f1 in fn_1f858). Shows "DIALING <phone>", sends modemdial + the digits of phone (spaces dropped, one strcat per character), waits 0x110 ticks before and after sending, then returns wait_connect(), or 0 with "CANCELLED" when a wait was aborted. The screen_keep/screen_back pair is written out on the main path and called on the cancel path (as in modem and wait_connect).

**`answer_call`**: 0x1e0f4, 471 bytes: answers a call (caller 0x20a11 in fn_1f858). "WAITING FOR CALL....", then com_waitfor("RING") until it succeeds or a wait is aborted (sendfail: "CANCELLED", 0); on RING "ANSWERING CALL...", sends "ATA" and returns wait_connect().

**`wins_clear`**: 0x1e2cc, 21 bytes: clears karts[0].wins and karts[1].wins (the pair classes_menu and cup_menu clear inline). No caller in the image: dead code kept by the linker.

**`demo_mode`**: no code; ends the block, see the note

**`demo_mode`**: 0x1e2e4, 1013 bytes: the demo races. mode 3 when the menus sit idle (idle_frames >= 500, callers 0x1faaf/0x1fb04), mode 1 from a menu entry (0x20f48). The mode picks the picture set ("OR"/"INT", demo_pics[1..n] = "<set><i>.PCX" for n = 11/8/1) and the starting group/class (demo_cup, demo_race). Then, with detail_full/engine saved and forced to 2/1, it runs one single-player race (0x2fd8c with countplays = 1) per pass, rotating the driver demo_player through 0-7, until a race sets demo_quit or demo_race passes 5.

**`demo_mode`**: MATCH (2026-12-23): 8 rows were instruction order in the store run at 0x1e4d2; a block cut on each side of `song_turn = 0` gives the game's order. The cuts are stand-ins: the original had block ends there, what made them is unknown (if/else with equal arms, a ternary, a one-pass loop, do-while: 1-8 rows). pcx_blit takes no arguments (pushal..popal); page_draw is saved in a short (0x1e472).


## main_menu.c

**`sound_test`**: 0x1e6dc, 132 bytes: keeps one looping sample going (callers 0x1eab7, 0x1ecb5 in 0x1e760). With no voice (test_sound == -1) it plays test_data at fxvol, priority 1. When that voice ends it sets the pause flag test_first and restarts ticks2, and the next start waits until ticks2 >= 0x13.

**`volume_menu`**: 0x1e760, 1922 bytes: the SOUND VOLUMES screen (caller 0x21198 in fn_1f858). Rows are indexed from 1 like menu_rows: MUSIC when musicready, SOUND FX and ENGINE FX when sfxsoft, kind[] 1/2/3. Each row's volume is a bar of (vol / 5) clamped to 1..0x33, times 4 pixels (box_draw); a blinking cursor (arrow_pic) marks the selected row while sound_test keeps the test sample looping. Left and right change the volume by 5 within 5..255 and apply it at once; up and down move the row; ESC (last_scan) saves the config.

**`volume_menu`**: MATCH (2026-12-23): written plainly (`rows[i]`, `i <= n`) every instruction was the game's and only the frame order was not. The order came from the slot sort: the int `x` of the first centred line adds the list entries that let the loop limit and `step` change places, and the declaration order and the copies below were found with tools/wcc95/slotsearch.py. The self-copies are weight stand-ins without code; the 1994 declaration order is not known from this.

**`credits_page`**: 0x1eee4, 201 bytes: prints n centred credit lines from line `first` (1-based) at y 0x4c, 10 apart, and records each line's box (x, y, right edge; 0 for an empty line) in cboxes[1..n] (callers 0x1f02b, 0x1f41c in 0x1efb0). `first` itself is the line counter: the game keeps the incremented parameter in esp+0 though nothing reads it, which a separate `i` does not give.

**`credits_screen`**: 0x1efb0, 1164 bytes: the credits (caller 0x21099 in fn_1f858). Up to five pages of 12 lines (credits_page); on each, a driver's face (faces[face].img[frame], frames 0-7) walks along the printed lines - right along one line, left along the next, skipping empty lines and switching to the next driver at each line - then runs in place for 0x88 ticks2 or until a key or button. ESC (last_scan) leaves at any point. MATCH (2026-12-23): 11 rows were three scheduler ties (the later statement wins): `page = 1` after credits_page, spr_y before spr_w in both draws; plus the weight of `first` and `y` (self-copies) and spr_y through a local in the first draw. The self-copies are stand-ins for uses the source had, not known source.

**`credits_screen`**: differs: near miss, 1164 bytes like the game since iter 36, 32 rows, two causes: 1. slots: the game has dir at esp+0x08 and y at esp+0x10, ours the other way round (QUESTIONS 9/10 class); 48 declaration orders tried, `dir, page, first, y` is the closest (52 -> 47 scored). (The `mov edx,1` at 0x1f01f and the reload at 0x1f414 went with `void pcx_blit(void)`, iter 36.) 2. scheduling around page_copy: the game computes `imul edi,esi,0x98` (face) into the dead save register before the call and stores page_from last (0x1f0d0-0x1f10e). Tried iter 36: all 6 orders of the page_draw/page_to/page_from stores (no change), `char **img = faces[face].img` before the call (44), `struct face *fp` (44), save reused as `face * 0x98` (75). Levers that did matter: `int save` (movzx), `if (dir != 0)` arms in both places, and `++face` repeated in each direction arm.

**`link_menu`**: 0x1f43c, 803 bytes: the link game menu (caller 0x1f9d9 in fn_1f858). Mode: RACE HEAD TO HEAD (link_race 1), RACE WITH ALL CARS (2), SHOOT OUT GAME (link_game 3) or TERMINATE LINK (link_game 4); then SPLIT SCREEN or FULL SCREEN (link_split). Each side sends its detail level (detail_split split, detail_full full) with net_key, keeps the lower detail of the two (the higher number) in link_detail and says which.

**`main_menu_names`**: 0x1f760, 196 bytes: fills the main menu's nine rows (callers 0x1f963, 0x1f9a1, 0x1fa7d in fn_1f858). " COMM#BAT~ PLAY" is the game's own spelling of the row text (0x61118).

**`main_menu`**: fade_out_screen 0x1bf80 is defined above; called by its own name -oe inlines it here, where the game calls 0x1bf80 (0x1ffa9, 0x200a9), so main_menu calls it through an alias.

**`main_menu`**: 0x1f858-0x2130c, 0x1ab5 bytes: the main menu dispatcher (no callers in the code: entered from the game's main loop setup). Loops forever around menu(9): 1 one player (saved_games[] restore, cars, the race loop), 3 two player, 4 the shoot-out (voices on), 5 the link (modem/serial, phonebook, SYNC and version check), 6 options (detail, volumes, race-screen toggles), 7 info (ordering, instructions, famous drivers, credits), 8 the demo, 9 return (the jump table sends 9 to engines_menu's identical epilogue at 0x16978: GOTCHAS cross-function epilogue merge). after_intro != 0 shows the menu once with the palette reloaded and item 1 forced. MATCH (2026-12-24; 62 -> 0 rows). What was wrong before: each failure of the modem branches closes the port itself (`if (comopen)` stands four times: 0x20993, 0x209ff, 0x20a24, 0x20b33), and `out:` stands inside the failed-sync branch, before the success path 0x20b84 (a `fail:` label at the end gave 0x20b27 a long jump); baud_menu returns an int; FADE stores pcx_src before it reads page_draw and has its own variable each time. Stand-ins, all needed: five empty `if (k) ;` that end a block (without the first two the 9 of `m` is folded; the one after the second CHECK.PCX keeps the two copies 0x1ff96 and 0x20096 apart), two self-copies of m, and the address of a phone book entry worked out in an int.


## karts.c

**`ent_sprites_load`**: 0x21310, 221 bytes: loads the sprites the level's entities use (callers 0x21504, 0x2152c in ents_load 0x21490). For each SPRITE.ATR record i that some ents[j].id names, w*h*nframes bytes are read from the DAT entry named at +0x10 into the running buffer ent_next (from ent_mem), and the first kind-2 record (+0) is remembered in weapon_ent. MATCH (2026-12-23), no stand-ins: the id is a variable and indexes attrs throughout, not i, which is equal to it there. It holds ESI across both calls, which is why `size` goes to the stack (0x21395); 9.5b then uses i for the index.

**`ents_flags`**: 0x213f0, 159 bytes: per-entity flags after loading a level (caller 0x301b6 in race_run). The iterator is the global curent. ents[].f2 = -1 marks a kind >= 2 sprite in a one-player, off-line KID MODE (race_class 4) race; with duck_shoot set, every kind > 2 entity becomes sprite weapon_ent.

**`ents_load`**: 0x21490, 165 bytes: loads the level's entity list (caller 0x27f1d in 0x279e8): finds the DAT entry named in entname (copied from 0x7d770 by the caller), reads nents and ents[], clears each f2, moves x and y by 0x400, then loads their sprites. A missing entry is logged when edited is set.

**`swap16`**: 0x21538, 27 bytes: swaps two shorts; no caller in WW.EXE (dead code).

**`line_points`**: stand-in: weight only, no code

**`line_points`**: 0x21554, 330 bytes: Bresenham line from (lx0, ly0) to (lx1, ly1) (caller 0x28011 in 0x279e8). Appends the (x, y) short pairs, both ends included, at linep and returns their count; lx0/ly0 end at the far point. A steep line swaps dx/dy and sx/sy and runs the second loop. Everything is short, the return value too (`mov eax,[n]` 0x2167d without movsx); t and u are two swap temporaries.

**`kart_hit`**: 0x216a0, 516 bytes: what the kart at (lx0 + at_x, ly0 + at_y) hits (callers in 0x21de0). surface_at classifies the map point into surf_class: 10 on a kart whose f0a is clear sets f0a, clears f44 (and the player's f5c and the kart's f5a when f44 was set), plays voice 12 and sets f0c/f10 = 8, f0e = 0x28, hit_what = 4; 3 sets hit_what = 1. Otherwise a kart with f0a clear touches the first live entity (f2 != -1) within Manhattan distance 13 (hit_what 2), else any other player whose f02 is not 2 (hit_what 3): curkart->f7c and the touched f2/f02 become 1. The iterators are the globals curent and curdriver.

**`shot_hit`**: 0x218a4, 1338 bytes: what the shot at (lx0, ly0) hits (callers in 0x22230); curshot is the shot (owner, kind, f08 armed flag, x, y). Map class 3: hit_what 1. A live entity within |dx|+|dy| < 14: hit_what 2. Else the first player (i <= nplayers) not out (f02 != 2) whose kart f0a is clear, within 18 - not the owner unless the shot is armed and of kind 1-4 - is hit (hit_what 3): the shot stops at the player. Computer drivers (ai) spin (kind 5) or lose f64 / start f58; humans in a two-player race with kind <= 2 are knocked out (f02 = 2, engine sound stopped), kind 4 sets kart f14, kind 5 spins, and the rest run the hit animation on that player's kart (f1a = 7, table spin_anim). The index is a named int (n = i) before the f02 store: `movsx edx,cx` 0x21be1. One self-copy of n is a weight stand-in.

**`shot_hit`**: differs: near miss, 28 fndiff rows (13 of them masked-fixup pairs, so 2 rows are real). Cause 2 is FIXED here: the index as its own statement `n = cur_player * 2;` plus `(char *)curdriver + 0x38 + n` writes it in byte arithmetic and gives the game's `lea edx,[eax*2]` then `[edx+eax+0x38]` (0x21b0a-0x21b1d); the f38 read sits above `f58 = 1` as the game's does (load 0x21b1d, store 0x21b22). Remaining, both dead-end classes: 1. the AI path's flag lives in EDX in the game (the dying `kind` register), EBX in ours, so `f66 = 1` stores BX instead of an immediate (0x21aad-0x21aee) and the function is 2 bytes short; 24 declaration orders, `kind` itself as the flag (much worse), a second flag local (much worse), a `(char *)+0x66` store (no change) and `flag = 1` above `kind = curshot->kind` (25 rows, but the store lands at 0x21a7b, not the game's 0x21aad) all fail: the coin flip. 2. the game hoists the karts[i] index conversion `movsx edx,cx` to 0x21be1, above the `f02 = 2` store; ours emits it inside the `soundon` arm. Iter 101 vbatch (.work/vbatch/shot_hit.py, 9 spellings, control 2): a `struct kart *k = &karts[i]` local at that slot, after `voice_play`, or for the whole arm gives 52 / 57 / 79 rows (the shared pointer removes the game's second `movsx edx,cx` 0x21c16), `(char *)karts + i * 0x104` byte arithmetic 25, an `int` local holding the sign-extended index 2 (byte-identical: no local owns that `movsx`), `int flag` 6, and moving the `soundon` arm or the stores costs rows (f02-first 4, stores-rev 5, soundon-first 16). Nothing hoists the index. Levers that mattered: `kind != 5` / `kind != 4` arms first, and every branch falling into one `hit_what = 3; return;` (the compiler duplicates the tail; per-branch stores get scheduled early).

**`kart_line`**: 0x21de0, 259 bytes: moves the kart along the Bresenham line (lx0, ly0) -> (lx1, ly1), calling kart_hit at every point, the far end included; stops at the first point where hit_what is set (caller 0x238ac in 0x237e4). lx0/ly0 end at the last point tested.

**`line_plot`**: 0x21ee4, 29 bytes: plots the point (lx0, ly0) with pixel_plot; no caller in WW.EXE (dead code). The call is a tail jump.

**`line_draw`**: the major half, read before the rotation: movsx edx,cx 0x21fad

**`line_draw`**: 0x21f04, 303 bytes: draws the Bresenham line (lx0, ly0) -> (lx1, ly1) point by point with pixel_plot, the far end included (callers 0x22182, 0x221b2 in 0x22034). kart_line's walk with line_plot's body written out.

**`line_draw`**: Source shape (iter 100, MATCH): the else arm reads the major half BEFORE the rotation (`err = dy >> 1;` first; the game's `movsx edx,cx` 0x21fad sits before the rotation moves 0x21fb0-0x21fb4, `sar edx,1` lands late at 0x21fc2, interleaved with the loop-test load) and the two rotations use two temps (`t` for dx/dy, `u` for sx/sy). err stays a short local (the game's `cmp dx,bx` 0x21f87); with one shared temp 9.5b sinks the movsx after the rotation, where the value it reads is in the other register (2 rows).

**`crack_draw`**: 0x22034, 505 bytes: the cracked-screen effect (caller 0x2fc75 in 0x2f794): ink = 20, the crack sprite at (0x76, 0x5a), then seven straight cracks drawn with line_draw. The plain for loop is right: 9.5b peels pass 0 and unrolls the other six by three itself.

**`shot_line`**: 0x22230, 260 bytes: kart_line for a shot - shot_hit at every point of the line (lx0, ly0) -> (lx1, ly1) until hit_what is set (caller 0x25fd6 in 0x25e6c).

**`kart_anim2`**: 0x22334 (callers 0x22609, 0x22659 in 0x224ec): animation 2 of turn_anim, f1c = 2.

**`kart_anim2`**: 0x22334-0x224eb: four kart animation starters (animation f1a, phase f18, frame pointer f4e into a table of int[2] rows indexed by the player). Each keeps only EDX and builds f4e through two stack temporaries.

**`kart_anim2r`**: 0x22390 (no caller found): the same after clearing turn_right/turn_left and the kart's f1e-f24, f42.

**`kart_anim79`**: 0x2241c (no caller found): animation 7 (phase 1) when `which` is set, else 9 (phase 2), of spin_anim.

**`kart_anim0`**: 0x22494 (no caller found): animation 0 of spin_anim, phase 0xe.

**`kart_state`**: through f: 39 -> 18 rows; the turn_right twin below is direct

**`kart_state`**: kart_anim2 under another name: -oe cannot inline a body it does not see, and the game calls it (0x22609)

**`kart_state`**: 0x224ec, 1799 bytes: per-frame kart state (caller 0x297c9 in 0x290a0); runs only while the player's f58 is clear and race_state == 2. f06 counts a short spin (turn_right/turn_left = 0x78 one side); f20 steps animation 7 (f20 1) or 9 (f20 2) back or on each tick until it ends in kart_anim2; f3c is the charge phase (1 or 2, by f22/f24 against f3e, f40 counting down 10 per call); with neither, a charge starts when f42 >= 100 (one-player, off-line, map class not 2). f26 decays by f36 (16.16) on every path. steer_left / steer_right select which side's value goes to turn_left / turn_right.

**`kart_state`**: MATCH (2026-12-23), from 18 rows, no stand-ins: the f4e statement stands in both arms of `if (f20 == 1)` (9.5b shares the tail and computes pl * 4 once above the branch, 0x225ab), and the row offset goes through t, like the tick test, so both spills are one variable and one slot (0x22582, 0x2266b). `f = turn_hop; turn_left = f;` in the f3c == 1 arm: a grind run, 39 -> 18. kart_anim2 is called through an aux alias (-oe would inline it); pl keeps cur_player in EDX.

**`kart_bump`**: 0x22bf4, 2993 bytes: the viewing kart against the other records of arr79a28 (0x28 bytes each, currec from [1], ncrecs of them; caller 0x25486 in 0x253d8). self_rec = the first record with f24 == 0 (the viewing kart's own). Each other record gets its side f1e (1 ahead, 2 behind, 3 level) and lane f20 (3 within 4, 4 left, 5 right); for a kart record (f24 > 0) the driver's horn/voice and per-viewer state f28-f34 run, and a touch (f1c with curkart->f7c) on an entity record (f24 == -1) picks it up, a bump (f24 > 0) can knock karts out; then sparks (f46-f4a) and voice 0x15/0x16. The compiler keeps swipe_done and spr_y in CX/SI for the whole function, writing them back before calls. The soundon/FX_StopSound blocks are engine_stop() inlined (index loaded before the soundon test). MATCH. Levers: `if (bump_speed == 0)` 0x15 first, the f20 arms ordered 4, 5, 3, `m = cur_player` below the f28/f2c tests, `y - z` with the clock read first in case 2 (0x231ae), the picture's f34 through an int. oy and k each serve more than one purpose; that sharing gives the bytes, which does not prove it is the author's. The six self-copies emit no code; what the original had in their place is not known.

**`pair_reset`**: 0x237a8, 57 bytes, no callers (dead code): both of wall_right/wall_left set, or both clear, clears both.

**`kart_move`**: 0x237e4, 2740 bytes: moves curkart for one frame (caller 0x297e8 in 0x290a0). The asm track code works through globals: f283a4 sets the heading for move_heading, vec_scale scales the vector (vec_x, vec_y) by vec_k into (vec_kx, vec_ky), surface_at classifies the map point (probe_x, probe_y) into surf_class, path_pt_scale maps the track pair at vecp to a point (from_x/from_y, probe_x/probe_y). The kart line from (view_x, view_y) by speed move_speed goes through kart_line; a wall (hit_what 1) bounces the heading by half a turn and probes both sides (wall_left/wall_right, cleared together by the inlined pair_reset when both or neither hit) to push the kart 0x12 track steps off the wall with sparks; otherwise turn_left/turn_right drift it along the track. Ends with the surface record. The push-off tail is written in both branches: the game has two copies (2740 bytes, one copy 2351). MATCH (2026-12-23): the "movsx eax,X; mov [esp],eax; mov ebx,[esp]" spills are the compiler's own and share one slot only when no named temporary stands in their places: the probes and both drifts are plain sums. A named t in any one of them took a second slot (frame 8, not 4). Only the last probe works through t (0x24152-0x24177: view_x, then vec_ky).

**`kart_class10`**: 0x24298, 99 bytes, no callers (dead code): kart_hit's map-class-10 block on its own.

**`kart_boost`**: 0x242fc, 68 bytes, no callers (dead code): starts a boost once (fb4): f42 = 0xa0, fb6 = 0x10, speed f26 = speeds[f42], voice 12.

**`kart_fire`**: 0x24364, 1232 bytes: fires curkart's weapon (callers 0x325de, 0x32718 in 0x30aae). btn_fire is the fire key: held for 20 ticks2 without a weapon it makes the driver's call and sets weapon 8. The weapon is f16 (0: from the fe0 bits) or the ammo count f6a; nothing: voice 0x1a. Each kind sets the shot sprite shot_pic, its mode shot_frames and the shot's track position shot_heading (read by shot_fire from memory) and launches shot_fire(kind, player); then the weapon voice and f16 = 0 or f6a--. players[].f12 blocks firing until the shot is gone. jt_24340 slots 7 and 8 are the same target, the default 0x247c4. MATCH (2026-12-23), from 61 rows. What the source says: case 4 sets shot_heading = facing before the i test and adds or subtracts in place (0x24613); that is what puts shot_heading in ECX everywhere, with its reloads before the exits; the tick test keeps f8e in t (0x2440c). Stand-ins for the allocator: the self-copy of t and the four one-line temps.

**`sky_move`**: 0x24834, 118 bytes: shifts the view offset sky_at after a track drift (kart_move side 0 left, 1 right, and 0x30a09 in race_run), only when demo_state is 0 or 3. Left: from the left stop sky_first jump to sky_from_first, subtract f52, clamp at sky_first; right: from sky_last jump to sky_from_last, add f54, clamp at sky_last.


## projection.c

**`setvmode`**: 0x248ac, 36 bytes: BIOS set video mode (caller 0x362f8).

**`setvmode_keep`**: 0x248d0, 130 bytes: sets a video mode with BIOS default palette loading off (INT 10h AH=12h BL=31h AL=1) around it, then on again, and sets the mode once more (callers 0x36711, 0x369dd).

**`path_join`**: 0x24954, 91 bytes, no callers (dead code): file_name = track_name followed by s.

**`isqrt`**: 0x249b0, 86 bytes: integer square root, two bits per step for 16 steps, rounded to nearest (callers 0x2572c, 0x25bc7, 0x26462).

**`in_sector`**: 0x24a08, 148 bytes: is the slope (view_y - thing_y) / (view_x - thing_x), 16.16, inside the sector between the slopes slopes[sight_left] and slopes[sight_right]? (callers 0x25664, 0x25b08, 0x263a0) The early `test esi,esi` (0x24a31, above the four table loads) is the rest of `if (dx == 0) q = dy;`: the store is dead, because both arms below set q again, and 9.5b drops it but keeps the test.

**`rec_marker`**: 0x24a9c, 93 bytes, no callers (dead code): draws mark_pic (11x28) above the arr79a28 record currec, lifted by f10 while the kart's f0a is set.

**`marker_draw`**: 0x24afc, 208 bytes: draws a two-cell marker (13x18 frames of 0xea bytes) at (x+5, y+11) and 11 to the right when view_shown is set (caller 0x25086 in 0x24bcc): mode 0 with n 0..10 marker1_pics, mode 1 marker2_pics (voice 0x18 unless curkart->f44), n > 100 marker3_pics.

**`kart_draw`**: 0x24bcc, 2060 bytes: draws curkart from its arr79a28 record currec (caller 0x254b0 in 0x253d8): the kart lifted by f10 while f0a (1 up to f0e, 2 down, then 3 and voice 0x17), the 4-frame flash f5a/f5c from f60 at (0x8d,0xa8), rec_marker (inlined), the surface animations: setp walks the six 8-byte sprite sets of set_onep/set_twop for the kart's sprite; found: surface animation 1 (f100, frames f126, f108 bytes apart, f112 of them) at +0x10, else marker_draw and animation 2 (f104/f12a/f114/f11e, 0x18 wide ones twice with voice 0x10); k1/k2[track-1] == 3 keeps the previous one (f6e/f72). Then the three swipe_y markers and the sparks f46/f4a. p2offset lifts everything for player 2. MATCH (2026-12-23), no stand-ins: spr_h, f76, the spark pointer and the first product's frame number go through block locals (LIKELY their order of creation decides the later registers, 0x2536c), the second product is f7a * f114 with f7a first, and the track test is *(k2 + track - 1), which loads cursurf before track (0x2508b).

**`sprites_draw`**: 0x253d8, 506 bytes: draws the scene's sprite records (callers 0x1350e, 0x13617 in frame_draw; 0x289e4 jumps here): view_shown = draw flag of player cur_player (view_on[0]/view_on[1]), bubble sort of records 1..ncrecs by f10 through rec_swap (swaps *swap_a and *swap_b), kart_bump, then each record: record self_rec is curkart (kart_draw); the others drawn plainly, except that with duck_shoot a kart record's player f66 toggles and a set f66 hides it. Then the spark animation f46/f48/f4a of curkart.

**`players_project`**: 0x255d4, 1186 bytes: adds a sprite record for every other player in view (callers frame_draw 0x134e1, 0x135ea; 0x289b9): inside the box sight_x1..sight_x2 x sight_y1..sight_y2 and in_sector, rotated by dir_x/dir_y into depth and side, screen x 160 - side*160/(depth*tan 30), distance scaled by lens[x] picks the size step (scales, 10 steps) and screen y ground_y[d]; sprite from the face (f38 per viewer, f5a while f58 == 1) or gn7c7f0[f56] for kind 2; the split-screen car frame override; clipped to 320x200. curdriver walks players[]. MATCH (2026-12-23): as in shots_project the skips step the global pointer themselves; r is the working variable, and the record is stored f1c, f00, f02, f04, f10, f06 .. f1a (f10 after f04: 0x259f2, 0x259f6; stored any earlier in the source, the f10 store comes out before f1c's load). Stand-ins, no code: the self-copies `{ T c_ = v; v = c_; }` give sy, sx, r, dy, side and d the weight they had in 1994; what gave it there is open.

**`ents_project`**: 0x25a78, 1011 bytes: the same projection for the ents (callers frame_draw 0x134e6, 0x135ef; 0x289be): every ent with f2 != -1 in the view box and in_sector gets a sprite record (f24 = f18 = -1, f1c = f2, f22 = its index); sprite sprattr[id].data + frame * w*h, size scales[f0c*20 + step]. MATCH since 2026-12-24, without stand-ins. The body is shots_project's. What it took: the f1c store plain, the quotient in a name of its own, `t = r = isqrt()`, and then a declaration order that gives both the frame and the registers. The names q, f and skip and the order are what matches, not proof of the author's. findings/compiler.md.

**`shot_step`**: no code; cuts the block, see the note

**`shot_step`**: 0x25e6c, 447 bytes: moves the shot curshot one step (callers 0x26090 in 0x2602c, 0x2d5d3): heading shot_heading = its dir for kinds 1-4, for kinds < 1 and 5 shot_from turned by dir (0 straight, 1 left, 2 right by 0x1e of 0x780); a kind > 1 that does not move stays put; else the step vectors[shot_heading] * speed through vec_scale gives lx1/ly1. With move, shot_line tests the segment and the shot stops at lx0/ly0 unless it is a kind 1 that hit (hit_what == 3). MATCH (2026-12-23): `if (v) ;` ends the block between t and its use, so t is loaded before vectors (0x25f46) and gets the game's slot; it replaces a `volatile int t` (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE.

**`shots_move`**: 0x2602c, 462 bytes: moves the active shots (caller 0x327a0): animation f0e of f10 frames (an exploding shot, f06 == 0xff, ends with it), shot_step from the owner's track position; kind 1 bounces back (dir + 0x3c0) on hit_what 1 or 2, kinds 0 and 5 run out after range. A hit (hit_what) plays voice 0x12, releases one of the owner's shots (players[].f12) and turns the shot into the 3-frame hogdata explosion. curshot is kept in ECX (by our build too). MATCH (2026-12-23): the pair is `x = *vecp++; y = *vecp;` with vec_x stored last (6 -> 3 rows), and the f12-- indexes through a local `n = owner` (3 -> 0, the value the allocator oracle named).

**`anim_tick`**: 0x261fc, 302 bytes: one animation tick (callers frame_draw 0x13689, 0x2fb73, 0x308f2): each ent with f2 != -1 gets f2 = 0 and its frame stepped through sprattr nframes; players 2-8 (and the first unless split) step the kind-2 sprite f56 up to 4 or the face frame f5a (0-7) while f58 == 1; f02 other than 2 drops to 0, f54 counts 0-3 and f62 steps when set; cars 0/1 f8c cleared. The game keeps shoot_out in DI (written back at the exit), curent in EBX, curdriver in EDX; so do we. The ents loop is a guard clause with the pointer step at its tail (the game's `je 0x26247` targets `add ebx,0xc`, the counter step sits after it): see GOTCHAS "a for tail reschedules".

**`shots_project`**: 0x2632c, 891 bytes: the same projection for the active shots (callers frame_draw 0x134ff, 0x13608; 0x289d7): size scales_shot[step], sprite spr + frame * fsize, record f1c = 0, f24 = f18 = -1. MATCH 2026-12-23: the loop pointer is curshot itself and the three late skips step it themselves (0x26529, 0x2655e, 0x265ae); t is the working variable, as in lights_project. Stand-ins, no code: the self-copies `{ T c_ = v; v = c_; }` give t, r, c, d and k the weight they had in 1994.

**`lights_project`**: 0x266a8, 916 bytes: the start lights (callers frame_draw 0x134fa, 0x13603 while lights_shown; 0x289d2): during the countdown (race_state == 1) the frame light goes to 1 after 0x11 ticks of ticks2 since lights_start and to 2 after 0x22, which also starts the race (race_state = 2) with voice 10; then the lights at (lights_x, lights_y) are projected like a shot (scales sizes, gn7eb40[light]) and lights_shown stays set only while they are on screen. LIKELY: "lights" from the 3 frames and the timing. MATCH 2026-12-23, no stand-ins. One working variable t from the first product to the distance (d and a are copies of it), `side * side + d * d`, and `case 2: break;` for the game's `jb`/`ja` (any second case above 1 gives that; which one stood there is SPECULATIVE).

**`self_project`**: the clip's byte offset goes through an int (iter 107 astperm: 3 -> 0)

**`self_project`**: 0x26a3c, 1158 bytes: the sprite record of the viewer's own kart at the bottom centre (caller frame_draw 0x134fa..; between ents_project and lights_project): nothing while fall_state == 4 or self_hidden; a kind-2 viewer in a split/net game only steps its sprite f56; while f44 (engine trouble?) the 8-frame f64 animation with voice 0xe until f56 changes (then voice 0xf, f5a = 2); else the kart frame from f4e, and the fall_state intro: 1 drives in (up_anim frames, fall_y down by 6 to 0x72), 2 waits 11 ticks, 3 drives out (fall_anim frames, fall_y up by 4 to 0xc7), 4 done. The kart bobs a pixel every other frame while racing. The game keeps the global spr_y in CX throughout (so do we). differs (near-miss, 233 vs 233 insns, 1 real block + fixup noise): the bottom-clip test - the game puts spr_h - 1 in EDX and spr_y in EAX, ours the other way round; six forms of the sum tried. Iter 22 adds one more: `spr_y + spr_h - 1` (the spelling the four other project functions use at src/ww.c 11036, 11136, 11417, 11532) puts the sum in EAX from spr_h as before and costs a row, 10 -> 11, so it is not the game's form here. Game 0x26df2-0x26dfc is `movsx edx,[spr_h]`, `movsx eax,cx`, `dec edx`, `add eax,edx`: the sum starts from spr_y. GOTCHAS "Which pseudo gets EAX is a coin flip" - the only 3 real rows of this 1160-byte function are that swap. Iter 95 (vbatch, 6 spellings: noparen-cond, y-first-paren, both-y-first, body-y-first, w-temp, reuse-k): `(spr_h - 1) + spr_y`, `spr_h - 1 + spr_y` and `spr_y + (spr_h - 1)` compile BYTE-IDENTICAL (3 rows each), so the operand order and parentheses of this sum never reach the codegen - which addend gets EAX is decided after parsing. A `w = spr_h - 1` local is 31 (it removes the game's second `mov ax,[spr_h]` 0x26e06), reusing the switch local `k` 17, the y-first body 21. Found: `k = fall_state; switch (k)` (else the n/fall_state registers swap), `(m = fall_time, ticks2 - m)` for the inlined since2(), `sprptr = boom_pics[f56]; f56++;`, and f56 > 3 (not <= 3) for the kind-2 step.


## files.c

**`pal_6bit`**: 0x26ec4, 37 bytes: palette 8-bit to 6-bit, 0x300 bytes in place (callers 0x18537, 0x194e7, 0x27c46; inlined in dat_pal and file_pal).

**`dat_pal`**: 0x26eec, 118 bytes, no callers (dead code): the last 0x300 bytes of the WACKY.DAT entry name (a PCX palette) into buf, made 6-bit. The game inlines seekdat(telldat() + datsize() - 0x300); the two temps reproduce the inlined calls' order (the since2 pattern of car_laps).

**`flength`**: 0x27028, 56 bytes: the length of an open file, keeping its position (inlined in file_pal).

**`file_pal`**: 0x26f64, 140 bytes: the palette at the end of the PCX file name into buf, made 6-bit (caller 0x349cf in 0x348f4).

**`read_line`**: 0x26ff0, 56 bytes: reads a CR-terminated line from f into s (the LF after it is read over), NUL-terminated (callers 0x27205, 0x27215, 0x27225 in 0x271ce).

**`pcx_load`**: 0x27060, 124 bytes: the picture data of the WACKY.DAT entry name (after the 128-byte PCX header, without the 0x300-byte palette) into the screen buffer screen0[n] (callers frame_draw 0x133fe, 0x17dee, 0x18625, the menus). differs (near-miss, 33 vs 33 insns, n and size swap ESI/EDI): tried declaration orders, five parameter-name pairs, short n, the seek as one expression, a pointer temp. size - 0x380 up front (the game's `sub edi,0x380` before the header read) is right. 24 more spellings (iter 18, .work/probe_pcxload/{P,Q}.C): both locals' types (int/long/unsigned/long cast), separate, last and split declarations, register, n copied into a local, a pointer temp at the definition and at the use, a struct-pointer and a datidx temp, two-statement size, the sub at the use, whence 0, unsigned and long n, and the global externs declared in the other order - all give the same five rows, so the ESI/EDI pairing is a 9.5b tie-break (GOTCHAS "coin flip"), not a missing stmt. iter 98 vbatch (.work/vbatch/pcx_load.py, 8 variants, rows in brackets): no-t `fseek(datfile, ftell(datfile), SEEK_SET)` [11], no-size `- 0x380` in the fread arg [14], both deleted [14], size before ftell [11], t reused as size [12], `char *dst = screen0_s[n]` at the top [9], `int t` [5], `unsigned long size` [5]. Neither local is a compiler temp; the pairing stands. iter 105: 25 more, each traced (findings/compiler.md "iter 105"): every spelling, K&R parameters, inner blocks, do/while(0) give the same allocator input; flipsim.py: n must gain savings, size lose some, or one temp appear at list positions 2..9 / id27 vanish. Callee knowledge (datfind defined before/after, its declaration, modify pragmas on the four callees): never under 5 rows. iter 114 MATCH (wcperm.py, the decomp-permuter driver ported to wcc95emu): the winning spelling is split declarations plus a temp for the size load - `long new_var; long t; long size;` and `new_var = datdir[datidx].size; size = new_var - 0x380;` (108 s alone, verified in place). The temp is the extra conflict flipsim's winning positions needed; the hand searches never split the declaration and took the temp in one.

**`pcxfile_load`**: 0x270dc, 160 bytes: the same from the PCX file name; 0 when it does not open or its data is over 64000 bytes, else 1 (caller 0x349b7 in 0x348f4).

**`gam_load`**: 0x2717c, 806 bytes: reads the track's .GAM text from WACKY.DAT (caller 0x27c01 in 0x279e8): the four 14-byte names road_files[0..1] and road2_files[0..1] (each given an "A_" prefix), the name back_file (BLANK.PCX in a split/two-player game with split_screen), the start point view_x/view_y (+0x400), a skipped line, the eight start-order pairs order_a/order_b (+0x3e0) and, when cycle_wait, the three values cycle_every, cycle_rest, cycle4_every. pic_file = the first name.

**`ytab_init`**: 0x274a4, 168 bytes: fills ground_y[0..0xfff], the screen row of the ground at distance i: height h = 0x4650 / i rounded, clamped to 0x15..0xf0, row 0x78 - h/2 + h (caller 0x3677a).

**`effects_load`**: 0x2754c, 620 bytes: loads the surface animations of this track from EFFECTS.SP (caller 0x17d6f in 0x17928): for surfaces 0..nsurfs whose k1/k2 byte for the track is 1, the frames (f108 * f112 resp. f114 * f11e bytes at offset f100/f104) go to effect_next (from effect_mem) unless a surface before it uses the same offset, which then shares the frames (f126/f12a).

**`track_pics_load`**: 0x277b8, 266 bytes: loads the track's pictures (caller 0x27f18 in 0x279e8): for each of the two road_files / road2_files names, pcx_load into screen 2 and the asm 0x376d7 copies it (screen0 -> road_from, screen2 -> pcx_src) to road_to, which steps through tiles_mem by a quarter of tiles_size, the second set starting half of tiles_size further on.

**`wait_release`**: 0x278c4, 91 bytes: waits until no input is held - keyboard (key_select sets btn_go) and the four joy88b4x flags, polled through buttons_poll; with flag, the abort key (last_scan == 1) ends it early (callers 0x18767, 0x18e99, 0x195c0, 0x1c7d9, 0x1cc2a).

**`wait_input`**: 0x27920, 200 bytes: waits for an input; 1 for the abort key (with mode), else 0 on any key or joy88b4x flag or, in mode 2, after 0x440 ticks; the screenshot key is served while waiting (callers 0x17f24, 0x17fa0, 0x1c7ea, 0x1c801, 0x1da77).

**`seekdat_in`**: The DAT helpers as the game inlines them at some sites (the seekdat/readdat/telldat macros above name non-inlinable aliases); pal_6bit called, not inlined.

**`seekdat_in`**: 0x279e8, 1614 bytes: loads track `track` (caller 0x17d6a in 0x17928): its picture set from 0x80ace (0xf3c bytes per cup_race; 2 while bonus_race, then 5) unless map_mode/split_screen; the names SHRINK<n>.PCX, <n>.SPW (entname), <n>.PAR, <n>.RD; gam_load; the palette of pic_file into next_pal; <n>.POS: the 0x2000-byte map (64x64 shorts, zone classes, map_at src/ww.c:1513) and ncells (its max; quarter_cells = ncells / 4); <n>.SIN: 0x6c 12-byte records at 0x7ad88 - the first dword is read and dropped, the kept pair is the surface class of that tile with mask byte 0 / nonzero, read back by surface_at 0x37b80-0x37ba9 (findings/formats.md); screen 1 from back_file unless demo_state is 1 or 2; tilemap_fill; <n>.M: rows 0x20..0x5f of tilemap (scale_w dwords each), 0x40 tile pointers tiles_mem + b * 0x400 from offset 0x80, b = 1..107 (tile 32x32, mask half at tiles_mem + 0x1b000); track_pics_load; ents_load; <n>.RD: nlines + 1 lines of 14 bytes, each a segment (+0x400) whose points line_points appends at linep (trklines[i]: points, count, f0a). Most DAT reads here are the inlined seekdat/readdat/telldat (the _in copies), the palette ones real calls, pal_6bit a call (alias). Two shapes this function needed for its bytes (iter 29): the .SIN loop as a do/while whose end pointer comes from the loop variable (`end = sp + 0x6c` -> `lea edi,[esi+0x360]` 0x27d80; the `for` with the folded constant compares against an immediate, a `while` adds a second pre-test), which also hoists the fread count (`mov ebp,1` 0x27d86, `mov ebx,ebp` 0x27d9a/0x27dae); and the 0x80ace seek written on its own local (`m = cup_race - 1; m *= 0xf3c; seekdat_in(t + m);`) so that the sign-extend lands in ECX and the decrement is `dec ecx` (0x27a49/0x27a50) instead of 9.5b's `movsx eax` + `lea ecx,[eax - 1]` for the one-expression form.

**`kartsets_load`**: 0x28038, 328 bytes: loads the kart sprite sets into the stream at scale_mem (callers 0x28399, 0x3491a, 0x34e95): with `one`, ACTION.SP (0x5e2 bytes into screen2) and the single set 251X6.INF; else the six sets named in kartset[]. Each set is 10 frames: w, h (shorts) then (h + 1) * w * 4 bytes; scales[set * 20 + frame] points at each. MATCH (2026-12-23), no stand-ins. The levers: datfind in an if/else, not a ternary argument (9.5b then strength-reduces k away); scalep += sz through an int alias; the block-local declarations with h before w. The frame's last rotation was one compiler temporary too many (the slot sort simulated: any one of ten entries less gives the game's order), and `p = kartfr[k][i] = scalep` with sz read back through p (0x28121) makes one less.

**`data_load`**: 0x28180, 546 bytes: loads the game-wide data once (caller 0x36770 in 0x35ca4): MAP.XY (two 0x800 tables at 0x802cc, 0x7faca); WACKY.SDX (nsurfs surface records of 0x12e bytes into surfs[], nsurfs left one less); carves the v7d750 block into vectors (TRIG.DAT, vectors_size bytes), ndist (NDIST, ndist_size), tilemap, scale_mem, tiles_mem (sizes ndist_size, tilemap_size, kartsets_size), with v7d69c = vectors + 4 (written as a += 4, read, -= 4) and v7d698 = vectors + 0x3bf8; CARS.SP (0x18f00 bytes at faces_mem, face_mem its end); GIG.MOV (banner_steps, then banner_steps * 4 + 4 bytes at 0x7b548); then kartsets_load(1).


## drivers.c

**`track_around`**: 0x283a4, 168 bytes: the track pairs around the heading (callers in kart_move): move_heading's pair -> (dir_x, dir_y); the one 0x12 steps behind facing (wrapping at 0x780) -> (dirr_x, dirr_y), its index heading_minus; the one 0x12 ahead -> (dirl_x, dirl_y), index heading_plus; vecp left at the last pair's second word. Same bytes as `(int *)(vectors + i * 8)`, but the int-pointer form puts the facing load after the first pair's stores, as the game does (0x283ca), and EBX/ECX the right way round: 31 rows -> MATCH (iter 32).

**`track_here`**: 0x2844c, 52 bytes: facing's track pair -> (vec_x, vec_y), vecp pointing at it (caller 0x305cd in 0x2fd8c). Index first and the int alias of vectors: the char * form loads vectors first.

**`view_box`**: 0x28480, 488 bytes: the view box around the kart (callers 0x134ac, 0x135a4, 0x2de14, 0x2f9b4): the track points 0xa0 steps behind (index sight_left) and ahead (sight_right), each scaled by 0x462 through vec_scale and offset by the kart (view_x, view_y); the box (sight_x1, sight_y1) - (sight_x2, sight_y2) holds both and the kart. Then facing's pair into vec_x/vec_y and dir_x/dir_y.

**`cycles_step`**: 0x28668, 259 bytes: steps the two colour cycles while cycle_wait runs (callers 0x2f7a0, 0x308e8): every cycle4_every frames cycle4_step (0..3) picks cycle4_pal + 12 * it for dac_put8; cycle_step (0..8) picks cycle_pal + 15 * it for dac_put5 every cycle_every ticks of cycle_wait, but at 3 it waits cycle_rest and jumps to 4.

**`kart_dirframe`**: 0x2876c, 128 bytes: curdriver's direction frame from its track position (caller 0x288bc in 0x287ec): octant = pos / 0xf0, frame = octant & 7, moved one on (wrapping 0..7) in the second half of a 0xf0 step - up when pos > octant, else down; f1a = octant_view[frame].

**`players_frames`**: 0x287ec, 426 bytes: each player's sprite frame as seen by viewer cur_player (callers 0x134dc, 0x135e5, 0x289b4): my_octant is the viewer's direction class from facing (as kart_dirframe); per player (curdriver, drv; in two-player or the first two of split screen kart_dirframe first) f38[viewer] = side_seen[my_octant][f1a]; with f28[viewer] clear, f30[viewer] is set for frames 0/2/4/6 of the other karts in a net game, else for frame 4 with f5c clear.

**`sprites_build`**: 0x28998, 84 bytes: builds the frame's sprite list for viewer cur_player: clears bump_now and the count ncrecs, starts the records at arr79a28, sets the player frames, projects players, ents, the own kart, the start lights (while lights_shown) and shots, and draws the list if it has any.

**`hit_timer`**: 0x289ec, 289 bytes: curdriver's hit timer (caller 0x28ce7 in 0x28cac). The limit is 0x21 ticks for f58 1, else 0x32 (4 in a net game). At 0x32 the hit voice alternates: f58 2 <-> 3 with voices 0x19 / 0x18 when the voice channel is free (the first voice_check gets 0x19 for 2, 0x18 for 3, the uninitialised value otherwise). When ticks2 - f4c reaches the limit f58 is cleared; in a net game voice 0xd plays, f56/f58/f5c clear, f02 = 2 and duck_score rises by 2 for the kart whose face is duck_face_alias, else by 1, capped at 0x63.

**`kart_catchup`**: 0x28b20, 380 bytes: catch-up for the computer kart in place n (caller 0x28da9 in 0x28cac), single-player races only (not split screen, net voices or kid_mode). From place 4 on, while curdriver->f04 is not 0 or 1: a kart more than 7 - n + catch_up behind karts[0] (f2e) goes to state 3 with f0e 0x7d00 and speed f0a = speeds[cpu_top] + 0x10/0x1c/0x24/0x28 for places 4..7; a close one leaves state 3 for 2. From place 5 on, curkart->place 1..3 adds to cpu_steps. Written on cpu_steps directly: the game holds it in CX for the whole function (and our build does the same); d is an int (movsx load). differs (near-miss, 1 real block): after `f0a = d` the game reloads `mov cx,[ebx+0xa]` for cpu_steps, ours copies EDX. Tried: a local c (6 declaration orders, register), short d, chained assignment, volatile read, a local struct pointer, a different lvalue for the read; iter 31 `(volatile short *)&curdriver->f0a` on the read - 9.5b still forwards the word store into `mov ecx,edx` (GOTCHAS). The other 20 fndiff rows are 3 masked-fixup `[ebx-@]/[ebx+@]` fakes and 17 alignment-epilogue rows (ours 396 bytes vs the game 380, LAYOUT-class).

**`cpu_drive`**: 0x28cac, 954 bytes: drives the computer karts for one frame (callers 0x3277c, 0x3278d in 0x30aae). Per player (curdriver, drv; not the human ones: 0, and 1 in two-player or split screen; f58 set runs hit_timer instead; net games skip f02 == 2): the f04 state sets the step count cpu_steps - 0: f0c steps for f06 frames, then 1; 1: f0a steps for f0e frames, then 2; 2: f08 steps and kart_catchup; 3: f0a steps until f0e runs out or the gap to karts[0] closes, then 2. A spin (f00, 3 = the other way) pushes x by f14, which falls by 4 a frame. In state 2 a kart within 0x14 (x + y distance) of another adds 0x3c steps; kid_mode without race_over takes 0xc off (at least 4). Each step reads the next (x, y) of the track line at f5e (x + the push), moving to the next trklines[] entry (f1c, wrapping after nlines) when f10 runs out, and checks the human karts: within 0xe sets f02 = 1 and that kart's f7c.

**`kart_frame`**: 0x290a0, 3436 bytes: the human kart's frame (curkart; callers 0x325b7, 0x326cf in 0x30aae). fall_state 1: the kart is pushed 0x40 back along the track pair at facing, kept in 0x400..0xbfe, and (at_x, at_y) is 0x7c further. fall_state 0: while knocked out (f0a) the hit animation (f18 0xe, f1a 0..7, spin_anim/turn_anim) and f0c count down; otherwise the steer keys (ctl_right right -> steer_right, ctl_left left -> steer_left, swapped while f14) pick the lean animation f1c, btn_go accelerates (f42 up to 0x64, +6 in two-player/net, 0x36 under kid_mode), btn_brake brakes (f42 - 8, voice 0x11) and its hold drives the dope animation, btn_hop hops (f06, voice 0x11), f42 maps to the speed f26 through speeds; then kart_state, kart_move and the boost zone (surf_class 2: in_zone, voice 0xc, f42 0xa0). Every frame f18 > 0 (one tick since f32) steps animation f18: 1/2/14 the hit frames, 3/4 the hop, 5 lean f1a toward f1c, 6/7 look_anim frames with a 3-tick hold into 8/9 (the stamp is the dword at +2), 10 the win voice and tb7b378, 13 the tb7b238 loop. Animation resets go to f18 0, f1a 2, f1c 2, f00 0 with turn_anim. MATCH. The game holds curkart in EDX and copies it into EAX at twenty places. KEEP_CURKART (a store of the pointer to itself through a local) makes 9.5b do the same, and so does a local copy that is alive over a few statements (the f06 lines, and f1c/f18 after a left turn at a standstill). What the original had there is not known. The self-copy of f18 in front of the switch, the double copy before f3c = 1 and the empty if before f22 = 0 make no code: they only order the register allocator's list.


## hud.c

**`hud_draw`**: 0x29e0c, 1114 bytes: the race HUD (callers 0x13684, 0x314f2, 0x3195d), not in split screen without split_screen, a demo_state mode other than 0/3, or a net game. One player: the lives digit karts[view_on[0] ? 0 : 1].f6c at (0x76, 0xb); two players: both scores (karts[0].wins/karts[1].wins, the own one first by netgame) as two zero-padded digits from the font at 0x6e380 by character. With split_screen: the two 'SCORE' panels (box_draw) and in the full screen both scores at (0x107, 0x64) and (0x107, 0). Then, in a one-player race with no lives left (curkart->f6c), GAME OVER and the song_over tune to its end (or 500 ticks without music), then the menu song.

**`showlines_def`**: index, not a pointer: the game's `mov esi,0x3c; add esi,netstats`

**`showlines_def`**: 0x2a268, 425 bytes: shows netstats[1..n] in a centred box (the width from netstats[1]) on the dimmed palette (page_to 0xbb80, page_draw = page_from = page_shown; restored after), then with `wait` waits for a key (escaped = wait_input(1)) or else until ticks passes t (callers 0x113f3, 0x18de3 and more). Defined under its own name: the callers' prototype carries a pragma for the ECX pass-through. Iter 73: 18 -> 13 rows and the game's 428 bytes with `for (i = 1; i <= n; i++, y += 9) print_at(x, y, netstats[i], 0)` - an index loop, not the line pointer: 9.5b folds a pointer's `&netstats[1]` into one immediate, an index's strength-reduced pointer starts as `mov esi,0x3c` + `add esi,netstats` like the game (probe: the shape needs an int index, GOTCHAS dead-end entry rewritten). Left: the x/y vs n/wait slot order and the two `mov ax` loads (`int x, y` fixes the loads but gives y a register: 24 rows). MATCH (2026-12-23): x and y are ints cast to short at print_at, i starts before the loop, page_draw is stored before page_from (0x2a2b1) and page_to (0x2a3dc), and x is mentioned first so it gets the slot at esp+0 (the self-copy is a stand-in for whatever did that).

**`msgbox`**: 0x2a414, 152 bytes: one line in a centred box, 0x10 high, at row y (0x5c when 0).

**`minimap`**: 0x2a4ac, 364 bytes: the minimap (caller 0x2a935 in 0x2a92c), while map_mode: the map image map_pic at (0, 0x3c), 0x32 x 0x4e, then a dot per player (pixel_plot) at the track position mapped through the 0x800-entry tables MAP.XY (map_dot_x for x, map_dot_y for y, +0x3c), x/y - 0x400 clamped to 0..0x7ff. Colour 0xff for the own player (1 for netgame 2), 0x54 for the other one in a net game with more than two players, else 0x5a. MATCH (iter 36): spr_x and spr_y are the clamp variables themselves; the game caches spr_y in ESI across the loop because it is the working variable (no local copies).

**`time_str`**: no code; cuts the block, see the note

**`time_str`**: 0x2a618, 224 bytes: formats a race time t (tenths) as "MM:SS:T" into out (callers 0x2a9a4, 0x2aa19 in 0x2a92c); a time over 0x8ca0 (one hour) shows as 0 and clears racetime. MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE.  Here t = 0 stays before the store to racetime (0x2a62b). 27 -> 2 rows before that: `buf[6]` (5 to 8 give the frame) and `sec = t / 10; min = sec / 60; sec %= 60;`.

**`time_draw`**: 0x2a6f8, 70 bytes: draws the 7 characters of s at (x, y) with the 7 x 9 font at 0x7d618 (indexed by character; callers 0x2a9c9, 0x2a9e4).

**`lap_banner`**: 0x2a740, 491 bytes: the lap / finish banner for the two players (caller 0x2b15a in 0x2a92c), outside demo_state modes. While karts[i].fe4 (the banner, 1-based into giggle_pics) runs: the frame fe4 (0..3) of giggle_pics[fd4 - 1] (0x688 bytes each), or with fe0 (finished) puff_pics[3 - fe4] moved down 8; shown for split-screen players (the second one p2offset higher) or the viewers in view_on[0]; offset by the GIG.MOV path entry fe8 (0x7b548: x + 0xfa, y), which advances until fe0 is 1 and after banner_steps restarts with fe0 = 1. n is reused for the 3 - f index and the show flag (one register in the game); 3 - f is written f + 3 - (f + f) for the game's lea/lea/sub. After frame 3 a finished banner ends (fd4/fdc 0, its sound stopped); an ended sound (FX_SoundActive) calls car_finished first.

**`overlay_draw`**: 0x2a92c, 2370 bytes: the race overlay (callers 0x1367f, 0x2fb6e): the minimap; in a one-player race the clock (racetime, total_time while race_over; reset unless race_state is 2) when optclock or race_class 4; in a net game the countdown duck_time - racetime (time_up set at 0) and the count duck_score; the msg_shown message; in two-player / split screen the second banner (karts[].fc0, like lap_banner at x 0x8d, but shown where view_on[0] is clear); per player the engine pitch from the speed karts[].f26 and the speedometer needle f28 (shown with optspeed: icon speed_panel and two digits of 0x7c118) easing toward 2 * f26; the place icons (0x6e6ec); the pickup counts karts[].f6a; the blinking light f96/f98 (wrong_way1/wrong_way2); in demo_state modes 2/3 the ofont2 panel instead of the rest; else lap_banner and LAP n / LAST LAP! / FINISHED! (race_over) while f94, unless banner fd4 runs. MATCH (2026-12-23): the last loop counts with t, not i. With i in all six loops the allocator's ties fall the other way in the place-icon loop (0x2af07), whatever the declaration order; a second counter turns them. That it is t and only the last loop is one of several solutions, and the declaration order was found with tools/wcc95/slotsearch.py: neither is known to be the 1994 text. The three self-copies are weight stand-ins without code.


## results.c

**`leaderboard`**: 0x2b270, 744 bytes: the leader board between races (caller 0x2c1fb in 0x2bff0): " LEADER BOARD AFTER " + the race name (0x6aa68) centred at y 4 (11 px per character), two POINTS headers, then places 1..nplayers + 1 from the sorted table 0x799d8 (score, player) in two columns of four, 0x26 apart: the name padded to 8, the two-digit score and the face. The own player's (myplayer) and, in split screen, the second player's (player_two) place is returned through the pointers (x, y, player, place) instead of drawing the face, for the caller. i is an int read as short (`cmp word ptr`), so its slot 0x5c lies under row's 0x60: slots go to the smaller types first, from the top down, and a short i would get the higher one. `row = 0x32` stands in the title's block, before that call (the scheduler's tie). Three pointer self-copies are weight stand-ins.

**`bigdigits`**: 0x2b558, 143 bytes: n as two digits (leading 0) in the 0x16 x 0x1d font 0x6e350 at (x, y), 0x16 apart; spr_x ends after the second digit (caller 0x2b86c in 0x2b5e8).

**`duck_screen`**: 0x2b5e8, 1518 bytes: the Duck Shoot screen on ORDER.PCX (callers 0x17e41, 0x31142). With after set (the shoot is over) the score duck_score enters the four-place hall of fame 0x6e768 if it reaches a place (jingle song_win, enter_name, the lower places move down) and is shown big; before it the two-line instructions. Then the two drivers' faces (digger_face_alias facing right, duck_face_alias left), THE WACKY DUCK TOP SHOOTERS with the table, after the shoot the race song song_menu2 again, PRESS FIRE, fade_in and wait_input. Without after the function returns right after the table (0x2bad6 `je` to the epilogue 0x2bbc9): no PRESS FIRE, no fade, no wait - CONFIRMED by the bytes (the caller does the rest). MATCH (2026-12-23): MUSIC_ONCE, music_start(x, 0) with a block's end after its arguments (0x2b692-0x2b699).

**`overall_winner`**: 0x2bbd8, 1045 bytes: the two-player overall winner on ORDER.PCX (caller 0x31468 in 0x30aae): the scores karts[0/1].fd0 capped at hits_target; the higher one (myplayer for car 0, player_two for car 1) IS THE OVERALL WINNER! with the face, or YOU HAVE BOTH DRAWN! with both. PRESS FIRE (the net second player waits for player one); in a net game the fire is exchanged with net_key (player one sends 1), EXCESSIVE ERRORS! on failure.

**`race_results`**: 0x2bff0, 4722 bytes: after a race (callers 0x315fa, 0x31e01 in 0x30aae). The points players[].f1e / face go to standings[1..] (0x799d8), sorted by score with rec_swap, and leaderboard draws them on ORDER.PCX; the own (and split-screen second) face then talks (faces[].img[0..7]) until fire (net: exchanged with net_key). After the last race (cup_race 5): the places with equal scores are grouped onto the three rostrum steps (two in a two-player game; a player not on it stands left / right), or with a bonus track won (race_class 3, bonus_won) three showlines lines and bonus_race = 1. Else THE ROSTRUM on WIN.PCX: the karts drop in (puff_pics frames, phase 1), then stand as faces, the own kart animated (lose_anim) and the side ones (win_anim), a duck (cup_pics) walks to the winner, and the flags (gn7eb24[g]) rise on each step with voice 0x17; fire ends it (the own winner first goes to scores_screen). MATCH (2026-12-24). The fire test leaves early (`if (!btn_go) continue;` 0x2d1f1), so scores_screen needs no second look at btn_go. `w = 0xc` stands twice (0x2c311): assigned once it is folded into the compare. Which counter shares which variable is one of several solutions, not evidence of the original's; the self-copy of n and the empty test before MUSIC_ONCE are stand-ins.

**`result_msg`**: 0x2d264, 406 bytes: the result message (caller 0x31896 in 0x30aae) into msg_text with msg_shown set and centred at msg_x (8 px per character): in time trial (race_class 4) TIMES HAVE BEEN RECORDED, else by the place of player cur_player the line of race cup_race from the 0x28-byte tables 0x63d44 (1st), 0x63e0c (2nd), 0x63ed4 (3rd). The case bodies keep a dead race_class == 4 branch (YOU ARE (TOO) GOOD! TRY A REAL RACE!, except in race 5) that the game also has.


## shots.c

**`bump_turn`**: 0x2d3fc, 255 bytes: a pending turn bump (bump_now; callers 0x2f7a5, 0x2fa2c in 0x2f794): facing turns by 0x12 (left with bump_side 5, else right) in 0..0x780, the move vector is applied, and on bump_row 2 / 1 with bump_speed curkart->f42 rises / falls by 0x28 within 0..0xbe.

**`shots_clear`**: 0x2d4fc, 73 bytes: clears karts[0..1].f12/f04 and every shot's live flag f04 (caller 0x300fb); curshot is left past the table. MATCH (iter 94): the shot pointer is the global curshot walked in place - there is no local for it, and the game's EBX is the compiler's cached global (`mov ebx,0x7f2b0` 0x2d4fe, one store `mov [curshot],ebx` 0x2d53c); a local `p` gives EBX to the counter instead.

**`shot_fire`**: 0x2d548, 223 bytes: launches a shot of kind for player (callers in 0x24364): the first free slot (f04 0) gets speed 0x10 for kinds 1 and 6 (else 0xa), range 0x3e8, the direction shot_heading and position (at_x, at_y); shot_step(0) moves it off the kart, then the animation (shot_pic, shot_frames frames of 0xea). curshot ends on the shot (or past the table). MATCH (iter 37): the loop walks the global curshot itself (the game caches it in EDX, stores it before shot_step, reloads it after - GOTCHAS cached-global lever), and shot_from = facing sits after the y store (found by tools/wc/permute.py, round 1).

**`gig_sound2`**: 0x2d628 / 0x2d67c, 81 bytes each: the GIG sound of a car's banner (gigs[n - 1] at sfxvol, n-- kept apart, priority 0x22): gig_sound2 for the second banner fb0 (handle fc8, playing flag fcc; overlay_draw), car_finished for the lap banner fdc (handle fec, flag ff0; car_laps, lap_banner).

**`kart_buttons`**: 0x2d6d0, 634 bytes: the human kart's special buttons (callers in 0x30aae). Outside race state 2 only fire stays; in two-player / split screen a pending gig_asked starts the second banner (fbc counts them, voice 0x1a from the sixth) with its GIG sound. Keys and buttons are dropped while the kart is busy (f20, f7e, f06, race_over) or players[].f58 runs. Outside demo_state modes, buttons 2 + 1 with ability bit 1 start a boost (fb4, f42 0xa0, speed speeds), and 2 + 0 with bit 2 a jump (f0a; ends a f44 state).


## net.c

**`netkeys_in`**: 0x2d94c, 92 bytes: the received key byte keys_in as the second set of controls (caller 0x31fb9): bits 1/2 keys cd5/cdd, 4..0x20 buttons b40..b46, 0x40 esc_now. Reads keys_in in every statement, no local (iter 93s: the local-c spellings put c in AL; the game's DL is the compiler's own temp for the global, findings/compiler.md).

**`netkeys_in1`**: 0x2d9a8, 57 bytes (no caller found): the same byte as keys cd6/cd3, button b40, esc_pressed.

**`netkeys_out`**: 0x2d9e4, 65 bytes (no caller found): packs keys cd6/cd3, button b40 and esc_pressed into the byte keys_out to send (chat_out cleared). Builds the byte in keys_out itself, no local (iter 93s: every local-c spelling put c in AL; the game's DL is the compiler's temp for the global, findings/compiler.md).

**`netkeys_pack`**: 0x2da28, 104 bytes: packs all local controls (keys cd5/cdd, buttons b40..b46, esc_now) into the byte keys_out to send (callers 0x19811, 0x1ac3f); chat_out cleared. Builds the byte in keys_out itself, no local (iter 93s: every local-c spelling put c in AL; the game's DL is the compiler's temp for the global, findings/compiler.md).

**`com_getc_wait`**: 0x2da90, 111 bytes: com_getc (inlined) retried until a byte comes or timeout ticks pass; -1 on timeout. int, not short: net_recv uses the inlined result without a cwde.

**`net_recv`**: 0x2db00, 312 bytes: receives one packet (caller 0x2de44 in 0x2dd30): six values, the first 'Z', 'D' or 'W' (other leading bytes count as noise; after noise_timeout ticks of noise net_bad = net_bad_max and give up), each within byte_timeout ticks. Fewer than six: timeouts, 'N'. The CRC of the first four (crcupdate) must equal the bytes 4 and 5, else badcrc, 'N'. A 'D' packet carries recv_keys / recv_chat; recv_seq = value 3; returns the type. net_bad counts errors. `crc ^= crc; crc ^= o` is a stand-in for `crc = o`: the game keeps crc live (in CX) past the load of EAX.

**`net_send`**: 0x2dc38, 247 bytes: sends one packet (callers in 0x2dd30): type, a, b (zero for 'Z' and 'W'), net_seq, then the CRC of those four, low byte first. buf[12] puts the CRC at esp+0xc as in the game; the send loop is unrolled by the compiler, which keeps buf in memory.

**`net_key`**: 0x2dd30, 576 bytes: one exchange of the control bytes with the other machine (key, flag; x set while racing). A 'D' packet carries ours, the reply 'D' carries theirs (into keys_in / chat_in) and is acknowledged with 'Z'; 'W' means wait. The sequence byte net_seq advances when the exchange completes; a stale packet (recv_seq < seq_low) makes us resend 'W'. With x the game draws (view_box, sprites_build, 0x2f794) while waiting. A half-done exchange is parked in net_waits / wait_kept / resend_kept / keys_next / chat_next and resumed by the next call. Returns 1 once more than net_bad_max errors (net_bad) pile up, else 0. The inner switch has case 'Z' first (layout). seq_low is the low byte of net_seq: `mov ax,[net_seq]; xor ah,ah; mov [seq_low],ax` at 0x2dd42-0x2dd4e, so the load goes through a word-typed alias of net_seq (w7ed8c).

**`com_wait_byte`**: 0x2df70, 152 bytes (no caller found): com_getc until a byte comes; without esc gives up after 0x110 ticks (net_error = 1), with esc when key 0xcd0 is 1 (net_error = 2); 0 then. The start time is left in com_start. `c ^= c` and the three self-copies are stand-ins: as in com_expect c (EAX) is still live where the game computes `ticks - t0` in ECX.

**`com_expect`**: 0x2e008, 158 bytes: com_getc until the byte want arrives (1); key 0xcd0 aborts (net_error = 2, 0); a non-zero timeout gives up after that many ticks (0). com_start = start. `c ^= c` (the same `xor eax,eax`) and the self-copy of want are stand-ins: the game computes `ticks - t0` in ECX because c (EAX) is still live there; a plain `c = 0` leaves EAX free and takes it.

**`com_flush`**: 0x2e0a8, 82 bytes: drops everything in the receive buffer.

**`net_sync`**: 0x2e0fc, 315 bytes: starts a link (caller 0x20a86 in main_menu): clears the packet state and counters, sets the hang-up text NO CARRIER, drains the line, then player one (netgame 1) sends 0x7f until a 0x7f comes back (0x28-tick waits), the other side waits for 0x7f and answers it. Returns 1 when aborted (net_error), else 0 with linked set.


## demo.c

**`demo_start`**: 0x2e238, 145 bytes (caller 0x30f77): record: opens <level>.MAC for writing; play: first run.

**`demo_start`**: 0x2e238..0x2e3f4: demo recording and playback (demo_state 1 = record, 2/3 = play). The recording is the .MAC file (one control byte per frame, demo_rec); playback reads the .BMC entry, runs of (count, control byte) at 0x7d9a0.

**`demo_load`**: 0x2e2cc, 75 bytes (no caller found): loads the runs of DAT entry name.

**`demo_rec`**: 0x2e318, 47 bytes (no caller found): packs this frame's controls and appends them. differs: only the call displacement to netkeys_pack (the near misses before it are 4 bytes shorter here in total); the code is identical.

**`demo_play`**: no code; cuts the block, see the note

**`demo_play`**: 0x2e348, 169 bytes (no caller found): sets this frame's controls from the current run. MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE.  Here the store to demo_keys must stay with the copy before the first mask (0x2e35f-0x2e367).

**`rows_pad`**: 0x2e3f4, 172 bytes (no caller found): pads menu rows 1..n with spaces to the length of row a.

**`trial_book`**: 0x2e4b8, 4080 bytes: the TIME TRIAL hall of fame for track b of group a (1..3 bronze / silver / gold, 4..6 bonus). With show set (after a time trial, caller 0x31e98) the six lap times of the run (laptimes) and the race time total_time are shown first; a best lap that makes the top four, or a race time at least as good as the record, asks for a name (enter_name) and goes into the book, trials[(a - 1) * 5 + b - 1]. Records are marked with a blinking pointer (arrow_pic) until fire / Esc / a joystick button. The menu calls (0x1911f, 0x1d6ca) only show the book. MATCH. ny and my are plain `y - 10`: the compiler makes the stepped copies itself (0x2ec8b, 0x2eb0a). The music starts through MUSIC_ONCE (0x2e728). The loop counters are shared: i is the counter of the two searches and the blink flag, j that of the shift loop, the lap list and the hall of fame; only `at` is on its own. That this sharing is the original's is likely, not certain. The self-copies give i, pos and nx the weight that puts the variables in the game's stack slots: they emit no code, and what the original had in their place is not known.


## race.c

**`view_at_curpos`**: 0x2f408, 158 bytes (no caller found): the view point for the track position facing (as at the end of 0x288xx's track step): the path vector at vectors[facing] scaled to 0x7c (vec_scale), plus the camera view_x / view_y, into probe_x / probe_y and the shorts at 0x6aaa6 / 0x6aaa8. MATCH (2026-12-23): view_x goes through a local read before the sum. The spill of view_y is the compiler's own; a local for view_y, or for vec_kx, takes a second slot (iter 20 and 97).

**`net_input`**: 0x2f4a8, 632 bytes (caller 0x3105d in the race loop): one frame's controls in a net game. Reads the local controls, F1..F6 (scancodes 0x3b..0x40) give a gig 1..6 in gig_asked, packs them (netkeys_pack) and swaps them with the other machine (net_key with drawing). After the first two frames noise_timeout / byte_timeout get 0x2a8 / 0x16. Too many errors: the EXCESSIVE ERRORS box. Player one (netgame 1) keeps its own controls and takes the peer's into ctl_left2..cc7 / gig_asked2; player two moves its own there and takes the peer's as its kart controls, so both machines drive kart 0 with player one's input. Esc (esc_now) also comes from the peer. The own-controls branch reads keys_in plainly and the other through the volatile alias: with both plain, 9.5b hoists the two masks they share. The game may have used two names or casts there.

**`view_sprites`**: 0x2f720, 114 bytes (no caller found): view_box, the star field when view_on[0], then the sprite list as in sprites_build; view_done = 1.

**`race_frame2`**: 0x2f794, 1528 bytes (callers net_key 0x2de3f while it waits, the race loop 0x310c0): the rest of a race frame after the first view: cycles and turn bumps, the swipe_state curtain of three bars (swipe_y: 1 slides them in to 0x72/0x80/0x8e, 2 out to 0xc7/0xc7/0xb1 setting swipe_done, 3 ends), the second view in split screen (view2_in .. view2_out, with the second player's controls from the keyboard: F1..F6 = scancodes 2..7 as gigs in gig_asked2), the overlays, animations and faces, the crack, and the Pause key (scancode 0xc5) outside net games and demos: palette dimmed, music paused, PAUSED until a key.

**`race_run`**: 0x2fd8c, 10834 bytes: one race session (callers demo_mode 0x1e5d0, main_menu 0x20028 / 0x202ea / 0x204fd). Sets up the karts and views, then restarts at `restart` for every try (crash in split screen, lost life, menu "restart"), runs the frame loop at `loop` until the race is decided, and leaves through `out`. Single-player races outside time trials (self_hidden) start with the camera fly-in along the track; time trials end in trial_book; championship races add the placings to the scores (placed[], 9/6/3 .. 15/12/9 points by class race_class) and go to race_results; a kart that fails to qualify (place > 3) loses a life (f6c) and gets the TRY AGAIN menu. Demo record (demo_state 1) and playback (2, 3; demo_no picks the shown record) are inlined (demo_rec, demo_play). Esc gives the in-race menu (BACK TO RACE / LEAVE RACE / SAVE AND QUIT / RESTART RACE). MATCH since 2026-12-24. The lines `if (i) ;`, `if (j) ;`, `if (sel) ;` and `sel = sel` are stand-ins without code: they change the order of equal values in the compiler's sort (findings/compiler.md "race_run"), which picks EAX or EDX in the camera sum 0x30b0c, the lap compare 0x3161d and the path walk. What the author had there instead is not known. `placed[10]` is sized from the frame: its base is [esp+0x28] at 0x30192, the two scalar slots are [esp+0x3c] and [esp+0x40].


## resources.c

**`render_scales`**: 0x327b4, 41 bytes (no caller found): resets four scale constants of the asm renderer (0x80, 0x80, 0x1000, 0x1000).

**`digger_load`**: 0x327e0, 241 bytes (caller main_menu 0x2028c, before the race loop): picks the first two players other than myplayer into digger_face_alias and duck_face_alias, then loads DIGGER.SP (0x2140 bytes each, 8 frames of 0x428) over their CARS.SP slots in faces_mem (stride 0x31e0) and points faces[].img[0..7] at them. f328d4 (after the loop) reloads CARS.SP. What the mode is: LIKELY a digger race; evidence is only the file name.

**`faces_reset`**: 0x328d4, 573 bytes (caller main_menu 0x202bc, after the digger loop reloaded CARS.SP): puts the eight player sprite file names back into face_files (PANDA, CAMEL, MOOSE, PELICAN, SHARK, RINGO, ELE, TIGER), points faces[i].img[0..11] at consecutive 0x428-byte frames of faces_mem, sets each face's two frame counts f90/f92 (4/2, 4/4, 4/8, 4/8, 2/2, 1/7, 2/2, 1/4), its record size f94 = (f90 + f92 + 12) * 0x428, and img[12..23] plus f90 frames at img[24] and f92 at img[28] from face_mem (the same base for every face). Undoes digger_load.

**`kbd_on`**: 0x32b14, 144 bytes (callers chat 0x1x after ESC, f-net paths): drains the BIOS key buffer, calls kbd_off, saves the current int 9 vector (DOS 0x3509: ES:EBX into oldkbd_seg/oldkbd_off) and installs the game's keyboard handler (asm at 0x40907, outside the C modules) with DOS 0x2509. The undo is in chat (0x2509 with oldkbd_off/oldkbd_seg, then kbd_off).

**`kbd_off`**: 0x32ba4, 169 bytes (callers kbd_on, chat, 0x32c50): clears every key-state byte the int 9 handler sets (0x88cc..0x88ce2 group, 0x7b6d9..0x7b6ef odd bytes) so no key stays held across a handler change.

**`kbd_restore`**: 0x32c50, 71 bytes (no direct caller found): gives int 9 back (DOS 0x2509 with oldkbd_off/oldkbd_seg) and clears the key state; the same steps chat does inline.

**`pic_show`**: 0x32c98, 41 bytes (no direct caller found): pcx_blit with pcx_src = p, pcx_skip = n and page_draw = a for the call, page_draw restored after; the same steps race_run does inline for the demo records. Followed by fade_out's loop tail (0x32cc1-0x32cf7), which the compiler emits here because fade_out is defined next (see there); check.sh differs only in the tail's two rel32 jumps back to 0x1c03a / 0x1c017 (LAYOUT, iter 56c).

**`fade_out`**: 0x1bf94 and 0x32cc1-0x32cf7: fade the palette `p` out to black (callers: frame_draw, main_menu, pal_out and eight more). The mirror of fade_in 0x32cf8: a 0x300-byte working copy (signed bytes), dac_count = 0x100 entries from dac_first = 0, palptr = the copy; with fade_song and musicon set the music fades too (ticks = ticks2 = 0, MUSIC_FadeVolume(0, 4000)); every step lowers each entry above 0 by fade_step (read as a word for the test, 0x1c033), clamped at 0, then dac_load uploads it; stops after a step with no entry above 0. The k counter (0..2) is computed but unused, as in fade_in. Layout (CONFIRMED by this rebuild): defined HERE, after pic_show and before its mirror fade_in, the compiler emits the loop tail (the clamp store, k, i++, dac_load, the epilogue) here, at 0x32cc1 straight after pic_show's `ret`, and the entry block where the tail call in fade_out_screen jumps to it, at 0x1bf94; that is the game's layout. Instruction-identical in both parts; the only differing bytes are the six rel32 displacements between them, each 0x2c4 short = the size our build lacks between 0x1c068 and 0x32cc1, so a LAYOUT match. Spellings that mattered: the copy loop is a `while` on k (a `for` gets an alignment nop; `for` on i swaps the i/k registers), the clamp in the else arm, k short.

**`fade_in`**: 0x32cf8, 218 bytes (callers race_run 0x307a9, main_menu 0x1e9d4, 0x1ec2e, ...): fades the VGA palette in from black to `target`: a 0x300-byte working palette (signed bytes) starts at 0 and every step moves each entry by fade_step towards target, clamped, then dac_load uploads it (palptr = working copy, dac_count = 0x100 entries from dac_first = 0); stops after a step with no change. The k counter (0..2, the RGB component) is computed but unused. iter 97: the init loop is a `do` with `k = 0;` written before `i = 0;`, and `palptr = cur` is written before `dac_count`/`dac_first` - that gives the game's i EDX / k EBX (0x32d20, 0x32d23) and its `mov eax,esp` above the dac_count store (0x32d38). Byte-identical. (The same function as a `for` init loop keeps i EBX / k EDX, 13 rows: iter 97 tried 14 whole-file spellings - the comma order `for (k = 0, i = 0; ...)`, `while` and `for` forms with both init orders, declaration order `short i, k`, chained `k = i = 0` - all 12 to 15 rows.)

**`song_size`**: 0x32dd4, 115 bytes (no direct caller found): size of the DAT entry `name` + pathext (the music extension, .KLM / .MID); datfind seeks to it as a side effect.

**`songs_pick`**: 0x32e60, 1963 bytes (callers main_menu before each race / zone): fills the song table song_files[] (14-byte names + pathext; load_level reads entry cup_race - 1, two-player and net entry zone). One-player: three songs a/b/c chosen by class + metal (race_cup + cup_offset, 1..6) rotate through slots 0..3 (song_turn 1 -> a, 2 -> b, 3 -> c; it starts at 1), slot 4 is OVERDRIV. Two-player / net: fixed BANSHI, KARD, TURBO, BRICWALL, STARBRAI, FLIGHT. `&"NAME"[0]` gives the game's byte-loop strcpy (a plain literal gets movsd) and keeps the names in CONST at 0x61b34 (extern arrays matched the code but shifted every later CONST string).

**`songs_load`**: 0x3360c, 185 bytes (caller 0x35ca4 at 0x36530, start-up): with music on, allocates the race song buffer race_song (0xcb20 bytes) and loads the five menu songs MAINMENU, LEADRBRD, GAMEOVER, SPACEY, ASHES (+ pathext) into malloc'd buffers menusongs[0..4] (0x7c648; menusong = [0]); mem_total sums the bytes. Returns 0 when a malloc fails, else 1. The name offset goes through `n` (the datsize local, homed in EAX) to get the game's EAX/EDX roles; names[i] and six other spellings swap them.


## startup.c

**`mem_alloc`**: 0x336c8, 2832 bytes (caller 0x35ca4 at 0x363f3, start-up): allocates every fixed buffer: the voice / engine / horn sample buffers (only for fx cards other than -1, 2 and 7), the six kart sprite set names and sizes (kartsets[], 38X28 .. 18X13.INF), the level block v7d750 (0x4fa00 + scale_w * scale_h * 4 + the set sizes), the car pool, palettes, picture buffers, sprite sets and fonts. mem_total sums the sizes; on a failure the request size goes to mem_need, the message (the game's own names: "Car_pool", "posmap", "sel_pal", ...) to the log when edited, and it returns 0. Returns 1 after logging "tot malloc".

**`waitkey`**: 0x341d8, 48 bytes (callers sound setup 0x1127, 0x1146, ...; T2.C): drains the key buffer, prints "Press any key when ready.." and waits for a key.

**`players_ahead`**: 0x34208, 408 bytes (no direct caller found): draws every player with f00 == 1 straight ahead of the camera (no turn, no side offset: spr_x centred on 0xa0) with the 4th face frame (img[4]) at the scale of its distance |view_y - y|; a player more than 1000 away gets f00 = 2. A cut-down players_project; LIKELY the start-line view of the karts in front. clipy = the rows cut off the bottom * 4, from the n computed before spr_h is shortened (0x34332-0x3435f). MATCH (2026-12-23), no stand-ins: every skip steps the global itself (`curdriver++; continue;`) and so does the end of the body; 9.5b merges the tails (0x3437c), only the far skip keeps its own (0x3425b). With one shared step the pointer has too few uses for a register and stays in memory: that was the "promotion" this function was thought to miss.

**`pic_at`**: 0x343a0, 184 bytes (caller 0x348f4 at 0x34c08): draws the screen2 picture at the scale of distance d (row ground_y[d], frame size scales[(d - 0x7c) / 0x46, 0..9]), lifted by `lift` and centred on x. spr_y itself is the register value (BX): stored before the call, loaded again after it, 0x3444b. c is a copy of d used once, so it lives in a stack slot (0x343a9). Stand-ins without code: the empty ifs and the self-copies.

**`release_check`**: this spelling gives the game's slot order (permute.py, iter 56)

**`release_check`**: 0x34458, 860 bytes (caller 0x35ca4 at 0x3677f, start-up): the release check. 42.GAM in the DAT means registered and upgraded (edition 3), 20.GAM registered (2), neither shareware (1, and upgrade_lock 1). Shows CHECK.PCX (palette from its last 0x300 bytes into work_pal) with the release lines, the copyright and PRESS FIRE; unless skip_intro, fades in and waits up to 2000 ticks for fire (or the key_select key) or Esc. differs: only the stack slots of n and y swap (game n esp+0x190 and y esp+0x194 - fndiff's game column at 0x344f5 is `mov dword [esp+0x190],2` and at 0x345f0 `mov dword [esp+0x194],0x54`; ours the reverse); declaration order, placement and int/short mixes do not move them. Documented dead end: Watcom's scalar slot permutation (GOTCHAS "Watcom does not allocate scalar stack slots in declaration order", 43 declaration orders probed for enter_name). Iter 30: y first assigned at the top or before the upgrade_lock test (8 rows), int n, y (34 rows). Iter 54: `volatile short n, y` - 18 rows, the two slots unchanged (0x190/0x194): volatile forces memory but not the slot order.

**`tiles_setup`**: 0x347b4, 320 bytes (caller 0x348f4 at 0x34b63): draws the 60 32x32 tiles of tiles_mem (0x400 bytes each) as a 10 x 6 grid with grab32, then fills the 128 x 128 tile-pointer map at tilemap (through tilep) with them repeated: row r of the map uses tile row r % 6, column c tile c % 10. LIKELY the background of a menu screen.

**`intro`**: 0x348f4, 2534 bytes (caller 0x35ca4 at 0x36784, start-up): the intro. Unless skip_intro (skip): the APOGEE song (+ pathext) into race_song; TABLES.DAT as a picture (up to 3000 ticks, fire / Esc after 100); then APOG1.PCX as the camera flies along the demo track (facing from 0x5a0, the view growing from a 1-line strip, spr_y 0x81 / spr_h 1, by 6 a frame) while the screen0 logo drops in with pic_at once the view is full (voice 0xc); the APOGEE song plays once (to its end with music, else 0x16 logo steps). Then the menu song, BEAVIS.PCX (0x110 ticks), and WINTRO.PCX with the eight karts driving past one by one (players_ahead, voice 8 as each starts) until the last is gone, 0x3c ticks and a key. Ends with the WINTRO palette copied to work_pal and CHECK.PCX loaded (palette into main_pal). demo_state is 1 during the fly-over and restored after. MATCH (2026-12-23), from 12 rows: the fread buffer in a local (0x3499a); MUSIC_ONCE for music_start(race_song, 0) (0x34c5c); frame_start in a local with one self-copy in the wait loop (EAX, the difference EDX, 0x3515d); `j == k + 1` once that was right; y and w declared before lift and dist; two self-copies of oldmode for the frame order. The self-copies are stand-ins for weight the source had by other means.

**`vga_check`**: 0x352dc, 69 bytes (missing from the start list; caller see names file): sets text mode 3 (int 10h AX 3), then asks for the display combination code (AX 0x1a00); returns 1 when the BIOS answers AL 0x1a, i.e. a VGA BIOS is present.

**`trial_write`**: 0x35324, 261 bytes (caller trial_book 0x2f01b): writes the time-trial book trials (0xe10 bytes) to <savedir>WACKY<n>.TIM.

**`scores_write`**: 0x3542c, 261 bytes (caller 0x1d0d0, the high-score entry): writes the score rows from scores + 0x450 (0x19e0 bytes, six rows of 0x450) to <savedir>WACKY<n>.HI.

**`duckfame_load`**: 0x35534, 483 bytes (caller 0x35ca4 at 0x36845, start-up): reads WACKY.DTT (0x60 bytes: four records {name padded with blanks to 16, value}) into dtt6e768. When the file is missing it first writes the defaults SHAUN 16, ANDY 12, NUGGET 8, RUEBEN 6. This is the Duck Shoot hall of fame (duckfame, shown and updated by duck_screen).

**`duckfame_write`**: 0x35718, 148 bytes (caller main_menu 0x20585): writes the Duck Shoot hall of fame to <savedir>WACKY.DTT.

**`records_load`**: 0x357ac, 970 bytes (callers detail_full_menu 0x... and start-up, n = the save slot engine): reads <savedir>WACKY<n>.TIM into trials (0xe10) and WACKY<n>.HI into scores + 0x450 (0x19e0); a missing file is first created from the DAT's defaults WAC<n>.OTT / WAC<n>.HTT.

**`cursor_at`**: 0x35b78, 54 bytes (caller end_screen): puts the text cursor at column x, row y (1-based; int 10h AH 2, page 0); without `show` parks it below the screen (row 0x19, column 0).

**`end_screen`**: 0x35bb0, 241 bytes (caller 0x35ca4 at 0x36a2f, on exit): shows the DOS end screen `name` from the DAT (0xfa0 bytes = 80 x 25 text cells, read into screen0 and put on screen by textscreen_show), cursor to the last row, waits for a key. When the entry is missing: beep, "Cannot find DOS end screen %s", key.

**`main`**: 0x35ca4, 3498 bytes: main (called from the C start-up 0x4374a). Initialises the globals, opens WACKY.DAT and reads WACKY.ING into cfg_game, finds WACKY.CFG (in %APOGEECD% when set), checks its size (0xada) and its 0xfa marker, parses the command line (cheats TURBO 1, JUMP 2, HOG 4, ICE 8, FIRE 0x10 into the karts' fe0 flags; NOW skips the intro; /1 /2 /3 the frame rate frame_ticks0 12 / 6 / 0; /DEBUG the error log), checks for VGA, allocates (mem_alloc), starts sound and the three timer tasks, loads songs, sprites and tables (VEL.TAB, VEL2.TAB, VIEW, SLP), sets mode 0x13 with the BEACH.PCX palette, installs the keyboard handler, runs the release check, the intro and the main menu; on the way out END1.PCX for the shareware release, shuts everything down and shows the DOS end screen (WWSW.BIN / WWREG.BIN). MATCH (2026-12-23). `k = 6` stands before the sprites_load call (0x3656f). Which uses share a variable decided the rest: the exact text has one flag for the CD path and the VGA test, one palette pointer, `v` for the options too and `bad` as the VEL2 counter. The sharing is what the search found, not proof of the author's names. setvmode sets ah before al (0x35dd0), the size test is an inlined flength (0x36002). Self-copies and the int copies are stand-ins, no code.

# Remarks from inside the functions

Moved on 2026-12-25: registers, stack places and addresses.

## car_select.c

**`cars_menu`**: 0x60 goes through EAX, the inlined helper | the top row's four icons (0x1a4b1) | the bottom row's four icons (0x1a52d) | 0x1a5c6 movsx eax,cx = the centred capx, not label_x (iter 60) | in front of these calls: they use EBX and ECX, so blink gets EDI | the frame-10 variant (0x1a6b8) | the nine-record walk (0x1a777) | 0x1a8f6 add dword [0x7d838],4: once per pass, not per row | F1 on the local keyboard (0x1ab47) | all eight icons (0x1af29, 0x1af8a cmp eax,0x60) | the locked-car nag, not in a net game (0x1b27a) | the f2 latch of 0x1b946 records the slide direction | the chosen car's voice (0x1b987) | 0x1bbbb, the jump table at 0x1a370 | lea eax,[eax+eax*4]

**`grid_shuffle`**: 0x1be4e (clib srand at 0x430ac) | 0x1bea6 (the pre-test 0x1bea8 is on seat, eax)

**`duck_targets`**: 0x1bf04 (the game's first load)

**`date_text`**: 0x1c9b8 (arg eax = esp+0x40) | 0x1c9bd movzx eax,BYTE [esp+0x40]; call 0x425f9 | 0x1c9db (inlined strcat, repnz scas + copy) | eax = month*4 - 4, esi = esp + eax | 0x1ca75 movzx eax,WORD [esp+0x42]; edx = esp+0x30 | 0x1ca83 (edi re-armed from ebp = s at 0x1caa9, 0x1cabf) | cmp ecx,0xa; jae exit

**`help_screen`**: the game computes len*8 first | 0x1c3b4, base added at 0x1c43d | a self-copy: t gets EAX, the difference EDX (0x1c826)

**`enter_name`**: 0x1cb74-0x1cb8c (both inlined) | 0x1cbbf, the literal 0x60d8c | print_at takes an int y: the movsx at 0x1cbc1 | 0x1cc81, the literal 0x60da0 | 0x1cc8d, the literal 0x60db4 | EDI (0x1ccb8)


## demo.c

**`trial_book`**: emits nothing, see above; so do the next five


## drivers.c

**`view_box`**: this order (one of five of 24) gives the registers

**`hit_timer`**: the inlined since2() shape

**`cpu_drive`**: this order (of 120) gives the game's registers


## engine_sound.c

**`engine_stop`**: 0x10bf0

**`sfx_play2`**: 0x10c20

**`sfx_play`**: 0x10c90

**`engine_clear`**: 0x10cec


## files.c

**`track_load`**: the game's `lea edi,[esi+0x360]`, 0x27d80

**`kartsets_load`**: loaded before datfile


## hud.c

**`hud_draw`**: music_start, called (not inlined)

**`showlines_def`**: emits nothing; the first mention of x gives it the slot at esp+0. x is not set yet, so other compilers must not see this

**`time_str`**: 5 to 8 give the game's frame (0x10)

**`overlay_draw`**: esp+0x14 | a time, then the counter of the last loop (esp+0x28) | esp+0x2c | esp+0x20 | esp+0x30


## karts.c

**`kart_hit`**: <=: the game's bound (0x2189e jle)

**`shot_hit`**: 0x21b11 lea edx,[eax*2]: f38's byte offset (shot_hit) | 0x21ab9 je: the block runs when v7ec74 != 0 | read at 0x21b1d, above the f58 store

**`kart_line`**: this order gives the game's BX/CX/SI/DI | through the swap temp: movsx eax/sar/mov edx,eax

**`shot_line`**: this order gives the game's BX/CX/SI/DI | through the swap temp: movsx eax/sar/mov edx,eax

**`kart_bump`**: these six emit nothing; they stand in for uses that set the order of the stack slots


## link.c

**`karts_clear`**: EDX: movsx eax,dx / cmp dx,1 | +0x5a first, then the inc, then .face (0x183a7-0x183b1)

**`link_open`**: esp+0x00: itoa's buffer | esp+0x2c | 0x1db72, overwritten below when comdelay is set | 0x1dc41-0x1dc7d, inlined

**`wait_connect`**: screen_keep, inline | screen_back, inline | screen_keep, inline | screen_back, inline | screen_back, inline

**`dial`**: esp+0x00 | esp+0x2c | esp+0x54 | EDX; jb against strlen (0x1df71) | first: the game's xor edx,edx sits in the strcat (0x1decc) | before the copy: the game's store is in its unit (0x1defb) | screen_keep, inline | 0x1dfcf-0x1e00b, inlined | screen_back, inline

**`answer_call`**: screen_keep, inline | 0x1e14a; the failed wait goes to 0x1e234, after the return | screen_back, inline | screen_keep, inline | screen_back, inline | screen_back, inline (0x1e241)

**`demo_mode`**: esp+0x00 | esp+0x14 | esp+0x2c | ESI, EDI: movsx loads (0x1e461) | the tree 2 / <2 / 3 | 0x1e397-0x1e44a, demo_pics[i] in EBP | re-read as the setup does: movsx eax,di (0x1e6c0)


## main_menu.c

**`sound_test`**: ECX | 0x1e6fd; `play = 1` is the cold arm (0x1e730) | fxvol 0x77428, not sfxvol

**`volume_menu`**: esp+0x114: x after the label text | esp+0x00, rows[1..3] | esp+0x118 | esp+0xf0: each row's y | esp+0x100: 1 music, 2 sound fx, 3 engine | esp+0x128 | esp+0x110 | esp+0xa0: the centred help lines | test eax,eax / jge (0x1eb77): < 0, not < 1 | up, 0x1ee50 | down, 0x1ee73

**`credits_page`**: EAX, kept for print_at's cwde (0x1ef60)

**`credits_screen`**: EDI: movzx loads (0x1efd2) | esp+0x08, esp+0x00, esp+0x0c, esp+0x10: this order is the closest | EDX, EBX, ESI, ECX | a self-copy: weight for `first` in the allocator | 0x1efcb; the scheduler moves it up, its place breaks a tie | .x (0x7b19e), not .x2 | a self-copy, as above

**`link_menu`**: EDX after the second menu | the tree 2 / <2 / 3

**`main_menu_names`**: 0x1f812, inside the last copy's unit


## places.c

**`view2_in`**: the game has int f5e at +0x5E: pack(1) confirmed | raw short/int at an absolute address (Watcom folds [reg+disp] like the game)


## projection.c

**`setvmode`**: first: the order of the copies inlined in main (0x35dd0)


## race.c

**`view_at_curpos`**: read first, as the game does: its spill of view_y needs it

**`race_run`**: [esp+0x28]; frame 0x44 with two slots from 0x3c (0x2fe4d)


## race_menus.c

**`cup_menu`**: the same, not inlined | esp+0x300: "SB1.PCX" dat name | esp+0x328: "B" or "" | esp+0x33c | esp+0x314 | esp+0x000: working palette | +0x5a first, then the inc, then .face (0x183a7-0x183b1)

**`zone_menu`**: esp+0x000: working palette | esp+0x328: pal_flash a4 toggle

**`class_set`**: TIME TRIAL (0x19eac's menu): no class line


## race_setup.c

**`duck_check`**: +2, not place (0x16ec5 cmp [eax+0x6aa92],2)

**`grid_random`**: EDI across the rand loop: `mov edx,edi` 0x16f72

**`faces_load`**: 0x1741a, before the length 0x17425

**`race_load`**: esp+0x00 | esp+0x50 | [esp+0xa0] | shared tail: 0x179f5 | loaded before datfile


## scores.c

**`scores_screen`**: esp+0x28 (0x1ce68) | esp+0x3c (0x1cf5b) | esp+0x54 (0x1ce83) | j: esp+0x50 (0x1cf5f); i: BX (0x1ceb9) | ECX (0x1cf8c) | 0x1cf2f/0x1cf44/0x1cf4d: the game's temp is ECX, not CX | 0x1ce1c-0x1ce26, the string 0x60dc4 | 0x1ce57 mov dx | the empty heading is 0x600ac | 0x1cea6-0x1ced1, the displacement 0x7775c | 0x1ced5-0x1cf00, the displacement 0x778cc | 0x1cf04-0x1cf2d, the displacement 0x77a3c | guarantees the loop below takes a slot | 0x1cf72, the inc test at 0x1d0b9-0x1d0c3 | k in ECX | 0x1cfd5-0x1cff2, +0x1a first | 0x1cff3-0x1d01d, +6 second | 0x1d0e2-0x1d114, inlined by -oe like the game's

**`race_records_menu`**: 0x1d147-0x1d153, the esp slot restored at 0x1d32b | EDI: menu()'s initial cursor and the choice | 0x1d168 (1 on the first pass) | cmp/jne, the "" block falls through | DL (0x1d178), the other arm's copy AL (0x1d1be) | a self-copy: weight for c in the allocator | 0x1d2de-0x1d2ee, movsx EDI,AX

**`trial_records_menu`**: esp+0x00: itoa's buffer (0x1d590, 0x1d5e7) | esp+0x14: " BRONZE " etc., 9 bytes used | esp+0x2c (0x1d349-0x1d358) | esp+0x24 | esp+0x28, esp+0x30 | 0x1d516 -> 0x1d6f0 | the tree 2 / <2 / 3 | 0x1d571, the test at 0x1d643 | 0x1d6a8 -> 0x1d35c

**`scores_show`**: esp+0x78, itoa 0x1d9d8 | esp+0x8c | the tree 2 / <2 / 3 | 0x1d8b2, before the two slot stores | 0x1d8cd, the test at 0x1da43 | the stamp, 0x1d94c | one digit: "07"; num[0] is read first (0x1d9f1) | 16-bit add + movsx, 0x1da07-0x1da22


## serial.c

**`crchware`**: 0x10260

**`mk_crctbl`**: 0x10298

**`crcupdate`**: 0x102cc

**`com_dtr_on`**: 0x1051c

**`com_close`**: 0x1053c

**`xfree`**: 0x10b90

**`engine_keep`**: 0x10ba4

**`engine_back`**: 0x10bb4

**`com_shutdown`**: 0x10bcc


## sound.c

**`voice_play`**: v unused: game callers pass 1 or 2 args (EDX)


## sprites.c

**`wtext`**: volatile: keep it a real array, the game's slots 0/4/8/0xc


## startup.c

**`mem_alloc`**: startup.c: starting and ending the game

**`intro`**: self-copies: they order the frame slots, see the note | loaded before datfile | a self-copy: t0 gets EAX, the difference EDX (0x35162)

**`main`**: 0x3656f, before the call | side_seen_set[i][j], j first: 0x36583
