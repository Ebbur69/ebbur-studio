/* Ebbur Studio engine - vertical shooter, fighting, racing, sports and pushing blocks.
   Included by engine.c. */

static s16 midX(const Actor *a) { return PX(a->x) + (SPR(a)->w >> 1); }
static s16 footY(const Actor *a) { return PX(a->y) + SPR(a)->h; }
static s16 towards(s16 v, s16 want, s16 step)
{
    if (v < want) return min(v + step, want);
    return max(v - step, want);
}

static void banner(const char *s, u16 n)        /* a line of text that stops the game for a moment */
{
    if (hudDirty) drawHud();
    windowRows(5);
    fillRows(2, 3);
    center(s, 3);
    waitFrames(n);
    windowRows(2);
}

static void lostTry(const char *s)              /* lost a race or a match: costs a life if they count, then again */
{
    play_sound(g_cfg.sndHurt);
    banner(s, 120);
    hudDirty = 1;
    if (miniOn) { miniLost = 1; nextState = ST_OVER; return; }
    if (LIVES_COUNT) {
        if (game.lives <= 1) { game.lives = 0; nextState = ST_OVER; return; }
        game.lives--;
    }
    go_to_level(game.level);
}

static void wonLevel(const char *s)
{
    play_sound(g_cfg.sndGoal);
    banner(s, 90);
    if (nextState == ST_PLAY) nextState = ST_NEXT;
}

