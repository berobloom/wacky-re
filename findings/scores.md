# Score / record tables

Status: OPEN (five helpers of this area are rebuilt - `score_row`, `date_text`,
`enter_name` 0x1cb44, the table's owner `scores_screen` 0x1ce14 (near miss, 97
aligned instruction diffs) and the class record book `race_records_menu` 0x1d13c
(near miss, one diff block); the loader `records_load` 0x357ac is byte-identical,
so the gap "what first fills `tbl77758`" is closed)

## Summary

Records live in `tbl77758`: six used rows of 0x450 bytes, 0x77ba8 .. 0x79587 (the row at
0x77758 is slack, see below); each row is 24 records of 0x2e (46) bytes - three class groups of
eight - read through the pointer `cur_score`. `score_row`
(0x1cad0) selects a record into `cur_score`, `date_text` (0x1c994) builds the
fixed-width stamp string that goes in the record's `+6` field, `enter_name`
0x1cb44 is the "PLEASE ENTER NAME.." screen, and `scores_screen` 0x1ce14 loads
the leader board, runs the name entry and inserts the run's score among the
first four records of the current mode's group. All of them sit between the
car-select chain and the name entry.

## Findings

- CONFIRMED (rebuild `src/ww.c`, `src/check.sh`: 115 bytes MATCH at 0x1cad0, its
  four address fixups checked against the game's bytes): `score_row(which, idx)`
  with arg1 = EAX and arg2 = EDX computes `idx * 0x2e` first (0x1cad0), then a
  switch over 1/2/3 (the compare chain 0x1cad3-0x1cadd) and stores
  `cur_score = tbl77758 + (race_cup + cup_offset) * 0x450 + {0, 0x170, 0x2e0} + idx * 0x2e`
  (0x1cb3b-0x1cb40); anything else returns without storing (0x1cadf). The three
  groups start 8 and 16 records into the row.
- CONFIRMED (disassembly 0x43169 `mov ah,0x2a`, stores 0x4316d-0x43179): `dos_getdate`
  0x43164 is Watcom's `_dos_getdate`, DOS Get Date (INT 21h/AH=2Ah): `[p] = dl` (day),
  `[p+1] = dh` (month), `[p+2..3] = cx` (year) and `[p+4] = al` (weekday) - a
  `struct dosdate_t`. Its sibling `0x4317f` is `_dos_gettime` (AH=2Ch, 0x43184; ch/cl/dh/dl to
  `[p]..[p+3]`). Until 2026-11-22 this file had the two DOS functions swapped (2Ah called the
  time), and the port answered with the time: its records were stamped "31 JUN 3370".
- CONFIRMED (rebuild `src/ww.c`, 312 of 313 bytes at 0x1c994, 4 instruction
  diffs): `date_text(s)` appends to the NUL-terminated string `s`:
  `itoa(seconds_100ths)` padded to two digits (0x1c9bd-0x1c9d8), one space
  (0x600a0), one 4-byte entry of the month table at 0x10154, one space, and
  then the `itoa` of a value plus spaces until `strlen(s) >= 10`
  (0x1ca83-0x1cac1). The buffer is a caller's stack buffer (called at 0x1cf67
  with `lea eax,[esp+0x3c]`).
- CONFIRMED (0x10154 holds "JAN\0FEB\0MAR\0...DEC\0", 48 bytes; the copy at
  0x1c9b6 is `mov ecx,0xc` + `rep movsd`): the month table is a local
  `char mth[12][4]` in `date_text`, not a pointer table.
- CONFIRMED (0x1c9bd reads `[esp+0x40]`, 0x1ca08 reads `[esp+0x41]`, 0x1ca75
  reads `WORD [esp+0x42]`, and 0x43164 fills those bytes as above): the stamp is
  today's date, "DD MON YYYY" - `itoa(day)` padded to two digits, `mth[month - 1]`,
  `itoa(year)` - the same form as the defaults' "01 SEP 1994". (An earlier LIKELY here,
  "the original meant a date and got a time", rested on the swapped DOS functions and is
  withdrawn.)
- CONFIRMED (record copies at 0x1cfb4-0x1d01d and the insert at 0x1d03b-0x1d0b6, read in
  the `scores_screen` rebuild: words at +0, +2, +4 and inline `strcpy`s at +6 and +0x1a;
  46 = 6 + 20 + 20): a record is
  `short f00, f02, f04; char stamp[20] /*+6*/; char name[20] /*+0x1a*/` (an earlier
  version of this file had the two strings the other way round). Gap: the three
  words' meaning beyond row/player/score has not been tested.
