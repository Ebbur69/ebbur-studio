/* machines in a level: fans, cannons, tubes, buttons, crushers, traps, seesaws, flippers, air bubbles, bars, gates,
   powers (shield, star, shoes, super form), and the tricks of platforms and enemies. Included by engine.c. */

enum { G_LINE, G_SWING, G_CIRCLE, G_SINK, G_BELT, G_STEPON, G_BRIDGE, G_BLINK };           /* ObjDef.trick of a platform */
#define ZAPPING(a) (lv->mode == MODE_PLATFORM && DEF(a)->trick == E_ZAP && (a)->brain > DEF(a)->rate + 20)
enum { W_SHIELD, W_STAR, W_SHOES, W_RANDOM, W_OWN };                           /* ... of a power */
#define AIR_WARN (AIR_END - 300)
#define AIR_END  g_cfg.air                       /* 20 seconds, if the maker has not changed it */
#define JUMPS (BUTTON_A | BUTTON_B | BUTTON_C)

static s16 bodyX(void) { const SpriteDef *s = SPR(&player); return PX(player.x) + s->bx + (s->bw >> 1); }
static s16 bodyY(void) { const SpriteDef *s = SPR(&player); return PX(player.y) + s->by + (s->bh >> 1); }

static void bodyTo(s16 x, s16 y)
{
    const SpriteDef *s = SPR(&player);
    player.x = FX(x - s->bx - (s->bw >> 1));
    player.y = FX(y - s->by - (s->bh >> 1));
}

static s16 midY(const Actor *a) { return PX(a->y) + (SPR(a)->h >> 1); }

/* the player flies off; the body stays a ball in a fast game */
static void launch(Actor *a, s16 vx, s16 vy)
{
    air.held = 0;
    player.vx = vx; player.vy = vy;
    player.wave = 1; player.ground = 0; player.stun = 1; coyote = 0; player.ride = NONE8;
    seenVx = ~vx; airJumps = 1;
    a->act = 30;
    play_sound(DEF(a)->sound);
}

static void hold(Actor *a)
{
    if (air.mount) getOff(0);
    air.held = idx(a);
    player.vx = player.vy = 0; player.ground = 0; player.ride = NONE8; player.stun = 0;
    gsp = seenVx = seenVy = 0; rolling = spin = 0; ang = 0; climbing = 0; coyote = 0; air.hook = 0;
    fire(T_TOUCH, a->obj);
}

/* ------------------------------------------------------------ tubes */
static u8 tubeNext(Actor *a)                    /* the closest opening that has not been passed */
{
    u8 i, best = 0;
    s16 near_ = 400, x = midX(a), y = midY(a);
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *o = &actors[i];
        s16 dx, dy;
        if (!o->on || o->hidden || o->obj != a->obj || o == a || (air.seen[i >> 3] & (1 << (i & 7)))) continue;
        dx = abs(midX(o) - x); dy = abs(midY(o) - y);
        if (dx > 224 || dy > 224 || dx + dy >= near_) continue;
        near_ = dx + dy; best = i;
    }
    return best;
}

static u8 tubeLeg(Actor *a)
{
    u8 to = tubeNext(a);
    s16 dx, dy, n;
    if (!to) return 0;
    air.seen[to >> 3] |= 1 << (to & 7);
    dx = midX(&actors[to]) - midX(a); dy = midY(&actors[to]) - midY(a);
    n = max(divs((s32)max(abs(dx), abs(dy)) << 8, max(DEF(a)->speed, 256)), 2);
    air.tx = divs((s32)dx << 8, n); air.ty = divs((s32)dy << 8, n);
    air.heldT = n; air.held = to;
    return 1;
}

/* ------------------------------------------------------------ powers */
static void ownTake(const ObjDef *d);
static void usePower(const ObjDef *d)
{
    u8 w = d->trick;
    if (w == W_OWN) { ownTake(d); return; }
    if (w == W_RANDOM) w = random() % 3;
    if (w == W_SHIELD) air.shield = 1;
    else if (w == W_STAR) air.star = d->rate * 60;
    else air.shoes = d->rate * 60;
}

