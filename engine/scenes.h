/* Pages with pictures (intros, how to play, cutscenes), menus of your own, the title's rows and the options. */

static u8 wet;                                  /* the level is gone from video memory */
static u16 keepPal[64];
static u8 menuOpen, menuNext;
static u8 rushed;                               /* Start was pressed: leave out the rest of the pages */

/* The picture goes on plane B in the second palette. The letters lose their black background until dry(). */
static void showScreen(const Screen *s)
{
    const u16 *r = s->runs;
    u16 at = mapTile, i;
    wet = 1;
    VDP_loadFontData(g_clearFont, FONT_LEN, DMA);
    for (; r[1]; r += 2) { VDP_loadTileData(g_tiles + ((u32)r[0] << 3), at, r[1], DMA); at += r[1]; }
    freeTile = at;
    VDP_setAutoInc(2);
    *((vu32 *)VDP_CTRL_PORT) = VDP_WRITE_VRAM_ADDR(VDP_BG_B);
    for (i = 0; i < 64 * 32; i++) *((vu16 *)VDP_DATA_PORT) = s->map[i] + mapTile;
    memcpy(&palBuf[16], s->pal, 32);
    palBuf[0] = s->sky;
}

static void flatPlanes(void)
{
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_B, 0); VDP_setVerticalScroll(BG_B, 0);
    VDP_setHorizontalScroll(BG_A, 0); VDP_setVerticalScroll(BG_A, 0);
    VDP_clearPlane(BG_A, TRUE);
}

static void dry(void) { VDP_loadFontData(g_font, FONT_LEN, DMA); }

static void drift(const Screen *s, u8 move, u16 t)
{
    u16 room = s->rows > 28 ? (s->rows - 28) << 3 : 0;
    if (move == MV_LEFT) VDP_setHorizontalScroll(BG_B, -(s16)(t >> 1));
    if (move == MV_RIGHT) VDP_setHorizontalScroll(BG_B, t >> 1);
    if (move == MV_DOWN) VDP_setVerticalScroll(BG_B, min(t >> 2, room));
    if (move == MV_UP) VDP_setVerticalScroll(BG_B, room - min(t >> 2, room));
}

static u16 countRows(const char *s) { u16 n = 1; for (; *s && *s != '\f'; s++) if (*s == '\n') n++; return n; }

#define PRESSED (joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))

static void crawl(const ScenePage *p, const Screen *pic, const char *s)     /* the text rises over the picture */
{
    u16 v = 0, t = 0, end = (countRows(s) + 29) << 3;
    char b[41];
    windowRows(0);
    VDP_setTextPlane(BG_A);
    fadeIn();
    while (v < end) {
        if (!(v & 7) && !(t & 1)) {
            u16 row = ((v >> 3) + 28) & 31, n = 0;
            VDP_clearTileMapRect(BG_A, 0, row, 40, 1);
            while (*s && *s != '\n') { if (n < 40) b[n++] = *s; s++; }
            if (*s) s++;
            b[n] = 0;
            if (n) VDP_drawText(b, (40 - n) >> 1, row);
        }
        t++;
        if (!(t & 1)) VDP_setVerticalScroll(BG_A, ++v);
        if (pic) drift(pic, p->move, t);
        frame();
        if (PRESSED) break;
    }
}

static void scenePage(const ScenePage *p)       /* starts and ends in the dark */
{
    const Screen *pic = p->screen == NONE8 ? NULL : &g_screens[p->screen];
    const char *s = p->text == NONE16 ? "" : g_texts[p->text];
    u16 t = 0, rows, left;
    blackScreen();
    if (pic || p->crawl) flatPlanes();
    if (pic) showScreen(pic);
    else if (p->crawl) { wet = 1; VDP_clearPlane(BG_B, TRUE); }
    if (pic && p->move == MV_UP) drift(pic, MV_UP, 0);
    if (p->crawl) crawl(p, pic, s);
    else for (;;) {                             /* one part of the text after the other */
        rows = countRows(s);
        clearWindow();
        lines(s, p->place == 0 ? 26 - rows : p->place == 1 ? 14 - (rows >> 1) : 2);
        if (!t) fadeIn();
        for (left = p->time; ; t++) {
            if (!p->time) text((t & 16) ? " " : ">", 37, 26);
            if (pic) drift(pic, p->move, t);
            frame();
            if (PRESSED || (p->time && !--left)) break;
        }
        while (*s && *s != '\f') s++;
        if (!*s || (joyNew & BUTTON_START)) break;
        s++; t++;
    }
    if (joyNew & BUTTON_START) rushed = 1;
    fadeOut();
    windowRows(28);
    if (pic) dry();
}