- CONFIRMED (rebuild `src/ww.c` `scores_screen`, `src/check.sh`: 793 of the game's 807
  bytes, 97 aligned instruction diffs, all of them slot/register shape - see its
  `differs:` note): the insert writes `+0` = the row index `race_cup + cup_offset`
  (0x1d04b-0x1d05d), `+2` = `myplayer` (0x1d060-0x1d06a), `+4` = the run's score
  `my_points` (0x1d040-0x1d047), `+6` = the `date_text` stamp (`strcpy` at 0x1d06e) and
  `+0x1a` = the `enter_name` name (0x1d08c).
- CONFIRMED (0x1ce87-0x1cf2d: three copies of one loop, reading through the
  displacements 0x7775c / 0x778cc / 0x77a3c = the three group bases plus 4): the insert works
  on the `+4` field of records **0..3** of the group picked by `race_class` (1/2/3; any other value
  leaves the local array untouched, 0x1ce95/0x1ce9e) - the group holds 8 records but only its
  first four take part.
- CONFIRMED (0x1cf2f-0x1cf57, 0x1cf77-0x1d02c): higher scores are better. The slot is the first
  `j` of 0..3 with `my_points >= sc[j]`; `record[k] = record[k-1]` for k = 3 down to j+1 shifts the
  rest and the new record goes into `j`, so the table is best-first. If the score is lower than
  all four entries the game sets `sc[3] = my_points - 1` first (0x1cf51-0x1cf57), which makes the run
  land in the last slot anyway: every run that reaches this function writes a record.
- CONFIRMED (0x1ce14's only call is 0x2d227, inside the end-of-race screen 0x2bff0, after the
  `btn_go` / `two_race` / `[esp+0x338] == 1` tests at 0x2d204-0x2d221): the record book runs
  once, at the end of a race.
- CONFIRMED (0x3542c's prologue: `strcpy` of the string at 0x7c158, `itoa(arg)`, `strcat` of
  "WACKY" 0x61f9c and more): after the insert `scores_screen` calls `fn_3542c(engine)`
  (0x1d0c9-0x1d0d0) - SPECULATIVE: a per-slot score file name - and then `scores_show(race_class,
  race_cup + cup_offset)` (0x1d119-0x1d12d), which loads the same "LEAD.PCX" 0x60dc4 behind it (0x1d71f)
  and walks records with `add cur_score, 0x2e` (0x1da3c): the table screen. LIKELY: `fn_3542c` reads
  or writes the saved table; nothing else in it has been read.
- CONFIRMED (0x1ce7d and 0x1d120 load `race_class` with `movsx`): `race_class` is a signed `short`;
  declaring it unsigned turns the 0x1d120 argument load into a `movzx`. The `mov dx,[page_draw]` at 0x1ce57 is
  not a parameter: it is a `short` save of page_draw around `pcx_blit` (findings/video.md).
- CONFIRMED (`tools/le/xref.py ww 0x77758`: four references in the whole image,
  0x1caf8/0x1cb12/0x1cb31/0x1d870, all of them `add eax, 0x77758` - the base of the row product,
  never a destination; `xref.py ww 0x7d8a8`: the record pointer has exactly two writers, 0x1cb3d in
  `score_row` and 0x1d8a8 in `scores_show`, both from that product; and 0x77758 is zeros in the file):
  **the table's row 0 is never read or written, because the row index is never 0.** `race_cup` is
  clamped to 1..3 (0x192e8-0x19318: `inc [0x88bb6]` + `cmp word [0x88bb6],3` + `mov 1`, then
  `dec` + `cmp ..,1` + `mov 3`) and
  `cup_offset` is 0 or 3 (0x16669, 0x167c8), so `race_cup + cup_offset` spans 1..6 and `tbl77758 + 0..0x44f`
  is slack. Reads through `0x7775c/0x778cc/0x77a3c` at 0x1cebf/0x1ceee/0x1cf1d are that slack plus
  4 *plus the runtime row product* (`movsx edx,[ecx+edx+0x7775c]`, `ecx = (race_cup+cup_offset)*0x450`).
