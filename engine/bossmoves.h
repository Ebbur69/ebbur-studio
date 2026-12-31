/* More that a boss can do: bombs, a ring of shots, a dash and back, a swinging chain, a drop from above, a quake.
   Part of extras.h. Each step of a boss can also be kept for one half of its health, and be the only time it can be hurt. */

static u8 bossSafe(Actor *a)                    /* can't be hurt in this step: a spark, nothing more */
{
    const ObjDef *d = DEF(a);
    if (a->kind != K_BOSS || !d->stepCount || d->steps[a->wave].open) return 0;
    if (!a->inv) { a->inv = 16; effect((midX(a) + midX(&player)) >> 1, (midY(a) + midY(&player)) >> 1); }
    return 1;
}

static u8 bossNext(const Actor *a, const ObjDef *d, u8 half)       /* the next step that fits how much health is left and where the player is */
{
    u8 i, k = a->wave, any = NONE8, n = d->stepCount;
    u8 far_ = abs(midX(&player) - midX(a)) > 80 || abs(midY(&player) - midY(a)) > 96;
    if (d->plan & 2) k = random() % n;          /* any of them, but not the same twice in a row */
    for (i = 0; i < n; i++) {
        u8 w;
        if (++k >= n) k = 0;
        w = d->steps[k].when;
        if (w == (half ? 1 : 2)) continue;
        if ((d->plan & 2) && k == a->wave && a->brain > 1) continue;
        if (w < 3 || w == (far_ ? 4 : 3)) return k;
        if (any == NONE8) any = k;
    }
    return d->plan & 2 || any == NONE8 ? a->wave : any;
}

static u8 bossWarns(const ObjDef *d, u8 act)    /* attacks are worth a warning, walking about is not */
{
    return (d->plan & 1) && act != B_WAIT && act != B_WALK && act != B_HOVER && act != B_VANISH;
}

static void stone(const Actor *a, s16 x, s16 y, s16 vx, s16 vy)    /* a shot that falls */
{
    Actor *b = shoot((Actor *)a, K_ENEMYSHOT);
    if (!b) return;
    b->x = FX(x - (SPR(b)->w >> 1)); b->y = FX(y);
    b->vx = vx; b->vy = vy; b->brain = 1;
}

static void quake(Actor *a, const ObjDef *d)    /* blocks that can break go under the player's feet, never under its own */
{
    u8 i;
    air.shake = max(air.shake, 24);
    play_sound(d->sound);
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *o = &actors[i];
        if (!o->on || o->dying || o->hidden || o->kind != K_BREAK) continue;
        if (abs(midX(o) - midX(&player)) > 24 || PX(o->y) < footY(&player) - 8 || PX(o->y) > camY + VIEW_H) continue;
        if (abs(midX(o) - midX(a)) < (SPR(a)->w + SPR(o)->w) >> 1) continue;
        damage(o, 250);
    }
}

static u8 every(Actor *a, const BossStep *s)
{
    if (a->near2) { a->near2--; return 0; }
    a->near2 = max(s->arg, 6);
    return 1;
}

static u16 angleTo(s16 dx, s16 dy)              /* the nearest of 32 ways, 0..1023 */
{
    u16 t, best = 0;
    s32 most = -0x7fffffff;
    for (t = 0; t < 1024; t += 32) {
        s32 k = (s32)dx * cosFix16(t) + (s32)dy * sinFix16(t);
        if (k > most) { most = k; best = t; }
    }
    return best;
}

static void ownShots(Actor *a, const BossStep *s, s16 dx, s16 dy)
{
    u8 k;
    u16 t = s->aim == 0 ? angleTo(dx, dy) : s->aim == 1 ? (a->left ? 512 : 0) : s->aim == 2 ? 768 : s->aim == 3 ? 256 : (random() & 1023);
    u16 gap = s->spread << 2;
    t -= (gap * (s->shots - 1)) >> 1;
    for (k = 0; k < s->shots; k++, t += gap) {
        Actor *b = shoot(a, K_ENEMYSHOT);
        if (!b) return;
        b->x = FX(midX(a) - (SPR(b)->w >> 1)); b->y = FX(midY(a) - (SPR(b)->h >> 1));
        b->vx = ((s32)cosFix16(t & 1023) * (s->fast << 4)) >> 6;
        b->vy = ((s32)sinFix16(t & 1023) * (s->fast << 4)) >> 6;
        b->brain = s->falls;
    }
}

