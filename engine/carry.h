/* Part of engine.c. Things to carry and throw, and animals to ride, in platform games. */

enum { C_REST, C_HELD = 3, C_THROWN, C_SLIDES };    /* Actor.brain of a thing to carry; 1 and 2 are for things left behind */
#define CARRY_BREAKS 1                              /* ObjDef.trick of a thing to carry */
#define CARRY_SLIDES 2

/* ------------------------------------------------------------ things to carry */
static void putCarried(Actor *a, u8 brain)      /* it leaves the hands and needs a free place */
{
    s16 x = PX(a->x), y = PX(a->y);
    const SpriteDef *s = SPR(a), *p = SPR(&player);
    if (!roomFor(s, x, y)) x = midX(&player) - s->bx - (s->bw >> 1);
    if (!roomFor(s, x, y)) y = PX(player.y) + p->by + p->bh - s->by - s->bh;
    a->x = FX(x); a->y = FX(y);
    a->brain = brain; a->ground = 0; a->act = 0;
    air.carry = 0; air.carryT = 12;
}

static void carryHome(Actor *a)
{
    a->x = FX(a->homeX); a->y = FX(a->homeY);
    a->vx = a->vy = 0; a->brain = C_REST; a->ground = 0;
}

static void dropCarried(void)
{
    Actor *a = &actors[air.carry];
    if (!air.carry) return;
    if (a->on && a->brain == C_HELD) { a->vx = a->vy = 0; putCarried(a, C_THROWN); }
    air.carry = 0;
}

static void carryButton(void)                   /* B picks up, throws, or with down puts down */
{
    Actor *a;
    u8 i;
    if (air.carryT) air.carryT--;
    if (air.carry) {
        a = &actors[air.carry];
        if (!a->on || a->hidden || a->brain != C_HELD) { air.carry = 0; return; }
        if (climbing || air.held) { dropCarried(); return; }
        if (!(joyNew & BUTTON_B)) return;
        joyNew &= ~BUTTON_B;
        if (joy & BUTTON_DOWN) {
            a->x = player.left ? player.x + FX(SPR(&player)->bx - SPR(a)->bx - SPR(a)->bw - 1) : player.x + FX(SPR(&player)->bx + SPR(&player)->bw - SPR(a)->bx + 1);
            a->y = player.y + FX(SPR(&player)->by + SPR(&player)->bh - SPR(a)->by - SPR(a)->bh);
            a->vx = a->vy = 0;
        } else {
            const ObjDef *d = DEF(a);
            u8 up = (joy & BUTTON_UP) != 0;
            a->vx = up ? player.vx >> 1 : (player.left ? -d->speed : d->speed) + (player.vx >> 1);
            a->vy = up ? -1500 : d->jump;
            a->left = player.left;
            player.act = 10;
            play_sound(g_cfg.sndShoot);
        }
        putCarried(a, C_THROWN);
        if (a->vx || a->vy) a->act = 1;             /* thrown: it can hurt */
        return;
    }
    if (!(joyNew & BUTTON_B) || climbing || air.ball || air.mount || air.held || blade.swing) return;
    for (i = 0; i < listN; i++) {
        Rect16 b, p;
        a = &actors[list[i]];
        if (!a->on || a->hidden || a->kind != K_CARRY || a->brain == C_HELD) continue;
        box(a, &b); box(&player, &p);
        p.l -= 7; p.r += 7; p.b += 3;
        if (!hit(&b, &p)) continue;
        air.carry = a - actors;
        a->brain = C_HELD; a->vx = a->vy = 0; a->act = 0;
        joyNew &= ~BUTTON_B;
        play_sound(DEF(a)->sound != NONE8 ? DEF(a)->sound : g_cfg.sndSelect);
        fire(T_TOUCH, a->obj);
        return;
    }
}

static void shatter(Actor *a, const ObjDef *d)
{
    const SpriteDef *s = SPR(a);
    effect(midX(a), PX(a->y) + (s->h >> 1));
    add_score(d->points);
    if (d->drop != NONE8) {
        const SpriteDef *q = &g_sprites[g_objs[d->drop].sprite];
        Actor *c = spawn(d->drop, midX(a) - (q->w >> 1), PX(a->y) + s->by + s->bh - q->by - q->bh);
        if (c && !FOE(c)) { c->brain = 2; c->vy = -900; c->timer = 20; }
    }
    play_sound(g_cfg.sndHit);
    fire(T_DEFEAT, a->obj);
    remove_actor(a);
}

static u8 carryHits(Actor *a, const ObjDef *d)  /* 1 = it hit somebody */
{
    Rect16 b, e;
    u8 i;
    box(a, &b);
    for (i = 0; i < listN; i++) {
        Actor *o = &actors[list[i]];
        if (!o->on || o->hidden || o->dying || o->inv || !FOE(o)) continue;
        box(o, &e);
        if (!hit(&b, &e)) continue;
        damage(o, max(d->damage, 1));
        return 1;
    }
    return 0;
}

