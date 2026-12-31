/* Rooms that belong together: the edge of one leads into the next, the game remembers what was taken,
   and the pause screen shows a map. A cell of the map is one screen, 20 x 13 tiles. */
#define CELL_W 320
#define CELL_H 208
#define INROOM(n) (g_levels[n].roomX != NONE8)

static u8 byRoom, inRooms;                      /* arrive at roomToX, roomToY; the level before this one was a room too */
static s16 roomToX, roomToY;
static s16 keepVx, keepVy; static u8 keepLeft, keepClimb, keepGround;
static s16 safeX, safeY; static u8 safeT;
static u8 saveRoom = NONE8; static s16 saveX, saveY;    /* the last checkpoint */
static u32 seenCells[32];

static u8 roomW(u8 n) { return divu(g_levels[n].w + 19, 20); }
static u8 roomH(u8 n) { return divu(g_levels[n].h + 12, 13); }

static u8 roomAt(s16 cx, s16 cy)
{
    u8 i;
    if (cx < 0 || cy < 0 || cx > 31 || cy > 31) return NONE8;
    for (i = 0; i < g_levelCount; i++) {
        const LevelDef *l = &g_levels[i];
        if (l->roomX != NONE8 && cx >= l->roomX && cy >= l->roomY && cx < l->roomX + roomW(i) && cy < l->roomY + roomH(i)) return i;
    }
    return NONE8;
}

static u8 roomType(u8 n, s16 tx, s16 ty)
{
    const LevelDef *l = &g_levels[n];
    if (tx < 0 || ty < 0 || tx >= (s16)l->w || ty >= (s16)l->h) return TT_SOLID;
    return l->metaType[l->map[mulw(ty, l->w) + tx]];
}

/* go to the room at this place of the world, if there is one */
static u8 toRoom(s16 wx, s16 wy, s16 dx, s16 dy)
{
    s16 cx = wx < 0 ? -1 : divu(wx, CELL_W), cy = wy < 0 ? -1 : divu(wy, CELL_H), rx, ry;
    u8 n = roomAt(cx, cy);
    const SpriteDef *s = SPR(&player);
    if (n == NONE8 || n == game.level) return 0;
    rx = wx - mulw(g_levels[n].roomX, CELL_W); ry = wy - mulw(g_levels[n].roomY, CELL_H);
    if (roomType(n, rx >> 4, ry >> 4) == TT_SOLID) return 0;
    /* the middle of the hero is at rx, ry; stand just inside */
    if (dx > 0) rx = (s->bw >> 1) + 3;
    if (dx < 0) rx = (g_levels[n].w << 4) - (s->bw >> 1) - 3;
    if (dy > 0) ry = (s->bh >> 1) + 1;
    if (dy < 0) ry = (g_levels[n].h << 4) - (s->bh >> 1) - 3;
    roomToX = rx - s->bx - (s->bw >> 1);
    roomToY = ry - s->by - (s->bh >> 1);
    keepVy = player.vy;
    if (dy < 0 && keepVy > -FX(5)) keepVy = -FX(5);
    keepLeft = player.left; keepClimb = climbing; keepGround = player.ground;
    byRoom = 1; keepBall = air.ball;
    go_to_level(n);
    return 1;
}

