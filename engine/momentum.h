/* A fast runner: speed along the ground, slopes, loops, rolling and spin starts.
   Angles are 0..255: 0 floor, 64 right wall, 128 ceiling, 192 left wall. */
static s16 gsp, seenVx, seenVy;             /* speed along the ground */
static u8 ang, side, rolling, locked, spin, bothSides, oneWay, wasWet, pushing;

static const s8 DX[4] = { 0, 1, 0, -1 }, DY[4] = { 1, 0, -1, 0 };
#define SIN(a) sinFix16((u16)(a) << 2)
#define COS(a) cosFix16((u16)(a) << 2)
#define LOOP_HIGH 25                        /* no loop is higher, in tiles */
#define BALL (rolling || spin)

static u8 solidPix(s16 x, s16 y)
{
    s16 tx = x >> 4, ty = y >> 4;
    u16 m;
    if (tx < 0 || tx >= (s16)lv->w) return 1;
    if (ty < 0 || ty >= (s16)lv->h) return 0;
    m = lv->map[mulw(ty, lv->w) + tx];
    switch (lv->metaType[m]) {
    case TT_SOLID: case TT_ICE: case TT_BOOST: return 1;
    case TT_ONEWAY: return oneWay;
    case TT_LOOPL: if (!side && !bothSides) return 0; break;
    case TT_LOOPR: if (side && !bothSides) return 0; break;
    case TT_SLOPE: break;
    default: return 0;
    }
    return (g_shapes[lv->metaShape[m]][y & 15] >> (15 - (x & 15))) & 1;
}

/* the same, for many pixels close to each other: the tile is only looked up when it is a new one */
static s16 probeX, probeY;
static const u16 *probeShape;
static u8 probe(s16 x, s16 y)
{
    static const u16 empty[16], full[16] = { 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535 };
    s16 tx = x >> 4, ty = y >> 4;
    if (tx != probeX || ty != probeY || !probeShape) {
        probeX = tx; probeY = ty; probeShape = empty;
        if (tx < 0 || tx >= (s16)lv->w) probeShape = full;
        else if (ty >= 0 && ty < (s16)lv->h) {
            u16 m = lv->map[mulw(ty, lv->w) + tx];
            switch (lv->metaType[m]) {
            case TT_SOLID: case TT_ICE: case TT_BOOST: probeShape = full; break;
            case TT_ONEWAY: if (oneWay) probeShape = full; break;
            case TT_LOOPL: if (side || bothSides) probeShape = g_shapes[lv->metaShape[m]]; break;
            case TT_LOOPR: if (!side || bothSides) probeShape = g_shapes[lv->metaShape[m]]; break;
            case TT_SLOPE: probeShape = g_shapes[lv->metaShape[m]]; break;
            }
        }
    }
    return probeShape == full || (probeShape != empty && (probeShape[y & 15] >> (15 - (x & 15))) & 1);
}

/* distance from a foot to the surface; negative = inside it; 99 = nothing there */
static s16 sense(s16 x, s16 y, u8 mode, s16 reach, u8 *angle)
{
    s16 dx = DX[mode], dy = DY[mode], d = 0;
    u16 m;
    u8 a = mode << 6;
    probeShape = NULL;
    if (probe(x, y)) {
        while (d > -16 && probe(x - dx, y - dy)) { x -= dx; y -= dy; d--; }
    } else {
        do { x += dx; y += dy; if (++d > reach) return 99; } while (!probe(x, y));
    }
    if ((x >> 4) >= 0 && (x >> 4) < (s16)lv->w && (y >> 4) >= 0 && (y >> 4) < (s16)lv->h) {
        m = lv->map[mulw(y >> 4, lv->w) + (x >> 4)];
        if (lv->metaType[m] >= TT_SLOPE) {
            u8 b = g_shapeAngle[lv->metaShape[m]];
            if ((u8)(b - a + 64) >= 128) b += 128;      /* the side that faces the player */
            a = b;
        }
    }
    *angle = a;
    return d;
}

