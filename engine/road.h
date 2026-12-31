/* Racing in 3D: the road seen from the driver's seat.
 *
 * The level is an ordinary race map. Line i of the road (1 = far away ... 120 = the bottom of the
 * screen) shows the ground 4800 / i pixels ahead. One picture of a straight road is in plane A; for every
 * line the horizontal scroll bends it and the vertical scroll picks which line of the picture to show. */

#define HORIZON  104            /* first line of the screen that can show the road */
#define CAR_LINE 104            /* the road line where the player's car stands */
#define CAR_AHEAD 46            /* 4800 / CAR_LINE */
#define NO_ROAD  220            /* an empty line of the picture */
#define EMPTY_SCROLL (NO_ROAD - 20)

/* the processor's own multiply and divide, without a function call */
static inline __attribute__((always_inline)) s32 times16(s16 a, s16 b)
{
    s32 r = a;
    __asm__("muls.w %1,%0" : "+d" (r) : "dm" (b) : "cc");
    return r;
}
static inline __attribute__((always_inline)) u16 quot16(u32 a, u16 b)
{
    __asm__("divu.w %1,%0" : "+d" (a) : "dm" (b) : "cc");
    return a;
}

static u16 lineV[2][256];       /* vertical scroll of plane A for each line: one is shown, one is made */
static vu16 *volatile showV = lineV[0];
static u8 makeV, readyV;
static vu8 roadLive;            /* the road may write to the video chip */
static u16 stripeZ[121];        /* what is where, in pixels ahead */
static u8 cars[17], carN;        /* the player and the rivals */
static s16 footP;                /* where the player's wheels are */
static s16 sideK;               /* from map pixels to screen pixels */
static u8 mipOf[256];           /* sprite -> its place in the level's list */
static const u8 steps3[] = { 4, 6, 8, 12, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120 };

/* Every second line below the sky: the vertical scroll of the line the picture has come to. Asking the
 * video chip for the line keeps the road whole even when an interrupt was held up and one got lost. */
const u16 *volatile nextV;
void roadPair(void);
__asm__(".text\n.even\n.globl roadPair\nroadPair:\n"
        "    move.l %a0,-(%sp)\n"
        "    move.l %d0,-(%sp)\n"
        "    move.l nextV,%a0\n"
        "    moveq #1,%d0\n"
        "    add.b 0xC00008,%d0\n"
        "    and.b #0xFE,%d0\n"
        "    add.w %d0,%d0\n"
        "    move.l #0x40000010,0xC00004\n"
        "    move.w (%a0,%d0.w),0xC00000\n"
        "    move.l (%sp)+,%d0\n"
        "    move.l (%sp)+,%a0\n"
        "    rte\n");

HINTERRUPT_CALLBACK roadLine(void)      /* the first one, in the sky */
{
    if (*(vu8 *)0xC00008 > 200) return;                         /* late: the picture is finished */
    *((vu16 *)VDP_CTRL_PORT) = 0x8A01;                          /* after the next one, one for every second line */
    nextV = (const u16 *)showV;
    SYS_setHIntCallback(roadPair);
}

static void roadTick(void)      /* in every vertical blank */
{
    if (roadLive) {
        *((vu16 *)VDP_CTRL_PORT) = 0x8A00 | 25;                 /* the sky needs no work: lines 25, 51, 53, 55 ... */
        SYS_setHIntCallback(roadLine);
        *((vu32 *)VDP_CTRL_PORT) = 0x40000010;
        *((vu16 *)VDP_DATA_PORT) = EMPTY_SCROLL;
    }
    snd_tick();
}

static void roadSwap(void)      /* the new tables are shown from this frame */
{
    if (readyV) { showV = lineV[makeV]; makeV ^= 1; readyV = 0; }
}

static void roadTables(void)
{
    u16 i;
    if (!road) return;
    for (i = 1; i < 121; i++) stripeZ[i] = quot16(4800, i);
    for (i = 0; i < 256; i++) lineV[0][i] = lineV[1][i] = NO_ROAD - i;
    for (i = 0; i < lv->spriteCount; i++) mipOf[lv->sprites[i].sprite] = i;
    sideK = quot16(21845, road->half);
    for (cars[0] = 0, carN = 1, i = 1; i < FIRST_SHOT && carN < 17; i++) if (actors[i].on && actors[i].kind == K_CAR) cars[carN++] = i;
    readyV = 0;
}

