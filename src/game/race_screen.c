/* ---- status bar */

extern char driver_names[][12];
extern short v88ca0, v88bde, v7eb80, netgame;
extern int v7ec7c;
extern char *img7eb5c, *img7eb3c, *img7d83c, *img7eb60, *img7d814, *img7d810;
void spr_grab(void);

/* MATCH (2026-12-23): sprptr through a local (9 rows -> 4), and after the one-player name's strcpy a block cut and buf
 * through a local, so print_at's arguments are set up after the copy (0x13123, 0x13133). Findings/compiler.md
 * "The scheduler's rule"; the cut reproduces a block's end, not a known source. */
void draw_status(void)
{
    char buf[80];

    if (v7d998 != 0 && v7d998 != 3)
        return;
    if (v88ca0) {
        spr_x = 0;
        spr_y = 0x3C;
        spr_w = 0x4E;
        spr_h = 0x32;
        sprptr = img7eb5c;
        spr_draw();
        if (v88ca0 == 1) {
            {
                char *img = img7eb3c;

                sprptr = img;
            }
            spr_grab();
            v88ca0 = 2;
        }
    }
    if (v88bde) {
        spr_x = 4;
        spr_y = 1;
        strcpy(buf, driver_names[v88c6a]);
        print_at(spr_x, spr_y, buf, 0);
        strcpy(buf, driver_names[myplayer]);
        spr_x = 4;
        spr_y = 0x65;
        print_at(spr_x, spr_y, buf, 0);
    } else {
        if (!twoplayer) {
            spr_x = 4;
            spr_y = 0x32;
            if (v7eb80)
                strcpy(buf, driver_names[myplayer]);
            else
                strcpy(buf, driver_names[v88c6a]);
            if (twoplayer)
                ;                       /* no code; cuts the block, see the note */
            {
                char *b = buf;

                print_at(spr_x, spr_y, b, 0);
            }
            spr_x = 0x11;
            spr_y = 6;
            spr_w = 0x26;
            spr_h = 0x29;
            sprptr = img7d83c;
            spr_draw();
            if (netvoices) {
                spr_x = 0x1A;
                spr_y = 0xE;
                spr_w = 0x13;
                spr_h = 0xE;
                sprptr = img7eb60;
                spr_draw();
            }
        }
        if (!splitscreen && !netvoices) {
            if (!twoplayer) {
                spr_x = 0x44;
                spr_y = 6;
                spr_w = 0x41;
                spr_h = 0x13;
                sprptr = img7d814;
                spr_draw();
            } else {
                spr_x = 4;
                spr_y = 0xB;
                if (netgame == 1)
                    strcpy(buf, driver_names[myplayer]);
                else
                    strcpy(buf, driver_names[v88c6a]);
                print_at(spr_x, spr_y, buf, 0);
                spr_x = 0x4A;
                print_at(spr_x, spr_y, "SCORE", 0);
                spr_x = 4;
                spr_y += 0x1E;
                if (netgame == 1)
                    strcpy(buf, driver_names[v88c6a]);
                else
                    strcpy(buf, driver_names[myplayer]);
                print_at(spr_x, spr_y, buf, 0);
                v7ec7c = spr_y;
                spr_x = 0x4A;
                print_at(spr_x, spr_y, "SCORE", 0);
            }
        }
        spr_x = 0x92;
        spr_y = 6;
        spr_w = 0x3D;
        spr_h = 0x13;
        sprptr = img7d810;
        spr_draw();
    }
    if (v7d998 == 3)
        print_at(0xE8, 6, "DEMO MODE ", 0);
    if (!twoplayer && !splitscreen && !netvoices && race_class == 4)
        print_at(0xE8, 6, "TIME TRIAL", 0);
}

/* ---- one frame */

struct rec14 { char f00[0x14]; };
extern struct rec14 rec7c208[];
extern short v88b72, v88c8e, pcx_skip, v88bf4, v88b78, v88c38, v7eb82;
extern volatile char key88ccd;
extern char *pal7d850, *p6a97c, *pcx_src, *p7d718;
extern char arr79a28[];
extern char *p7d86c;
extern char *palptr;
void getpalette(void);
void page_copy(void);
void pcx_load(char *name, int n);
void fade_out(char *p);
void pcx_blit(void);                  /* asm 0x375cd: pushal..popal, no arguments, reads pcx_src; every register survives */
void view_box(void);
void floor_draw(void);
void players_frames(void);
void players_project(void);
void ents_project(void);
void self_project(void);
void lights_project(void);
void shots_project(void);
void sprites_draw(void);
void floor_draw_upper(void);
void overlay_draw(void);
void hud_draw(void);
void anim_tick(void);
void page_show(void);
void fade_in(unsigned char *target);