static void powerFrame(const ObjDef *d)
{
    if (air.star) air.star--;
    if (air.shoes) air.shoes--;
    if (player.ground && !BALL) air.chain = 0;
    if (air.superOn) {
        if (!--air.drain) {
            air.drain = 60; hudDirty = 1;
            if (game.coins) game.coins--;
            if (!game.coins) air.superOn = 0;
        }
    } else if ((d->flags & F_SUPER) && game.coins >= g_cfg.superCoins && !player.ground && !coyote && !air.held && (joyNew & BUTTON_UP)) {
        air.superOn = 1; air.drain = 60;
        effect(bodyX(), bodyY());
        play_sound(g_cfg.sndGoal);
    }
    if (g_cfg.flags & CF_DROWN) {
        if (rawType(bodyX() >> 4, bodyY() >> 4) != TT_SLOW) air.breath = 0;
        else if (++air.breath >= AIR_END) { air.breath = 0; killPlayer(); }
        else if (air.breath >= AIR_WARN && !swapped) {
            u16 t = air.breath - AIR_WARN;
            if (modu(t, 60) == 0) play_sound(g_cfg.sndSelect);
        }
    }
}

/* ------------------------------------------------------------ what the player hangs in; 1 = nothing else moves the player */
static u8 gadgetHold(const ObjDef *d)
{
    Actor *a;
    const ObjDef *g;
    s16 w;
    powerFrame(d);
    if (player.dying) return 1;
    if (!air.held) return 0;
    a = &actors[air.held]; g = DEF(a);
    if (!a->on || a->hidden) { air.held = 0; seenVx = ~player.vx; return 0; }
    if (player.inv < 2) player.inv = 2;
    player.vx = player.vy = 0; player.ground = 0; player.ride = NONE8;
    setAnim(&player, a->kind == K_SPRING ? AN_STAND : a->kind == K_BAR && (SPR(&player)->len[AN_UP] || SPR(&player)->len[AN_HANG]) ? (joy & (BUTTON_LEFT | BUTTON_RIGHT) ? AN_CLIMB : AN_HANG) : AN_JUMP);
    animate(&player);
    switch (a->kind) {
    case K_CANNON:
        bodyTo(midX(a), midY(a));
        if (g->rate ? !--air.heldT : (joyNew & JUMPS)) launch(a, g->speed, g->jump);
        break;
    case K_TUBE:
        player.x += air.tx; player.y += air.ty;
        if (!--air.heldT) {
            bodyTo(midX(a), midY(a));
            if (!tubeLeg(a)) {
                launch(a, air.tx, abs(air.ty) > abs(air.tx) && air.ty < 0 ? air.ty : air.ty >> 1);
                memset(air.seen, 0, sizeof(air.seen));
            }
        }
        break;
    case K_BAR:
        w = (SPR(a)->w >> 1) - 4;
        if ((joy & BUTTON_LEFT) && air.tx > -w) { air.tx--; player.left = 1; }
        if ((joy & BUTTON_RIGHT) && air.tx < w) { air.tx++; player.left = 0; }
        bodyTo(midX(a) + air.tx, PX(a->y) + SPR(a)->by + SPR(a)->bh + (SPR(&player)->bh >> 1) - 4);
        if (joyNew & JUMPS) {
            launch(a, (joy & BUTTON_LEFT) ? -d->speed : (joy & BUTTON_RIGHT) ? d->speed : 0, (joy & BUTTON_DOWN) ? 256 : d->jump);
            play_sound(g_cfg.sndJump);
        }
        break;
    case K_FLIPPER:                             /* slides towards the tip; the closer to it, the harder the hit */
        w = SPR(a)->w >> 1;
        if (!(game.frames & 1)) air.tx++;
        bodyTo(midX(a) + (g->speed < 0 ? -air.tx : air.tx), PX(a->y) + SPR(a)->by - (SPR(&player)->bh >> 1) + 2);
        if (joyNew & JUMPS) {
            s16 at = clamp(air.tx + w, 0, w << 1), part = 160 + divs(at * 96, max(w << 1, 1));
            launch(a, (s32)g->speed * part >> 8, (s32)g->jump * part >> 8);
        } else if (air.tx > w) { launch(a, g->speed < 0 ? -200 : 200, 100); }
        break;
    case K_SPRING:
        if (g->trick == 2) {                    /* a springboard bends by itself, and throws further with the jump button held */
            s16 far = midX(&player) - PX(a->x), f = joy & JUMPS ? 256 : 176;
            if (a->left) far = SPR(a)->w - far;
            far = far < 24 ? 0 : far > 68 ? 44 : far - 24;
            bodyTo(midX(&player), PX(a->y) + SPR(a)->by - (SPR(&player)->bh >> 1) + 1 + (((far * far / 100) * (s16)(air.heldT >> 4)) >> 4));
            if (air.heldT < 240) air.heldT += 16;
            else launch(a, g->speed ? g->speed : boardVx, mulsw(g->jump, f) >> 8);
            break;
        }
                                                /* sinks while a jump button is held, throws when it is let go */
        bodyTo(midX(a), PX(a->y) + SPR(a)->by - (SPR(&player)->bh >> 1) + 2 + ((air.heldT * 5) >> 7));
        if (joy & JUMPS) { if (air.heldT < 252) air.heldT += 4; }
        else if (air.heldT) {
            s16 f = 96 + ((air.heldT * 5) >> 3);
            launch(a, mulsw(g->speed, f) >> 8, mulsw(g->jump, f) >> 8);
        } else if (joy & (BUTTON_LEFT | BUTTON_RIGHT)) {
            player.left = (joy & BUTTON_LEFT) != 0;
            launch(a, player.left ? -400 : 400, -300);
        }
        break;
    default: air.held = 0;
    }
    return 1;
}