/* each frame, after the hero has moved; vx = the speed before the edge stopped the hero */
static void roomStep(s16 vx)
{
    Rect16 b;
    s16 x, y, wx, wy;
    u8 cx, cy;
    box(&player, &b);
    x = (b.l + b.r) >> 1; y = (b.t + b.b) >> 1;
    wx = mulw(lv->roomX, CELL_W); wy = mulw(lv->roomY, CELL_H);
    if (y >= 0 && y < (s16)(lv->h << 4)) {
        cx = lv->roomX + divu(max(x, 0), CELL_W); cy = lv->roomY + divu(y, CELL_H);
        if (cx < 32 && cy < 32) seenCells[cy] |= 1UL << cx;
        keepVx = vx;
        if (b.l <= 1 && (vx < 0 || joy & BUTTON_LEFT) && toRoom(wx - 8, wy + y, -1, 0)) return;
        if (b.r >= (s16)(lv->w << 4) - 2 && (vx > 0 || joy & BUTTON_RIGHT) && toRoom(wx + (lv->w << 4) + 8, wy + y, 1, 0)) return;
    }
    if (lv->mode != MODE_PLATFORM) {
        if (b.t <= 1 && joy & BUTTON_UP) toRoom(wx + x, wy - 8, 0, -1);
        else if (b.b >= (s16)(lv->h << 4) - 2 && joy & BUTTON_DOWN) toRoom(wx + x, wy + (lv->h << 4) + 8, 0, 1);
        return;
    }
    keepVx = player.vx;
    if (y < 0 && (player.vy < 0 || climbing) && toRoom(wx + x, wy - 8, 0, -1)) return;
    if (y >= (s16)(lv->h << 4) - 4 && (player.vy > 0 || climbing) && toRoom(wx + x, wy + (lv->h << 4) + 8, 0, 1)) return;
    if (player.ground && player.ride == NONE8 && !player.inv && !air.ball && ++safeT > 15) {
        u8 l = rawType((b.l - 6) >> 4, (b.b + 4) >> 4), r = rawType((b.r + 6) >> 4, (b.b + 4) >> 4);
        safeT = 0;
        if (l == TT_SOLID && r == TT_SOLID) { safeX = PX(player.x); safeY = PX(player.y); }
    }
}

/* the hero is below the bottom of the level */
static void fellOut(void)
{
    if (player.dying || nextState != ST_PLAY) return;
    if (lv->roomX != NONE8) {
        Rect16 b;
        box(&player, &b);
        if (toRoom(mulw(lv->roomX, CELL_W) + ((b.l + b.r) >> 1), mulw(lv->roomY, CELL_H) + (lv->h << 4) + 8, 0, 1)) return;
        if (game.hp > 1) {
            game.hp--; hudDirty = 1;
            play_sound(g_cfg.sndHurt);
            player.x = FX(safeX); player.y = FX(safeY); player.vx = player.vy = 0; player.inv = 90;
            return;
        }
    }
    killPlayer();
}

/* at the end of loadLevel */
static void roomArrive(u8 n)
{
    if (!INROOM(n)) { inRooms = byRoom = 0; return; }
    if (byRoom) {
        u8 up = 0;
        player.x = FX(roomToX); player.y = FX(roomToY);
        for (; up < 24; up++) {                 /* out of the floor */
            Rect16 b; s16 tx; u8 bad = 0;
            box(&player, &b);
            for (tx = b.l >> 4; tx <= b.r >> 4; tx++) if (roomType(n, tx, b.b >> 4) == TT_SOLID && b.b < (s16)(lv->h << 4)) bad = 1;
            if (!bad) break;
            player.y -= FX(1);
        }
        player.vx = keepVx; player.vy = keepVy; player.left = keepLeft; player.ground = keepGround;
    }
    safeX = PX(player.x); safeY = PX(player.y); safeT = 0;
    if (!inRooms && !byRoom) { saveRoom = n; saveX = safeX; saveY = safeY; }
    inRooms = 1;
}

/* back to the last checkpoint: 1 = it is in another room */
static u8 roomBack(void)
{
    if (lv->roomX == NONE8 || saveRoom == NONE8) return 0;
    checkX = saveX; checkY = saveY;
    if (saveRoom == game.level) return 0;
    byRoom = 1; roomToX = saveX; roomToY = saveY;
    keepVx = keepVy = 0; keepLeft = keepClimb = 0; keepGround = 1;
    game.hp = 0;
    go_to_level(saveRoom);
    return 1;
}

/* ------------------------------------------------------------ in the cartridge's memory */
static struct {
    u32 magic, seen[32];
    u16 game, sum;
    s16 x, y;
    u8 room, keys, been[8];
    u8 taken[64][13];
} rsave;
#define RSAVE_AT 512

static u16 rsaveSum(void)
{
    const u8 *p = (const u8*)&rsave;
    u16 i, s = 0x5A, keep = rsave.sum;
    rsave.sum = 0;
    for (i = 0; i < sizeof(rsave); i++) s = (s << 1 | s >> 15) ^ p[i];
    rsave.sum = keep;
    return s;
}