static void roadOn(void)
{
    if (!road) return;
    roadLive = 1;
    SYS_setHIntCallback(roadLine);
    VDP_setHIntCounter(25);
    VDP_setHInterrupt(TRUE);
}

static void roadOff(void)
{
    if (!road) return;
    road = NULL; roadLive = 0;
    VDP_setHInterrupt(FALSE);
    VDP_setVerticalScroll(BG_A, 0);
}

static void drawRoad(void)
{
    u16 i;
    HOLD
    VDP_setAutoInc(2);
    *((vu32 *)VDP_CTRL_PORT) = VDP_WRITE_VRAM_ADDR(VDP_BG_A);
    for (i = 0; i < 64 * 32; i++) *((vu16 *)VDP_DATA_PORT) = road->plane[i] + mapTile;
    FREE
}

/* value of a table at a place on the map, with the steps between the rows evened out */
#define ROWS_AT(y) s16 r = (y) >> 4, q = (y) & 15; if (r < 0) r = q = 0; else if (r > (s16)lv->h - 2) { r = lv->h - 2; q = 15; }
#define MIX(t) ((t)[r] + ((s16)times16((s16)((t)[r + 1] - (t)[r]), q) >> 4))

static s16 laneAt(s16 y)        /* the middle of the road, pixels */
{
    const u16 *t = road->lane;
    ROWS_AT(y)
    return (s16)(t[r] + (times16((s16)(t[r + 1] - t[r]), q) >> 4)) >> 3;
}

static s16 curveAt(s16 y) { const s16 *t = road->curve; ROWS_AT(y) return t[r] + (times16((s16)(t[r + 1] - t[r]), q) >> 4); }
static s16 hillAt(s16 y) { const s8 *t = road->hill; ROWS_AT(y) return MIX(t); }
static s16 turnAt(s16 y) { return curveAt(y - 16) - curveAt(y); }       /* where the road is heading */

static s16 kx[sizeof(steps3)], ky[sizeof(steps3)], kTop[sizeof(steps3)];

static void roadScroll(void)
{
    s16 y = footP = PX(player.y) + SPR(&player)->h, c0 = curveAt(y), h0 = hillAt(y), p = turnAt(y);
    s16 side = times16(midX(&player) - laneAt(y), sideK) >> 6;
    s16 k, top = 224, bx = -(p >> 1) - 96;
    u16 travel = -y;
    u16 *v = lineV[makeV];
    readyV = 0;
    for (k = 0; k < (s16)sizeof(steps3); k++) {
        s16 n = steps3[k], z = (s16)stripeZ[n] - CAR_AHEAD, at = y - z, d, lim;
        d = curveAt(at) - c0 - (s16)(times16(p, z) >> 4) - side;
        d = times16(d, n) >> 8;
        lim = 330 - n - (n >> 2);
        kx[k] = clamp(d, -lim, lim);
        ky[k] = HORIZON - 1 + n - (s16)(times16(hillAt(at) - h0, n) >> 6);
    }
    /* a sharp bend far away would be drawn out to a thin line along the horizon */
    for (k = sizeof(steps3) - 2; k >= 0; k--) {
        s16 m = ky[k + 1] - ky[k];
        m = m > 0 ? (m << 1) + m + 2 : 2;
        kx[k] = clamp(kx[k], kx[k + 1] - m, kx[k + 1] + m);
    }
    /* from the bottom of the screen to the horizon; what is behind a hilltop is skipped */
    for (k = sizeof(steps3) - 1; k >= 0; k--) {
        s16 i = steps3[k], n = 4, x = (kx[k] - 96) << 4, dx, dy = -16;
        const u16 *z = &stripeZ[i];
        u32 *s = &lineScroll[top];
        u16 *w = &v[top];
        u16 swap = i >= 25 ? 96 : 0;            /* dark and light parts look the same far away */
        kTop[k] = top;
        if (k) {
            u16 bits;
            n = i - steps3[k - 1];
            bits = n == 8 ? 1 : n == 4 ? 2 : 3;
            dx = (kx[k - 1] - kx[k]) << bits; dy = (ky[k - 1] - ky[k]) << bits;
        } else dx = (kx[0] - kx[1]) << 3;
        {
            s16 sy = ky[k] << 4, st = 1;
            if (n == 8) { st = 2; n = 4; sy += dy; dx += dx; dy += dy; }     /* two lines at a time close by */
            for (; n--; i -= st, z -= st, x += dx, sy += dy) {
                s16 line = sy >> 4;
                u32 both;
                u16 c;
                if (line >= top) continue;
                if (line < 56) line = 56;
                both = (u32)(u16)(x >> 4) << 16 | (u16)bx;
                c = i - top;
                if ((*z + travel) & 16) c += swap;
                line = top - line; top -= line;
                do { *--s = both; *--w = c; } while (--line);
            }
        }
    }
    {
        u32 b = (u16)bx, *s = &lineScroll[top];
        u16 *w = &v[top];
        for (k = top - 50; k > 0; k--) { *--s = b; *--w = NO_ROAD - 49 - k; }
        for (k = 0; k < 10; k++) { *--s = b; *--s = b; *--s = b; *--s = b; *--s = b; }
    }
    DMA_queueDma(DMA_VRAM, lineScroll, VDP_HSCROLL_TABLE, 448, 2);
    VDP_setVerticalScrollVSync(BG_B, 24);
    readyV = 1;
}

