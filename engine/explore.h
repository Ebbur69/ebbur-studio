/* Exploring: things in the bag that give new abilities (a ball, missiles, ice, stronger shots, a suit), larger tanks,
   and doors that open for the right shot or the right thing. Everything is off until a game uses it. */

/* ------------------------------------------------------------ what the player has */
static void learnGear(u8 obj)                       /* bagChanged() calls this for each thing in the bag */
{
    u8 t = g_objs[obj].trick;
    if (g_objs[obj].kind != K_ITEM || !t) return;
    gear |= 1 << t; gearObj[t] = obj;
}

static u8 collectTank(u8 what, u16 n)           /* 1 = it was one of these */
{
    switch (what) {
    case G_TANK: n = min(n, 99 - more.tanks); more.tanks += n; game.maxHp += n; game.hp = game.maxHp; break;
    case G_AMMO: more.ammo = min(more.ammo + n, more.maxAmmo); break;
    case G_MOREAMMO: more.maxAmmo = min(more.maxAmmo + n, 99); more.ammo = min(more.ammo + n, more.maxAmmo); break;
    case G_RESERVE: more.maxReserve = min(more.maxReserve + n, 99); break;
    default: return 0;
    }
    hudDirty = 1;
    return 1;
}

/* the last energy is gone: 1 = the reserve tank saves the player */
static u8 useReserve(void)
{
    if (!more.reserve || duel) return 0;
    game.hp = min(more.reserve, game.maxHp);
    more.reserve -= game.hp;
    player.inv = 90;
    hudDirty = 1;
    play_sound(g_cfg.sndHurt);
    return 1;
}

/* ------------------------------------------------------------ the ball */
#define STANDING (&g_sprites[DEF(&player)->sprite])

static u8 standing(void)                       /* the picture on two legs, also with a power of its own */
{
    u8 s = air.own ? OWNP(air.own)->look : NONE8;
    return s != NONE8 && spriteAttr[s] ? s : DEF(&player)->sprite;
}

static u8 roomFor(const SpriteDef *s, s16 x, s16 y)     /* is there nothing solid where this picture would be? */
{
    s16 tx, ty, l = (x + s->bx) >> 4, r = (x + s->bx + s->bw - 1) >> 4, b = (y + s->by + s->bh - 1) >> 4;
    for (ty = (y + s->by) >> 4; ty <= b; ty++) for (tx = l; tx <= r; tx++) if (tileType(tx, ty) == TT_SOLID) return 0;
    return 1;
}

static u8 changeShape(u8 sprite)                /* the feet stay where they are */
{
    static const s8 aside[5] = { 0, -2, 2, -5, 5 };
    const SpriteDef *s = SPR(&player), *t = &g_sprites[sprite];
    s16 x = PX(player.x) + s->bx + (s->bw >> 1) - t->bx - (t->bw >> 1), y = PX(player.y) + s->by + s->bh - t->by - t->bh;
    u8 i;
    for (i = 0; i < 5; i++) if (roomFor(t, x + aside[i], y)) {
        player.x = FX(x + aside[i]); player.y = FX(y);
        player.sprite = sprite;
        player.anim = player.frame = player.tick = 0;
        return 1;
    }
    return 0;
}

static u8 ballSprite(void) { return gear >> X_BALL & 1 ? g_objs[gearObj[X_BALL]].shot : NONE8; }

static void noBall(void) { if (air.ball) { air.ball = 0; player.sprite = standing(); } }

static void ballAgain(void)                     /* the hero rolls into the next room */
{
    u8 s = ballSprite();
    if (!keepBall || s == NONE8) return;
    player.sprite = s; air.ball = 1;
}

static void squeezed(void)                      /* a saved place inside a narrow passage */
{
    u8 s = ballSprite();
    if (lv->mode != MODE_PLATFORM || air.ball || s == NONE8 || roomFor(SPR(&player), PX(player.x), PX(player.y))) return;
    if (changeShape(s)) air.ball = 1;
}

/* 1 = the player is a ball. Down on the ground curls up; up or jump stands up where there is room. */
static u8 ballStep(void)
{
    u8 s = ballSprite();
    if (s == NONE8) return 0;
    if (air.ball) {
        if (joyNew & (BUTTON_UP | BUTTON_A | BUTTON_C)) {
            if (changeShape(standing())) { air.ball = 0; play_sound(g_cfg.sndSelect); }
            joyNew &= ~(BUTTON_UP | BUTTON_A | BUTTON_C);
        }
        return air.ball;
    }
    if (!(joyNew & BUTTON_DOWN) || !player.ground || climbing || air.hook || air.mount || air.carry || (DEF(&player)->flags & F_MOMENTUM)) return 0;
    {
        Rect16 b;
        u8 t;
        box(&player, &b);
        t = tileType((b.l + b.r) >> 5, (b.b + 1) >> 4);
        if (t == TT_LADDER || t == TT_ONEWAY || !changeShape(s)) return 0;
    }
    air.ball = 1;
    play_sound(g_cfg.sndSelect);
    return 1;
}

/* ------------------------------------------------------------ missiles, ice, stronger shots */
static void missileStep(void)                   /* C */
{
    u8 me = player.obj;
    if (!(gear >> X_MISSILE & 1) || air.ball || !(joyNew & BUTTON_C) || shootWait || !more.ammo) return;
    if (((DEF(&player)->flags | powers) & F_HOOK) && (joy & BUTTON_UP)) return;       /* up and C throws the hook */
    player.obj = gearObj[X_MISSILE];
    if (shoot(&player, K_SHOT)) { more.ammo--; shootWait = 16; hudDirty = 1; }
    player.obj = me;
}