/* ------------------------------------------------------------ touching */
#define TIMED(d) ((d)->trick & 4)               /* a button: everything changes back after a while */
#define FLIPS(d) ((d)->trick & 8)               /* it turns the switch blocks on and off */
static u8 heldDown(const Actor *a);             /* carry.h */
static void timedStart(Actor *a, const ObjDef *d), flipBlocks(void);     /* tricks.h */
static void openAll(u8 obj, Actor *from)        /* what is there goes away, what is hidden comes */
{
    u8 i;
    if (obj == NONE8) return;
    for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].obj == obj && &actors[i] != from) actors[i].hidden ^= 1;
    play_sound(g_cfg.sndDoor);
}

static void press(Actor *a, const ObjDef *d)
{
    if (!a->act) { play_sound(d->sound); fire(T_TOUCH, a->obj); if (TIMED(d)) timedStart(a, d); else if (FLIPS(d)) flipBlocks(); else openAll(d->drop, a); }
    a->act = d->trick & 3 ? 6 : 255;               /* 1 while it is held down, 2 every time it is stepped on */
}

static void gadgetTouch(Actor *a, const ObjDef *d, const Rect16 *pb, const Rect16 *ab)
{
    if (lv->mode != MODE_PLATFORM && a->kind != K_BUTTON && a->kind != K_TRAP) return;
    switch (a->kind) {
    case K_ROLLER: {                            /* curls the player up one way, lets go the other way */
        s16 go = player.ground ? gsp : player.vx;
        if (!(DEF(&player)->flags & F_MOMENTUM) || !go) return;
        if ((go > 0) != (d->speed > 0)) { air.roll = 0; return; }
        if (!air.roll) { air.roll = 1; play_sound(d->sound); fire(T_TOUCH, a->obj); }
        if (player.ground) { rolling = 1; if (abs(gsp) < 1024) gsp = go > 0 ? 1024 : -1024; }
        return;
    }
    case K_CANNON:
        if (air.held || a->act) return;
        hold(a); air.heldT = d->rate; play_sound(g_cfg.sndDoor);
        return;
    case K_TUBE:
        if (air.held || a->act) return;
        memset(air.seen, 0, sizeof(air.seen));
        air.seen[idx(a) >> 3] |= 1 << (idx(a) & 7);
        if (!tubeNext(a)) return;
        {
            u8 to;
            hold(a);
            if (!a->on || !tubeLeg(a)) { air.held = 0; return; }
            to = air.held; bodyTo(midX(a), midY(a)); air.held = to;
            play_sound(d->sound);
        }
        return;
    case K_BAR:
        if (air.held || a->act || player.ground || player.vy < 0 || air.arm.st) return;
        hold(a); air.tx = clamp(bodyX() - midX(a), 4 - (SPR(a)->w >> 1), (SPR(a)->w >> 1) - 4); play_sound(d->sound);
        return;
    case K_FLIPPER:
        if (air.held || a->act || player.vy < 0 || pb->b > ab->b + 4) return;
        hold(a);
        air.tx = bodyX() - midX(a);
        if (d->speed < 0) air.tx = -air.tx;
        return;
    case K_SEESAW:
        if (a->act || player.vy <= 0 || player.ground) return;
        {
            s16 v = -(player.vy + (player.vy >> 2));
            a->left ^= 1;
            fire(T_TOUCH, a->obj);
            launch(a, player.vx, max(min(v, d->jump), -2600));
            a->act = 10;
        }
        return;
    case K_BUBBLES:
        if (!air.breath || a->act) return;
        air.breath = 0; a->act = 60; play_sound(d->sound); fire(T_TOUCH, a->obj);
        return;
    case K_TRAP: hurt_player(max(d->damage, 1)); return;
    case K_BUTTON: press(a, d); return;
    }
}