static s16 feet(s16 cx, s16 cy, s16 hw, s16 hh, u8 mode, s16 reach, u8 *angle)
{
    s16 fx = cx + DX[mode] * hh, fy = cy + DY[mode] * hh, wx = DY[mode] * hw, wy = DX[mode] * hw;
    u8 a1, a2;
    s16 d1 = sense(fx - wx, fy - wy, mode, reach, &a1), d2 = sense(fx + wx, fy + wy, mode, reach, &a2);
    if (d1 == 99 && d2 == 99) return 99;
    if (d1 < d2 || (d1 == d2 && (u8)(a1 + 4) < 8)) { *angle = a1; return d1; }
    *angle = a2;
    return d2;
}

static u8 platformUnder(s16 oldB)
{
    Rect16 b, d;
    u8 i;
    box(&player, &b);
    for (i = 0; i < platCount; i++) {
        Actor *p = &actors[plats[i]];
        if (!p->on || p->hidden) continue;
        box(p, &d);
        if (b.r < d.l || b.l > d.r || oldB > d.t + 6 || b.b < d.t - 1) continue;
        player.y = FX(d.t - SPR(&player)->bh - SPR(&player)->by);
        player.ride = plats[i];
        return 1;
    }
    return 0;
}

/* the picture that fits what the runner does */
static void momentumPicture(const SpriteDef *s, u16 dir, s16 top, s16 cx, s16 cy, s16 hw, s16 hh)
{
    static u16 idle;
    static u8 turn, was, gasp;
    s16 v = abs(gsp), wait = 1;
    u8 an, level = (u8)(ang + 24) < 48;
    if (gsp || !player.ground || joy) idle = 0; else if (idle < 1500) idle++;
    if (air.breath > 90) gasp = 1; else if (gasp && !air.breath && ++gasp > 24) gasp = 0;
    if (player.left != was) { was = player.left; turn = player.anim == AN_SKID ? 10 : 0; }
    if (turn) turn--;
    if (player.ground || BALL || player.vy > 500) twirl = 0;
    if (spin) { an = s->len[AN_CHARGE] ? AN_CHARGE : AN_JUMP; wait = 3; }
    else if (BALL) { an = AN_JUMP; wait = 4 - (v >> 8); }
    else if (player.act) { player.act--; an = s->len[AN_ATTACK] ? AN_ATTACK : AN_STAND; wait = s->speed; }
    else if (gasp > 1 && s->len[AN_GASP]) an = AN_GASP;
    else if (air.jet) { an = AN_FLY; wait = 3; }
    else if (!player.ground) {
        an = player.vy > 500 ? AN_FALL : twirl && s->len[AN_TWIRL] ? AN_TWIRL : AN_UP;
        wait = an == AN_TWIRL ? 5 : s->speed;
    }
    else if (turn && s->len[AN_TURN]) { an = AN_TURN; wait = 5; }
    else if (level && dir && (pushing || solidPix(cx + (dir == BUTTON_LEFT ? -hw - 3 : hw + 3), cy))) { an = s->len[AN_PUSH] ? AN_PUSH : AN_WALK; wait = 9; }
    else if (v > 700 && ((dir == BUTTON_LEFT && gsp > 0) || (dir == BUTTON_RIGHT && gsp < 0)) && s->len[AN_SKID]) { if (player.anim != AN_SKID) play_sound(g_cfg.sndSkid); an = AN_SKID; wait = 6; }
    else if (gsp || !level) { an = v + 64 >= top && s->len[AN_RUN] ? AN_RUN : AN_WALK; wait = 8 - (v >> 8); }
    else if (joy & BUTTON_DOWN) { an = AN_DOWN; wait = 16; }
    else if (joy & BUTTON_UP) { an = AN_LOOK; wait = 16; }
    else if (player.ride == NONE8 && !ang && s->len[AN_EDGE] && !solidPix(cx, cy + hh + 2) && !solidPix(cx, cy + hh + 6)) {
        an = solidPix(cx + (player.left ? hw : -hw), cy + hh + 2) ? AN_EDGE : AN_PANIC;     /* facing the drop, or with the back to it */
        wait = 9;
    }
    else { an = idle > 900 ? AN_SLEEP : idle > 620 ? AN_BORED : idle > 240 ? AN_WAIT : AN_STAND; wait = s->len[AN_WAIT] ? 24 : s->speed; }
    setAnim(&player, an);
    if (++player.tick >= max(wait, 2)) {
        player.tick = 0;
        if (++player.frame >= s->len[player.anim]) player.frame = 0;
    }
}