/* ------------------------------------------------------------ driving */
static void followRoad(Actor *a, s16 before)    /* going straight on means following the road */
{
    s16 y = footY(a);
    a->x += FX(laneAt(y) - laneAt(before));
}

static void playerRoad(const ObjDef *d)
{
    s16 v = -player.vy, top = d->speed, want = 0, side, y = footP = footY(&player), off = midX(&player) - laneAt(y), edge = road->half + 12;
    u8 p, out = abs(off) > (s16)road->half - 6;
    if (countdown) return;
    if (boost) { boost--; top += top >> 1; v += 80; }
    else if (out) top = top / 3;
    if ((joy & (BUTTON_A | BUTTON_C | BUTTON_UP)) || (lv->flags & LF_BONUS && !(joy & (BUTTON_B | BUTTON_DOWN)))) v += (d->speed >> 6) + 6;
    else v -= 16;
    if (joy & (BUTTON_B | BUTTON_DOWN)) v -= 60;
    if (v > top) v = max(v - 48, top);
    if (v < 0) v = 0;
    side = min(v, 480);
    if (!player.act) {
        if (joy & BUTTON_LEFT) want = -side;
        if (joy & BUTTON_RIGHT) want = side;
    }
    if (want) player.left = want < 0;
    player.vx = towards(player.vx, want, 80);
    side = times16(turnAt(y - 48) - turnAt(y + 16), road->pull) >> 6;      /* pushed out in the curves */
    side = times16(clamp(side, -400, 400), min(v, 1400)) >> 10;
    player.x += (s32)(player.vx - side) << 1;
    player.y -= (s32)v << 1;
    if (player.y < 0) player.y = 0;
    player.vy = -v;
    followRoad(&player, y);
    y = footP = footY(&player);
    off = midX(&player) - laneAt(y);
    if (off > edge) { player.x -= FX(off - edge); player.vx = 0; }
    if (off < -edge) { player.x += FX(-edge - off); player.vx = 0; }
    if (player.act) { player.act--; player.left = (player.act >> 2) & 1; }
    if (out && v > 300 && !(game.frames & 14)) play_sound(g_cfg.sndHit);
    setAnim(&player, player.act || want ? AN_ATTACK : AN_WALK);
    if (v) { animate(&player); animate(&player); }
    p = place_;
    if ((game.frames & 14) == 0 || y < 40) {
        p = racePlace();
        place_ = p; hudDirty = 1;
    }
    if (nextState == ST_PLAY && (y < 24 || rawType(laneAt(y) >> 4, y >> 4) == TT_GOAL)) finishRace(p);
}

static void rivalRoad(Actor *a, const ObjDef *d)
{
    s16 y = footY(a), v = -a->vy, top = d->speed, gap = PX(player.y - a->y), off, want;
    u8 i;
    if (gap > 500) top -= top >> 2;             /* waits a little, or hurries */
    else if (gap < -200) top += top >> 3;
    if (a->ground == 0) { a->ground = 1; a->homeX = clamp(midX(a) - laneAt(y), 16 - (s16)road->half, (s16)road->half - 16); }
    off = midX(a) - laneAt(y);
    if (((a - actors) ^ game.frames) & 2) for (i = 0; i < carN; i++) {      /* somebody slower in the same lane */
        const Actor *b = &actors[cars[i]];
        s16 z;
        if (b == a || !b->on || b->hidden ) continue;
        z = y - footY(b);
        if (z > 0 && z < 90 && b->vy > a->vy && abs(midX(b) - midX(a)) < 26) {
            a->homeX = off > 0 ? off - 34 : off + 34;
            break;
        }
    }
    want = clamp((a->homeX - off) << 4, -260, 260);
    a->vx = towards(a->vx, want, 48);
    v = towards(v, top, 20);
    a->homeY = off + (a->vx >> 7);              /* how far from the middle of the road */
    a->x += (s32)a->vx << 1;
    a->y -= (s32)v << 1;
    if (a->y < 0) a->y = 0;
    a->vy = -v;
    followRoad(a, y);
    y = footY(a);
    if (y < 24 || rawType(laneAt(y) >> 4, y >> 4) == TT_GOAL) { a->act = 1; a->hidden = 1; carsHome++; }
}