static s16 ownMove(Actor *a, const BossStep *s, u8 begin, u8 free_, s16 dx, s16 dy, s16 *vy)      /* made by the user, move by move */
{
    s16 v = s->pace << 4, x = PX(a->x);
    if (begin) a->left = dx < 0;
    if (s->shots && every(a, s)) ownShots(a, s, dx, dy);
    switch (s->go) {
    case 1: case 2:                             /* towards the player, or away */
        if (abs(dx) <= 6) return 0;
        a->left = dx < 0;
        if (free_ && s->go == 1 && abs(dy) > 6) *vy = dy < 0 ? -v : v;
        return (dx < 0) == (s->go == 1) ? -v : v;
    case 3:                                     /* from side to side */
        if (x <= camX) a->left = 0;
        if (x >= camX + VIEW_W - SPR(a)->w) a->left = 1;
        return a->left ? -v : v;
    case 4:                                     /* hops, or up and down in the air */
        if (free_) *vy = a->timer & 32 ? -v : v;
        else if (a->ground) { a->vy = -(v + (v >> 1)); a->ground = 0; }
        a->left = dx < 0;
        return 0;
    }
    a->left = dx < 0;
    return 0;
}

static s16 bossMore(Actor *a, const ObjDef *d, const BossStep *s, u8 begin, u8 free_, s16 v, s16 dx, s16 dy, s16 *vy)
{
    s16 half = s->time >> 1, x = PX(a->x), w = SPR(a)->w;
    switch (s->act) {
    case B_OWN: return ownMove(a, s, begin, free_, dx, dy, vy);
    case B_BOMBS:                               /* from side to side: drops them from the air, throws them from the ground */
    case B_DASH:                                /* across at full speed, and back again */
        if (begin) { a->act = 0; a->left = dx < 0; }
        if (s->act == B_DASH && a->timer == half) a->left = !a->left;
        if (x <= camX) a->left = 0;
        if (x >= camX + VIEW_W - w) a->left = 1;
        if (s->act == B_DASH) return a->left ? -v * 3 : v * 3;
        if (free_ && PX(a->y) > camY + 28) *vy = -400;
        if (every(a, s)) {
            if (free_) stone(a, midX(a), footY(a) - 12, 0, 256);
            else stone(a, midX(a), PX(a->y), (random() & 511) - 256, -1300);
        }
        return a->left ? -(v + (v >> 1)) : v + (v >> 1);
    case B_RING:                                /* eight ways at once, turned a little each time */
        if (every(a, s)) {
            u8 k;
            u16 t = a->timer & 32 ? 64 : 0;
            for (k = 0; k < 8; k++, t += 128) {
                Actor *b = shoot(a, K_ENEMYSHOT);
                if (!b) break;
                b->x = FX(midX(a) - (SPR(b)->w >> 1)); b->y = FX(midY(a) - (SPR(b)->h >> 1));
                b->vx = ((s32)cosFix16(t) * d->shotSpeed) >> 6;
                b->vy = ((s32)sinFix16(t) * d->shotSpeed) >> 6;
            }
        }
        return 0;
    case B_CHAIN:                               /* swings a chain of pieces round and round */
        orbHits(a, d);
        if (abs(dx) < 40) return 0;
        a->left = dx < 0;
        return dx < 0 ? -(v >> 1) : v >> 1;
    case B_DROP:                                /* out of the picture, then down on the player */
        if (begin) { effect(midX(a), midY(a)); a->hidden = 1; a->near2 = 1; }
        if (!a->hidden) { if (free_ && a->near2) *vy = 1100; return 0; }
        if (a->timer > half) {
            if (!(a->timer & 7)) effect(midX(a), footY(&player) - 4);       /* shows where it will land */
            return abs(dx) > 6 ? (dx < 0 ? -v - 256 : v + 256) : 0;
        }
        {
            s16 y = PX(a->y), top = camY - SPR(a)->h + 16;
            while (y > top && (y < 16 || tileType(midX(a) >> 4, (y - 16) >> 4) != TT_SOLID)) y -= 16;
            a->y = FX(max(y, 0)); a->vy = 600; a->ground = 0; a->hidden = 0;
        }
        return 0;
    case B_QUAKE:                               /* a short hop, the ground shakes, stones fall */
        if (begin) { a->near2 = 1; if (free_) { quake(a, d); a->near2 = 0; } else { a->vy = -800; a->ground = 0; } }
        if (a->near2 != 1 && every(a, s)) { stone(a, camX + 12 + random() % (VIEW_W - 24), camY - 8, 0, 256); if (a->near2 == 1) a->near2 = 2; }
        return 0;
    }
    return 0;
}

static void bossLands(Actor *a, const ObjDef *d, const BossStep *s)
{
    if (a->near2 != 1) return;
    if (s->act == B_SLAM || s->act == B_DROP) { slam(a, d); a->near2 = 0; }
    else if (s->act == B_QUAKE) { quake(a, d); a->near2 = 0; }
}