static void playerMomentum(const ObjDef *d)
{
    const SpriteDef *s = SPR(&player);
    s16 hw = (s->bw >> 1) - 1, hh = s->bh >> 1, ox = s->bx + (s->bw >> 1), oy = s->by + hh;
    s16 cx, cy, dist, top = d->speed, speedUp = d->pickUp, k, sn;
    s16 brake = d->brake, leap = d->jump, pull = gravP, cut = g_cfg.jumpCut;
    s32 oldX = player.x, oldY = player.y;
    u16 dir = joy & (BUTTON_LEFT | BUTTON_RIGHT);
    u8 jump = (joyNew & (BUTTON_A | BUTTON_C | ((d->flags & F_SHOOTS) ? 0 : BUTTON_B))) != 0;
    u8 mode, a, wet, under = TT_EMPTY;
    Rect16 b, r;

    if (hookStep(d)) { rolling = spin = 0; ang = 0; return; }
    if ((d->flags | powers) & F_HOOK) jump = (joyNew & BUTTON_A) != 0;
    if ((d->flags & (F_JET | F_BLIMP)) && flyStep(d, &jump)) { rolling = spin = 0; ang = 0; seenVx = player.vx; seenVy = player.vy; return; }
    if (air.lock) { air.lock--; dir = 0; }
    if (player.vx != seenVx || player.vy != seenVy) {       /* a spring, a hit or a new start */
        player.ground = 0; ang = 0; spin = 0;
        if (player.stun != 1) rolling = 0;
    }
    player.stun = 0;
    cx = PX(player.x) + ox; cy = PX(player.y) + oy;
    wet = rawType(cx >> 4, cy >> 4) == TT_SLOW;
    if (air.superOn) { top = divs(mulsw(top, 5), 3); speedUp <<= 2; brake <<= 1; leap += (leap >> 2) - (leap >> 5); }
    else if (air.shoes) { top <<= 1; speedUp <<= 1; }
    if (wet) { top >>= 1; speedUp >>= 1; brake >>= 1; leap = mulsw(leap, 138) >> 8; pull = divs(pull << 1, 7); cut >>= 1; }
    if (wet != wasWet) {                        /* water slows you on the way in and lets go on the way out */
        wasWet = wet;
        play_sound(g_cfg.sndSplash);
        if (wet) { gsp >>= 1; player.vx >>= 1; player.vy >>= 2; }
        else if (!player.ground && player.vy < 0) player.vy = max(player.vy << 1, -4096);
    }
    bothSides = 0; oneWay = 1; pushing = 0;

    if (player.ground && player.ride != NONE8) {
        Actor *p = &actors[player.ride];
        if (!p->on || p->hidden) { player.ride = NONE8; player.ground = 0; }
    }
    if (player.ground) {
        if (air.roll) rolling = 1;
        mode = ang < 38 ? 0 : ((u8)(ang + 32) >> 6) & 3;     /* 45 degrees still counts as a floor */
        bothSides = mode == 2;
        sn = SIN(ang);
        if (mode == 0) under = rawType(cx >> 4, (cy + hh + 2) >> 4);
        if (locked) { locked--; dir = 0; }
        /* spin start */
        if (spin) {
            if (jump) { play_lifted(g_cfg.sndSpin, spin >> 5); spin = min(spin + 64, 255); jump = 0; }
            else spin -= spin >> 5;
            if (!(joy & BUTTON_DOWN)) {
                gsp = (air.superOn ? 2816 : 2048) + ((s16)spin << 2);
                air.lag = 24;
                if (player.left) gsp = -gsp;
                rolling = 1; spin = 0;
                play_sound(g_cfg.sndDash);
            }
        } else if ((joy & BUTTON_DOWN) && !dir) {
            if (abs(gsp) > 200) { if (!rolling) { rolling = 1; } }
            else if (jump && (u8)(ang + 24) < 48) { spin = 1; gsp = 0; jump = 0; play_sound(g_cfg.sndSpin); }
        }
        if (!spin) {
            /* hills pull; rolling down is faster than rolling up is slow */
            k = rolling ? ((gsp > 0) == (sn > 0) ? 20 : 80) : 32;
            if (mode != 2 && (gsp || abs(sn) > 26 || rolling)) gsp -= (sn * k) >> 6;
            if (rolling) {
                if ((dir == BUTTON_LEFT && gsp > 0) || (dir == BUTTON_RIGHT && gsp < 0)) gsp += gsp > 0 ? -32 : 32;
                gsp = towards(gsp, 0, d->roll);
                if (air.roll) { if (!gsp) gsp = dir == BUTTON_LEFT || (dir != BUTTON_RIGHT && player.left) ? -1024 : 1024; }
                else if (abs(gsp) < 128 && (u8)(ang + 16) < 32) rolling = 0;
            } else if (dir == BUTTON_LEFT) {
                if (gsp > 0) { gsp -= brake; if (gsp <= 0) gsp = -brake; }
                else if (gsp > -top) gsp = max(gsp - speedUp, -top);
                player.left = 1;
            } else if (dir == BUTTON_RIGHT) {
                if (gsp < 0) { gsp += brake; if (gsp >= 0) gsp = brake; }
                else if (gsp < top) gsp = min(gsp + speedUp, top);
                player.left = 0;
            } else if (under != TT_ICE) gsp = towards(gsp, 0, d->slow);
            if (under == TT_BOOST) {
                if (abs(gsp) < 2400) play_sound(g_cfg.sndDash);
                gsp = player.left ? -2560 : 2560;
            }
        }
        gsp = clamp(gsp, -3840, 3840);
        /* too slow for a wall or a ceiling */
        if (mode && abs(gsp) < 640) {
            locked = 30;
            if ((u8)(ang - 60) < 136) { player.ground = 0; if (mode == 2) { player.vx = -gsp; player.vy = 0; } }
        }
        if (jump && mode == 0) {                /* no room above the head: stay on the ground */
            oneWay = 0; bothSides = 1;
            if (feet(cx, cy, hw - 1, hh, 2, 5, &a) < 6) jump = 0;
            oneWay = 1; bothSides = 0;
        }
        if (jump) {
            player.vx = (mulsw(gsp, COS(ang)) >> 6) + (mulsw(leap, sn) >> 6);
            player.vy = (-mulsw(gsp, sn) >> 6) + (mulsw(leap, COS(ang)) >> 6);
            if (player.ride != NONE8) player.vx += actors[player.ride].vx;
            player.ground = 0; player.ride = NONE8; rolling = 1; airJumps = 1; player.wave = 0; locked = 0;
            coyote = 0;
            play_sound(g_cfg.sndJump);
        } else if (player.ground) {
            player.vx = mulsw(gsp, COS(ang)) >> 6;
            player.vy = -mulsw(gsp, sn) >> 6;
        }
        if (player.ground) {
            s16 sx, sy, push = 0;
            player.x += player.vx; player.y += player.vy;
            if (player.ride != NONE8) { player.x += actors[player.ride].vx; }
            cx = PX(player.x) + ox; cy = PX(player.y) + oy;
            if (gsp) {                          /* walls in front */
                s16 f = gsp > 0 ? 1 : -1;
                oneWay = 0;
                sx = DY[mode] * f; sy = -DX[mode] * f;
                cx += sx * (hw + 2); cy += sy * (hw + 2);
                while (push < 18 && solidPix(cx, cy)) { cx -= sx; cy -= sy; push++; }
                cx -= sx * (hw + 2); cy -= sy * (hw + 2);
                oneWay = 1;
                if (push) { gsp = 0; player.x = FX(cx - ox); player.y = FX(cy - oy); }
            }
            if (player.ride != NONE8) {
                Rect16 p;
                box(&actors[player.ride], &p); box(&player, &b);
                if (b.r < p.l || b.l > p.r) { player.ride = NONE8; player.ground = 0; coyote = g_cfg.coyote; }
                else player.y = FX(p.t - s->bh - s->by);
                player.vy = 0;
            } else {
                dist = feet(cx, cy, hw, hh, mode, mode || abs(gsp) > 700 ? 14 : 8, &a);
                if (dist == 99) { player.ground = 0; coyote = g_cfg.coyote; }
                else {
                    if (mode & 1) player.x = FX(PX(player.x) + dist * DX[mode]);
                    else player.y = FX(PX(player.y) + dist * DY[mode]);
                    if ((u8)(a - ang + 44) >= 88) a = mode << 6;
                    ang = a;
                }
            }
            /* loops open the side the runner is leaving */
            if (player.ground) {
                if (mode == 2) side = gsp > 0;
                else if ((u8)(ang + 8) < 16) {
                    static s16 seenX[2] = { -1, -1 }, seenY[2];
                    static u8 clear[2];                         /* no loop above this square; one for each player */
                    s16 tx = cx >> 4, ty = cy >> 4, i;
                    if (tx != seenX[swapped] || ty != seenY[swapped]) {
                        seenX[swapped] = tx; seenY[swapped] = ty;
                        for (i = 0; i < LOOP_HIGH && ty - i >= 0; i++) {
                            u8 t = rawType(tx, ty - i);
                            if (t == TT_LOOPL || t == TT_LOOPR) break;
                        }
                        clear[swapped] = i == LOOP_HIGH || ty - i < 0;
                    }
                    if (clear[swapped]) side = gsp < 0 || (!gsp && player.left);
                }
            }
        }
    } else {
        u8 press = jump;
        s16 oldB;
        spin = 0; player.ride = NONE8;
        if (coyote) coyote--;
        if (!wet && wallJump(d, press)) { press = 0; rolling = 1; dir = 0; }
        if (press) {
            if (coyote || wet) { player.vy = leap; coyote = 0; rolling = 1; player.wave = 0; play_sound(g_cfg.sndJump); }
            else if (airJumps && ((d->flags | powers) & F_DOUBLEJUMP)) { player.vy = leap; airJumps = 0; rolling = 1; play_sound(g_cfg.sndJump); }
        }
        if (dir == BUTTON_LEFT) { if (player.vx > -top) player.vx = max(player.vx - (speedUp << 1), -top); player.left = 1; }
        if (dir == BUTTON_RIGHT) { if (player.vx < top) player.vx = min(player.vx + (speedUp << 1), top); player.left = 0; }
        if (rolling && !player.wave && player.vy < -cut && !(joy & (BUTTON_A | BUTTON_B | BUTTON_C))) player.vy = -cut;
        if (player.vy >= 0) player.wave = 0;
        player.vy = min(player.vy + pull, wet ? 1024 : 3584);
        if (!wet && player.vy < 0 && player.vy > -1024) player.vx -= player.vx / 32;     /* air drag near the top of a jump */
        ang = ang < 128 ? max((s16)ang - 2, 0) : (ang > 253 ? 0 : ang + 2);
        oldB = PX(player.y) + s->by + s->bh - 1;
        player.x += player.vx;
        cx = PX(player.x) + ox; cy = PX(player.y) + oy;
        oneWay = 0;
        for (k = -1; k <= 1; k += 2) {
            s16 n = 0;
            while (n < 18 && (solidPix(cx + k * (hw + 1), cy) || solidPix(cx + k * (hw + 1), cy - hh + 4)
                              || tileType((cx + k * (hw + 1)) >> 4, (cy + hh - 5) >> 4) == TT_SOLID)) { cx -= k; n++; }
            if (n) { player.x = FX(cx - ox); if ((k > 0) == (player.vx > 0)) player.vx = 0; }
        }
        if (dir) {
            k = dir == BUTTON_LEFT ? -1 : 1;
            if (solidPix(cx + k * (hw + 2), cy) && solidPix(cx + k * (hw + 2), cy + hh - 6)) wallTouch(d, k);
        }
        player.y += player.vy;
        cy = PX(player.y) + oy;
        if (player.vy < 0) {
            dist = feet(cx, cy, hw - 1, hh, 2, 0, &a);
            if (dist <= 0 && dist > -16) { player.y = FX(PX(player.y) - dist + 1);
                if ((u8)(a - 66) > 125 && abs(player.vy) > abs(player.vx)) {      /* a steep curve overhead: run on along it */
                    gsp = SIN(a) > 0 ? -player.vy : player.vy;
                    ang = a; player.ground = 1; rolling = 0; locked = 0; airJumps = 1;
                    player.vx = mulsw(gsp, COS(ang)) >> 6; player.vy = -mulsw(gsp, SIN(ang)) >> 6;
                } else player.vy = 0;
            }
        } else {
            oneWay = 1;
            dist = feet(cx, cy, hw - 1, hh, 0, 0, &a);
            if (dist <= 0 && dist >= -(player.vy >> 8) - 6) {
                player.y = FX(PX(player.y) + dist);
                gsp = player.vx;                /* flat ground keeps the speed forward, a hill turns the fall into speed */
                if ((u8)(a + 16) >= 32 && player.vy > abs(gsp)) {
                    gsp = (u8)(a + 32) < 64 ? player.vy >> 1 : player.vy;
                    if (SIN(a) > 0) gsp = -gsp;
                }
                gsp = clamp(gsp, -3840, 3840);
                ang = a; player.ground = 1; rolling = (joy & BUTTON_DOWN) && abs(gsp) > 200; locked = 0;
                player.vx = mulsw(gsp, COS(ang)) >> 6; player.vy = -mulsw(gsp, SIN(ang)) >> 6;
                airJumps = 1;
            } else if (platformUnder(oldB)) {
                gsp = player.vx; ang = 0; player.vy = 0; player.ground = 1; rolling = 0; airJumps = 1;
            }
        }
    }
    if (doorCount) {
        box(&player, &b);
        goX = player.vx ? 1 : 0; goY = player.ground ? 0 : player.vy > 0 ? 1 : -1;
        if (goY < 0) goX = 0;
        if (player.ground && dir) { if (dir == BUTTON_RIGHT) b.r++; else b.l--; }       /* leaning on it counts */
        else if (!player.ground && player.vy >= 0) b.b++;
        if (doorHit(&player, &b, &r)) {         /* out of a solid thing by the nearest way */
            Actor *o = bumped;
            u8 over = player.vy >= 0 && PX(oldY) + s->by + s->bh - 1 <= r.t + 4;
            if (over) {
                player.y = FX(r.t - s->bh - s->by);
                if (!player.ground) { gsp = player.vx; rolling = (joy & BUTTON_DOWN) && abs(gsp) > 200; airJumps = 1; locked = 0; }
                player.ground = 1; player.ride = idx(o); ang = 0; player.vy = 0;
            } else if (PX(oldY) + s->by > r.b - 4 && player.vy < 0) { player.y = FX(r.b + 1 - s->by); player.vy = 0; }
            else {
                s16 to = b.l + b.r < r.l + r.r ? 1 : -1;
                player.x = FX(to > 0 ? r.l - s->bw - s->bx : r.r + 1 - s->bx);
                if ((player.vx > 0) == (to > 0)) { player.vx = 0; if (player.ground) gsp = 0; }
                if (player.ground && o->kind == K_BLOCK && dir == (to > 0 ? BUTTON_RIGHT : BUTTON_LEFT)) pushBlock(o, to, 0);
                if (player.ground && dir) pushing = 1;
            }
        }
    }
    seenVx = player.vx; seenVy = player.vy;
    playerShoot(d, BUTTON_B);
    momentumPicture(s, dir, d->speed, PX(player.x) + ox, PX(player.y) + oy, hw, hh);
    if (PX(player.y) > (s16)(lv->h << 4)) fellOut();
}