/* ------------------------------------------------------------ vertical shooter */
static void playerShootUp(const ObjDef *d)
{
    const SpriteDef *s = SPR(&player);
    s16 vx = 0, vy = 0, x, y;
    u8 blocked = 0;
    if (camY > 0) blocked = moveY(&player, -lv->scroll);
    if (joy & BUTTON_LEFT) vx = -d->speed;
    if (joy & BUTTON_RIGHT) vx = d->speed;
    if (joy & BUTTON_UP) vy = -d->speed;
    if (joy & BUTTON_DOWN) vy = d->speed;
    moveX(&player, vx);
    moveY(&player, vy);
    x = PX(player.x); y = PX(player.y);
    if (x < camX) player.x = FX(camX);
    if (x + s->w > camX + VIEW_W) player.x = FX(camX + VIEW_W - s->w);
    if (y < camY) player.y = FX(camY);
    if (y + s->h > camY + VIEW_H) {
        if (blocked) killPlayer();
        player.y = FX(camY + VIEW_H - s->h);
    }
    player.face = 1;
    playerShoot(d, BUTTON_A | BUTTON_B | BUTTON_C);
    if (vx) player.left = vx < 0;
    setAnim(&player, vx && s->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
    animate(&player);
}

static void enemyShootUp(Actor *a, const ObjDef *d)
{
    s16 dx = midX(&player) - midX(a);
    switch (a->kind) {
    case K_FLY:
        a->wave += 2;
        if (d->flags & F_VERTICAL) {            /* a boss: stays at the top and moves sideways */
            s16 stop = camY + 16, off;
            if (PX(a->y) < stop) a->y = min(a->y + 256, FX(stop));
            if (PX(a->y) > stop) a->y = FX(stop);
            a->x += a->vy;
            off = PX(a->x) - a->homeX;
            if ((off > (s16)d->range && a->vy > 0) || (off < -(s16)d->range && a->vy < 0)) a->vy = -a->vy;
        } else {
            a->y += d->speed;
            a->x = FX(a->homeX) + ((s32)sinFix16((u16)a->wave << 2) << 7);
        }
        break;
    case K_WALK: a->y += d->speed; break;
    case K_CHASE:
        a->y += d->speed;
        a->x += abs(dx) < 3 ? 0 : dx < 0 ? -(d->speed >> 1) : d->speed >> 1;
        break;
    }
    a->left = 0;
    if (d->rate && d->shot != NONE8 && --a->timer <= 0) {
        a->timer = d->rate;
        a->face = 2;
        shoot(a, K_ENEMYSHOT);
        a->face = 0;
    }
    if (a->act) a->act--;
    setAnim(a, a->act && SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_WALK);
}

/* ------------------------------------------------------------ fighting */
static void lift(Actor *a)                      /* height above the floor */
{
    if (!a->z && !a->vz) return;
    a->vz -= grav;
    a->z += a->vz;
    if (a->z <= 0) { a->z = 0; a->vz = 0; }
}

static u8 inReach(const Actor *a, const Actor *t, s16 reach)
{
    s16 dx = midX(t) - midX(a);
    if (a->left) dx = -dx;
    return dx > -10 && dx < reach && abs(footY(t) - footY(a)) < 13 && abs(a->z - t->z) < 28 * 256;
}

static void knock(Actor *a, u8 toLeft, s16 power)
{
    a->vx = toLeft ? -power : power;
    a->stun = power > 600 ? 34 : 18;
    if (power > 600) a->vz = 640;
}

enum { M_PUNCH, M_KNEE, M_SPECIAL, M_DASH };     /* move */
#define HELD(a) ((a)->brain & 3)                /* of an enemy: 1 = held, 2 = thrown; 4 = has come in from behind */
#define TOO_HEAVY 16                            /* with this much health nobody can lift it */

static void letGo(s16 push)
{
    Actor *t = &actors[held];
    if (held && t->on && HELD(t) == 1) { t->brain &= 4; t->timer = 40; if (push) { knock(t, player.left, push); } }
    held = 0;
}

static void strike(Actor *t, u8 n, u8 left, s16 power)
{
    if (t->kind != K_BREAK) {
        foe = t - actors;
        hudDirty = 1;
        knock(t, left, power);
        t->act = 0;
    }
    damage(t, n);
}

static void toss(u8 left)
{
    Actor *t = &actors[held];
    held = 0;
    player.left = left;
    player.act = 12; move = M_KNEE;
    t->x = player.x + FX(((s16)SPR(&player)->w - SPR(t)->w) >> 1);
    t->z = 24 * 256; t->vz = 520; t->vx = left ? -900 : 900;
    t->stun = 60; t->inv = 0;
    t->brain = (t->brain & 4) | 2;
    play_sound(g_cfg.sndShoot);
}

static void holding(const ObjDef *d)            /* somebody is held: B hits, a direction with B or C throws */
{
    Actor *t = &actors[held];
    u8 side = joy & BUTTON_LEFT ? 1 : joy & BUTTON_RIGHT ? 0 : player.left;
    if (!t->on || t->dying || HELD(t) != 1) { held = 0; return; }
    if (!player.act) {
        if (joyNew & BUTTON_C) { toss(side == player.left ? !player.left : side); return; }
        if ((joyNew & BUTTON_B) && (joy & (BUTTON_LEFT | BUTTON_RIGHT))) { toss(side); return; }
        if (joyNew & BUTTON_B) { player.act = 14; move = M_KNEE; combo++; play_sound(g_cfg.sndShoot); }
        else if (!--holdT) { letGo(300); return; }
    } else if (player.act == 9) {
        u8 last = combo > 2;
        foe = held; hudDirty = 1;
        if (last) { combo = 0; letGo(800); }
        damage(t, max(d->damage, 1) + last);
        if (!held) return;
    }
    t->x = FX(midX(&player) + (player.left ? -24 : 24) - (SPR(t)->w >> 1));
    t->y = player.y + FX((s16)SPR(&player)->h - SPR(t)->h - 1);
    t->left = !player.left;
    t->timer = 3; t->act = 0; t->vx = 0; t->stun = 0;
}

static void playerBrawl(const ObjDef *d)
{
    const SpriteDef *s = SPR(&player);
    s16 vx = 0, vy = 0, x;
    u8 air, i, pow;
    lift(&player);
    air = player.z > 0;
    if (comboT) comboT--; else if (!held) combo = 0;
    if (tapT) tapT--;
    for (i = 0; i < nearCount; i++) {           /* somebody who is thrown knocks down the others */
        Actor *t = &actors[nearList[i]];
        u8 k;
        if (!t->on || t->dying || t->kind == K_BREAK || HELD(t) != 2) continue;
        for (k = 0; k < nearCount; k++) {
            Actor *o = &actors[nearList[k]];
            if (o != t && o->on && !o->dying && !o->inv && !HELD(o) && abs(midX(o) - midX(t)) < 26 && abs(footY(o) - footY(t)) < 14)
                strike(o, max(d->damage, 1), t->vx < 0, 800);
        }
    }
    if (player.stun) {
        if (held) letGo(0);
        dash = 0;
        player.stun--;
        moveX(&player, player.vx);
        player.vx -= player.vx >> 3;
        setAnim(&player, AN_JUMP);
    } else {
        if (held) holding(d);
        pow = d->flags & F_SHOOTS ? (joy & BUTTON_B) && (joyNew & BUTTON_C) : (joyNew & BUTTON_A) != 0;
        if (pow && !duel && !air && (!player.act || move == M_PUNCH) && game.hp > 1) {      /* hits all around, and costs strength if it hits */
            if (held) letGo(0);
            player.act = 28; move = M_SPECIAL; holdT = 0;
            player.inv = max(player.inv, 30);
            play_sound(g_cfg.sndShoot);
        }
        if ((!player.act || air) && !held) {
            if (joyNew & (BUTTON_LEFT | BUTTON_RIGHT)) {        /* twice the same way: run */
                u8 way = joyNew & BUTTON_LEFT ? 1 : 2;
                dash = tapT && (tapT & 1) == (way & 1) && !air ? way : 0;
                tapT = 24 + (way & 1);
            }
            if (dash && !(joy & (dash == 1 ? BUTTON_LEFT : BUTTON_RIGHT))) dash = 0;
            if (joy & BUTTON_LEFT) vx = -d->speed;
            if (joy & BUTTON_RIGHT) vx = d->speed;
            if (dash) vx += vx >> 1;
            if (!air) {
                if (joy & BUTTON_UP) vy = -(d->speed - (d->speed >> 2));
                if (joy & BUTTON_DOWN) vy = d->speed - (d->speed >> 2);
            }
            if (vx && !player.act) player.left = vx < 0;
            moveX(&player, vx);
            moveY(&player, vy);
        } else if (player.act > 5 && move == M_DASH) moveX(&player, player.left ? -(d->speed * 2) : d->speed * 2);
        if (!held && !air && !player.act && (joyNew & (BUTTON_C | (duel && !(d->flags & F_SHOOTS) ? BUTTON_A : 0)))) {
            player.vz = -d->jump;
            play_sound(g_cfg.sndJump);
        }
        if (!held && (joyNew & BUTTON_B) && !player.act) {
            player.act = dash && !air ? 20 : 15;
            move = dash && !air ? M_DASH : M_PUNCH;
            dash = 0;
            if (comboT) combo++; else combo = 0;
            comboT = 34;
            play_sound(g_cfg.sndShoot);
        }
        if (move == M_SPECIAL ? player.act == 22 || player.act == 9 : player.act == 11 && move != M_KNEE) {
            u8 hard = combo >= 2 || air || move != M_PUNCH;
            for (i = 0; i < nearCount; i++) {
                Actor *t = &actors[nearList[i]];
                u8 left = player.left;
                if (!t->on || t->dying || t->inv) continue;
                if (move == M_SPECIAL) {
                    if (abs(midX(t) - midX(&player)) > (s16)(s->w >> 1) + 26 || abs(footY(t) - footY(&player)) > 20) continue;
                    left = midX(t) < midX(&player);
                    if (!holdT) { holdT = 1; if (game.hp > 1) game.hp--; hudDirty = 1; }
                } else if (!inReach(&player, t, (s->w >> 1) + 18)) continue;
                strike(t, max(d->damage, 1) + (hard ? 1 : 0), left, hard ? 800 : 350);
            }
            if (combo >= 2) combo = comboT = 0;
        }
        if (vx && !air && !player.act && !duel && !held) for (i = 0; i < nearCount; i++) {     /* walk into somebody: hold on */
            Actor *t = &actors[nearList[i]];
            s16 dx = midX(t) - midX(&player);
            if (!t->on || t->dying || t->kind == K_BREAK || t->kind == K_BOSS || t->z || (t->act && t->act < 16) || HELD(t) || DEF(t)->hp >= TOO_HEAVY) continue;
            if ((vx < 0) != (dx < 0) || abs(dx) > 34 || abs(footY(t) - footY(&player)) > 7) continue;
            held = nearList[i]; foe = held; hudDirty = 1;
            holdT = 80; combo = 0; dash = 0;
            t->brain = (t->brain & 4) | 1; t->timer = 3; t->act = 0;
            vx = 0;
            break;
        }
        if (d->flags & F_SHOOTS) { if (!held) playerShoot(d, BUTTON_A); }
        else if (shootWait) shootWait--;
        if (player.act) {
            player.act--;
            if (move == M_SPECIAL && !(player.act & 3)) player.left ^= 1;
            setAnim(&player, AN_ATTACK);
        } else {
            move = M_PUNCH;
            setAnim(&player, air ? AN_JUMP : vx || vy ? dash && s->len[AN_RUN] ? AN_RUN : AN_WALK : AN_STAND);
        }
    }
    x = PX(player.x);
    if (x < camX - 4) player.x = FX(camX - 4);
    if (x + s->w > camX + VIEW_W + 4) player.x = FX(camX + VIEW_W + 4 - s->w);
    animate(&player);
}

static void enemyBrawl(Actor *a, const ObjDef *d, u8 n)
{
    s16 dx = midX(&player) - midX(a), dy = footY(&player) - footY(a), v, keep;
    u8 moving = 0, wide = duel && SPR(a)->w > 64 ? SPR(a)->w - 64 : 0;     /* large fighters stand further apart */
    if (d->trick == E_BEHIND && !(a->brain & 4)) {      /* waits until the screen has come, then walks in behind the player */
        a->brain |= 4;
        if (camX > SPR(a)->w) { a->x = FX(camX - SPR(a)->w); dx = midX(&player) - midX(a); }
    }
    lift(a);
    if (HELD(a) == 1) {
        if (!a->timer || !--a->timer) { a->brain &= 4; a->timer = 30; }
        a->stun = 1; setAnim(a, AN_STAND); a->stun = 0;
        return;
    }
    if (HELD(a) == 2 && !a->z) {                        /* lands after a throw */
        a->brain &= 4; a->stun = 24; a->inv = 0;
        air.shake = max(air.shake, 6);
        foe = n; hudDirty = 1;
        damage(a, 3);
        if (a->dying) return;
    }
    if (a->stun || (duel && !a->hp)) {                  /* a beaten opponent stays down */
        if (a->stun) a->stun--;
        moveX(a, a->vx);
        if (HELD(a) != 2) a->vx -= a->vx >> 3;
        if (a->hp) setAnim(a, AN_JUMP); else beaten(a);
        return;
    }
    if (a->timer > 0) a->timer--;
    if (a->act) {
        a->act--;
        setAnim(a, a->act < 16 ? AN_ATTACK : AN_STAND);
        if (a->act == 12 && !player.dying && !player.inv && inReach(a, &player, (SPR(a)->w >> 1) + 18)) {
            u8 hp = game.hp;
            hurt_player(d->damage);
            if (game.hp != hp) { player.act = 0; knock(&player, a->left, d->damage > 1 ? 800 : 400); player.inv = 50; }
        }
        return;
    }
    if (a->kind == K_STAND && abs(dx) > (s16)d->range) { setAnim(a, AN_STAND); return; }
    a->left = dx < 0;
    keep = (a->timer > 30 && (n & 1) ? 74 : 26) + wide;  /* they do not all attack at once */
    v = d->speed;
    if (a->kind != K_STAND) {
        if (abs(dx) > keep + 4) { moveX(a, dx < 0 ? -v : v); moving = 1; }
        else if (abs(dx) < keep - 8) { moveX(a, dx < 0 ? v : -v); moving = 1; }
        v -= v >> 2;
        if (abs(dy) > 3) { moveY(a, dy < 0 ? -v : v); moving = 1; }
        else if (keep > 30 && (a->wave = (a->wave + 1) & 63) < 40) { moveY(a, n & 2 ? v : -v); moving = 1; }
    }
    if (!a->timer) {
        if (d->shot != NONE8 && d->rate) {
            if (abs(dy) < 14 && abs(dx) > 50) { shoot(a, K_ENEMYSHOT); a->timer = d->rate; return; }
        }
        if (abs(dx) < 36 + wide && abs(dy) < 9) { a->act = 32; a->timer = 45 + (random() & 63); return; }
    }
    setAnim(a, moving ? AN_WALK : AN_STAND);
}

/* ------------------------------------------------------------ racing */
static u8 roadAt(s16 x, s16 y)
{
    u8 t = rawType(x >> 4, y >> 4);
    return t == TT_EMPTY || t == TT_GOAL || t == TT_ICE || t == TT_BOOST;
}

static u8 racePlace(void)
{
    u8 i, n = 1 + carsHome;
    for (i = 1; i < FIRST_SHOT; i++)
        if (actors[i].on && actors[i].kind == K_CAR && !actors[i].act && actors[i].y < player.y) n++;
    return n;
}

static void finishRace(u8 p)
{
    char b[24] = "YOU FINISHED NUMBER 0";
    if (lv->flags & LF_BONUS) {                 /* nothing to lose here */
        if (game.coins - bonusFrom >= lv->need) {
            game.lives = min(game.lives + 1, 99); hudDirty = 1;
            add_score(5000);
            wonLevel("WELL DONE! ONE EXTRA LIFE");
        } else wonLevel("BETTER LUCK NEXT TIME");
        return;
    }
    b[20] = '0' + min(p, 9);
    if (p <= lv->need) { add_score(1000 / p); wonLevel(b); }
    else lostTry(b);
}

static void playerRace(const ObjDef *d)
{
    s16 v = -player.vy, top = d->speed, want = 0, side;
    u8 t = rawType(midX(&player) >> 4, (footY(&player) - 12) >> 4), p;
    if (countdown) return;
    if (t == TT_BOOST) { if (!boost) play_sound(g_cfg.sndShoot); boost = 50; }
    if (boost) { boost--; top += top >> 1; v += 40; }
    else if (t == TT_SLOW) top = top / 3;
    if (t == TT_HAZARD && !player.act && !player.inv) { player.act = 40; player.inv = 80; v >>= 1; play_sound(g_cfg.sndHurt); }
    if (joy & (BUTTON_A | BUTTON_C | BUTTON_UP)) v += (d->speed >> 6) + 4;
    else v -= 10;
    if (joy & (BUTTON_B | BUTTON_DOWN)) v -= 44;
    if (v > top) v = max(v - 60, top);
    if (v < 0) v = 0;
    side = 100 + (min(v, 768) >> 1);
    if (!player.act) {
        if (joy & BUTTON_LEFT) want = -side;
        if (joy & BUTTON_RIGHT) want = side;
    }
    if (want) player.left = want < 0;
    player.vx = towards(player.vx, want, t == TT_ICE ? 10 : 60);
    if (moveX(&player, player.vx)) { player.vx = -player.vx; v -= v >> 3; }
    if (moveY(&player, -v)) v = 0;
    player.vy = -v;
    if (player.act) { player.act--; player.left = (player.act >> 2) & 1; }
    setAnim(&player, player.act || want ? AN_ATTACK : AN_WALK);
    if (v) animate(&player);
    p = racePlace();
    if (p != place_) { place_ = p; hudDirty = 1; }
    if ((game.frames & 7) == 0) hudDirty = 1;
    if ((t == TT_GOAL || PX(player.y) < 24) && nextState == ST_PLAY) finishRace(p);         /* the top edge ends the race beside the road too */
}

static void car(Actor *a, const ObjDef *d)
{
    s16 x = midX(a), y = footY(a) - 12, v = -a->vy, top = d->speed, want = 0, i, gap;
    if (countdown || a->act) return;
    gap = PX(player.y - a->y);                  /* > 0: ahead of the player */
    if (gap > 170) top -= top >> 2;
    else if (gap < -120) top += top >> 3;
    if (rawType(x >> 4, y >> 4) == TT_SLOW) top >>= 1;
    if (!roadAt(x, y - 56) || !roadAt(x - 8, y - 40) || !roadAt(x + 8, y - 40)) {
        for (i = 16; i < 176; i += 16) {
            if (roadAt(x - i, y - 56) && roadAt(x - i - 8, y - 56)) { want = -300; break; }
            if (roadAt(x + i, y - 56) && roadAt(x + i + 8, y - 56)) { want = 300; break; }
        }
    }
    a->vx = towards(a->vx, want, 50);
    if (want) a->left = want < 0;
    v = towards(v, top, 14);
    if (moveX(a, a->vx)) a->vx = 0;
    if (moveY(a, -v)) v = 0;
    a->vy = -v;
    setAnim(a, want ? AN_ATTACK : AN_WALK);
    if (rawType(x >> 4, y >> 4) == TT_GOAL) { a->act = 1; a->hidden = 1; carsHome++; }
}

static void bump(Actor *a)                      /* two cars touch */
{
    u8 left = midX(a) < midX(&player);
    s16 v = player.vy;
    player.vx = left ? 420 : -420;
    a->vx = left ? -420 : 420;
    if (player.y > a->y) { player.vy = a->vy + 60; a->vy = v; } else a->vy = 0;
    if (player.vy > 0) player.vy = 0;
    if (!a->inv) { a->inv = 20; play_sound(g_cfg.sndHit); }
}

/* ------------------------------------------------------------ sports */
static u8 teamOf(u8 i) { return actors[i].kind == K_RIVAL; }

static void kick(u8 i, s16 vx, s16 vy)
{
    Actor *b = &actors[ball];
    owner = NONE8;
    b->vx = vx; b->vy = vy;
    lastKick = i; kickT = 16;
    actors[i].act = 10;
    play_sound(g_cfg.sndShoot);
}

static void kickAt(u8 i, s16 x, s16 y, s16 power)
{
    s16 dx = x - midX(&actors[ball]), dy = y - footY(&actors[ball]);
    s16 m = max(abs(dx), abs(dy)) + (min(abs(dx), abs(dy)) >> 1);
    if (!m) m = 1;
    kick(i, divs((s32)dx * power, m), divs((s32)dy * power, m));
}

static void swapWith(u8 i)                      /* the player takes over a team mate */
{
    Actor *a = &actors[i], *p = &player;
    s32 l; s16 w; u8 b;
#define SWAP(t, f) t = a->f; a->f = p->f; p->f = t
    SWAP(l, x); SWAP(l, y); SWAP(w, vx); SWAP(w, vy); SWAP(w, homeX); SWAP(w, homeY); SWAP(b, left); SWAP(b, face);
#undef SWAP
    if (owner == i) owner = 0; else if (owner == 0) owner = i;
    if (lastKick == i) lastKick = 0; else if (lastKick == 0) lastKick = i;
}

static u8 nearestTo(s16 x, s16 y, u8 kind, u8 skip)
{
    u8 i, k, best = NONE8;
    s16 bd = 32000;
    for (k = 0; k < listN; k++) {
        Actor *a = &actors[i = list[k]];
        s16 q;
        if (!i || a->kind != kind || !a->on || a->brain || i == skip) continue;
        q = abs(midX(a) - x) + abs(footY(a) - y);
        if (q < bd) { bd = q; best = i; }
    }
    return best;
}

static void takeBall(u8 i)
{
    Actor *a = &actors[i], *b = &actors[ball];
    if (owner == i || (kickT && (lastKick == i || owner != NONE8))) return;
    if (abs(midX(a) - midX(b)) > 13 || abs(footY(a) - 3 - footY(b)) > 11) return;
    if (owner != NONE8 && (teamOf(owner) == teamOf(i) || (random() & 31))) return;
    if (owner != NONE8) actors[owner].stun = 45;            /* the one who lost the ball stumbles */
    owner = i; kickT = 40;
    if (i && a->kind == K_MATE && !a->brain) swapWith(i);
}

static void runTo(Actor *a, s16 x, s16 y, s16 sp)
{
    s16 dx = x - midX(a), dy = y - footY(a), wx = 0, wy = 0;
    u8 ice = rawType(midX(a) >> 4, (footY(a) - 4) >> 4) == TT_ICE;
    if (a->stun) { a->stun--; sp >>= 2; }
    if (abs(dx) > 4 && abs(dy) > 4) sp -= sp >> 2;
    if (abs(dx) > 3) wx = dx < 0 ? -sp : sp;
    if (abs(dy) > 3) wy = dy < 0 ? -sp : sp;
    a->vx = towards(a->vx, wx, ice ? 14 : 60);
    a->vy = towards(a->vy, wy, ice ? 14 : 60);
    if (moveX(a, a->vx)) a->vx = 0;
    if (moveY(a, a->vy)) a->vy = 0;
    if (wx) { a->left = wx < 0; a->face = 0; } else if (wy) a->face = wy < 0 ? 1 : 2;
    if (a->act) { a->act--; setAnim(a, AN_ATTACK); }
    else setAnim(a, wx || wy ? (a->face ? AN_UP - 1 + a->face : AN_WALK) : AN_STAND);
}

static void playerSport(const ObjDef *d)
{
    s16 sp = d->speed, wx = 0, wy = 0;
    if (joy & BUTTON_LEFT) wx = -1;
    if (joy & BUTTON_RIGHT) wx = 1;
    if (joy & BUTTON_UP) wy = -1;
    if (joy & BUTTON_DOWN) wy = 1;
    if (owner == 0) sp -= sp >> 3;
    if (shootWait) { shootWait--; if (shootWait > 20) sp += sp >> 1; }
    if (owner == 0 && ball) {
        s16 power = d->shotSpeed;
        if (joyNew & BUTTON_B) {
            if (wx >= 0) kickAt(0, goalX[1], goalMid + wy * 20, power);
            else kick(0, -power, wy * power);
        } else if (joyNew & (BUTTON_A | BUTTON_C)) {
            u8 m = nearestTo(midX(&player) + wx * 90 + (wx || wy ? 0 : 60), footY(&player) + wy * 80, K_MATE, NONE8);
            if (m != NONE8) kickAt(0, midX(&actors[m]), footY(&actors[m]), power - (power >> 2));
        }
    } else {
        if ((joyNew & BUTTON_B) && !shootWait) shootWait = 34;      /* a short sprint to win the ball */
        if ((joyNew & (BUTTON_A | BUTTON_C)) && ball) {
            u8 m = nearestTo(midX(&actors[ball]), footY(&actors[ball]), K_MATE, NONE8);
            if (m != NONE8) swapWith(m);
        }
    }
    runTo(&player, midX(&player) + wx * 40, footY(&player) + wy * 40, sp);
    animate(&player);
    if (ball) takeBall(0);
}

static void rivalPad(Actor *a, const ObjDef *d, u8 i)   /* the second player plays for the other team */
{
    s16 sp = d->speed, wx = 0, wy = 0;
    if (joy2 & BUTTON_LEFT) wx = -1;
    if (joy2 & BUTTON_RIGHT) wx = 1;
    if (joy2 & BUTTON_UP) wy = -1;
    if (joy2 & BUTTON_DOWN) wy = 1;
    if (a->timer > 0) { a->timer--; if (a->timer > 20) sp += sp >> 1; }
    if (owner == i) {
        s16 power = d->shotSpeed;
        sp -= sp >> 3;
        if (joy2New & BUTTON_B) {
            if (wx <= 0) kickAt(i, goalX[0], goalMid + wy * 20, power);
            else kick(i, power, wy * power);
        } else if (joy2New & (BUTTON_A | BUTTON_C)) {
            u8 m = nearestTo(midX(a) + wx * 90 - (wx || wy ? 0 : 60), footY(a) + wy * 80, K_RIVAL, i);
            if (m != NONE8) kickAt(i, midX(&actors[m]), footY(&actors[m]), power - (power >> 2));
        }
    } else if ((joy2New & BUTTON_B) && a->timer <= 0) a->timer = 34;
    runTo(a, midX(a) + wx * 40, footY(a) + wy * 40, sp);
    takeBall(i);
}

static void athlete(Actor *a, const ObjDef *d, u8 i)
{
    Actor *b = &actors[ball];
    s16 bx, by, x, y;
    u8 rival = a->kind == K_RIVAL;
    if (!ball) return;
    bx = midX(b); by = footY(b);
    if (rival && versus && !a->brain && i == (owner != NONE8 && teamOf(owner) && !actors[owner].brain ? owner : chaser[1])) { rivalPad(a, d, i); return; }
    if (owner == i) {
        s16 gx = goalX[rival ? 0 : 1];
        if (a->brain) {                         /* the keeper throws it out */
            if (++a->wave > 30) { a->wave = 0; kickAt(i, (goalX[0] + goalX[1]) >> 1, goalMid + (s16)(random() & 127) - 64, d->shotSpeed); }
            return;
        }
        if (abs(gx - midX(a)) < 120 && !kickT && (random() & 31) == 0)
            kickAt(i, gx, goalMid + (s16)(random() & 63) - 32, d->shotSpeed);
        else {
            x = gx; y = goalMid + (abs(gx - midX(a)) > 110 ? (a->homeY > goalMid ? 40 : -40) : 0);
            runTo(a, x, y, d->speed - (d->speed >> 3));
        }
        return;
    }
    if (a->brain) { x = a->homeX + (SPR(a)->w >> 1); y = clamp(by, goalTop + 8, goalBottom + 4); }
    else if (i == chaser[rival]) { x = bx; y = by; }
    else {
        x = a->homeX + (SPR(a)->w >> 1) + ((bx - ((goalX[0] + goalX[1]) >> 1)) >> 1);
        y = a->homeY + SPR(a)->h + ((by - goalMid) >> 2);
    }
    runTo(a, x, y, d->speed);
    takeBall(i);
}

static void sportReset(void)
{
    u8 i;
    for (i = 0; i < FIRST_SHOT; i++) {
        Actor *a = &actors[i];
        if (!a->on) continue;
        a->x = FX(a->homeX); a->y = FX(a->homeY); a->vx = a->vy = 0; a->act = 0; a->wave = 0; a->stun = 0;
    }
    owner = NONE8; kickT = 0; lastKick = NONE8;
}

static void sportInit(void)
{
    u16 x, y;
    u8 i, seen = 0;
    ball = 0;
    goals[0] = goals[1] = 0;
    goalX[0] = 16; goalX[1] = (lv->w << 4) - 16;
    goalTop = 0; goalBottom = lv->h << 4;
    for (y = 0; y < lv->h; y++) for (x = 0; x < lv->w; x++)
        if (rawType(x, y) == TT_GOAL) {
            if (!seen) goalTop = y << 4;
            seen = 1;
            goalBottom = (y << 4) + 15;
        }
    goalMid = (goalTop + goalBottom) >> 1;
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *a = &actors[i];
        if (!a->on) continue;
        if (a->kind == K_BALL) ball = i;
        if (a->kind == K_MATE) a->brain = a->homeX < 72;
        if (a->kind == K_RIVAL) a->brain = a->homeX + 72 > (s16)(lv->w << 4) - SPR(a)->w;
    }
    player.left = 0;
    owner = lastKick = NONE8;
}