/* ------------------------------------------------------------ one frame of a machine */
static void blow(Actor *a, const ObjDef *d)
{
    Rect16 b, p;
    s16 far_, v;
    if (player.dying || air.held || climbing) return;
    box(a, &b); box(&player, &p);
    if (d->flags & F_VERTICAL) {
        if (p.r < b.l || p.l > b.r) return;
        far_ = b.t - p.b;
        if (far_ < b.t - b.b - 2 || far_ > (s16)d->range) return;
        v = -abs(d->speed) + (s16)divs((s32)abs(d->speed) * max(far_, 0), max(d->range, 1));
        if (player.vy > v) {
            player.vy = max(player.vy - 112, v);
            if (player.vy < 0 || !player.ground) { player.stun = BALL ? 1 : 0; player.ground = 0; player.ride = NONE8; player.wave = 1; coyote = 0; }
        }
    } else {
        if (p.b < b.t || p.t > b.b) return;
        far_ = d->speed > 0 ? p.l - b.r : b.l - p.r;
        if (far_ < b.l - b.r - 2 || far_ > (s16)d->range) return;
        v = d->speed - (s16)divs((s32)d->speed * max(far_, 0), max(d->range, 1));
        moveX(&player, v);
    }
}

static void squeeze(Actor *a, s16 vx, s16 vy)   /* a crusher moved into the player */
{
    Rect16 c, p;
    if (player.dying || air.held) return;
    box(a, &c); box(&player, &p);
    if (!hit(&c, &p)) return;
    if (vy < 0) { player.y += FX(c.t - p.b - 1); if (player.vy > 0) player.vy = 0; }
    else if (vy > 0) {
        if (player.ground) { killPlayer(); return; }
        player.y += FX(c.b - p.t + 1); player.vy = max(player.vy, vy);
    } else {
        s16 d = vx > 0 ? c.r - p.l + 1 : c.l - p.r - 1;
        a->hidden = 1;                          /* it must not stop the player it pushes */
        if (moveX(&player, d << 8)) killPlayer();
        a->hidden = 0;
    }
}

static void crusher(Actor *a, const ObjDef *d)
{
    s16 vx = 0, vy = 0;
    switch (a->brain) {
    case 0: case 2:
        if (--a->timer <= 0) { a->brain++; if (a->brain == 1) play_sound(d->sound); }
        return;
    case 1: vx = d->speed; vy = d->jump; break;
    default: vx = -(d->speed >> 2); vy = -(d->jump >> 2);
    }
    a->x += vx; a->y += vy;
    if (a->brain == 1) {
        if (abs(PX(a->x) - a->homeX) + abs(PX(a->y) - a->homeY) >= (s16)d->range) { a->brain = 2; a->timer = d->rate; }
    } else {
        s16 off = d->speed ? PX(a->x) - a->homeX : PX(a->y) - a->homeY;
        if ((d->speed ? d->speed : d->jump) < 0) off = -off;
        if (off <= 0) { a->x = FX(a->homeX); a->y = FX(a->homeY); a->brain = 0; a->timer = d->rate; }
    }
    squeeze(a, vx, vy);
    if (partner) {
        Rect16 c, p;
        box(a, &c); box(&actors[partner], &p);
        if (hit(&c, &p)) { swapPlayers(); squeeze(a, vx, vy); swapPlayers(); }
    }
}

static void trap(Actor *a, const ObjDef *d)
{
    s16 dx = midX(&player) - midX(a), dy = midY(&player) - midY(a);
    switch (a->brain) {
    case 0:
        if (d->trick ? abs(dy) < 40 && abs(dx) < (s16)d->range : dy > 0 && dy < 200 && abs(dx) < (s16)d->range) {
            a->brain = 1; a->timer = 0; play_sound(d->sound);
            a->vx = d->trick ? (dx < 0 ? -d->speed : d->speed) : 0; a->vy = 0;
        }
        break;
    case 1:
        if (d->trick) {                         /* slides out as far as it is wide */
            a->x += a->vx;
            if (abs(PX(a->x) - a->homeX) >= SPR(a)->w) { a->brain = 2; a->timer = 60; }
        } else {
            a->vy = min(a->vy + 56, 1400);
            if (moveY(a, a->vy) || ++a->timer > 150) { a->brain = 2; a->timer = 60; }
        }
        break;
    case 2: if (--a->timer <= 0) a->brain = 3; break;
    default:
        a->x += clamp(FX(a->homeX) - a->x, -256, 256);
        a->y += clamp(FX(a->homeY) - a->y, -256, 256);
        if (a->x == FX(a->homeX) && a->y == FX(a->homeY)) a->brain = 0;
    }
}

