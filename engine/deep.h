/* Decorations that live in the background or in front of everything: birds, small clouds, signs far away.
   They are sprites that move slower (or faster) than the level when the camera moves. Behind the level they
   need the level's tiles and all other sprites to have priority; then the message box would be behind the
   sprites, so a row of masking sprites hides those that are under it. */
#define DEEPS 24
#define MASKS 7
static u8 deepList[DEEPS], deepN, deepMask;     /* deepMask: the first masking sprite */
static u16 deepT;                               /* frames, also while people talk */

static void deepMasks(u16 rows)                 /* each covers up to four rows */
{
    u16 i;
    for (i = 0; i < MASKS; i++) {
        VDPSprite *s = &vdpSpriteCache[deepMask + i * 2];
        u16 h = rows > 4 ? 4 : rows, k;
        for (k = 0; k < 2; k++) {               /* the one at 0 works only after another one on the same line */
            s[k].y = h ? 128 + (i << 5) : 0;
            s[k].size_link = SPRITE_SIZE(1, h ? h : 1) << 8 | (deepMask + i * 2 + k + 1);
            s[k].attribut = 0; s[k].x = k ^ 1;
        }
        rows -= h;
    }
}

static u16 decorFrame(const Actor *a, const SpriteDef *s)
{
    u8 len = s->len[AN_STAND];
    if (len < 2) return s->start[AN_STAND];
    /* those that share one picture in video memory all show the same; sprites change in different frames */
    return s->start[AN_STAND] + modu(divu(deepT + (s->stream ? a->sprite * 3 : a->homeX), s->speed), len);
}

static void deepInit(void)                      /* the level's objects are in place */
{
    u8 i;
    deepN = deep = 0; deepLv = lv;
    if (!road && lv->mode != MODE_SPORT)
        for (i = 1; i < FIRST_SHOT && deepN < DEEPS; i++) {
            Actor *a = &actors[i];
            if (!a->on || a->kind != K_DECOR || !DEF(a)->trick) continue;
            a->wave = 1; deepList[deepN++] = i;
            if (DEF(a)->trick < 16) deep = 1;
        }
    frontTile = mapTile | (deep ? TILE_ATTR_PRIORITY_MASK : 0);
}

static u16 deepDraw(u16 n, u8 front)
{
    u8 i;
    for (i = 0; i < deepN && n < 78; i++) {
        const Actor *a = &actors[deepList[i]];
        const ObjDef *d;
        const SpriteDef *s;
        s16 x, y, c;
        if (!a->on || a->hidden) continue;
        d = DEF(a);
        if ((d->trick >= 16) != front) continue;
        s = SPR(a);
        x = a->homeX; c = x - ((VIEW_W - s->w) >> 1); c = clamp(c, 0, maxCamX);     /* where it stood in the editor when the camera is there */
        x += (s16)(((s32)(s16)(c - camX) * d->trick) >> 4) - c;
        if (d->flags & 1) x = ((u16)(x + (s16)(((s32)(s16)deepT * d->speed) >> 8) + 96) & 511) - 96;
        if (x <= -(s16)s->w || x >= VIEW_W) continue;
        y = a->homeY; c = y - ((VIEW_H - s->h) >> 1); c = clamp(c, 0, maxCamY);
        y += (s16)(((s32)(s16)(c - camY) * d->trick) >> 4) - c;
        if (d->flags & 2) y += sinFix16((u16)((deepT << 2) + (a->homeX << 3)) & 1023) >> 3;
        if (y <= -(s16)s->h || y >= VIEW_H) continue;
        n = putSprite(n, a, s, x, y + HUD_H, decorFrame(a, s), d->speed < 0, 0);
    }
    return n;
}