- CONFIRMED (the rows are named by metal): row `race_cup + cup_offset` 1..6 = BRONZE / SILVER / GOLD
  (regular zones) then BONUS BRONZE / BONUS SILVER / BONUS GOLD. `race_load` switches on
  `race_cup + cup_offset - 1` (0x17a6b-0x17a72 `movsx eax,[0x88bb6]` + `add eax,[0x7ecb4]`) and its six
  arms copy BRONZEM.SP / SILVERM.SP / GOLDM.SP / BONUSB.SP / BONUSS.SP / BONUSG.SP
  (`src/ww.c:4319`); `race_records_menu`'s rows are the same 1-3 with the " BONUS" prefix
  (0x1d1cc-0x1d28b), and `scores_show`'s medal sprite is `cup_pics[(row - cup_offset - 1) * 2]`.
- CONFIRMED (one call site in the image, `xref.py ww 0x357ac`): rows 1..6 are filled by
  `records_load` 0x357ac, called only from 0x1691d inside `engines_menu` 0x167d8. Its argument is
  the value the tail block at 0x16915-0x16933 stores to `records_engine` (0x16917) and to `engine`
  (0x1692c, after `records_load`): the engine choice -
  1 = " FAST 12 HP ENGINES " (0x60534), 2 = " SLOW 6 HP ENGINES  " (0x6054c), read from
  `menu(2, 0, 0, 0x4e)` at 0x168d2. KID MODE (`kid_mode != 0`, set by `classes_menu` 0x1a054) forces
  2 at 0x16848 and skips the menu; `engines_menu(3)` (0x1fede, after the `saved_games[]` setup restore in
  `main_menu`) takes 0x1685f's `movsx edx,[0x7ee5a]` and reloads the current slot with no menu. So
  **the save slot is the engine setting**: each setting owns one `WACKY<n>.HI` score book and one
  `WACKY<n>.TIM` trial book, and `scores_show`'s box title says " 12 HP" / " 6 HP" off `records_engine` for
  exactly that reason.
- CONFIRMED (`original/WACKY1.HI` is 6624 = 6 * 0x450 bytes, matching the `fread(tbl77758 + 0x450,
  0x19e0, 1, f)` at 0x35b4d - the file *is* rows 1..6, no row 0 - and it is byte-identical to the
  DAT entry `WAC1.HTT`, 6624 bytes at file offset 7750632, which `WAC2.HTT` (7757256) also equals;
  `original/WACKY1.TIM` is 3600 = 0xe10 = `WAC1.OTT` at 7743432, the `trials` size): the
  shipped save files are the DAT defaults, and `records_load` copies the DAT entry to
  `<savedir>WACKY<n>.HI` when the file is missing. The score defaults are filler - every record is
  name "KNOCK ME OFF!", stamp "01 SEP 1994", `+4` falling by 9 / 12 / 15 per record in class group
  1 / 2 / 3, `+0` = 1..6 by row in group 1 but 2 and 3 in groups 2 and 3 - and a real run's
  stamp is that day's date. The `.TIM` defaults
  are real names with dword times (BRIAN DHATT, CHRIST WHITE, CRAIG HAMILTON, ...).
- CONFIRMED (one call site each): `scores_write` 0x3542c is called only from 0x1d0d0
  (`scores_screen`, argument `engine`) and `trial_write` 0x35324 only from 0x2f01b (`trial_book`,
  `trial_write(engine)`): the books are saved with the slot the engine menu chose.
- CONFIRMED (`race_results`'s fire tail 0x2d1e9-0x2d227, and the rebuild's copy of it is instruction
  for instruction identical - our `src/ww.c` sites 0x1cddd-0x1ce23, the continue block 0x2cb84 = our
  0x1c77a): what the fire button (`btn_go`) does on the victory screen is decided by `mypod`, the own
  player's podium step (a frame slot, [esp+0x338] in the game, [esp+0x350] in our frame). With
  `btn_go != 0`: `mypod != 1` exits the loop (0x2d1f9/0x2d202 -> 0x2d22c) with no scores screen,
  `mypod == 1 && two_race` exits it the same way (0x2d20e/0x2d216), and `mypod == 1 && !two_race`
  calls `scores_screen` 0x2d227 first. With `btn_go == 0` the loop continues at 0x2cb84, which is a
  mid-loop point (`frame_began = ticks; page_to = page_draw; page_copy(); if (musicon && ![esp+0x314] &&
  MUSIC_SongPlaying()) ...` 0x2cb84-0x2cbbb), not the loop head - and the game reads the flag only twice
  there because the first test's `je 0x2cb84` 0x2d1f1 already excluded 0 (`je` 0x2d1f7 and
  `jne 0x2d221` are dead code).