static void gadgetStep(Actor *a, const ObjDef *d)
{
    u8 i;
    switch (a->kind) {
    case K_FAN:
        if (d->rate && modu(game.frames, d->rate * 2) >= d->rate) { setAnim(a, AN_STAND); return; }
        setAnim(a, SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
        if (lv->mode != MODE_PLATFORM) return;
        blow(a, d);
        if (partner) { swapPlayers(); blow(a, d); swapPlayers(); }
        return;
    case K_CRUSHER: crusher(a, d); return;
    case K_TRAP: trap(a, d); return;
    case K_GATE: case K_ROLLER: return;
    case K_BUTTON:
        for (i = 0; i < doorCount; i++) {       /* a crate can hold it down */
            Actor *c = &actors[doors[i]];
            Rect16 b, e;
            if (!c->on || c->hidden || c->kind != K_BLOCK) continue;
            box(c, &b); box(a, &e); e.t -= 2;
            if (hit(&b, &e)) press(a, d);
        }
        if (heldDown(a)) press(a, d);
        if (a->act && a->act < 255 && !--a->act && (d->trick & 3) == 1) { if (FLIPS(d)) flipBlocks(); else openAll(d->drop, a); }
        break;
    case K_BAR:
        if (d->range) {
            u8 me = idx(a), on = air.held == me || (partner && other.air.held == me);
            s16 *v = d->flags & F_VERTICAL ? &a->vy : &a->vx;
            s16 off = d->flags & F_VERTICAL ? PX(a->y) - a->homeY : PX(a->x) - a->homeX, want = 0;
            if (d->speed < 0) off = -off;
            if (on && off < (s16)d->range) want = d->speed;
            else if (!on && off > 0 && !a->act) want = -(d->speed >> 1);
            *v = towards(*v, want, 48);
            if (!on && off <= 0) { *v = 0; a->x = FX(a->homeX); a->y = FX(a->homeY); }
            a->x += a->vx; a->y += a->vy;
        }
        if (a->act) a->act--;
        return;
    default:
        if (a->act) a->act--;
    }
    setAnim(a, a->act && SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
}

/* a gate lets the player through in one direction only */
static u8 gateOpen(const Actor *o)
{
    Rect16 g, p;
    box(o, &g); box(&player, &p);
    return DEF(o)->speed < 0 ? p.r > g.l : p.l < g.r;
}

/* ------------------------------------------------------------ platforms that do not go in a line */
static u8 ridden(const Actor *a);
/* A rope bridge: planks of the same kind side by side. They hang deepest under the rider. */
static s16 bridgeSag(Actor *a, s16 deep)
{
    u8 n = idx(a) + 1, i, more;
    s16 w = SPR(a)->bw, x = a->homeX, t;
    if (ridden(a)) {
        if (air.br != n) {
            s16 l = x, r = x;
            do {
                more = 0;
                for (i = 0; i < platCount; i++) {
                    const Actor *p = &actors[plats[i]];
                    if (p->obj != a->obj || p->homeY != a->homeY) continue;
                    if (p->homeX < l && p->homeX >= l - w - 8) { l = p->homeX; more = 1; }
                    if (p->homeX > r && p->homeX <= r + w + 8) { r = p->homeX; more = 1; }
                }
            } while (more);
            air.br = n; air.brL = l - w; air.brR = r + w; air.brX = x; air.brY = a->homeY;
            t = (air.brR - air.brL) >> 1;
            air.brD = divs(mulsw(deep, min(x - air.brL, air.brR - x)), t);
        }
        return air.brD;
    }
    if (air.br == n) air.br = 0;
    if (!air.br || a->homeY != air.brY || x <= air.brL || x >= air.brR || a->obj != actors[air.br - 1].obj) return 0;
    return x < air.brX ? divs(mulsw(air.brD, x - air.brL), air.brX - air.brL) : divs(mulsw(air.brD, air.brR - x), air.brR - air.brX);
}
static u8 ridden(const Actor *a)
{
    u8 n = idx(a);
    return (player.ground && player.ride == n) || (partner && actors[partner].ground && actors[partner].ride == n);
}

static void platformTrick(Actor *a, const ObjDef *d)
{
    s32 x = a->x, y = a->y;
    s16 r = d->range, off;
    u16 at;
    switch (d->trick) {
    case G_BELT: a->vx = d->speed; a->vy = 0; return;               /* it stays, but what is on it moves */
    case G_SWING:
    case G_CIRCLE:
        a->timer += d->jump;
        if (!awake[idx(a)] && ((u16)(a->homeX - camX + r + 200) > VIEW_W + 400 + (r << 1) || (u16)(a->homeY - camY + (r << 1) + 200) > VIEW_H + 400 + (r << 2))) return;   /* no part of its way can be seen */
        at = (u16)a->timer >> 6;
        if (d->trick == G_SWING) {
            at = (u16)((sinFix16(at) * 170) >> 6) & 1023;
            x = FX(a->homeX) + ((s32)sinFix16(at) * r << 2);
            y = FX(a->homeY - r) + ((s32)cosFix16(at) * r << 2);
        } else {
            x = FX(a->homeX) + ((s32)cosFix16(at) * r << 2);
            y = FX(a->homeY) + ((s32)sinFix16(at) * r << 2);
        }
        break;
    case G_SINK:
        off = PX(a->y) - a->homeY;
        if (ridden(a)) { if (off < r) y += abs(d->speed); }
        else if (off > 0) y -= abs(d->speed);
        break;
    case G_BRIDGE:
        off = PX(a->y) - a->homeY;
        r = bridgeSag(a, r);
        if (off < r) y += FX(1);
        else if (off > r) y -= FX(1);
        break;
    case G_BLINK:                               /* neighbours take turns */
        if (d->rate) {                          /* one clock for all of them, so a row stays in step */
            u16 t = modu(game.frames, d->rate << 1);
            a->brain = 1;                       /* keeps running while it is hidden */
            a->hidden = ((divs(a->homeX, max(SPR(a)->bw, 1)) + (a->homeY >> 5)) & 1) ^ (t >= d->rate);
            if (t >= d->rate) t -= d->rate;
            t = d->rate - t;
            a->inv = !a->hidden && t < 28 ? t : 0;
        }
        return;
    case G_STEPON:                              /* act: 0 waits, 1 travels, 2 is there; it comes back when nobody has used it for a while */
        if (!a->act && ridden(a)) a->act = 1;
        if (a->act == 1) {
            if (d->flags & F_VERTICAL) y += d->speed; else x += d->speed;
            if (abs(PX(x) - a->homeX) >= r || abs(PX(y) - a->homeY) >= r) { a->act = 2; a->timer = 0; }
        } else if (a->act == 2) {
            if (ridden(a)) a->timer = 0;
            else if (++a->timer >= 180) { a->x = FX(a->homeX); a->y = FX(a->homeY); a->vx = a->vy = 0; a->act = 0; return; }
        }
        break;
    }
    a->vx = x - a->x; a->vy = y - a->y;
    a->x = x; a->y = y;
}

/* ------------------------------------------------------------ enemies with a trick; 1 = it did everything */
static void footing(Actor *a)                    /* falls, or stands on the floor */
{
    a->vy = min(a->vy + grav, g_cfg.maxFall);
    a->ground = 0;
    if (moveY(a, a->vy)) { if (a->vy > 0) a->ground = 1; a->vy = 0; }
}

static u8 atEdge(const Actor *a)                 /* no floor in front of the feet */
{
    Rect16 b;
    s16 x;
    u8 t;
    if (!a->ground) return 0;
    box(a, &b);
    x = (a->vx > 0 ? b.r : b.l) >> 4;
    t = tileType(x, (b.b + 1) >> 4);
    return t != TT_SOLID && t != TT_ONEWAY && t != TT_LADDER && t != TT_SLOPE && tileType(x, (b.b + 9) >> 4) != TT_SLOPE;
}

static u8 enemyTrick(Actor *a, const ObjDef *d)
{
    s16 dx = midX(&player) - midX(a), dy = midY(&player) - midY(a);
    if (lv->mode != MODE_PLATFORM) return 0;
    switch (d->trick) {
    case E_LEAP:                                /* jumps out of a pit */
        if (a->act) {
            a->vy += 48; a->y += a->vy;
            setAnim(a, AN_JUMP);
            if (a->vy > 0 && PX(a->y) >= a->homeY) { a->y = FX(a->homeY); a->act = 0; a->timer = d->rate; }
        } else {
            setAnim(a, AN_STAND);
            if (--a->timer <= 0) { a->act = 1; a->vy = d->jump; a->left = dx < 0; play_sound(d->shot == NONE8 ? NONE8 : g_cfg.sndShoot); }
        }
        break;
    case E_SWOOP:                               /* waits high up and dives */
        if (a->act == 0) {
            setAnim(a, AN_STAND); a->left = dx < 0;
            if (a->timer > 0) a->timer--;
            else if (dy > 0 && dy < 180 && abs(dx) < (s16)d->range) {
                if (SPR(a)->len[AN_ATTACK]) { a->act = 4; a->timer = 24; break; }       /* a warning first */
            dive:
                a->act = 1; a->timer = 90;
                a->vy = abs(d->speed) + (abs(d->speed) >> 1);
                a->vx = clamp((s16)divs((s32)dx * a->vy, max(dy, 16)), -a->vy, a->vy);
            }
        } else if (a->act == 4) {
            setAnim(a, AN_ATTACK);
            if (--a->timer <= 0) goto dive;
        } else if (a->act == 1) {
            setAnim(a, AN_WALK);
            a->x += a->vx; a->y += a->vy;
            if (dy < 4 || --a->timer <= 0) { a->act = 2; a->timer = 24; }
        } else if (a->act == 2) { a->x += a->vx; if (--a->timer <= 0) a->act = 3; }
        else {
            s16 v = abs(d->speed);
            a->left = a->x > FX(a->homeX);
            a->x += clamp(FX(a->homeX) - a->x, -v, v); a->y += clamp(FX(a->homeY) - a->y, -v, v);
            if (a->x == FX(a->homeX) && a->y == FX(a->homeY)) { a->act = 0; a->timer = 60; }
        }
        break;
    case E_BURST:                               /* blows up when somebody is near */
        if (!a->act && !(abs(dx) < (s16)d->range && abs(dy) < 64)) return 0;
        setAnim(a, SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
        if (++a->act < 45) { a->hidden = 0; a->x += a->act & 2 ? 256 : -256; break; }
        {
            static const s16 vx[5] = { -500, -300, 0, 300, 500 }, vy[5] = { -100, -500, -650, -500, -100 };
            u8 i;
            for (i = 0; i < 5; i++) { Actor *s = shoot(a, K_ENEMYSHOT); if (s) { s->vx = vx[i]; s->vy = vy[i]; } }
            if (abs(dx) < 36 && abs(dy) < 36) hurt_player(max(d->damage, 1));
            effect(midX(a), midY(a));
            play_sound(g_cfg.sndHit);
            remove_actor(a);
            return 1;
        }
    case E_CHARGE:                              /* sees the player, revs up, rushes and brakes */
        if (a->act == 0) {
            setAnim(a, AN_STAND); a->left = dx < 0;
            if (a->timer > 0) a->timer--;
            else if (abs(dx) < (s16)d->range && abs(dy) < 48) { a->act = 1; a->timer = 24; }
        } else if (a->act == 1) {
            setAnim(a, SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
            if (--a->timer <= 0) { a->act = 2; a->timer = 150; a->vx = a->left ? -abs(d->speed) : abs(d->speed); }
        } else if (a->act == 2) {
            setAnim(a, AN_WALK);
            if (moveX(a, a->vx) || atEdge(a)) { a->act = 0; a->timer = 50; a->vx = 0; }
            else if (--a->timer <= 0 || (a->left ? dx > 48 : dx < -48)) { a->act = 3; a->timer = 30; }
        } else {
            setAnim(a, AN_STAND);
            if (!(a->timer & 7)) effect(midX(a) + (a->left ? -16 : 16), PX(a->y) + SPR(a)->h - 6);
            if (moveX(a, a->vx) || atEdge(a)) a->vx = 0;
            a->vx -= a->vx >> 4;
            if (--a->timer <= 0) { a->act = 0; a->timer = 40; }
        }
        footing(a);
        if (PX(a->y) > (s16)(lv->h << 4) + 16) { remove_actor(a); return 1; }
        break;
    case E_ZAP:                                 /* walks about, then lightning shoots out of both ends */
        if (++a->brain >= d->rate + 80) a->brain = 0;
        if (a->brain <= d->rate) return 0;
        if (a->brain <= d->rate + 20) { setAnim(a, AN_WALK); a->x += a->brain & 2 ? 256 : -256; return 1; }
        setAnim(a, SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
        if (abs(dx) < 16 && abs(dy) < (SPR(a)->h >> 1) + 8) hurt_player(max(d->damage, 1));
        break;
    case E_ORBIT:                               /* pieces that circle around it */
        if (abs(dx) < 64 && abs(dy) < 72) orbHits(a, d);
        return 0;
    case E_FLEE:                                /* runs away and is gone */
        if (a->act == 0) {
            setAnim(a, AN_STAND);
            if (a->spot == NONE8 || (abs(dx) < (s16)d->range && abs(dy) < 80)) {
                a->act = 1; a->left = dx > 0; a->vy = -900; a->ground = 0; a->timer = 32;
            }
        } else {
            u8 small = SPR(a)->h <= 24, stuck = moveX(a, a->left ? -abs(d->speed) : abs(d->speed));
            if (stuck) { if (small) a->left ^= 1; else if (a->ground) { a->vy = -1100; a->ground = 0; } }
            else if (small && a->ground) { a->vy = -560; a->ground = 0; }
            if (!small && --a->timer <= 0) { a->timer = 32; a->left = dx > 0; }
            setAnim(a, a->ground || !SPR(a)->len[AN_JUMP] ? AN_WALK : AN_JUMP);
        }
        footing(a);
        if (a->act && (PX(a->x) < camX - 48 || PX(a->x) > camX + VIEW_W + 24 || PX(a->y) > camY + VIEW_H + 32)) { remove_actor(a); return 1; }
        break;
    default: return 0;
    }
    animate(a);
    return 1;
}

/* ------------------------------------------------------------ the end of a level */
static void bonusLine(const char *what, u16 v, u16 y)
{
    char s[24];
    u16 i = strlen(what);
    strcpy(s, what);
    intToStr(v, s + i, 1);
    center(s, y);
}

static void endBonus(void)
{
    u16 t, c;
    if (!(g_cfg.flags & CF_BONUS) || lv->mode != MODE_PLATFORM) return;
    t = lv->time ? max(lv->time - game.seconds, 0) : max(300 - game.seconds, 0);
    t = min(t, 500) * 10; c = game.coins * 10;
    windowRows(6);
    fillRows(2, 4);
    bonusLine("TIME BONUS  ", t, 3);
    bonusLine(g_cfg.coinBonus, c, 4);
    waitFrames(50);
    add_score((u32)t + c);
    play_sound(g_cfg.sndGoal);
    drawHud();
    waitFrames(70);
}

/* ------------------------------------------------------------ dots around the player and chains of swinging platforms */
static u16 dot(u16 n, s16 x, s16 y)
{
    VDPSprite *q = &vdpSpriteCache[n];
    if (n >= 78 || x < camX - 8 || x > camX + VIEW_W || y < camY - 8 || y > camY + VIEW_H) return n;
    q->x = x + 124 - camX; q->y = y + 124 - camY + HUD_H;
    q->size_link = SPRITE_SIZE(1, 1) << 8 | (n + 1);
    q->attribut = TILE_ATTR_FULL(PAL0, 1, 0, 0, EXTRA_TILE);
    return n + 1;
}

static u16 drawPowers(u16 n, const Actor *a, const Air *r)
{
    u8 i, many = r->superOn ? 4 : r->star ? 3 : r->shield ? 2 : 0;
    if (r->own) {                               /* a power of its own: it blinks when it is almost over */
        const OwnPower *p = OWNP(r->own);
        i = p->flags & (OP_SAFE | OP_RAM) ? 3 : p->flags & OP_SHIELD ? 2 : p->look == NONE8;
        if (p->ends == END_TIME && r->ownT < 120) i = r->ownT & 8 ? 3 : 0;
        many = max(many, i);
    }
    if (!a->on || a->hidden || a->dying) return n;
    if (r->breath >= AIR_WARN) {                /* one dot over the head for each second of air that is left */
        u8 left = 5 - divu(min(r->breath, AIR_END - 1) - AIR_WARN, 60);
        for (i = 0; i < left; i++) n = dot(n, midX(a) - 16 + (i << 3), PX(a->y) - 6 - (game.frames >> 3 & 1));
    }
    for (i = 0; i < many; i++) {
        u16 t = (game.frames * (many > 2 ? 24 : 10) + i * divu(1024, many)) & 1023;
        n = dot(n, midX(a) + ((cosFix16(t) * 20) >> 6), midY(a) + ((sinFix16(t) * 20) >> 6));
    }
    return n;
}

static u16 drawChains(u16 n)
{
    u8 i, k;
    for (i = 0; i < platCount; i++) {
        const Actor *a = &actors[plats[i]];
        const ObjDef *d = DEF(a);
        s16 x, y, dx, dy;
        if (d->trick != G_SWING || a->hidden || !awake[plats[i]]) continue;
        x = a->homeX + (SPR(a)->w >> 1); y = a->homeY - (s16)d->range;
        dx = midX(a) - x; dy = PX(a->y) - y;
        for (k = 0; k < 6; k++) n = dot(n, x + divsw(mulsw(dx, k), 6), y + divsw(mulsw(dy, k), 6));
    }
    return n;
}