static void saveRooms(void)
{
    const u8 *p = (const u8*)&rsave;
    u16 i;
    for (i = 0; i < g_levelCount && !INROOM(i); i++);
    if (i == g_levelCount || !(g_cfg.flags & CF_SAVE)) return;
    rsave.magic = 0x524F4F4D; rsave.game = g_cfg.id;
    rsave.room = saveRoom; rsave.x = saveX; rsave.y = saveY; rsave.keys = game.keys;
    memcpy(rsave.seen, seenCells, sizeof(seenCells)); memcpy(rsave.been, been, sizeof(been)); memcpy(rsave.taken, taken, sizeof(taken));
    rsave.sum = rsaveSum();
    SRAM_enable();
    for (i = 0; i < sizeof(rsave); i++) SRAM_writeByte(RSAVE_AT + i, p[i]);
    SRAM_disable();
}

static void loadRooms(u8 level)
{
    u8 *p = (u8*)&rsave;
    u16 i;
    if (!INROOM(level)) return;
    SRAM_enableRO();
    for (i = 0; i < sizeof(rsave); i++) p[i] = SRAM_readByte(RSAVE_AT + i);
    SRAM_disable();
    if (rsave.magic != 0x524F4F4D || rsave.game != g_cfg.id || rsave.sum != rsaveSum()) return;
    memcpy(seenCells, rsave.seen, sizeof(seenCells)); memcpy(been, rsave.been, sizeof(been)); memcpy(taken, rsave.taken, sizeof(taken));
    if (rsave.room != level) return;
    game.keys = rsave.keys;
    saveRoom = level; saveX = rsave.x; saveY = rsave.y;
    byRoom = inRooms = 1; roomToX = saveX; roomToY = saveY;
    keepVx = keepVy = 0; keepLeft = keepClimb = 0; keepGround = 1;
}

/* a checkpoint in a room: rest, and save */
static void roomSave(void)
{
    if (lv->roomX == NONE8) return;
    saveRoom = game.level; saveX = checkX; saveY = checkY;
    game.hp = game.maxHp; more.ammo = more.maxAmmo; hudDirty = 1;
    saveGame(game.level);
}

/* ------------------------------------------------------------ "Save the game" in the middle of a level */
static void saveHere(void)
{
    u8 i;
    checkX = PX(player.x); checkY = PX(player.y) + SPR(&player)->h - STANDING->h;
    play_sound(g_cfg.sndSelect);
    if (lv->roomX != NONE8) { roomSave(); return; }
    sram.x = checkX; sram.y = checkY;
    memset(sram.gone, 0, sizeof(sram.gone)); memset(sram.shown, 0, sizeof(sram.shown)); memset(sram.rules, 0, sizeof(sram.rules));
    for (i = 0; i < lv->placeCount && i < 104; i++) if (g_objs[lv->places[i].obj].kind != K_PLAYER) sram.gone[i >> 3] |= 1 << (i & 7);
    for (i = 1; i < FIRST_SHOT; i++) {
        const Actor *a = &actors[i];
        if (!a->on || a->spot >= 104) continue;
        sram.gone[a->spot >> 3] &= ~(1 << (a->spot & 7));
        if (!a->hidden) sram.shown[a->spot >> 3] |= 1 << (a->spot & 7);
    }
    i = 0;
    do { if (ruleDone[i]) sram.rules[i >> 3] |= 1 << (i & 7); } while (++i);
    saveSpot = 1; saveGame(game.level); saveSpot = 0;
}
static u8 spotSaved(u8 i, u8 *shown) { *shown = sram.shown[i >> 3] >> (i & 7) & 1; return sram.gone[i >> 3] >> (i & 7) & 1; }
static void arriveSaved(void)
{
    u8 i = 0;
    player.x = FX(sram.x); player.y = FX(sram.y); game.keys = sram.keys;
    do ruleDone[i] = sram.rules[i >> 3] >> (i & 7) & 1; while (++i);
    backHere = 0;
}

/* ------------------------------------------------------------ the map */
/* colour 1 = lines, 2 = room, 3 = light edge, 4 = nothing here */
static const u32 mapTiles[10][8] = {
    { 0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222 },   /* corner: no walls */
    { 0x11111111,0x33333333,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222 },   /* wall above */
    { 0x13222222,0x13222222,0x13222222,0x13222222,0x13222222,0x13222222,0x13222222,0x13222222 },   /* wall at the side */
    { 0x41111111,0x13333333,0x13222222,0x13222222,0x13222222,0x13222222,0x13222222,0x13222222 },   /* both */
    { 0x13222222,0x13222222,0x13222222,0x13222222,0x11222222,0x22222222,0x22222222,0x22222222 },   /* a way out at the side */
    { 0x41111111,0x13333333,0x13222222,0x13222222,0x11222222,0x22222222,0x22222222,0x22222222 },   /* and a wall above */
    { 0x12222221,0x12222221,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222 },   /* a way out above */
    { 0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444445 },   /* not seen */
    { 0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444444,0x44444444 },
    { 0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222 },
};