- CONFIRMED (walks at 0x1da3c `add cur_score, 0x2e`): the record pointer is stepped
  record by record elsewhere (0x1d8a8 writes `cur_score` the same way 0x1cad0 does,
  from 0x1d870).

- CONFIRMED (rebuild `src/ww.c` `enter_name`, `src/check.sh`: 718 bytes at
  0x1cb44, 21 aligned instruction diffs, all of them stack slots - see its
  `differs:` note): `enter_name(name, heading, n)` (arg1 = EAX the name buffer,
  arg2 = EDX the heading, arg3 = EBX the last index a character may go at) is the
  name-entry screen. It centred-prints `heading` at y 0xa with `wtext`
  (`center_x(strlen * 11)` inlined, 0x1cb74-0x1cba5), copies "PLEASE ENTER NAME.."
  (0x60d8c) into a local 0x28-byte buffer and prints it at (0xa, 0x60) (0x1cbbf-0x1cbce),
  then per key redraws: `page_to = page_draw` + `page_copy`, the caret sprite `gn7eb2c`
  0xd x 0xf at (`cx`, 0x5b) with `cx = 0xaa + 8i` (0x1ccf0-0x1cd16), `wtext`, the
  prompt at (0xa, 0x60) and the name at (0xaa, 0x60), then `page_show`, the
  `key_f10_alias` screenshot wait and the `page_draw` flip (0x1cd45-0x1cd87).
- CONFIRMED (0x1cd88-0x1cdfa): the key loop. `getch`; 0xd and 0x1b leave through
  `kbd_on` (0x1ce04); a character >= 'a' is folded to upper case at 0x1cda3 and
  every later test uses the folded byte; backspace (8) deletes only while `i > 0`,
  writes a space over the deleted slot and steps `cx` back (0x1cda6-0x1cdb9); the
  accepted set is A-Z, space and 0-9 (0x1cdbd-0x1cdd8) - anything else restarts the
  redraw without storing; a character is stored only while `i <= n` (0x1cde1, so
  indices 0..n inclusive) and `cx` steps forward only while `(short)cx <
  name_x + 8*(n+1)` (0x1cdef, 0x1cdfa).
- CONFIRMED (0x1cc16-0x1cc65): before reading keys the screen calls `f32cf8(main_pal)`
  and `f278c4(0)`, then DOS SET VECTOR 9 (`int386x(0x21, &r, &r, &s)` with
  `r.x.eax = 0x2509`, `r.x.edx = oldkbd_off` 0x7d58c, `s.ds = oldkbd_seg` 0x7d5a4,
  `s.es = 0`), then `kbd_off`, then `page_from = 0x7d00`. Same shape as `chat()`
  (findings/menus.md): the game puts the BIOS keyboard vector back. LIKELY: to hand
  the keyboard to `getch` for the length of the entry.
- CONFIRMED (0x1cc6e-0x1cc90; the caller at 0x1ce3f sets EBX = 0xb before the call
  at 0x1ce78 and passes the pooled empty string 0x600ac as the heading and a local
  buffer at esp+0x28 as the name - 0x14 bytes, the stamp array starts at esp+0x3c
  0x1cf5b): the name buffer is blanked with 12 spaces when
  `n <= 0xb` and 16 spaces when `n > 0xb` (literals 0x60db4, 0x60da0) - the field
  width is `n + 1`.

- CONFIRMED (rebuild `src/ww.c`, near miss at 0x1d13c; callers 0x2107e and 0x2108f in `fn_1f858`):
  `race_records_menu` 0x1d13c-0x1d33e is the **class record book** menu. The
  "drivers by class" menu (its items at 0x61400-0x61460: " AMATEUR CLASS DRIVERS", " PRO CLASS
  DRIVERS", " CHAMP CLASS DRIVERS", " TIME TRIAL DRIVERS", " LEAVE THIS MENU") stores its 1-based
  choice in `menu_choice` (0x2103b); choice 4 calls 0x1d340 (the time-trial variant), any other choice
  calls 0x1d13c with EAX = the class (0x21088 `movsx eax, word [menu_choice]`). Inside, four rows
  " BRONZE RACE     " / " SILVER RACE     " / " GOLD RACE       " / " LEAVE THIS MENU "
  (0x60dd8/0x60dec/0x60e00/0x604d0) go through `menu`
  (0x1d2e9) and a selection calls `scores_show(class, cup_offset + choice)` (0x1d321) - so the group of
  `tbl77758` is `cup_offset + choice`, `cup_offset` being 0 regular / 3 bonus pack (`zones_menu` 0x16664).
  CONFIRMED: the item names are built by `strcat` on top of a prefix - `strcpy(row, " BONUS")` for
  the first three and `strcpy(row, "")` for the fourth when `cup_offset != 0`, `strcpy(row, "")` for all
  four otherwise (0x1d16f-0x1d1c7), then `strcat` of the row text (0x1d1cc-0x1d28b: the inline first
  `repne scasb`es the end of the destination), then `while (strlen(row3) < strlen(row0))
  strcat(row3, " ")` pads the last row to the first one's width (0x1d28e-0x1d2dc, the 1-char literal
  is 0x600a0). `menu_kind = 0xd` and `menu_choice = <previous choice>` are re-set on every pass of the loop
  (the back edge 0x1d326 jumps to 0x1d156), and `menu_choice` is saved on entry (0x1d147) and restored on
  exit (0x1d32b-0x1d331).
