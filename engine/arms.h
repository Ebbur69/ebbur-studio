/* A hero with long arms: B throws both hands the way the pad points. Part of engine.c.
   They fetch coins and things, and hold on to what they reach as long as B is held:
   an enemy or a crate pulls the hero there head first, walls and roofs are for hanging and climbing,
   and a bar is for spinning round. Let go at full speed and the hero flies on as a comet that rams what it meets. */
#define ARMS(d) ((d)->trick & 32)
#define ARM_LONG 74                     /* pixels */
#define ARM_SPINS 32                    /* how far from the bar the hero spins */
#define ARM_FULL 26                     /* full speed round a bar, 1024 = one turn */
#define COMET 110
#define SHOULDER (bodyY() - (SPR(&player)->bh >> 2))

static void armFree(u8 safe)            /* lets go */
{
    if (air.arm.st == ARM_SPIN) actors[air.arm.who].act = 30;           /* a bar is not taken again at once */
    air.arm.st = ARM_IN; air.arm.who = 0; air.arm.safe = safe;
    airJumps = 1; coyote = jumpBuf = 0; player.wave = 1;
}

static void armPlace(void)              /* where the hands are while the arms go out and in */
{
    s16 n = air.arm.dx && air.arm.dy ? (air.arm.len * 3) >> 2 : air.arm.len;
    air.arm.x = bodyX() + (air.arm.dx < 0 ? -n : air.arm.dx ? n : 0);
    air.arm.y = SHOULDER + (air.arm.dy < 0 ? -n : air.arm.dy ? n : 0);
}

static u8 armFind(void)                 /* what the hands meet; 1 = they hold on */
{
    Rect16 h, b;
    u8 k;
    h.l = air.arm.x - 7; h.r = air.arm.x + 7; h.t = air.arm.y - 7; h.b = air.arm.y + 7;
    for (k = 0; k < listN; k++) {       /* all that is close to the picture */
        Actor *t = &actors[list[k]];
        const ObjDef *d = DEF(t);
        if (!t->on || t->hidden || t->dying || !list[k] || list[k] == partner || abs(PX(t->x) - air.arm.x) > 80) continue;
        box(t, &b);
        if (t->kind == K_BAR) { b.l -= 10; b.r += 10; b.t -= 10; b.b += 10; }       /* easier to take hold of */
        if (!hit(&h, &b)) continue;
        if (STILL(t->kind) ? t->kind != K_DECOR : t->kind == K_ITEM || t->kind == K_POWER) { touch(t, d, &h, &b); continue; }
        if (t->kind == K_BAR ? t->act : t->kind == K_BREAK ? 0 : !FOE(t) || HARMLESS(t) || d->wareCount || t->inv) continue;
        air.arm.who = list[k];
        return 1;
    }
    air.arm.who = 0;
    return air.arm.y > 0 && grips(air.arm.x, air.arm.y);
}

static void armRam(u8 force)            /* everything the hero runs into is struck */
{
    Rect16 r, b;
    u8 k;
    box(&player, &r);
    r.l -= 5; r.r += 5; r.t -= 5; r.b += 5;
    for (k = 0; k < listN; k++) {
        Actor *t = &actors[list[k]];
        if (!t->on || t->hidden || t->dying || t->inv || abs(PX(t->x) - bodyX()) > 80 || (!FOE(t) && t->kind != K_BREAK) || HARMLESS(t) || DEF(t)->wareCount) continue;
        box(t, &b);
        if (hit(&r, &b)) damage(t, force);
    }
}

static void armGo(s16 x, s16 y, s16 most) /* the body moves towards a point */
{
    s32 dx = FX(x - bodyX()) - (player.x & 255), dy = FX(y - bodyY()) - (player.y & 255);
    player.ground = 0; player.ride = NONE8;
    moveX(&player, clamp(dx, -most, most));
    moveY(&player, clamp(dy, -most, most));
}