void frame_draw(void)
{
    if (v7d998 == 2)
        pcx_load(rec7c208[v88c8e].f00, 1);
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        cars[v88b72].f96 = 0;
        cars[v88b72].f98 = 0;
        cars[v88b72].f94 = 0;
    }
    if (!v7d998) {
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
    }
    pcx_skip = 0;
    page_draw = 16000;
    pcx_src = p6a97c;
    pcx_blit();
    page_draw = 16000;
    if (v7d998 != 0 && v7d998 != 3) {
        page_from = 16000;
        page_to = 32000;
        page_copy();
    }
    view_box();
    if (v7eb80)
        floor_draw();
    v88bf4 = 0;
    v88b78 = 0;
    p7d86c = arr79a28;
    players_frames();
    players_project();
    ents_project();
    self_project();
    if (v88c38)
        lights_project();
    shots_project();
    if (v88b78)
        sprites_draw();
    if (twoplayer || splitscreen) {
        view2_in();
        view_box();
        if (v7eb82) {
            if (v88bde)
                floor_draw_upper();
            else
                floor_draw();
        }
        v88bf4 = 0;
        v88b78 = 0;
        p7d86c = arr79a28;
        players_frames();
        players_project();
        ents_project();
        self_project();
        if (v88c38)
            lights_project();
        shots_project();
        if (v88b78)
            sprites_draw();
        view2_out();
    }
    if (v88ca0)
        v88ca0 = 1;
    draw_status();
    overlay_draw();
    hud_draw();
    anim_tick();
    draw_faces();
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    if (!v7d998)
        fade_in((unsigned char *)p7d718);
    page_draw = 0;
    page_from = 16000;
    page_to = 0;
    page_copy();
}

/* ---- the giggles / dope animations */

extern char *anidata;
extern int anidope, anitimer, anikick;
extern int aniphase, aniframe, ani7eb0c, ani7ea98, ani7ea8c, ani7ea94, anistart;
extern char *anip1, *anip2;
void ani_dope(void);

void ani_giggles(void)
{
    datfind("GIGGLES.SP");
    readdat(anidata, 0xB6E0);
    if (soundon) {
        datfind("QUACK.VOC");
        readdat(sfx2data, 0xE3A);
    }
    anidope = 0;
}

void ani_tick(void)
{
    if (anitimer >= 0x36) {
        anikick = 1;
        ani_dope();
        anitimer = 0;
    }
}

void ani_dope(void)
{
    if (!anidope) {
        datfind("DOPE.SP");
        readdat(anidata, 0x2E77);
        if (soundon) {
            datfind("BELCH.VOC");
            readdat(sfx2data, 0xD99);
        }
    }
    aniphase = 0;
    aniframe = 0;
    ani7eb0c = 0xC7;
    ani7ea98 = 0x78;
    ani7ea8c = 0;
    anip1 = anidata;
    ani7ea94 = 0xB0;
    anip2 = anidata + 0x2D00;
    anidope = 1;
    anistart = ticks2;
}

extern int ani7ea9c;
void drawsprite_clip(void);

void ani_draw(void)
{
    sprptr = anip1 + aniframe * (72 * 80);
    spr_x = ani7ea98;
    spr_h = 0x48;
    spr_y = ani7eb0c;
    spr_w = 0x50;
    if (spr_y <= 199)
        drawsprite_clip();
    if (ani7ea8c) {
        sprptr = anip2;
        spr_x = ani7ea94;
        spr_w = 0x19;
        spr_y = ani7ea9c;
        spr_h = 0xF;
        if (ani7ea8c == 1) {
            ani7ea8c = 2;
            spr_x++;
        } else {
            ani7ea8c = 1;
            spr_x--;
        }
        if (spr_y <= 199)
            drawsprite_clip();
        if (ani7ea9c == 0x6E) {
            ani7ea8c = 0;
        } else {
            ani7ea9c -= 2;
            if (ani7ea9c < 0x6E)
                ani7ea9c = 0x6E;
        }
    }
    switch (aniphase) {
    case 0:
        ani7eb0c -= 8;
        if (ani7eb0c <= 0x70) {
            ani7eb0c = 0x70;
            aniphase = 1;
            anistart = ticks2;
        }
        break;
    case 1:
        if (since2(anistart) >= 0x10) {
            aniphase = 2;
            anistart = ticks2;
            aniframe = 1;
            ani7ea8c = 1;
            ani7ea9c = ani7eb0c + 0x25;
            sfx_play2();
        }
        break;
    case 2:
        if (since2(anistart) >= 0x14) {
            aniphase = 3;
            aniframe = 0;
        }
        break;
    case 3:
        ani7eb0c += 4;
        if (ani7eb0c > 0xC7)
            anikick = 0;
        break;
    }
}