- CONFIRMED (rebuild `src/ww.c`, byte-identical at 0x1d340, 964 bytes; caller 0x2107e):
  `trial_records_menu` 0x1d340-0x1d703 is the TIME TRIAL record book. Its metal menu is
  `race_records_menu`'s with ` BRONZE TRIALS   ` / ` SILVER TRIALS   ` / ` GOLD TRIALS     `
  (0x60e14/0x60e28/0x60e3c) and the same " BONUS" prefix and padding rules. A metal choice copies
  " BRONZE "/" SILVER "/" GOLD   " (0x60e50/0x60e5c/0x60e68) into a frame buffer and opens a
  second menu: rows 1-5 are `metal + "TRACK " + itoa(i) + "  "` and row 6 is " LEAVE THIS MENU ",
  run through `menu(6, menu_fade, 0, 0)` (0x1d671). `menu_fade` is 0 for the first draw and set to 1
  after each track screen; LIKELY a "skip the fade-in" flag passed as menu()'s second argument.
  A track choice calls `f2e4b8(metal + cup_offset, track, 0)` (0x1d6ca), with `esc_now = 0` before and
  after, then `f27060("CHECK.PCX", 0)` reloads the menu backdrop (0x60e80). LEAVE (6) or escape
  returns to the metal menu, and metal 4 or escape exits with `menu_choice` restored.
- LIKELY: `f2e4b8(group, track, 0)` shows one track's time-trial records. The other caller,
  `cup_menu` 0x1911f, passes `(race_cup + cup_offset, cup_race, 0)`. Not read.
- STRONGLY SUPPORTED: the menu row array starts one row **before** `menu_text`. `menu_rows` at 0x7bc00 is
  `char[][0x3c]`, indexed from 1, so `menu_rows[1]` == `menu_text` 0x7bc3c. The track rows' pointer is
  formed as `mov ebp,0x3c; add ebp,0x7bc00` (0x1d579/0x1d584), which only `&menu_rows[i][0]` for
  `i = 1..5` compiles to: `&menu_text[(i-1)*0x3c]` gives `mov ebp,menu_text` (38 diffs), `menu_text - 0x3c
  + i*0x3c` 10 diffs. What `menu_rows[0]` holds is not known (`face_files` ends at 0x7bc00).

- CONFIRMED (rebuild `src/ww.c`, near miss at 0x1d704; callers 0x1d12d, 0x1d321): `scores_show(short
  which, int row)` draws the record table. LEAD.PCX (0x1d71f), then a box titled from a local
  `char cls[3][40] = {"AMATEUR CLASS", "PRO CLASS", "CHAMP CLASS"}` (the initializer at 0x10184,
  after the month table) plus " 12 HP" when `records_engine == 1`, else " 6 HP" (0x60e8c/0x60e94). Then
  the four records from `tbl77758 + row*0x450 + (which-1)*0x170`, one per 0x1a pixels from y = 0x53:
  name (+0x1a) at x 10, the face `faces[player].img[0]` (+2) at x 0x7a, stamp (+6) at x 0xaa,
  then the metal sprite `cup_pics[(row - cup_offset - 1) * 2]` and the score (+4) printed with two
  digits ("7" -> "07"). "POINTS" heads the score column on the first row only. It returns after
  the fade once `last_scan` is no longer 1 (0x1daa1).
- So the 0x170-byte third of a `tbl77758` row is a class (AMATEUR/PRO/CHAMP, `which` = `race_class`),
  and `row - cup_offset` (1-3) is the metal, which picks the sprite. Eight records per class, of which
  this screen shows the first four. The scores are two digits. LIKELY (read from the code, not
  seen on screen).