static u8 seen(s16 cx, s16 cy) { return cx >= 0 && cy >= 0 && cx < 32 && cy < 32 && seenCells[cy] >> cx & 1; }

/* the side of a cell: 0 = the same room goes on, 1 = wall, 2 = a way out */
static u8 cellSide(u8 n, s16 cx, s16 cy, s16 dx, s16 dy)
{
    const LevelDef *l = &g_levels[n], *o;
    u8 m = roomAt(cx + dx, cy + dy), i, run = 0;
    if (m == n) return 0;
    if (m == NONE8) return 1;
    o = &g_levels[m];
    for (i = 0; i < (dx ? 13 : 20); i++) {
        s16 x = dx ? (dx > 0 ? 19 : 0) : i, y = dy ? (dy > 0 ? 12 : 0) : i;
        s16 X = dx ? (dx > 0 ? 0 : 19) : i, Y = dy ? (dy > 0 ? 0 : 12) : i;
        if (roomType(n, x + mulw(cx - l->roomX, 20), y + mulw(cy - l->roomY, 13)) == TT_SOLID ||
            roomType(m, X + mulw(cx + dx - o->roomX, 20), Y + mulw(cy + dy - o->roomY, 13)) == TT_SOLID) run = 0;
        else if (++run == 2) return 2;
    }
    return 1;
}

static u8 isFind(u8 obj) { u8 k = g_objs[obj].kind; return k == K_ITEM || k == K_KEY || k == K_LIFE || k == K_WEAPON
                                 || (k == K_COLLECT && (g_objs[obj].trick == G_TANK || g_objs[obj].trick >= G_MOREAMMO)); }

static void drawMap(s16 vx, s16 vy, u8 hx, u8 hy, u8 blink)
{
    s16 i, j;
    HOLD
    for (j = 0; j < 10; j++) for (i = 0; i < 12; i++) {
        s16 cx = vx + i, cy = vy + j;
        u16 x = 2 + i * 3, y = 4 + (j << 1), q;
        if (blink != 2 && (cx != hx || cy != hy)) continue;
        if (!seen(cx, cy)) {
            for (q = 0; q < 6; q++) VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(PAL0, 1, 0, 0, TILE_USER_INDEX + (q == 1 ? 7 : 8)), x + q % 3, y + (q > 2));
        } else {
            u8 n = roomAt(cx, cy), pal = PAL0, l, r, t, b;
            const LevelDef *d;
            if (n == NONE8) continue;
            d = &g_levels[n];
            l = cellSide(n, cx, cy, -1, 0); r = cellSide(n, cx, cy, 1, 0); t = cellSide(n, cx, cy, 0, -1); b = cellSide(n, cx, cy, 0, 1);
            for (q = 0; q < d->placeCount; q++) {
                const Place *p = &d->places[q];
                u8 k = g_objs[p->obj].kind;
                if (k != K_CHECK && !isFind(p->obj)) continue;
                if (d->roomX + divu(p->x + 8, CELL_W) != cx || d->roomY + divu(p->y + 8, CELL_H) != cy) continue;
                if (k == K_CHECK) { pal = PAL2; break; }
                if (n < 64 && !(taken[n][q >> 3] >> (q & 7) & 1) && !(k == K_ITEM && has_item(p->obj))) pal = PAL3;
            }
            if (cx == hx && cy == hy && blink) pal = PAL1;
            /* tiles 0 to 5 = side * 2 + (wall above); sides: 0 open, 1 wall, 2 way out */
#define CORNER(side, wall) (TILE_USER_INDEX + ((side) << 1) + ((wall) != 0))
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 0, 0, CORNER(l, t)), x, y);
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 0, 0, TILE_USER_INDEX + (t == 2 ? 6 : t)), x + 1, y);
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 0, 1, CORNER(r, t)), x + 2, y);
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 1, 0, CORNER(l, b)), x, y + 1);
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 1, 0, TILE_USER_INDEX + (b == 2 ? 6 : b)), x + 1, y + 1);
            VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(pal, 1, 1, 1, CORNER(r, b)), x + 2, y + 1);
        }
    }
    FREE
}