static void playScene(u8 n)
{
    const SceneDef *s = &g_scenes[n];
    u8 i;
    rushed = 0;
    if (s->song != NONE8) play_music(s->song);
    for (i = 0; i < s->count && !rushed; i++) scenePage(&s->pages[i]);
    joyNew = 0;
}

/* ---- in the middle of a level ---- */
static void leaveLevel(void)
{
    curtain(0);
    memcpy(keepPal, palBuf, sizeof(keepPal));
    roadOff();
    wet = 0;
}

static void backToLevel(void)                   /* all is as it was, but still dark */
{
    if (wet) {
        VDP_clearPlane(BG_A, TRUE);
        road = lv->road;
        roadTables();
        loadGraphics();
        memset(stripAt, 0, sizeof(stripAt));
        scrollMode(); drawBack(); drawAll(); setScroll();
    }
    road = lv->road;
    memcpy(palBuf, keepPal, sizeof(keepPal));
    clearWindow(); drawHud(); windowRows(2);
    drawSprites();
    roadOn();
    joyNew = 0; hurry = 0; hudDirty = 1;
}

static void sceneHere(u8 n)
{
    if (n >= g_sceneCount) return;
    leaveLevel();
    playScene(n);
    backToLevel();
    if (g_scenes[n].song != NONE8) play_music(lv->music);
}

/* ---- menus ---- */
static u8 darkNext(const RuleAct *a) { return a->act == A_SCENE || a->act == A_STORY || a->act == A_FADE || a->act == A_MENU; }

static const RuleAct *menuRow(const MenuDef *m, u8 n)
{
    const RuleAct *a = &g_acts[m->first];
    while (n--) a += a->obj + 1;
    return a;
}

static void menuNames(const MenuDef *m, u8 top)
{
    u8 i;
    for (i = 0; i < m->count; i++) text(g_texts[menuRow(m, i)->n], 5, top + i);
}

static void doRow(const MenuDef *m, u8 n)
{
    const RuleAct *a = menuRow(m, n);
    if (faded && !(a->obj && darkNext(a + 1))) curtain(1);
    if (a->obj) runActs(a - g_acts + 1, a->obj);
}

static u8 pickMenu(const MenuDef *m)
{
    u8 at, rows = m->title == NONE16 ? 0 : countRows(g_texts[m->title]) + 1;
    if (m->screen != NONE8) {
        u8 top = 25 - m->count;
        leaveLevel();
        blackScreen();
        flatPlanes();
        showScreen(&g_screens[m->screen]);
        clearWindow();
        if (rows) lines(g_texts[m->title], 2);
        menuNames(m, top);
        fadeIn();
        at = pickRow(top, m->count, 0, m->leave);
        play_sound(g_cfg.sndSelect);
        fadeOut();
        dry();
        backToLevel();
        return at;
    }
    if (hudDirty) drawHud();
    curtain(1);
    windowRows(4 + rows + m->count);
    clearRows(2, rows + m->count + 2);
    if (rows) lines(g_texts[m->title], 3);
    menuNames(m, 3 + rows);
    at = pickRow(3 + rows, m->count, 0, m->leave);
    play_sound(g_cfg.sndSelect);
    windowRows(2);
    clearRows(2, 26);
    joyNew = 0; hurry = 0;
    return at;
}

/* A menu that opens another one makes room for it first, so menus can lead to each other for ever. */
static void openMenu(u8 n)
{
    if (menuOpen) { menuNext = n; return; }
    menuOpen = 1;
    while (n < g_menuCount && nextState == ST_PLAY) {
        const MenuDef *m = &g_menus[n];
        u8 at = pickMenu(m);
        menuNext = NONE8;
        if (at != NONE8) doRow(m, at);
        n = menuNext;
    }
    menuOpen = 0;
}