static void roadActor(Actor *a, const ObjDef *d)
{
    s16 z, x;
    if (a->kind == K_DECOR && a->ground && !a->dying) { z = PX(player.y - a->y); if (z > 150 || z < -100) return; }
    if (a->dying) { if (!--a->dying) remove_actor(a); return; }
    if (a->inv) a->inv--;
    if (a->kind == K_CAR && !countdown && !a->act) rivalRoad(a, d);
    if (a->hidden || a->kind == K_FX) return;
    if (a->kind == K_CAR ? countdown : !a->ground) { a->homeY = midX(a) - laneAt(footY(a)); if (a->kind != K_CAR) a->ground = 1; }
    z = footP - footY(a);
    if (z > 12 || z < -12) return;
    x = abs((s16)(times16(clamp(midX(a) - midX(&player), -90, 90), sideK) >> 7));
    x -= x >> 3;                                /* pixels apart on the screen */
    if (a->kind == K_DECOR) {
        if (x < (SPR(&player)->w >> 2) + (SPR(a)->w >> 3) && !player.inv && abs(a->homeY) > (s16)road->half - 8) {
            player.vy = player.vy >> 2; player.act = 20; player.inv = 45;
            player.vx = midX(a) > midX(&player) ? -500 : 500;
            play_sound(g_cfg.sndHurt);
            fire(T_TOUCH, a->obj);
        }
        return;
    }
    if (x < (SPR(&player)->w + SPR(a)->w) * 3 >> 3) {
        Rect16 b, pb;
        box(a, &b); box(&player, &pb);
        if (a->kind == K_SPIKES) { if (!player.inv) { player.vy >>= 1; player.act = 20; player.inv = 40; play_sound(g_cfg.sndHurt);
            if (lv->flags & LF_BONUS) { game.coins = max((s16)game.coins - 10, (s16)bonusFrom); hudDirty = 1; remove_actor(a); } } }
        else touch(a, d, &pb, &b);
    }
}

/* ------------------------------------------------------------ things beside the road */
static u16 drawFar(u16 n, const Actor *a)
{
    static const u8 from[] = { 90, 66, 48, 34, 23, 14 };
    s16 z = footP - footY(a) + CAR_AHEAD, i, x, y;
    const Mip *m;
    u16 attr = spriteAttr[a->sprite];
    u8 px, py, k = 0;
    if (!attr || z < 40 || z > (a->kind == K_CAR ? 1200 : 960)) return n;
    i = quot16(4800, z);
    {
        static const u8 near[] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4 };
        u8 at = i > 16 ? ((i + 7) >> 3) + 2 : near[i];
        if (i > 120) return n;
        x = kx[at]; y = ky[at];
        if (at) {
            u8 bits = at > 4 ? 3 : at > 2 ? 2 : 1;
            s16 d = steps3[at] - i;
            x += times16(kx[at - 1] - x, d) >> bits;
            y += times16(ky[at - 1] - y, d) >> bits;
        }
        if (y > kTop[at] + 2) return n;         /* behind a hill */
    }
    while (k < 6 && i < from[k]) k++;
    m = &road->mips[mipOf[a->sprite]][k];
    attr += m->at;
    x += 160 + (s16)(times16((s16)(times16(a->homeY, sideK) >> 6), i) >> 8) - (m->w >> 1) + 128;
    y += 1 - m->h + 128;
    for (px = 0; px < m->w; px += 32) {
        u8 pw = min(32, m->w - px);
        for (py = 0; py < m->h; py += 32) {
            u8 ph = min(32, m->h - py);
            if (x + px > 128 - pw && x + px < VIEW_W + 128 && n < 80) {
                sat->y = y + py; sat->size_link = SPRITE_SIZE(pw >> 3, ph >> 3) << 8 | (n + 1);
                sat->attribut = attr; sat->x = x + px;
                sat++; n++;
            }
            attr += (u16)(pw * ph) >> 6;
        }
    }
    return n;
}