static u8 armPull(const ObjDef *d)
{
    Actor *t = &actors[air.arm.who];
    s16 x = air.arm.x, y = air.arm.y, dx, dy, far;
    u8 stuck;
    if (air.arm.who) {
        if (!t->on || t->hidden || t->dying) { armFree(8); return 0; }
        x = air.arm.x = midX(t); y = air.arm.y = midY(t);
    }
    dx = x - bodyX(); dy = y - bodyY();
    far = root((s32)dx * dx + (s32)dy * dy);
    if (air.arm.who && t->kind == K_BAR && far <= ARM_SPINS + 10) {
        air.arm.st = ARM_SPIN;
        air.arm.a = abs(dx) > abs(dy) ? (dx < 0 ? 256 : 768) : dy < 0 ? 0 : 512;
        air.arm.w = (player.vx ? player.vx < 0 : player.left) ? -9 : 9;
        play_sound(DEF(t)->sound);
        return 1;
    }
    {   /* straight there: the longer way sets the pace */
        s16 s = max(max(abs(dx), abs(dy)), 1), sx = divs((s32)dx * 1700, s), sy = divs((s32)dy * 1700, s);
        u8 a = moveX(&player, sx), b;
        player.ground = 0; player.ride = NONE8;
        b = moveY(&player, sy);
        stuck = (a || abs(dx) < 6) && (b || abs(dy) < 6);
    }
    if (air.arm.who) {
        Rect16 r, b;
        box(&player, &r); box(t, &b);
        r.l -= 5; r.r += 5; r.t -= 5; r.b += 5;
        if (hit(&r, &b)) {
            effect(x, y);
            damage(t, bladeForce());
            player.vy = -1000;
            player.vx = (joy & BUTTON_LEFT) ? -500 : (joy & BUTTON_RIGHT) ? 500 : dx > 0 ? -260 : 260;
            armFree(14);
        } else if (stuck || ++air.arm.t > 45) armFree(8);
        return 1;
    }
    if (stuck || far < (air.arm.dy < 0 && !air.arm.dx ? (SPR(&player)->len[AN_REACH] < 8 ? 34 : 46) : 14) || ++air.arm.t > 30) { air.arm.st = ARM_HOLD; air.arm.t = 0; }
    return 1;
}

static void armHold(const ObjDef *d)
{
    player.vx = player.vy = 0;
    if ((joy & BUTTON_B) && !(joyNew & (BUTTON_A | BUTTON_C)) && grips(air.arm.x, air.arm.y)) return;
    joyNew &= ~(BUTTON_A | BUTTON_C);
    if (air.arm.dx) {                   /* a wall: off it, or up along it */
        player.vx = (joy & BUTTON_UP) ? 160 : 760;
        if (air.arm.dx > 0) player.vx = -player.vx;
        player.vy = (joy & BUTTON_UP) ? -1350 : -1050;
        air.lock = 9;
    } else if (air.arm.dy > 0) player.vy = -1450;                       /* the ground: up like a spring */
    else player.vx = (joy & BUTTON_LEFT) ? -d->speed : (joy & BUTTON_RIGHT) ? d->speed : 0;
    armFree(0);
    play_sound(g_cfg.sndJump);
}

static void armSpin(void)
{
    Actor *t = &actors[air.arm.who];
    s16 s, c;
    if (!t->on || t->hidden) { armFree(0); return; }
    air.arm.x = midX(t); air.arm.y = midY(t);
    if (abs(air.arm.w) < ARM_FULL && !(++air.arm.t & 3)) air.arm.w += air.arm.w < 0 ? -1 : 1;
    air.arm.a = (air.arm.a + air.arm.w) & 1023;
    s = sinFix16(air.arm.a); c = cosFix16(air.arm.a);
    armGo(air.arm.x + ((s * ARM_SPINS) >> 6), air.arm.y + ((c * ARM_SPINS) >> 6), 2000);
    player.left = air.arm.a > 512;
    if (!(air.arm.a & 511) || (abs(air.arm.w) == ARM_FULL && (air.arm.a & 511) < ARM_FULL)) play_sound(g_cfg.sndSelect);
    armRam(1);
    if (joy & BUTTON_B) return;
    player.vx = ((s32)air.arm.w * 66 * c) >> 6; player.vy = -(((s32)air.arm.w * 66 * s) >> 6);
    player.left = player.vx < 0;
    s = abs(air.arm.w);
    armFree(6);
    air.lock = 6;
    if (s == ARM_FULL) { air.arm.st = ARM_COMET; air.arm.t = COMET; }
    play_sound(g_cfg.sndShoot);
}

static u8 armComet(const ObjDef *d)
{
    if (!--air.arm.t || (joyNew & (BUTTON_A | BUTTON_C))) {
        if (air.arm.t) { player.vy = d->jump; joyNew &= ~(BUTTON_A | BUTTON_C); play_sound(g_cfg.sndJump); } else player.vy >>= 1;
        armFree(10);
        return 0;
    }
    if (joy & BUTTON_UP) player.vy -= 36;
    if (joy & BUTTON_DOWN) player.vy += 36;
    if (joy & BUTTON_LEFT) player.vx -= 36;
    if (joy & BUTTON_RIGHT) player.vx += 36;
    player.vx = clamp(player.vx, -1750, 1750); player.vy = clamp(player.vy, -1750, 1750);
    if (bodyY() < 20 && player.vy < 0) player.vy = -player.vy;
    player.ground = 0; player.ride = NONE8;
    if (moveX(&player, player.vx)) { player.vx = -player.vx; play_sound(g_cfg.sndHit); }
    if (moveY(&player, player.vy)) { player.vy = -player.vy; play_sound(g_cfg.sndHit); }
    player.left = player.vx < 0;
    player.ground = 0; player.ride = NONE8;
    armRam(2);
    return 1;
}

