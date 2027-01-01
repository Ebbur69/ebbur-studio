/* A status bar without a black bar: pieces that lie anywhere on the picture, made of sprites (app/hud.py, LevelDef.own).
   Every letter has its own pattern in video memory from hudTile on, and is loaded again only when it changes. */

enum { P_TEXT, P_SCORE, P_COINS, P_TIME, P_LIVES, P_HEARTS, P_BAR, P_KEYS, P_NAME, P_BEST, P_OWN1, P_OWN2, P_BOSS, P_LEVEL, P_AMMO, P_RESERVE, P_NUMBER, P_LEFT };
#define OWN_CELLS 72
#define OWN_SPRITES 28
static VDPSprite ownSprites[OWN_SPRITES];
static u8 ownCount, ownMoved, ownAt;            /* ownAt: the first letter of the piece that is being drawn */

static void ownPut(u16 x, u16 tile)
{
    u16 at = ownAt + x;
    if (at >= OWN_CELLS || hudWas[0][at] == tile) return;
    hudWas[0][at] = tile; ownMoved = 1;
    HOLD VDP_loadTileData(tile >= TILE_FONT_INDEX ? g_clearFont + ((tile - TILE_FONT_INDEX) << 3) : lv->hudClear + ((tile - TILE_USER_INDEX) << 3),
                          hudTile + at, 1, CPU); FREE
}

static void ownBlank(u16 from, u16 to) { while (from < to) ownPut(from++, TILE_FONT_INDEX); }

static void ownNumber(u32 v, u16 x, u16 w, u8 right)        /* without zeros in front */
{
    char b[8];
    u16 n = 0, i;
    do { b[n++] = '0' + v % 10; v /= 10; } while (v && n < 8);
    n = min(n, w); i = right ? w - n : 0;
    ownBlank(x, x + i); x += i; w -= i;
    ownBlank(x + n, x + w);
    while (n) ownPut(x++, TILE_FONT_INDEX + b[--n] - 32);
}

static void ownIcon(u16 icon, u16 v, u16 w) { ownPut(0, ICON + icon); ownNumber(v, 1, w - 1, 0); }

static void ownSpriteList(void)                 /* up to four letters in each sprite, empty ones left out */
{
    const HudItem *q = lv->own;
    u16 at = 0, k, i;
    ownCount = ownMoved = 0;
    for (k = lv->ownCount; k--; at += q->w, q++)
        for (i = 0; i < q->w; i += 4) {
            u16 n = min(q->w - i, 4), c = n;
            VDPSprite *s = &ownSprites[ownCount];
            while (c && hudWas[0][at + i + c - 1] == TILE_FONT_INDEX) c--;
            if (!c || ownCount == OWN_SPRITES) continue;
            s->x = 128 + ((q->x + i) << 3); s->y = 128 + (q->y << 3);
            s->size = SPRITE_SIZE(c, 1); s->link = ++ownCount;
            s->attribut = TILE_ATTR_FULL(PAL0, 1, 0, 0, hudTile + at + i);
        }
}

static void drawOwnHud(u8 rich, u8 pay)
{
    const HudItem *q = lv->own;
    u16 k, i;
    if (!labels) {
        labels = 1;
        memsetU16(hudWas[0], TILE_FONT_INDEX, 80);
        HOLD VDP_fillTileData(0, hudTile, OWN_CELLS, TRUE); FREE
        ownMoved = 1;
    }
    ownAt = 0;
    for (k = lv->ownCount; k--; ownAt += q->w, q++) {
        u16 w = q->w;
        switch (q->what) {
        case P_TEXT: for (i = 0; i < w; i++) ownPut(i, TILE_FONT_INDEX + q->text[i] - 32); break;
        case P_SCORE: ownNumber(game.score, 0, w, 1); break;
        case P_BEST: { u32 b = bestScore(); ownNumber(max(b, game.score), 0, w, 1); break; }
        case P_COINS: if (rich || pay) ownIcon(I_COIN, game.coins, w); break;
        case P_TIME: hudTime(0, 0); break;
        case P_LIVES: if (LIVES_COUNT) ownIcon(I_HEAD, game.lives, w); break;
        case P_HEARTS: if (!rich && more.tanks) hudBar(0, 0, w, game.hp, game.maxHp); else if (!rich) for (i = 0; i < w; i++) ownPut(i, i < game.hp ? TILE_USER_INDEX : i < game.maxHp ? TILE_USER_INDEX + 1 : TILE_FONT_INDEX); break;
        case P_BAR: if (!rich) hudBar(0, 0, w, game.hp, game.maxHp); break;
        case P_KEYS: if (game.keys) ownIcon(I_KEY, game.keys, w); else ownBlank(0, w); break;
        case P_NAME: hudName(lv->name, 0, 0, w, q->x > 8 && q->x + w > 32); break;
        case P_OWN1: case P_OWN2: i = q->what - P_OWN1; if (g_own[i] != NONE8) ownIcon(I_BIG + i, got[g_own[i]], w); break;
        case P_NUMBER: ownNumber(nums[(q->text[0] - '0') & (NUMS - 1)], 0, w, 1); break;
        case P_LEFT: if (!COUNTS) break; for (i = 0; i < 4; i++) ownPut(i, TILE_FONT_INDEX + "LEFT"[i] - 32); ownNumber(aimLeft(), 5, w - 5, 0); break;
        case P_LEVEL: ownNumber(game.level + 1, 0, w, 0); break;
        case P_AMMO: if (more.maxAmmo) { ownPut(0, TILE_FONT_INDEX + 'M' - 32); ownNumber(more.ammo, 1, w - 1, 0); } else ownBlank(0, w); break;
        case P_RESERVE: if (more.maxReserve) { ownPut(0, TILE_FONT_INDEX + 'R' - 32); ownNumber(more.reserve, 1, w - 1, 0); } else ownBlank(0, w); break;
        case P_BOSS: {
            u8 n = bossNo ? bossNo : lv->mode == MODE_BRAWL ? foe : 0;
            if (n && actors[n].on && !actors[n].dying) hudBarLeft(0, 0, w, actors[n].hp, DEF(&actors[n])->hp);
            else hudName(lv->mode == MODE_BRAWL && (goT & 16) ? "GO >>" : "", 0, 0, w, 1);
        } }
    }
    if (ownMoved) ownSpriteList();
}

/* first in the list, so that nothing hides them; a message box covers those behind it */
static u16 ownHudSprites(void)
{
    u16 i, n = 0, below = 128 + (winRows << 3);
    const VDPSprite *o = ownSprites;
    VDPSprite *p = vdpSpriteCache;
    if (!labels) return 0;
    for (i = ownCount; i; i--, o++) {
        if (o->y < below) continue;
        *(u32 *)p = *(const u32 *)o; ((u32 *)p)[1] = ((const u32 *)o)[1];
        p->link = ++n; p++;
    }
    return n;
}