static void pauseMenu(void)                     /* 1 = go on, then what the level has, then your own rows */
{
    const MenuDef *m = &g_menus[g_cfg.pauseMenu];
    u8 n = 1, again = 0, crew = 0, own, at;
    windowRows(8 + m->count);
    clearRows(2, 12 + m->count);
    center("PAUSE", 3);
    text("CONTINUE", 5, 5);
    if (hasBlocks) { again = n; text("TRY AGAIN", 5, 5 + n++); }
    if (teamN) { crew = n; text("YOUR TEAM", 5, 5 + n++); }
    own = n;
    menuNames(m, 5 + n);
    n += m->count;
    showBag(6 + n);
    if (winRows < 6 + n) windowRows(6 + n);
    at = pickRow(5, n, 0, 1);
    joyNew = 0;
    windowRows(2);
    clearRows(2, 26);
    hudDirty = 1;
    if (at == NONE8 || !at) return;
    play_sound(g_cfg.sndSelect);
    if (again && at == again) { go_to_level(game.level); return; }
    if (crew && at == crew) { teamScreen(); return; }
    doRow(m, at - own);
    sceneEnd();
    joyNew = 0;
}

/* ---- options ---- */
static u8 optLives;                             /* 0 = not changed */

static void optionRow(u8 what, u8 y, u8 v)
{
    static const char *const names[] = { "DIFFICULTY", "LIVES", "MUSIC", "SOUND", "BACK" }, *const hard[] = { "EASY  ", "NORMAL", "HARD  " };
    text(names[what], 9, y);
    if (what == 0) text(hard[v], 24, y);
    else if (what < 4) number(v, 2, 24, y);
}

static void optionScreen(void)
{
    u8 rows[5], n = 0, at = 0, i, song = 0, sound = 0, top;
    if (g_cfg.options & 1) rows[n++] = 0;
    if (g_cfg.options & 2) rows[n++] = 1;
    if ((g_cfg.options & 4) && g_songCount) rows[n++] = 2;
    if ((g_cfg.options & 4) && g_sfxCount) rows[n++] = 3;
    rows[n++] = 4;
    top = 15 - n;
    blackScreen();
    center("OPTIONS", 5);
    for (i = 0; i < n; i++) optionRow(rows[i], top + i * 2, rows[i] == 0 ? difficulty : rows[i] == 1 ? optLives : 1);
    fadeIn();
    for (;;) {
        u8 what = rows[at], y = top + at * 2;
        s8 d;
        text(">", 7, y);
        do frame(); while (!joyNew);
        d = joyNew & BUTTON_RIGHT ? 1 : joyNew & BUTTON_LEFT ? -1 : 0;
        if (joyNew & (BUTTON_UP | BUTTON_DOWN)) {
            text(" ", 7, y);
            at = joyNew & BUTTON_DOWN ? (at + 1 < n ? at + 1 : 0) : at ? at - 1 : n - 1;
            play_sound(g_cfg.sndSelect);
        } else if ((joyNew & (BUTTON_B | BUTTON_START)) || (what == 4 && PRESSED)) break;
        else if (what == 2 || what == 3) {
            u8 *p = what == 2 ? &song : &sound, most = what == 2 ? g_songCount : g_sfxCount;
            if (d) { *p = d > 0 ? (*p + 1 < most ? *p + 1 : 0) : *p ? *p - 1 : most - 1; optionRow(what, y, *p + 1); }
            else if (PRESSED) { if (what == 2) play_music(song); else play_sound(sound); }
        } else {
            if (!d) d = PRESSED ? 1 : 0;
            if (!d) continue;
            if (what == 0) difficulty = d > 0 ? (difficulty < 2 ? difficulty + 1 : 0) : difficulty ? difficulty - 1 : 2;
            else { u8 most = max(g_cfg.lives, 9); optLives = d > 0 ? (optLives < most ? optLives + 1 : 1) : optLives > 1 ? optLives - 1 : most; }
            optionRow(what, y, what ? optLives : difficulty);
            play_sound(g_cfg.sndSelect);
        }
    }
    play_sound(g_cfg.sndSelect);
    fadeOut();
    joyNew = 0;
}