/* Reaching can have a drawing for each way: standing to the side and up, the same two in the air,
   down, at a slant down, and pulled along to the side and at a slant. With fewer than eight the first does for all. */
static u8 armReach(void)
{
    u8 up = air.arm.dy < 0;
    if (SPR(&player)->len[AN_REACH] < 8) return 0;
    if (air.arm.dy > 0) return air.arm.dx ? 5 : 4;
    if (air.arm.st == ARM_PULL && air.arm.dx) return up ? 7 : 6;
    return (player.ground ? 0 : 2) + up;
}

static u8 armsStep(const ObjDef *d)     /* before anything else moves the player; 1 = nothing else does */
{
    u8 i;
    if (!ARMS(d)) return 0;
    if (air.arm.safe) air.arm.safe--;
    if (player.stun || player.inv > 66 || climbing || air.carry || air.held || air.blimp) { if (air.arm.st) armFree(0); return 0; }
    if (!air.arm.st) {
        if (!(joyNew & BUTTON_B)) goto done;
        air.arm.dx = (joy & BUTTON_LEFT) ? -1 : (joy & BUTTON_RIGHT) ? 1 : 0;
        air.arm.dy = (joy & BUTTON_UP) ? -1 : (joy & BUTTON_DOWN) && !player.ground ? 1 : 0;
        if (!air.arm.dx && !air.arm.dy) air.arm.dx = player.left ? -1 : 1;
        air.arm.st = ARM_OUT; air.arm.len = 6; air.arm.t = 0; air.arm.who = 0;
        play_sound(g_cfg.sndShoot);
    }
    if (air.arm.st == ARM_OUT) {
        if (player.ground) { air.lock = 2; player.vx -= player.vx >> 2; }
        for (i = 0; i < 2 && air.arm.st == ARM_OUT; i++) {
            air.arm.len += 5; armPlace();
            if (armFind()) {
                air.arm.st = ARM_PULL; air.arm.t = 0; air.spinJ = 0;
                play_sound(g_cfg.sndHit);
            } else if (air.arm.len >= ARM_LONG) air.arm.st = ARM_BACK;
        }
    } else if (air.arm.st == ARM_BACK) {
        air.arm.len -= 9; armPlace();
        if (air.arm.len <= 6) air.arm.st = ARM_IN;
        else if (player.ground) air.lock = 1;
    }
done:
    if (air.arm.st < ARM_PULL) { if (!BLADE(d)) blade.safe = air.arm.safe != 0; return 0; }
    if (!BLADE(d)) blade.safe = 2;
    rolling = spin = 0;
    i = 1;
    switch (air.arm.st) {
    case ARM_PULL: i = armPull(d); break;
    case ARM_HOLD: armHold(d); break;
    case ARM_SPIN: armSpin(); break;
    case ARM_COMET: i = armComet(d); break;
    }
    if (!i) return 0;
    setAnim(&player, air.arm.st == ARM_COMET ? AN_TWIRL : air.arm.st == ARM_SPIN || (air.arm.st == ARM_HOLD && !air.arm.dx) ? AN_SWING : air.arm.st ? AN_REACH : AN_JUMP);
    if (air.arm.st == ARM_COMET) animate(&player); else if (air.arm.st) player.frame = player.anim == AN_REACH ? armReach() : 0;
    if (PX(player.y) > (s16)(lv->h << 4)) fellOut();
    return 1;
}

static u8 armPose(void)                 /* walking or falling with the arms out */
{
    if (!air.arm.st) return 0;
    setAnim(&player, AN_REACH); player.frame = armReach();
    return 1;
}

/* Spinning is four drawings (0, 30, 60 and 90 degrees) turned over for the rest of the circle. */
static u16 armFrame(const SpriteDef *s, const Air *r, u16 fr, u8 *flipH, u8 *flipV)
{
    static const u8 pic[12] = { 0, 1, 2, 3, 2 | 8, 1 | 8, 0 | 8, 1 | 12, 2 | 12, 3 | 4, 2 | 4, 1 | 4 };
    u8 p;
    if (r->arm.st != ARM_SPIN || s->len[AN_SWING] < 4) return fr;
    p = pic[modu(((r->arm.a + 43) * 12) >> 10, 12)];
    *flipH = (p & 4) != 0; *flipV = (p & 8) != 0;
    return s->start[AN_SWING] + (p & 3);
}

