/* Part of engine.c. More for platform games: a pocket for something saved, switches with a clock, blocks that a switch
   turns on and off, a spin jump and secret ways out. Things to carry and animals to ride are in carry.h.
   Everything is off until a game uses it. */

static u16 timedT; static u8 timedBy;               /* a switch with a clock is on: frames left, which one */

/* ------------------------------------------------------------ the pocket */
#define POCKET (DEF(&player)->trick & 16)

static u8 pocketTake(const Actor *a)            /* 1 = there is no use for it now, so it is saved */
{
    if (!POCKET) return 0;
    if (a->kind == K_HEART ? game.hp < game.maxHp : !(air.shield || air.star || air.shoes || air.own)) return 0;
    pocket = a->obj + 1;
    return 1;
}

static void pocketDrop(void)                    /* it falls from the top of the screen */
{
    u8 o = pocket - 1;
    Actor *c;
    if (!pocket || !POCKET || player.dying) return;
    c = spawn(o, midX(&player) - (g_sprites[g_objs[o].sprite].w >> 1), camY + 20);
    if (!c) return;
    c->brain = 2; c->timer = 12;
    pocket = 0;
    play_sound(g_cfg.sndSelect);
}

static u16 drawPocket(u16 n)
{
    static Actor thing;
    const SpriteDef *s;
    if (!pocket || !POCKET || pocket > g_objCount) return n;
    thing.sprite = g_objs[pocket - 1].sprite;
    s = SPR(&thing);
    return putSprite(n, &thing, s, (VIEW_W - s->w) >> 1, HUD_H + 3, s->start[AN_STAND], 0, 0);
}

/* ------------------------------------------------------------ switches */
static void swapShow(Actor *a)                  /* a switch block turns solid when nobody is inside it */
{
    u8 want = flipped ^ (DEF(a)->trick & 1) ^ 1;
    if (want && !a->act) {
        Rect16 b, p;
        box(a, &b); box(&player, &p);
        if (hit(&b, &p)) return;
        if (partner) { box(&actors[partner], &p); if (hit(&b, &p)) return; }
    }
    a->act = want;
    setAnim(a, want ? AN_STAND : AN_DOWN);
}

static void flipBlocks(void)
{
    u8 i;
    flipped ^= 1;
    for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_SWAP) swapShow(&actors[i]);
    play_sound(g_cfg.sndDoor);
}

static void timedOver(void)                     /* everything is as it was; what was taken stays gone */
{
    u8 i, o = DEF(&actors[timedBy])->drop, s = DEF(&actors[timedBy])->shot;
    if (!timedT) return;
    timedT = 0;
    if (actors[timedBy].on) actors[timedBy].act = 0;
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *a = &actors[i], *b;
        if (!a->on || a->obj != o || a->brain != 9) continue;
        a->brain = 0;
        if (a->ride == NONE8) { a->hidden ^= 1; continue; }
        b = &actors[a->ride];
        a->ride = NONE8;
        a->hidden = 0;
        if (b->on && b->obj == s && b->homeX == a->homeX) remove_actor(b); else remove_actor(a);
    }
    play_sound(g_cfg.sndDoor);
}

static void timedStart(Actor *a, const ObjDef *d)   /* all of one thing turn into another for a while */
{
    u8 i, k;
    timedOver();
    timedT = max(d->rate, 1) * 60; timedBy = a - actors;
    if (d->drop == NONE8) return;
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *o = &actors[i];
        if (!o->on || o->obj != d->drop || o == a || o->dying || o->brain) continue;
        if (d->shot == NONE8) { o->hidden ^= 1; o->brain = 9; continue; }
        if (o->hidden) continue;
        k = place(d->shot, PX(o->x), PX(o->y) + SPR(o)->h - g_sprites[g_objs[d->shot].sprite].h);
        if (k == NONE8) break;
        o->hidden = 1; o->brain = 9; o->ride = k;
    }
    play_sound(g_cfg.sndDoor);
}

/* ------------------------------------------------------------ called from engine.c */
static void trickStep(Actor *a, const ObjDef *d)
{
    if (a->kind == K_CARRY) carryStep(a, d);
    else if (a->kind == K_MOUNT) mountStep(a);
    else swapShow(a);
}

static void trickTouch(Actor *a, const ObjDef *d, const Rect16 *pb, const Rect16 *ab)
{
    if (a->kind == K_MOUNT) mountTouch(a, pb, ab);
    else if (a->kind == K_CARRY && a->brain == C_SLIDES && player.vy > 0 && !player.ground && pb->b < ab->t + 10) {
        a->vx = 0; a->act = 0; a->brain = C_REST;       /* stopped by a foot */
        player.vy = g_cfg.bounce; player.wave = 1;
        play_sound(g_cfg.sndHit);
    }
}

static const ObjDef *trickPlayer(const ObjDef *d)   /* before the player moves: whose legs are used? */
{
    if (air.mountT) air.mountT--;
    if (air.spinJ && (player.ground || climbing || air.held)) air.spinJ = 0;
    if (pocket && (joyNew & (BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_MODE))) pocketDrop();
    if (air.mount) {
        if (air.held || !actors[air.mount].on) getOff(0);
        else if ((joy & BUTTON_DOWN) && (joyNew & (BUTTON_A | BUTTON_C))) {
            joyNew &= ~(BUTTON_A | BUTTON_C);
            getOff(0);
            player.vy = d->jump; player.ground = 0; player.wave = 0; coyote = 0;
            play_sound(g_cfg.sndJump);
        } else return DEF(&actors[air.mount]);
    }
    carryButton();
    return d;
}

static void trickFrame(void)
{
    if (!timedT) return;
    if (timedT == 1) { timedOver(); return; }
    timedT--;
    if (timedT < 180 ? !(timedT & 15) : modu(timedT, 60) == 0) play_sound(g_cfg.sndSelect);
}

static u8 spinOver(const Rect16 *pb, const Rect16 *ab)      /* a spin jump lands safely on anything */
{
    if (!air.spinJ || player.vy <= 0 || player.ground || pb->b >= ab->t + 10) return 0;
    player.vy = g_cfg.bounce; player.wave = 1;
    play_sound(g_cfg.sndHit);
    return 1;
}

static void tricksOff(void)                     /* the player is gone */
{
    getOff(0);
    dropCarried();
    air.spinJ = 0;
}
