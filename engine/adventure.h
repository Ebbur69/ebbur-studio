/* Adventures seen from above: ledges to jump down from, things in the bag that open the way (a tool for bushes and
   rocks, a raft for water), and day and night. Everything is off until a game uses it. */

/* ------------------------------------------------------------ tools: a block that needs a thing from the bag */
static u8 needsTool(const Actor *o)             /* need = the thing + 1 */
{
    u8 n = DEF(o)->need;
    return (o->kind == K_BREAK || o->kind == K_BLOCK) && n && !has_item(n - 1);
}

static void toolMissing(const Actor *o)         /* a dull sound once for each push; a rule can explain what is needed */
{
    pushHeld = 2;
    if (pushT < 10 && ++pushT == 10) { play_sound(g_cfg.sndHit); fire(T_TOUCH, o->obj); }
}

static u8 useTool(Actor *o)                     /* the player walks into it: 1 = it is a matter for a tool */
{
    if (!DEF(o)->need) return 0;
    if (needsTool(o)) toolMissing(o);
    else if (!o->inv) { if (lv->mode == MODE_TOPDOWN) player.act = 12; damage(o, max(DEF(&player)->damage, 1)); }
    return 1;
}

/* ------------------------------------------------------------ ledges: only down, with a hop */
#define HOP 20
static u8 landing(s16 x, s16 y)                 /* is there room for the hero here? */
{
    const SpriteDef *s = SPR(&player);
    Rect16 b, d;
    u8 i;
    if (!roomFor(s, x, y)) return 0;
    b.l = x + s->bx; b.r = b.l + s->bw - 1; b.t = y + s->by; b.b = b.t + s->bh - 1;
    for (i = 0; i < doorCount; i++) {
        const Actor *o = &actors[doors[i]];
        if (!o->on || o->hidden || o->dying) continue;
        box(o, &d);
        if (hit(&b, &d)) return 0;
    }
    return 1;
}

static u8 ledgeHop(void)                        /* 1 = the hero is in the air */
{
    if (!air.hop) {
        const SpriteDef *s = SPR(&player);
        Rect16 b;
        s16 tx, ty, x = PX(player.x), y;
        if (!(joy & BUTTON_DOWN) || (joy & BUTTON_UP)) return 0;
        box(&player, &b);
        tx = (b.l + b.r) >> 5; ty = (b.b + 1) >> 4;
        if (rawType(tx, ty) != TT_LEDGE || rawType(tx, b.b >> 4) == TT_LEDGE) return 0;
        while (rawType(tx, ty) == TT_LEDGE) ty++;
        y = (ty << 4) - s->by;
        if (!landing(x, y)) {                   /* straight in front of the opening */
            x = (tx << 4) + 8 - s->bx - (s->bw >> 1);
            if (!landing(x, y)) return 0;
            player.x = FX(x);
        }
        air.hop = HOP; air.hopY = y;
        player.vx = 0; player.vy = divs(FX(y) - player.y, HOP);
        player.face = 2; player.act = 0;
        play_sound(g_cfg.sndJump);
    }
    player.y += player.vy;
    if (--air.hop) player.z = mulu(air.hop, HOP - air.hop) * 32;
    else { player.y = FX(air.hopY); player.z = 0; player.vy = 0; }
    player.inv = max(player.inv, 2);
    setAnim(&player, SPR(&player)->len[AN_JUMP] ? AN_JUMP : AN_STAND + AN_DOWN);
    animate(&player);
    return 1;
}

/* ------------------------------------------------------------ the raft */
static u16 drawRaft(u16 n, s16 x, s16 y)        /* under the feet of a hero on the water */
{
    static Actor raft;
    const SpriteDef *s = SPR(&player), *r;
    u8 shot = g_objs[gearObj[X_RAFT]].shot;
    if (shot == NONE8 || air.hop || rawType(midX(&player) >> 4, (footY(&player) - 4) >> 4) != TT_WATER) return n;
    raft.sprite = shot; r = &g_sprites[shot];
    return putSprite(n, &raft, r, x + ((s->w - r->w) >> 1), y + s->h - r->h + 6 + HUD_H, r->start[AN_STAND] + modu(game.frames >> 4, r->len[AN_STAND]), 0, 0);
}