/* The hands are the hero's shot picture: open to the right, at a slant and upwards, a piece of arm, then the three closed.
   With four more the arms are smooth rods: level (left half) and upright (right half), then sloping a little, half and steep. */
static u16 drawArms(u16 n, const Actor *a, const Air *r, u8 behind)
{
    static Actor hand;
    const SpriteDef *s;
    s16 x, y, dx, dy, ox, oy, i, steps, e, lx, ly;
    s16 px = 124, py = 124;
    u8 pic, fh, fv, side, rods, near = 0, piece = 3, size = SPRITE_SIZE(1, 1), st = r->arm.st;
    u16 attr = 0;
    if (!st || st == ARM_COMET || !a->on || a->hidden || DEF(a)->plan == 0) return n;
    hand.sprite = DEF(a)->plan - 1;
    s = &g_sprites[hand.sprite];
    rods = s->len[AN_STAND] >= 11;
    if (!spriteAttr[hand.sprite] || behind != (rods && (st == ARM_SPIN || r->arm.y < PX(a->y) + SPR(a)->by))) return n;     /* rods that go up are behind the head */
    { const SpriteDef *b = SPR(a); x = PX(a->x) + b->bx + (b->bw >> 1); y = PX(a->y) + b->by + (b->bh >> 2); }
    dx = r->arm.x - x; dy = r->arm.y - y;
    if (rods) {                             /* the first piece ends at the shoulder */
        e = max(max(abs(dx), abs(dy)), 12);
        ox = divs(dx * 12, e); oy = divs(dy * 12, e);
        x += ox; y += oy; dx -= ox; dy -= oy; near = 1;
    }
    else if (st == ARM_SPIN || (st == ARM_HOLD && dy < 0 && abs(dx) < 8)) {      /* they come up behind the head */
        s16 q = min(st == ARM_SPIN ? SPR(a)->bh : (SPR(a)->bh * 3) >> 2, 24);
        ox = (dx * q) >> 5; oy = (dy * q) >> 5;
        x += ox; y += oy; dx -= ox; dy -= oy;
    }
    e = max(abs(dx), abs(dy));
    pic = abs(dy) * 2 < abs(dx) ? 0 : abs(dx) * 2 < abs(dy) ? 2 : 1;
    fh = dx < 0; fv = dy > 0;
    ox = pic == 0 ? 0 : 3; oy = pic == 2 ? 0 : pic == 1 && fh != fv ? -3 : 3;       /* the two arms side by side */
    if (rods) {
        s16 h = abs(dx), v = abs(dy);
        piece = v * 5 < h || h * 5 < v ? 7 : v * 3 < h * 2 ? 8 : h * 3 < v * 2 ? 10 : 9;
        steps = divs(e, 15) + 1;
        if (piece == 7) { size = h > v ? SPRITE_SIZE(2, 1) : SPRITE_SIZE(1, 2); px = h > v ? 120 : 124; py = h > v ? 124 : 120; }
        else { size = SPRITE_SIZE(2, 2); px = py = 120; }
    } else steps = divs(e + (min(abs(dx), abs(dy)) >> 1), 9);
    x -= camX; y -= camY - HUD_H;
    for (side = 0; side < 2; side++) {
        lx = side ? ox : -ox; ly = side ? oy : -oy;
        if (n < 78) n = putSprite(n, &hand, s, x + dx + lx - 8, y + dy + ly - 8, s->start[AN_STAND] + pic + (st >= ARM_PULL ? 4 : 0), fh, fv);
        for (i = steps - 1; i >= !near && n < 78; i--, n++) {
            if (!attr) {                /* the first piece finds its place in the video memory, the others share it */
                u16 was = n;
                n = putSprite(n, &hand, s, 0, 0, s->start[AN_STAND] + piece, rods && fh, rods && fv);
                if (n == was) return n;
                n = was; sat--;
                attr = sat->attribut + (piece == 7 && abs(dx) < abs(dy) ? 2 : 0);
            }
            sat->y = y + divs(dy * i, steps) + ly + py;
            sat->size_link = size << 8 | (n + 1);
            sat->attribut = attr;
            sat->x = x + divs(dx * i, steps) + lx + px;
            sat++;
        }
    }
    return n;
}