static void matchOver(void)
{
    if (goals[0] > goals[1]) { add_score(500 * (goals[0] - goals[1])); wonLevel("YOU WIN THE MATCH!"); }
    else lostTry("YOU LOST THE MATCH");
}

static void sportFrame(void)                    /* the ball, goals and the clock */
{
    Actor *b = &actors[ball];
    s16 x, y;
    if (!ball || nextState != ST_PLAY) return;
    if (kickT) kickT--;
    if ((game.frames & 3) == 0) {               /* the teams take turns, so no single frame gets heavy */
        u8 rival = (game.frames >> 2) & 1;
        chaser[rival] = nearestTo(midX(b), footY(b), rival ? K_RIVAL : K_MATE, NONE8);
        if (owner != NONE8 && !teamOf(owner)) chaser[0] = NONE8;    /* spread out when we have the ball */
    }
    if (owner != NONE8) {
        Actor *o = &actors[owner];
        x = midX(o) - (SPR(b)->w >> 1) + (o->face ? 0 : o->left ? -10 : 10);
        y = footY(o) - SPR(b)->h + (o->face == 1 ? -8 : o->face == 2 ? 5 : 1);
        b->x = FX(x); b->y = FX(y);
        b->vx = o->vx; b->vy = o->vy;
        if (rawType(midX(b) >> 4, (footY(b) - 4) >> 4) == TT_SOLID) { b->x = FX(midX(o) - (SPR(b)->w >> 1)); b->y = FX(footY(o) - SPR(b)->h); }
    } else {
        u8 slide = rawType(midX(b) >> 4, footY(b) >> 4) == TT_ICE ? 8 : 6;
        if (moveX(b, b->vx)) b->vx = -(b->vx - (b->vx >> 2));
        if (moveY(b, b->vy)) b->vy = -(b->vy - (b->vy >> 2));
        b->vx -= b->vx >> slide; b->vy -= b->vy >> slide;
        if (abs(b->vx) < 40 && abs(b->vy) < 40) b->vx = b->vy = 0;
    }
    if (b->vx || b->vy) animate(b);
    if (rawType(midX(b) >> 4, (footY(b) - 4) >> 4) == TT_GOAL) {
        u8 ours = midX(b) > (s16)(lv->w << 3);
        goals[ours ? 0 : 1]++;
        hudDirty = 1;
        play_sound(ours ? g_cfg.sndGoal : g_cfg.sndHurt);
        banner(ours ? "GOAL!" : "THE OTHER TEAM SCORES", 80);
        if (goals[0] >= lv->need || goals[1] >= lv->need) { matchOver(); return; }
        if (lv->time && game.seconds >= lv->time) { matchOver(); return; }
        sportReset();
    }
}

