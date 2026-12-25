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
- `v7eca4` (menu.c): pointer_left declared above
- `arr16` (race_setup.c): 0x6AA90: per-vehicle state shorts (0x68 stride)
- `order_a`, `order_b` (race_setup.c): 0x7D7CC / 0x7D7E0: start order tables
- `v70720` (race_setup.c): 0x70720 (indexed table)
- `arr7bba0` (race_setup.c): per-player 12-byte DAT file names
- `link_edition`, `v7e574` (car_select.c): v7d338[] is declared at 2536
- `tab6e5b0` (car_select.c): 0x6e5b0: p7d838's source, one entry per countdown step (0x1a8c5)
- `hits_target` (car_select.c): 0x7eda0: the deathmatch hit target (0x1bcfb, 0x1bd03)
- `v7b6df` (car_select.c): 0x7b6df: byte 3 of the 12-byte cfg control records (0x1b392)
- `cfg7712c` (car_select.c): 0x7712c = cfg77128 + 4
- `v7d854` (car_select.c): 0x7d854 (main_pal is declared at 3095)
- `v7ec6c`, `v7ec70` (car_select.c): 0x7ec6c / 0x7ec70: read as words here; elsewhere they * are dwords multiplied by 0x98 (0x2b912, 0x2b950, 0x328a3)
- `tbl77758` (car_select.c): 0x77758: two rows of 0x450 bytes = 24 records of 0x2e * (the second row 0x77ba8 is +0x450)
- `v7d8a8` (car_select.c): 0x7d8a8: record pointer, set here and at 0x1d8a8
- `ctl_names77432` (car_select.c): 0x77432, inside cfg77128 (0x77128 + 0x30a)
- `cfg77128w`, `cfg7712a` (car_select.c): 0x77128, 0x7712a: shorts inside cfg77128
- `v7ed5c` (scores.c): 0x7ed5c: the score of the run just finished
- `menu_rows` (scores.c): 0x7bc00: the menu rows indexed from 1, menu_rows[1] == menu_text (0x1d579: * mov ebp,0x3c + add ebp,0x7bc00 is i*0x3c + &menu_rows[0]; spelling it * &menu_text[(i-1)*0x3c] gives mov ebp,menu_text and 38 diffs)
- `com_port` (link.c): the COM port number: index of comports, com_open's ECX arg (0x1dc2e: WCC's 4th parameter)
- `modemdial` (link.c): 0x771bc, between modeminit and modemhangup (0x40 apart)
- `phone` (link.c): 0x7ebdc: the number to dial
- `v7e724` (main_menu.c): 0x7e724: ticks at the start of a frame (0x1eadf)
- `credits` (main_menu.c): 0x632f0: "PROGRAMMING AND DESIGN", ...
- `cboxes` (main_menu.c): 0x7b198, used from [1]
- `shots` (karts.c): 0x7F2B0, 0x22 bytes each
- `a7d838x` (files.c): p7d838 as an int: `add [p7d838],eax` (0x2814f)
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