## Traps

- The 1-char menu-name padding literal 0x600a0 is `" "`, and the padding loop uses `strcat`, not
  `strcpy`: `strcpy(row, " ")` inside that loop would loop forever once `strlen(row0) > 1`. The
  Watcom inline gives it away - `repne scasb` over the destination before the copy is `strcat`
  (`strcpy` of a constant starts copying immediately).
- The four rows of these menus, 0x7bc3c / 0x7bc78 / 0x7bcb4 / 0x7bcf0, are `menu_text[0]`, `[0x3c]`,
  `[0x78]`, `[0xb4]` - `0x7bc3c + 3 * 0x3c = 0x7bcf0`, four consecutive slots, which is how `menu()`
  reads them (`menu_text[i * 0x3c]`). Writing the last row at `menu_text[0xf0]` shows a blank fourth row.
- `menu_choice` is both `menu()`'s initial cursor and the choice of the drivers-by-class menu: 0x2103b
  stores `menu`'s return there and 0x21088 reads it back as `race_records_menu`'s argument, while
  `race_records_menu` itself saves it (0x1d147) and rewrites it with the previous choice each pass
  (0x1d168). A port that treats it as one thing loses either the menu cursor or the class.
- The two 20-byte strings of a record are `+6` = the `date_text` stamp and `+0x1a` = the typed
  name, the reverse of what their order in the record suggests: the insert writes the stamp into
  `+6` (0x1d06e) and the name into `+0x1a` (0x1d08c), while the shift copies `+0x1a` first
  (0x1cfd5) and `+6` second (0x1cff3). A port that reads the strings by field order swaps time
  and name.
- `scores_screen` lowers `sc[3]` to `score - 1` when the run beats none of the four entries
  (0x1cf51-0x1cf57), so the run is inserted anyway, in the last slot. A port that inserts only on
  a real beat never shows that name.
- The insert scans records 0..3 of the group but shifts `record[k] = record[k-1]` down to
  `k = j+1`: with `j = 0` the whole top four moves and record 3's contents are lost, while
  records 4..7 of the group are never touched.
- `enter_name`'s name buffer here is 0x14 bytes, not the 0x28 the frame seems to leave: the stamp
  array starts at `esp+0x3c` (0x1cf5b), 0x14 after the name at `esp+0x28` (0x1ce68).

- `enter_name` pads its caller's name buffer and writes indices 0..`n` inclusive
  (0x1cde1); a port that bounds the name by `n` alone drops the last character, and
  one that skips the pad keeps whatever the buffer held (the 0x1ce78 caller's buffer
  is an uninitialised 0x14-byte local).
- The `page_from = 0x7d00` store at 0x1cc65 sits between `kbd_off` and the padding
  `strcpy`, easy to skip when that block is read as one "keyboard hand-off"
  sequence - it cost 7 phantom instruction diffs in the first rebuild.
- The row index of these tables is `race_cup + cup_offset`, not either global alone
  (0x1cae5-0x1caf2); a port that uses one of them reads the wrong row.
- `WACKY<n>.HI` holds **rows 1..6** and is loaded at `tbl77758 + 0x450` (0x35b4d). A port that
  reads the file into its row 0 shows every class one race off, and the `+0` field the insert
  writes (`race_cup + cup_offset`) stops matching the row it lives in.
- `score_row` returns without touching `cur_score` for `which` not in 1..3
  (0x1cadf) - the callers at 0x1cf9f/0x1cfaf call it twice and then read
  `cur_score` for both, so a stale pointer changes both records.
- `tools/wc/starts.py` lists 0x1c66c, 0x1c88c and 0x1c968 inside `help_screen`. Only 0x1c66c is not a
  start: it is the target of the `jbe` at 0x1c660 (and the byte before it ends a `jmp`-terminated
  block, which is how starts.py picks it up). 0x1c88c and 0x1c968 ARE functions - each has its own
  `push` prologue, its own `ret` (0x1c964, 0x1c993) and 4-byte padding - they are simply never
  called; see findings/menus.md, and `help_screen` ends at the `ret` at 0x1c88b (0x798 = 1944 bytes,
  not the 0x8a0 an earlier note measured by running on to 0x1c993, the next *named* function, past
  these two. Ghidra's `FUN_0001c0f4` stops with them; `tools/le/disasm.py --func` stops at the first
  `ret` and gets the end right too.