/* ------------------------------------------------------------ one against one */
static void brawlPad(Actor *a, const ObjDef *d)         /* the opponent, moved by the second player */
{
    s16 vx = 0, vy = 0, x;
    u8 air, hard;
    lift(a);
    air = a->z > 0;
    if (a->timer > 0) a->timer--; else a->near2 = 0;
    if (a->stun || !a->hp) {
        if (a->stun) a->stun--;
        moveX(a, a->vx);
        a->vx -= a->vx >> 3;
        if (a->hp) setAnim(a, AN_JUMP); else beaten(a);
        return;
    }
    if (!a->act || air) {
        if (joy2 & BUTTON_LEFT) vx = -d->speed;
        if (joy2 & BUTTON_RIGHT) vx = d->speed;
        if (!air) {
            if (joy2 & BUTTON_UP) vy = -(d->speed - (d->speed >> 2));
            if (joy2 & BUTTON_DOWN) vy = d->speed - (d->speed >> 2);
        }
        if (vx && !a->act) a->left = vx < 0;
        moveX(a, vx); moveY(a, vy);
    }
    if (!air && !a->act && (joy2New & (BUTTON_C | (d->shot != NONE8 ? 0 : BUTTON_A)))) { a->vz = d->jump ? -d->jump : 900; play_sound(g_cfg.sndJump); }
    if (d->shot != NONE8 && (joy2New & BUTTON_A) && !a->act && !a->wave) { shoot(a, K_ENEMYSHOT); a->act = 15; a->wave = max(d->rate, 20); }
    if (a->wave) a->wave--;
    if ((joy2New & BUTTON_B) && !a->act) {
        a->act = 15;
        a->near2 = a->timer ? a->near2 + 1 : 0;
        a->timer = 34;
        play_sound(g_cfg.sndShoot);
    }
    if (a->act == 11 && !player.dying && !player.inv && inReach(a, &player, (SPR(a)->w >> 1) + 18)) {
        u8 hp = game.hp;
        hard = a->near2 >= 2 || air;
        hurt_player(max(d->damage, 1) + hard);
        if (game.hp != hp) { player.act = 0; knock(&player, a->left, hard ? 800 : 350); player.inv = 12; }
        if (a->near2 >= 2) a->near2 = a->timer = 0;
    }
    if (a->act) { a->act--; setAnim(a, AN_ATTACK); }
    else setAnim(a, air ? AN_JUMP : vx || vy ? AN_WALK : AN_STAND);
    x = PX(a->x);
    if (x < camX - 4) a->x = FX(camX - 4);
    if (x + SPR(a)->w > camX + VIEW_W + 4) a->x = FX(camX + VIEW_W + 4 - SPR(a)->w);
}