static void percent(u16 a, u16 b, u16 x, u16 y)
{
    u16 v = b ? divu(mulw(a, 100), b) : 100;
    number(v, 3, x, y);
    text("%", x + 3, y);
}

static void mapScreen(void)
{
    static const u16 fill[4] = { 0x0A42, 0x04EE, 0x02A4, 0x00AE }, edge[4] = { 0x0E86, 0x0EEE, 0x08E8, 0x06EE };
    s16 cx = lv->roomX + divu(max(midX(&player), 0), CELL_W), cy = lv->roomY + divu(max(PX(player.y) + (SPR(&player)->h >> 1), 0), CELL_H), vx, vy;
    u16 cells = 0, been_ = 0, got = 0, all = 0, i, j, c[5];
    u8 t = 0, bag = 0, n;
    for (n = 0; n < g_levelCount; n++) {
        const LevelDef *d = &g_levels[n];
        if (d->roomX == NONE8) continue;
        for (j = 0; j < roomH(n); j++) for (i = 0; i < roomW(n); i++) { cells++; been_ += seen(d->roomX + i, d->roomY + j); }
        for (i = 0; i < d->placeCount; i++) if (isFind(d->places[i].obj)) {
            all++;
            if ((n < 64 && taken[n][i >> 3] >> (i & 7) & 1) || (g_objs[d->places[i].obj].kind == K_ITEM && has_item(d->places[i].obj))) got++;
        }
    }
    vx = min(max(cx - 5, 0), 20); vy = min(max(cy - 4, 0), 22);
    PAL_setColors(0, palette_black, 64, DMA_QUEUE);
    hideSprites();
    frame();
    VDP_loadTileData((const u32*)mapTiles, TILE_USER_INDEX, 10, DMA_QUEUE);
    for (i = 0; i < 4; i++) {
        c[0] = 0x0EEE; c[1] = fill[i]; c[2] = edge[i]; c[3] = 0x0200; c[4] = 0x0842;
        PAL_setColors((i << 4) + 1, c, 5, CPU);
    }
    c[0] = 0x0200; c[1] = 0x0EEE;
    PAL_setColors(14, c, 2, CPU);
    fillRows(0, 28);
    windowRows(28);
    for (;;) {
        if (!t) {
            fillRows(0, 28);
            if (bag) { center("THINGS YOU CARRY", 1); for (i = n = 0; i < g_objCount && i < 104 && n < 40; i++) if (has_item(i)) { text(g_objs[i].name, n & 1 ? 22 : 4, 4 + (n >> 1)); n++; } }
            else {
                center(lv->name, 1);
                drawMap(vx, vy, cx, cy, 2);
                text("SEEN", 2, 25); percent(been_, cells, 7, 25);
                text("FOUND", 15, 25); number(got, 2, 21, 25); text("OF", 24, 25); number(all, 2, 27, 25);
            }
            text(bag ? "A MAP" : "A BAG", 33, 25);
        }
        frame();
        if (!bag && !(++t & 15)) drawMap(vx, vy, cx, cy, t >> 4 & 1);
        t = t & 31 ? t : 32;
        if (joyNew & (BUTTON_START | BUTTON_B | BUTTON_C)) break;
        if (joyNew & BUTTON_A) { bag ^= 1; t = 0; }
        if (joyNew & BUTTON_LEFT && vx > 0) { vx--; t = 0; }
        if (joyNew & BUTTON_RIGHT && vx < 20) { vx++; t = 0; }
        if (joyNew & BUTTON_UP && vy > 0) { vy--; t = 0; }
        if (joyNew & BUTTON_DOWN && vy < 22) { vy++; t = 0; }
        if (!t) continue;
    }
    joyNew = 0;
    PAL_setColors(0, palette_black, 64, DMA_QUEUE);
    frame();
    VDP_loadTileData(lv->hud, TILE_USER_INDEX, 10, DMA_QUEUE);
    clearWindow();
    drawHud();
    windowRows(2);
    drawSprites();
    frame();
    PAL_setColors(0, palBuf, 64, DMA_QUEUE);
}