static u8 shotIs(const Actor *a)                /* what kind of shot, as the locks count them */
{
    const ObjDef *d = DEF(a);
    return d->kind == K_ITEM && d->trick == X_MISSILE ? LOCK_MISSILE : gear >> X_FREEZE & 1 ? LOCK_FREEZE : LOCK_SHOT;
}

static void unlock(Actor *d)
{
    play_sound(DEF(d)->sound != NONE8 ? DEF(d)->sound : g_cfg.sndDoor);
    fire(T_TOUCH, d->obj);
    remove_actor(d);
}

static u8 shotMeets(const Actor *a, Actor *t)   /* 1 = something else than damage happened */
{
    u8 kind = shotIs(a), i;
    if (t->kind == K_DOOR) {
        u8 lock = DEF(t)->trick;
        if (lock == kind || lock == LOCK_SHOT) unlock(t); else if (lock) play_sound(g_cfg.sndHit);
        return 1;
    }
    if (kind != LOCK_FREEZE || !FOE_KIND(t->kind) || t->ice || DEF(t)->wareCount || lv->mode == MODE_BRAWL) return 0;
    for (i = 0; i < ICES && ices[i]; i++);
    if (i == ICES) {                            /* the first one thaws */
        actors[ices[0]].ice = 0;
        for (i = 0; i < ICES - 1; i++) ices[i] = ices[i + 1];
    }
    ices[i] = t - actors;
    t->ice = 250; t->vx = t->vy = 0;
    play_sound(g_cfg.sndHit);
    return 1;
}

static u8 stronger(const Actor *a) { return gear >> X_STRONG & 1 && DEF(a)->kind == K_PLAYER ? max(g_objs[gearObj[X_STRONG]].damage, 1) : 0; }

static void iceStep(void)
{
    u8 i, k = 0;
    for (i = 0; i < ICES; i++) {
        Actor *a = &actors[ices[i]];
        ices[k] = ices[i];
        if (!ices[i]) continue;
        if (!a->on || a->dying || !a->ice || !--a->ice) a->ice = 0; else k++;
    }
    while (k < ICES) ices[k++] = 0;
}

static u8 standOnIce(Actor *a, const SpriteDef *s, const Rect16 *b, s16 oldB)   /* frozen enemies carry the player */
{
    u8 i;
    Rect16 d;
    for (i = 0; i < ICES && ices[i]; i++) {
        Actor *p = &actors[ices[i]];
        if (!p->ice || p->hidden) continue;
        box(p, &d);
        if (b->r < d.l || b->l > d.r || oldB > d.t + 4 || b->b < d.t - (a->ride == ices[i] ? 4 : 0)) continue;
        a->y = FX(d.t - s->bh - s->by);
        a->ride = ices[i];
        return 1;
    }
    return 0;
}

static u16 dot(u16 n, s16 x, s16 y);
static u16 drawIce(u16 n)                       /* glints that wander around the edge, faster just before the thaw */
{
    u8 i, k;
    for (i = 0; i < ICES && ices[i]; i++) {
        const Actor *a = &actors[ices[i]];
        Rect16 b;
        u8 t = game.frames >> (a->ice < 60 ? 0 : 2);
        if (!a->on || a->hidden) continue;
        box(a, &b);
        for (k = 0; k < 4; k++, t += 16) {
            s16 p = t & 31, w = b.r - b.l, h = b.b - b.t;
            n = p < 16 ? dot(n, b.l + ((w * p) >> 4), k & 1 ? b.b : b.t) : dot(n, k & 1 ? b.l : b.r, b.t + ((h * (p - 16)) >> 4));
        }
    }
    return n;
}

/* ------------------------------------------------------------ saved with the game, after the rooms */
#define MORE_AT 2048
static struct { u32 magic; u32 game; More m; u8 sum; } moreSave;

static u8 moreSum(void)
{
    const u8 *p = (const u8*)&moreSave.m;
    u8 i, s = 0x5A;
    for (i = 0; i < sizeof(More); i++) s = (s << 1 | s >> 7) ^ p[i];
    return s;
}

static void saveMore(void)
{
    const u8 *p = (const u8*)&moreSave;
    u16 i;
    more.spare[1] = been[0]; more.spare[2] = been[1];        /* the first 16 levels, for games without rooms */
    moreSave.magic = 0x4D4F5245; moreSave.game = g_cfg.id; moreSave.m = more; moreSave.sum = moreSum();
    SRAM_enable();
    for (i = 0; i < sizeof(moreSave); i++) SRAM_writeByte(MORE_AT + i, p[i]);
    SRAM_disable();
}

static void loadMore(void)
{
    u8 *p = (u8*)&moreSave;
    u16 i;
    SRAM_enableRO();
    for (i = 0; i < sizeof(moreSave); i++) p[i] = SRAM_readByte(MORE_AT + i);
    SRAM_disable();
    if (moreSave.magic == 0x4D4F5245 && moreSave.game == g_cfg.id && moreSave.sum == moreSum()) { more = moreSave.m; been[0] |= more.spare[1]; been[1] |= more.spare[2]; }
}
