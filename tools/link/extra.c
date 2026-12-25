/* extra.c: C functions of the game module that src/game leaves out on purpose, compiled apart for
 * the hybrid link (tools/link/build.sh). Defined in ww.c, -oe would inline them at every call site,
 * where the game calls them (analysis/ww_names.txt screen_keep / screen_back); in their own file nothing
 * can inline them. Bodies from the game's code 0x1c068-0x1c0f0. */
extern unsigned short page_draw, page_from, page_to, page_shown;
extern unsigned short page_draw_kept, page_from_kept, page_to_kept;
void page_copy(void);

/* ---- 0x1c068: keep the page offsets, show page page_shown through 48000, tail jmp page_copy */
void screen_keep(void)
{
    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
}

/* ---- 0x1c0ac: the reverse - page_from = 48000, page_draw = page_to = page_shown, page_copy, then restore */
void screen_back(void)
{
    page_from = 48000;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
}