static void duelInit(void)
{
    u8 i;
    duel = roundWait = rounds[0] = rounds[1] = 0;
    if (!(lv->flags & LF_DUEL) || lv->mode != MODE_BRAWL) return;
    for (i = 1; i < FIRST_SHOT && !duel; i++) if (actors[i].on && FOE(&actors[i])) duel = i;
    game.hp = game.maxHp;
}

static void roundOver(u8 who)                   /* 0: the player won it, 1: the opponent */
{
    Actor *a = who ? &player : &actors[duel];
    if (roundWait) return;
    rounds[who]++;
    roundWait = 100; hudDirty = 1;
    play_sound(who ? g_cfg.sndHurt : g_cfg.sndHit);
    a->act = 0; knock(a, midX(a) < midX(who ? &actors[duel] : &player), 900);
    a->stun = 100;
}

static void versusFrame(void)
{
    Actor *a = &actors[duel];
    if (!versus && joy2New && (duel || lv->mode == MODE_SPORT)) {
        versus = 1; hudDirty = 1; labels = 0;
        play_sound(g_cfg.sndSelect);
        banner("PLAYER 2 JOINS", 50);
    }
    if (!duel || nextState != ST_PLAY) return;
    if (!player.act && !player.stun && !player.z) player.left = midX(a) < midX(&player);        /* face each other */
    if (versus && !a->act && !a->stun && !a->z) a->left = midX(&player) < midX(a);
    if (!roundWait) return;
    joy = joyNew = joy2 = joy2New = 0;
    if (a->timer < 60) a->timer = 60;
    if (--roundWait) return;
    if (rounds[0] >= 2) { add_score(DEF(a)->points); wonLevel(versus ? "PLAYER 1 WINS THE FIGHT" : "YOU WIN THE FIGHT!"); return; }
    if (rounds[1] >= 2) {
        if (versus) { play_sound(g_cfg.sndGoal); banner("PLAYER 2 WINS THE FIGHT", 120); go_to_level(game.level); }
        else lostTry("YOU LOSE THE FIGHT");
        return;
    }
    player.x = FX(player.homeX); player.y = FX(player.homeY); a->x = FX(a->homeX); a->y = FX(a->homeY);
    player.stun = player.act = a->stun = a->act = 0;
    player.z = a->z = 0; player.vz = a->vz = 0;
    a->hp = DEF(a)->hp; game.hp = game.maxHp; game.seconds = 0; hudDirty = 1;
    setAnim(a, AN_STAND);
    drawSprites();
    banner(rounds[0] + rounds[1] > 1 ? "LAST ROUND" : "ROUND 2", 60);
}