/* ------------------------------------------------------------ day and night
   The day has 256 steps and begins in the morning. The clock runs in the levels that ask for it and is saved with the game. */
#define CLOCK more.spare[0]
#define SHADE_NIGHT 3
static u16 dayT;
static u8 shadeNow, wasNight;
static const u8 shadeR[4][8] = { {0,1,2,3,4,5,6,7}, {0,1,2,3,4,5,6,7}, {0,1,2,3,3,4,5,6}, {0,0,1,1,2,2,3,4} };
static const u8 shadeG[4][8] = { {0,1,2,3,4,5,6,7}, {0,1,2,2,3,4,5,6}, {0,1,1,2,2,3,4,4}, {0,0,1,2,2,3,3,4} };
static const u8 shadeB[4][8] = { {0,1,2,3,4,5,6,7}, {0,1,1,2,3,4,4,5}, {0,1,2,2,3,3,4,5}, {0,1,2,3,3,4,5,6} };

static u8 shadeAt(void)
{
    u8 c = CLOCK;
    if (lv->light == 2) return SHADE_NIGHT;
    if (lv->light == 3) return 2;
    if (lv->light != 1) return 0;
    return c < 104 || c >= 248 ? 0 : c < 114 ? 1 : c < 124 ? 2 : c < 232 ? SHADE_NIGHT : c < 240 ? 2 : 1;
}

static u8 nightNow(void)                        /* also indoors, where nothing is darker */
{
    return lv->light == 2 || (lv->light != 3 && CLOCK >= 124 && CLOCK < 232);
}

static u8 wrongTime(u8 when) { return when & 2 ? nightNow() : when & 4 ? !nightNow() : 0; }     /* Place.hidden: 2 only by day, 4 only at night */

static void lightPal(void)                      /* the colours of the level in the light of the hour */
{
    u8 i, s = shadeAt();
    const u8 *r = shadeR[s], *g = shadeG[s], *b = shadeB[s];
    shadeNow = s;
    if (!lv->light) return;
    for (i = 0; i < 64; i++) {
        u16 c = i ? lv->pal[i] : lv->sky;
        u8 red = c >> 1 & 7, green = c >> 5 & 7, blue = c >> 9 & 7;
        if (i == 15 || i == 14 || (s && red > 5 && green > 4 && blue < 4)) { palBuf[i] = c; continue; }     /* the text, and lit lamps and windows */
        palBuf[i] = (b[blue] << 9) | (g[green] << 5) | (r[red] << 1);
    }
}

static void timedThings(void)                   /* those that are only there by day or at night come and go */
{
    u8 i, near = 0;
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *a = &actors[i];
        u8 w, h;
        if (!a->on || a->dying || a->spot == NONE8 || !((w = lv->places[a->spot].hidden) & 6)) continue;
        h = wrongTime(w) || ((w & 1) && a->spot < 104 && !(called[a->spot >> 3] >> (a->spot & 7) & 1));     /* still waits for a rule */
        if (h == a->hidden) continue;
        a->hidden = h;
        if (awake[i]) effect(midX(a), midY(a));
        if (!h && FOE(a) && abs(midX(a) - midX(&player)) < 32 && abs(midY(a) - midY(&player)) < 32) near = 1;
    }
    if (near) player.inv = max(player.inv, 60);
}

static void clockNews(void)
{
    u8 n = nightNow();
    if (shadeAt() != shadeNow) { lightPal(); if (!faded) PAL_setColors(0, palBuf, 64, DMA_QUEUE); }
    if (n == wasNight) return;
    wasNight = n;
    timedThings();
    fire(n ? T_NIGHT : T_DAY, NONE8);
}

static void clockStep(void)                     /* each frame of a level */
{
    if (lv->light != 1 || ++dayT < g_cfg.dayStep) return;
    dayT = 0; CLOCK++;
    clockNews();
}

static void clockSet(u8 when)                   /* 0 morning, 1 evening, 2 night: in the dark, like after a sleep */
{
    static const u8 at[3] = { 0, 114, 124 };
    u8 was = faded;
    if (!was) curtain(0);
    CLOCK = at[when < 3 ? when : 0]; dayT = 0;
    clockNews();
    if (!was) curtain(1);
}