static void carryStep(Actor *a, const ObjDef *d)
{
    u8 me = a - actors, wall;
    if (a->brain == C_HELD) {                   /* over the head */
        Actor *who = air.carry == me ? &player : partner && other.air.carry == me ? &actors[partner] : NULL;
        if (!who) { a->brain = C_THROWN; a->vx = a->vy = 0; return; }
        a->x = FX(midX(who) - SPR(a)->bx - (SPR(a)->bw >> 1));
        a->y = who->y + FX(SPR(who)->by - (SPR(who)->by >> 2) - SPR(a)->by - SPR(a)->bh);
        a->left = who->left;
        return;
    }
    a->vy = min(a->vy + grav, g_cfg.maxFall);
    if (a->act && carryHits(a, d)) {
        if (d->trick & CARRY_BREAKS) { shatter(a, d); return; }
        if (!(d->trick & CARRY_SLIDES)) { a->vx = -(a->vx >> 1); a->vy = -500; a->act = 0; }
    }
    if (a->vx) {
        bumped = NULL;
        wall = moveX(a, a->vx);
        if (wall) {
            if (a->act && bumped && bumped->kind == K_BREAK && !DEF(bumped)->trick) damage(bumped, max(d->damage, 1));
            if (a->act && (d->trick & CARRY_BREAKS)) { shatter(a, d); return; }
            if (d->trick & CARRY_SLIDES) { a->vx = -a->vx; a->left = a->vx < 0; } else a->vx = -(a->vx / 3);
        }
    }
    a->ground = 0;
    if (moveY(a, a->vy)) {
        if (a->vy > 0) {
            a->ground = 1;
            if (a->act && (d->trick & CARRY_BREAKS)) { shatter(a, d); return; }
            if ((d->trick & CARRY_SLIDES) && a->act && a->vx) { a->vy = 0; a->brain = C_SLIDES; }
            else {
                a->vy = a->vy > 500 ? -(a->vy / 3) : 0;
                a->vx = a->vx - a->vx / 4;
                if (abs(a->vx) < 64) { a->vx = 0; a->act = 0; if (!a->vy) a->brain = C_REST; }
            }
        } else a->vy = 0;
    }
    if (PX(a->y) > (s16)(lv->h << 4)) carryHome(a);     /* never lost for good */
    setAnim(a, a->brain == C_REST ? AN_STAND : AN_WALK);
}

/* does something that was put down hold this button? */
static u8 heldDown(const Actor *a)
{
    Rect16 b, e;
    u8 i;
    box(a, &e); e.t -= 2;
    for (i = 0; i < listN; i++) {
        const Actor *c = &actors[list[i]];
        if (!c->on || c->hidden || c->kind != K_CARRY || c->brain == C_HELD) continue;
        box(c, &b);
        if (hit(&b, &e)) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ the animal */
static void getOff(u8 lost)                     /* 1 = it was frightened and runs away */
{
    Actor *a = &actors[air.mount];
    if (!air.mount) return;
    a->x = player.x; a->y = player.y; a->left = player.left;
    a->hidden = 0; a->vx = a->vy = 0; a->ground = 0;
    a->brain = lost ? 3 : 0; a->timer = 240;
    if (lost) { a->left = !player.left; a->vx = a->left ? -DEF(a)->speed : DEF(a)->speed; }
    air.mount = 0; air.mountT = lost ? 50 : 30;
    if (!changeShape(standing())) player.sprite = standing();
    player.y -= FX(DEF(a)->range);              /* from the saddle */
    if (!roomFor(SPR(&player), PX(player.x), PX(player.y))) player.y += FX(DEF(a)->range);
}

static void mountTouch(Actor *a, const Rect16 *pb, const Rect16 *ab)
{
    if (air.mount || air.mountT || air.ball || air.blimp || air.held || climbing || player.ground || player.vy <= 0 || pb->b > ab->b - 4) return;
    if (a->brain && a->timer > 200) return;
    dropCarried();
    air.mount = a - actors;
    air.spinJ = air.hook = 0;
    a->hidden = 1; a->brain = 0;
    player.x = a->x; player.y = a->y; player.left = a->left;
    player.sprite = a->sprite; player.anim = player.frame = player.tick = 0;
    player.vy = 0; player.act = 0;
    play_sound(DEF(a)->sound != NONE8 ? DEF(a)->sound : g_cfg.sndSelect);
    fire(T_TOUCH, a->obj);
}

static void mountStep(Actor *a)                 /* nobody is on it */
{
    if (a->brain == 3) {
        if (moveX(a, a->vx)) { a->vx = -a->vx; a->left = a->vx < 0; }
        if (!--a->timer) { a->brain = 0; a->vx = 0; }
    }
    a->vy = min(a->vy + grav, g_cfg.maxFall);
    if (moveY(a, a->vy)) a->vy = 0;
    if (PX(a->y) > (s16)(lv->h << 4)) { a->x = FX(a->homeX); a->y = FX(a->homeY); a->vx = a->vy = 0; a->brain = 0; }
    setAnim(a, a->brain ? AN_WALK : AN_STAND);
}

/* the rider, drawn after the animal and so behind it */
static u16 drawRider(u16 n, const Actor *p, const Air *r, s16 x, s16 y)
{
    static Actor who[2];
    Actor *w = &who[p != &player];
    const ObjDef *m = DEF(&actors[r->mount]);
    const SpriteDef *s, *a = SPR(p);
    if (n > 76) return n;
    w->sprite = DEF(p)->sprite;
    s = SPR(w);
    x += a->bx + (a->bw >> 1) - s->bx - (s->bw >> 1);
    y += a->by + a->bh - (s16)m->range - s->by - s->bh + (p->anim == AN_WALK && (p->frame & 1));
    return putSprite(n, w, s, x, y + HUD_H, s->start[AN_STAND], p->left, 0);
}