/* ------------------------------------------------------------ blocks to push */
static void pushBlock(Actor *o, s16 dx, s16 dy)
{
    s16 tx, ty;
    u8 i;
    if (o->vx || o->vy) return;
    if (needsTool(o)) { toolMissing(o); return; }
    pushHeld = 2;
    if (++pushT < 10) return;
    pushT = 0;
    tx = (PX(o->x) >> 4) + dx; ty = (PX(o->y) >> 4) + dy;
    if (tileType(tx, ty) != TT_EMPTY && tileType(tx, ty) != TT_GOAL) return;
    for (i = 0; i < doorCount; i++) {
        Actor *e = &actors[doors[i]];
        if (e->on && !e->hidden && e != o && (PX(e->x) + 8) >> 4 == tx && (PX(e->y) + 8) >> 4 == ty) return;
    }
    o->vx = dx * 256; o->vy = dy * 256; o->timer = 16;
    pushes = min(pushes + 1, 999);
    play_sound(DEF(o)->sound);
}

static void blockFrame(Actor *a)
{
    if (!a->vx && !a->vy) return;
    a->x += a->vx; a->y += a->vy;
    if (!--a->timer) { a->vx = a->vy = 0; solveCheck = 1; hudDirty = 1; }
}

static void checkSolved(void)
{
    u8 i, k, spots = 0;
    solveCheck = 0;
    for (i = 1; i < FIRST_SHOT; i++) {
        Actor *s = &actors[i];
        u8 full = 0;
        if (!s->on || s->kind != K_SPOT) continue;
        spots++;
        for (k = 1; k < FIRST_SHOT && !full; k++) {
            Actor *b = &actors[k];
            if (b->on && b->kind == K_BLOCK && abs(PX(b->x - s->x)) < 8 && abs(PX(b->y - s->y)) < 8) full = 1;
        }
        s->act = full;
        if (!full) spots = 100;
    }
    if (!spots || spots >= 100) return;
    for (i = 0; i < g_ruleCount; i++)
        if (g_rules[i].trig == T_SOLVED && (g_rules[i].level == NONE8 || g_rules[i].level == game.level)) {
            fire(T_SOLVED, NONE8);
            return;
        }
    wonLevel("SOLVED!");
}
