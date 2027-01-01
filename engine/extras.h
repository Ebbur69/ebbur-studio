/* Ebbur Studio engine - bosses, the second player, the world map and the cartridge's memory */

/* ------------------------------------------------------------ effects */
static void effect(s16 x, s16 y)                /* a puff that hurts nobody, centred on a point */
{
    const SpriteDef *s = &g_sprites[g_cfg.boom];
    u8 i;
    if (g_cfg.boom == NONE8) return;
    for (i = FIRST_SHOT; i < MAX_ACTORS; i++) if (!actors[i].on) {
        Actor *b = &actors[i];
        memset(b, 0, sizeof(Actor));
        b->on = 1; b->kind = K_FX; b->sprite = g_cfg.boom;
        b->x = FX(x - (s->w >> 1)); b->y = FX(y - (s->h >> 1));
        b->timer = s->len[0] * s->speed;
        b->homeY = y;
        shotCount = 1;
        return;
    }
}

static void setFree(const Actor *a, u8 sprite, u8 n)     /* number n flies out of something that opened */
{
    static const s16 out[8] = { 300, -340, 170, -200, 420, -110, 250, -430 }, up[8] = { -250, -300, -400, -200, -170, -430, -330, -240 };
    const SpriteDef *s = &g_sprites[sprite];
    u8 i, k = n;
    n &= 7;
    while (k && !s->len[k]) k--;                    /* Stand, Walk, Jump … are the different ones */
    for (i = FIRST_SHOT; i < MAX_ACTORS; i++) if (!actors[i].on) {
        Actor *b = &actors[i];
        memset(b, 0, sizeof(Actor));
        b->on = 1; b->kind = K_FX; b->sprite = sprite; b->obj = a->obj;
        b->x = a->x + FX(((SPR(a)->w - s->w) >> 1) + (n * 5 & 15) - 7); b->y = a->y + FX((SPR(a)->h >> 1) - s->h + 8);
        b->vx = out[n]; b->vy = up[n];
        b->left = out[n] < 0;
        b->anim = k; b->act = n + 1;
        if (s->len[k]) b->frame = modu(n, s->len[k]);
        b->timer = 200;
        shotCount = 1;
        return;
    }
}

/* ------------------------------------------------------------ pieces of a course */
static u8 smash(Actor *o)               /* the player runs into a block that can break: 1 = it stops the player, 2 = straight through */
{
    u8 fast = lv->mode == MODE_PLATFORM && (DEF(&player)->flags & F_MOMENTUM) && BALL;
    if (useTool(o) || lv->mode != MODE_PLATFORM || o->inv) return 1;
    if (bladeBlock(o) || DEF(o)->trick) return 1;
    if (air.spinJ && goY > 0 && !goX) { damage(o, 1); air.spinJ = 2; return 1; }        /* a spin jump goes through the floor */
    if (goY < 0 && !goX) { damage(o, 1); return 1; }                    /* from below */
    if (goY > 0 && !player.ground && fast && PX(player.y) + (SPR(&player)->h >> 1) < PX(o->y) + 4) {
        damage(o, 1);
        player.vy = -768; player.stun = 1;
        return 2;
    }
    if (player.ground && fast && abs(gsp) > 1150) { damage(o, 9); return 2; }
    return 1;
}

static s16 midX(const Actor *a), midY(const Actor *a);
static void bumper(Actor *a, const ObjDef *d)
{
    s16 dx = midX(&player) - midX(a), dy = PX(player.y) + (SPR(&player)->h >> 1) - PX(a->y) - (SPR(a)->h >> 1);
    s16 ax = abs(dx), ay = abs(dy), len = max(ax, ay) + ((min(ax, ay) * 3) >> 3), v = d->speed ? d->speed : 1792;
    if (a->act > 6 || lv->mode == MODE_RACE || lv->mode == MODE_BRAWL) return;
    if (!len) { dy = -1; len = 1; }
    player.vx = divs((s32)dx * v, len);
    player.vy = divs((s32)dy * v, len);
    if (lv->mode == MODE_PLATFORM) { player.wave = 1; player.ground = 0; player.stun = 1; coyote = 0; player.ride = NONE8; }
    else { moveX(&player, player.vx); moveY(&player, player.vy); }
    a->act = 10;
    add_score(d->points);
    play_sound(d->sound);
    fire(T_TOUCH, a->obj);
    if (d->trick && a->hp && !--a->hp) { effect(midX(a), midY(a)); remove_actor(a); }
}

static void hold(Actor *a);
static s16 boardVx;                              /* the speed the player had when stepping on a springboard */
static void springPush(Actor *a, const ObjDef *d)
{
    u8 mom = (DEF(&player)->flags & F_MOMENTUM) != 0;
    if (lv->mode != MODE_PLATFORM || a->act > 4) return;
    if (d->jump && !(player.vy > 0 || (player.ground && mom))) return;
    if (d->trick == 2 && (player.ground || bodyY() + (SPR(&player)->bh >> 1) > PX(a->y) + SPR(a)->by + 16)) return;    /* a springboard: only from above */
    if (d->trick) { if (!air.held && !a->act) { boardVx = player.ground && mom ? gsp : player.vx; hold(a); air.heldT = 0; } return; }
    if (d->speed) {
        player.left = d->speed < 0;
        player.vx = d->speed;
        pushed = 16;
        if (mom && player.ground && !d->jump) { gsp = d->speed; seenVx = player.vx; locked = 16; }
    }
    if (d->jump) { player.vy = d->jump; player.wave = 1; player.ground = 0; coyote = 0; player.ride = NONE8; }
    a->act = 10;
    play_sound(d->sound);
    fire(T_TOUCH, a->obj);
}

/* ------------------------------------------------------------ bosses */
static s16 bodyX(void), bodyY(void), midY(const Actor *a);

#define ORBS 3
#define ORBITING(a) ((a)->kind == K_BOSS ? (a)->brain == 2 && DEF(a)->stepCount && (DEF(a)->steps[(a)->wave].act == B_SPIN || DEF(a)->steps[(a)->wave].act == B_CHAIN) \
    : lv->mode == MODE_PLATFORM && (a)->kind >= K_STAND && (a)->kind <= K_CHASE && DEF(a)->trick == E_ORBIT)
static void orbAt(const Actor *a, u8 k, s16 *x, s16 *y)      /* the pieces that circle an enemy or a boss */
{
    u8 big = a->kind == K_BOSS;
    u16 t = (game.frames * (big ? 7 : 9) + k * 341) & 1023;
    s16 r = big ? min((SPR(a)->w >> 1) + 16, 62) : 28;
    if (big && DEF(a)->steps[a->wave].act == B_CHAIN) { t = (game.frames * 9) & 1023; r = 34 + k * 17; }       /* all in a row */
    *x = midX(a) + ((cosFix16(t) * r) >> 6);
    *y = PX(a->y) + (SPR(a)->h >> 1) + ((sinFix16(t) * r) >> 6);
}

static void orbHits(const Actor *a, const ObjDef *d)
{
    u8 k;
    if (player.dying) return;
    for (k = 0; k < ORBS; k++) {
        s16 x, y;
        orbAt(a, k, &x, &y);
        if (abs(bodyX() - x) < 12 && abs(bodyY() - y) < 18) hurt_player(max(d->damage, 1));
    }
}

static void bossShot(Actor *a, s16 vx, s16 vy)
{
    Actor *b = shoot(a, K_ENEMYSHOT);
    if (b) { b->vx = vx; b->vy = vy; }
}

static void slam(Actor *a, const ObjDef *d)          /* a wave runs both ways along the ground */
{
    u8 k;
    for (k = 0; k < 2; k++) {
        Actor *b = shoot(a, K_ENEMYSHOT);
        effect(midX(a) + (k ? 24 : -24), footY(a));
        if (!b) continue;
        b->vx = k ? d->shotSpeed : -d->shotSpeed; b->vy = 0;
        b->y = FX(footY(a) - SPR(b)->h - 1);
    }
    play_sound(d->sound);
}

#include "bossmoves.h"

static void boss(Actor *a, const ObjDef *d)
{
    u8 free_ = lv->mode != MODE_PLATFORM || (d->flags & F_FLIES), n = d->stepCount, half = a->hp <= (d->hp >> 1), begin = 0;
    s16 dx = midX(&player) - midX(a), dy = PX(player.y) + (SPR(&player)->h >> 1) - PX(a->y) - (SPR(a)->h >> 1), v = d->speed, vx = 0, vy = 0;
    const BossStep *s;
    if (!a->brain) {                            /* waits until it is seen */
        s16 x = midX(a) - camX;
        if (x < 0 || x > VIEW_W) return;
        a->brain = 1; bossNo = idx(a); hudDirty = 1; labels = 0;
        a->timer = 30; a->wave = n - 1; a->near2 = 0; begin = 0;
        if (lv->mode == MODE_PLATFORM && !lv->camera) maxCamX = clamp(midX(a) - VIEW_W / 2 + 32, camX, maxCamX);
        fire(T_TOUCH, a->obj);
    }
    a->timer--;
    if (half && (game.frames & 1)) a->timer--;  /* faster when it is hurt */
    if (a->timer <= 0 && (free_ || a->ground) && n) {
        if (a->brain != 3) a->wave = bossNext(a, d, half);
        if (a->brain != 3 && bossWarns(d, d->steps[a->wave].act)) {        /* stops and shivers first */
            a->brain = 3; a->timer = 36; a->hidden = 0;
            effect(midX(a), PX(a->y) - 6); play_sound(g_cfg.sndSelect);
        } else {
            a->timer = d->steps[a->wave].time;
            a->near2 = 0; a->brain = 2;         /* 1 until its first step, 3 while it warns */
            begin = 1;
        }
    }
    s = &d->steps[a->wave];
    if (half) v += v >> 2;
    if (a->act) a->act--;
    if (begin) { a->left = dx < 0; a->hidden = 0; }
    if (a->brain == 3) a->x += game.frames & 2 ? FX(1) : -FX(1);
    switch (n && a->brain != 3 ? s->act : B_WAIT) {
    case B_WALK:
        if (abs(dx) > 6) { a->left = dx < 0; vx = dx < 0 ? -v : v; }
        if (free_ && abs(dy) > 6) vy = dy < 0 ? -v : v;
        break;
    case B_HOVER:                               /* stays above the player */
        if (lv->mode == MODE_SHOOTER) { if (abs(dy) > 4) vy = dy < 0 ? -v : v; }
        else {
            if (abs(dx) > 6) vx = dx < 0 ? -v : v;
            if (free_ && lv->mode == MODE_PLATFORM && dy > 0 && dy < 80) vy = -400;
        }
        break;
    case B_JUMP:
        if (begin) {
            a->vy = d->jump ? d->jump : -1500;
            a->vx = clamp(dx * 5, -900, 900);
            a->ground = 0; a->homeY = PX(a->y);
        }
        if (free_) {                            /* a dive and back again */
            a->vy = a->timer > (s16)(s->time >> 1) ? 700 : -700;
            if (PX(a->y) <= a->homeY && a->vy < 0) a->vy = 0;
            vy = a->vy; vx = a->timer > (s16)(s->time >> 1) ? a->vx : 0;
        } else if (!a->ground) vx = a->vx;
        break;
    case B_CHARGE:
        if (begin) a->vx = dx < 0 ? -v * 3 : v * 3;
        if (lv->mode == MODE_SHOOTUP) vy = a->timer > (s16)(s->time >> 1) ? v * 3 : 0;
        else vx = a->vx;
        break;
    case B_SHOOT: case B_FAN: case B_RAIN:
        if (!free_ || s->act != B_RAIN) a->left = dx < 0;
        if (a->near2) a->near2--;
        else {
            a->near2 = max(s->arg, 6);
            if (s->act == B_SHOOT) {
                s16 m = max(max(abs(dx), abs(dy)), 1);
                bossShot(a, divs((s32)dx * d->shotSpeed, m), divs((s32)dy * d->shotSpeed, m));
            } else if (s->act == B_FAN) {
                s8 k;
                s16 p = d->shotSpeed;
                for (k = -2; k <= 2; k++) {
                    if (lv->mode == MODE_SHOOTUP || (lv->mode != MODE_SHOOTER && free_ && abs(dy) > abs(dx)))
                        bossShot(a, k * (p >> 2), dy < 0 ? -p : p);
                    else bossShot(a, a->left ? -p : p, k * (p >> 2) - (free_ ? 0 : p >> 2));
                }
            } else {
                Actor *b = shoot(a, K_ENEMYSHOT);
                if (b) { b->x = FX(camX + 8 + (random() % 300)); b->y = FX(camY - 8); b->vx = 0; b->vy = d->shotSpeed; }
            }
        }
        break;
    case B_BOLT:                                /* straight down, from right under it */
        if (abs(dx) > 6) vx = dx < 0 ? -(v >> 1) : v >> 1;
        if (free_ && dy > 0 && dy < 88) vy = -512;           /* up first, so there is room for it */
        if (a->near2) a->near2--;
        else { a->near2 = max(s->arg, 6); bossShot(a, 0, d->shotSpeed + (d->shotSpeed >> 1)); }
        break;
    case B_BEAM:                                /* to both sides at once, high and low by turns */
        if (a->near2) a->near2--;
        else {
            s8 k;
            s16 h = SPR(a)->h;
            a->near2 = max(s->arg, 6);
            for (k = 0; k < 2; k++) {
                Actor *b = shoot(a, K_ENEMYSHOT);
                if (!b) break;
                b->vx = k ? d->shotSpeed : -d->shotSpeed; b->vy = 0;
                b->y = a->y + FX(((a->timer / max(s->arg, 6)) & 1) ? h >> 2 : h - 14) - FX(SPR(b)->h >> 1);
            }
        }
        break;
    case B_SPIN:                                /* comes closer with pieces that circle around it */
        if (abs(dx) > 6) { a->left = dx < 0; vx = dx < 0 ? -(v >> 1) : v >> 1; }
        orbHits(a, d);
        break;
    case B_SLAM:                                /* up over the player and down hard */
        if (begin) {
            a->vy = d->jump ? d->jump : -1500;
            a->vx = clamp(dx * 5, -900, 900);
            a->ground = 0; a->near2 = 1;
        }
        if (free_) {
            vy = a->timer > (s16)(s->time >> 1) ? 900 : -500;
            if (a->near2 && vy < 0) { slam(a, d); a->near2 = 0; }
        } else if (!a->ground) vx = a->vx;
        break;
    case B_SPAWN:
        if (begin && s->arg < g_objCount && count[s->arg] < 4) {
            Actor *b = spawn(s->arg, midX(a) - 8, PX(a->y) + (SPR(a)->h >> 1) - 8);
            a->act = 20;
            if (b) effect(midX(b), PX(b->y) + 8);
        }
        break;
    case B_DIG:                                 /* down into the ground, and up where the player stands */
        if (begin) { effect(midX(a) - 16, footY(a)); effect(midX(a) + 16, footY(a)); a->hidden = 1; play_sound(d->sound); }
        if (a->hidden) {
            if (a->timer > (s16)(s->time >> 1)) {
                if (abs(dx) > 6) vx = dx < 0 ? -v - 256 : v + 256;
                if (!(a->timer & 15)) effect(midX(a), footY(a) - 4);       /* shows where it is */
            } else if (a->timer < (s16)(s->time >> 1) - 24) {
                a->hidden = 0; a->vy = d->jump ? d->jump : -1500; a->ground = 0;
                effect(midX(a) - 16, footY(a)); effect(midX(a) + 16, footY(a));
            }
        }
        break;
    case B_PULL:                                /* sucks the player in */
        if (abs(dx) > 10 && !player.dying) {
            moveX(&player, dx > 0 ? -220 : 220);
            if (!(a->timer & 15)) effect(midX(&player) - (dx >> 1), midY(&player) - (dy >> 1));
        }
        break;
    case B_VANISH:
        if (begin) {
            effect(midX(a), PX(a->y) + (SPR(a)->h >> 1));
            a->x = FX(clamp(dx < 0 ? camX + 24 : camX + VIEW_W - 24 - SPR(a)->w, camX, camX + VIEW_W - SPR(a)->w));
            if (!free_) a->y -= FX(8);
            effect(midX(a), PX(a->y) + (SPR(a)->h >> 1));
            a->left = !a->left; a->inv = 20;
        }
        break;
    case B_BOMBS: case B_RING: case B_DASH: case B_CHAIN: case B_DROP: case B_QUAKE: case B_OWN:
        vx = bossMore(a, d, s, begin, free_, v, dx, dy, &vy);
        break;
    default:
        a->left = dx < 0;
    }
    if (free_ && !vy && lv->mode != MODE_TOPDOWN) vy = (game.frames & 64) ? 24 : -24;       /* bobs in the air */
    if (free_ && lv->mode != MODE_TOPDOWN) {
        a->x += vx; a->y += vy;
        if (vy > 0 && lv->mode == MODE_PLATFORM && tileType(midX(a) >> 4, footY(a) >> 4) == TT_SOLID) { a->y -= vy; if (n && s->act == B_DROP) bossLands(a, d, s); }     /* not into the ground */
    }
    else {
        if (vx && moveX(a, vx)) a->vx = 0;
        if (free_) { if (vy) moveY(a, vy); }
        else {
            a->vy = min(a->vy + grav, g_cfg.maxFall);
            if (moveY(a, a->vy)) {
                if (a->vy > 1100) { u8 k; for (k = 0; k < 2; k++) effect(midX(a) + (k ? 24 : -24), footY(a)); }
                if (a->vy > 0) {
                    a->ground = 1;
                    if (n) bossLands(a, d, s);
                }
                a->vy = 0;
            } else a->ground = 0;
        }
    }
    {                                           /* never leaves the picture */
        s16 x = PX(a->x), y = PX(a->y), w = SPR(a)->w, h = SPR(a)->h;
        if (lv->mode == MODE_SHOOTER) { s16 stop = camX + VIEW_W - 8 - w; if (!vx && x < stop - 16) a->x += 256; if (x > stop) a->x -= 256; }
        if (x < camX - 8) a->x = FX(camX - 8);
        if (x > camX + VIEW_W + 8 - w && lv->mode != MODE_SHOOTER) a->x = FX(camX + VIEW_W + 8 - w);
        if (free_ && y < camY + 4) a->y = FX(camY + 4);
        if (free_ && y > camY + VIEW_H - h) a->y = FX(camY + VIEW_H - h);
    }
    setAnim(a, a->act ? (SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND)
            : !free_ && !a->ground ? (a->vy > 0 && SPR(a)->len[AN_FALL] ? AN_FALL : AN_JUMP)
            : n && vx && (s->act == B_CHARGE || s->act == B_DASH) && SPR(a)->len[AN_CHARGE] ? AN_CHARGE   /* head down */
            : vx || (vy && lv->mode == MODE_TOPDOWN) ? AN_WALK : AN_STAND);
}

static void bossGone(Actor *a, const ObjDef *d)
{
    if (bossNo == idx(a)) {
        bossNo = 0; labels = 0; clearWindow(); hudDirty = 1;
        maxCamX = max((s16)(lv->w << 4) - VIEW_W, 0);
    }
    {                                           /* its shots and helpers go with it */
        u8 i;
        for (i = 1; i < MAX_ACTORS; i++) {
            Actor *o = &actors[i];
            if (!o->on || o == a) continue;
            if (o->kind == K_ENEMYSHOT) remove_actor(o);
            else if (FOE(o) && o->spot == NONE8 && !o->dying && DEF(o)->trick != E_FLEE) { effect(PX(o->x), PX(o->y)); remove_actor(o); }
        }
    }
    if ((d->flags & F_LASTBOSS) && nextState == ST_PLAY) { remove_actor(a); wonLevel("BOSS BEATEN!"); }
}

/* ------------------------------------------------------------ doors to other levels, the world map */
static u8 isDone(u8 n) { return done[n >> 3] >> (n & 7) & 1; }

static u8 isFound(u8 n) { return found[n >> 3] >> (n & 7) & 1; }         /* a secret way out leads there */

static u8 entryOpen(const Actor *a)
{
    const Place *p = lv->places;
    u16 i;
    u8 before = NONE8;
    if (lv->mode == MODE_MAP && (DEF(a)->trick & 1)) return a->text != NONE16 && isFound(a->text);
    if (lv->mode != MODE_MAP || (DEF(a)->flags & F_STOMP) || a->text == NONE16 || isDone(a->text)) return 1;
    for (i = 0; i < lv->placeCount; i++, p++) {     /* open when the one before it is finished */
        if (g_objs[p->obj].kind != K_ENTER || p->text == NONE16 || (g_objs[p->obj].trick & 1)) continue;
        if (p->text == a->text) return before == NONE8 || isDone(before);
        before = p->text;
    }
    return 1;
}

static void enter(Actor *a)
{
    if (a->text == NONE16 || nextState != ST_PLAY) return;
    if (lv->mode == MODE_MAP) {
        if (entryName != a->text) { entryName = a->text; labels = 0; hudDirty = 1; }
        entryT = 2;
        if (!(joyNew & (BUTTON_A | BUTTON_B | BUTTON_C))) return;
    } else if (lv->mode == MODE_PLATFORM ? !(joyNew & BUTTON_UP) || !player.ground : enterWait || !(joy & 15)) { enterWait = max(enterWait, 2); return; }
    if (!entryOpen(a)) { play_sound(g_cfg.sndHurt); return; }
    play_sound(DEF(a)->sound != NONE8 ? DEF(a)->sound : g_cfg.sndDoor);
    fire(T_TOUCH, a->obj);
    if (nextState != ST_PLAY) return;
    go_to_level(a->text);
    fromLevel = lv->mode == MODE_MAP ? NONE8 : game.level;
    if (lv->mode == MODE_MAP) { mapLevel = game.level; mapEntry = a->text; }
    byDoor = 1;
}

/* ------------------------------------------------------------ the second player */
static struct {
    Blade blade;
    u8 coyote, jumpBuf, airJumps, climbing, shootWait, dropping, pushed, hp, ang, side, rolling, locked, spin, combo, comboT, foe, held, holdT, move, dash, tapT;
    s16 gsp, seenVx, seenVy;
    u16 joy, joyNew, dead;
    Air air;
} other;

#define XCH(t, a, b) { t v_ = a; a = b; b = v_; }
static void swapBytes(void *p, void *q, u16 size)
{
    u16 *a = p, *b = q, n;
    for (n = size >> 4; n; n--) {
        #define TWO "move.l (%0),%2\n\tmove.l (%1),(%0)+\n\tmove.l %2,(%1)+\n\t"
        u32 v;
        asm volatile(TWO TWO TWO TWO : "+a"(a), "+a"(b), "=&d"(v) : : "cc", "memory");
    }
    for (n = (size & 15) >> 1; n; n--) { u16 v = *a; *a++ = *b; *b++ = v; }
    if (size & 1) { u8 v = *(u8 *)a; *(u8 *)a = *(u8 *)b; *(u8 *)b = v; }
}

static void swapPlayers(void)                   /* the partner becomes "player" for a moment */
{
    swapBytes(&actors[0], &actors[partner], sizeof(Actor));
    XCH(Blade, blade, other.blade) XCH(u8, coyote, other.coyote) XCH(u8, jumpBuf, other.jumpBuf) XCH(u8, airJumps, other.airJumps)
    XCH(u8, climbing, other.climbing) XCH(u8, shootWait, other.shootWait) XCH(u8, dropping, other.dropping)
    XCH(u8, pushed, other.pushed) XCH(u8, game.hp, other.hp) XCH(u8, ang, other.ang) XCH(u8, side, other.side)
    XCH(u8, rolling, other.rolling) XCH(u8, locked, other.locked) XCH(u8, spin, other.spin)
    XCH(u8, combo, other.combo) XCH(u8, comboT, other.comboT) XCH(u8, foe, other.foe)
    XCH(u8, held, other.held) XCH(u8, holdT, other.holdT) XCH(u8, move, other.move) XCH(u8, dash, other.dash) XCH(u8, tapT, other.tapT)
    XCH(s16, gsp, other.gsp) XCH(s16, seenVx, other.seenVx) XCH(s16, seenVy, other.seenVy)
    swapBytes(&air, &other.air, sizeof(Air));
    XCH(u16, joy, other.joy) XCH(u16, joyNew, other.joyNew) XCH(u16, deadTimer, other.dead)
    swapped ^= 1;
}

static void meet(Actor *a, const ObjDef *d);

static void partnerJoin(void)
{
    Actor *p;
    if (g_cfg.partner == NONE8 || partner || (versus && lv->mode == MODE_BRAWL) || lv->mode == MODE_RACE || lv->mode == MODE_SPORT) return;
    if (partnerWait) { partnerWait--; return; }
    if (g_cfg.flags & CF_FOLLOW) { if (player.dying || lv->mode != MODE_PLATFORM || !player.ground) return; }
    else if (!joy2New || player.dying || (joined && game.lives < 2)) return;
    partner = place(g_cfg.partner, PX(player.x), PX(player.y) + SPR(&player)->h - g_sprites[g_objs[g_cfg.partner].sprite].h);
    if (partner == NONE8) { partner = 0; return; }
    if (joined && !(g_cfg.flags & CF_FOLLOW)) { game.lives--; hudDirty = 1; }
    joined = 1;
    p = &actors[partner];
    memset(&other, 0, sizeof(other));
    other.hp = max(DEF(p)->hp, 1);
    other.airJumps = 1;
    p->inv = 90; p->left = player.left;
    play_sound(g_cfg.sndSelect);
}

/* The computer does what the first player did a moment ago, until somebody takes the second controller. */
static u16 pastJoy[16], pastNew[16], idle2;
static void follow(void)
{
    u8 at = game.frames & 15;
    u16 j = pastJoy[at], n = pastNew[at];
    s16 dx;
    pastJoy[at] = joy; pastNew[at] = joyNew;
    if (!partner) return;
    if (joy2) idle2 = 600; else if (idle2) idle2--;
    if (idle2) return;
    dx = midX(&player) - midX(&actors[partner]);
    if (abs(dx) > 40 && !(j & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_DOWN))) j |= dx < 0 ? BUTTON_LEFT : BUTTON_RIGHT;
    if (other.pushed && player.y < actors[partner].y && !(game.frames & 31)) { n |= BUTTON_C; j |= BUTTON_C; }
    joy2 = j; joy2New = n;
}

/* At high speed the computer's friend runs in the first player's footsteps. That is much less work than a second runner. */
static struct { s16 x, y, vy, gsp; u8 anim, left, ground, ang, side; } steps[16];
static u8 trailing;
static u8 trail(void)
{
    u8 at = game.frames & 15, was;
    Actor *p = &actors[partner];
    s16 dx, dy, far;
    was = trailing;
    #define T steps[at]
    dx = T.x; dy = T.y; far = T.gsp;
    if (partner && !idle2 && !p->dying && !player.dying && !climbing && (was || abs(gsp) > 640) && abs(gsp) > 440 && far) {
        s16 room = (abs(gsp) >> 8) + 4;
        dx -= midX(p); dy -= footY(p);
        if (abs(dx) < 200 && abs(dy) < 160) {
            p->x += FX(clamp(dx, -room, room)); p->y += FX(clamp(dy, -room, room));
            p->left = T.left; p->ground = T.ground; p->vx = player.vx; p->vy = T.vy;
            other.gsp = far; other.ang = T.ang; other.side = T.side;
            setAnim(p, SPR(p)->len[T.anim] ? T.anim : AN_WALK);
            animate(p);
            if (p->inv) p->inv--;
            trailing = 1;
        } else trailing = 0;
    } else trailing = 0;
    T.x = midX(&player); T.y = footY(&player); T.vy = player.vy; T.gsp = gsp;
    T.anim = player.anim; T.left = player.left; T.ground = player.ground; T.ang = ang; T.side = side;
    #undef T
    return trailing;
}

static void partnerFrame(void)
{
    u8 k, gone = 0;
    if (g_cfg.flags & CF_FOLLOW) { follow(); if ((DEF(&player)->flags & F_MOMENTUM) && lv->mode == MODE_PLATFORM && trail()) return; }
    if (!partner) { partnerJoin(); return; }
    swapPlayers();                              /* from here "player" is the partner */
    joyNew = joy2New; joy = joy2;
    if (player.dying) {
        if (lv->mode == MODE_PLATFORM) { player.vy = min(player.vy + grav, g_cfg.maxFall); player.y += player.vy; }
        else player.hidden = (deadTimer >> 2) & 1;
        if (!--deadTimer) gone = 1;
    } else {
        s16 x, y;
        if (player.inv) player.inv--;
        playerStep(DEF(&player));
        if (!player.dying) playerTiles();
        for (k = g_cfg.flags & CF_FOLLOW ? game.frames & 1 : 0; k < listN && nextState == ST_PLAY; k += g_cfg.flags & CF_FOLLOW ? 2 : 1) {   /* the computer's friend looks at half of them at a time */
            Actor *a = &actors[list[k]];
            if (a->kind != K_GOAL && (OUTSIDE(a->x, FX(PX(player.x) - 72), FX(145)) || OUTSIDE(a->y, FX(PX(player.y) - 72), FX(145)))) continue;   /* meet would say the same */
            if (list[k] && list[k] != partner && a->on && !a->hidden && !a->dying && awake[list[k]]) meet(a, DEF(a));
        }
        x = PX(player.x) - camX; y = PX(player.y) - camY;
        if ((x < -72 || x > VIEW_W + 40 || y < -96 || y > VIEW_H + 32) && !player.dying && !actors[partner].dying) {   /* lost: back to the first player */
            player.x = actors[partner].x; player.y = actors[partner].y + FX(SPR(&actors[partner])->h - SPR(&player)->h);
            player.vx = player.vy = 0; player.inv = 60; player.ground = 0; gsp = 0; player.ride = NONE8;
        }
        if (shotCount && !player.dying) {
            Rect16 b, pb;
            box(&player, &pb);
            for (k = FIRST_SHOT; k < MAX_ACTORS; k++) {
                Actor *a = &actors[k];
                if (!a->on || a->kind != K_ENEMYSHOT) continue;
                box(a, &b);
                if (hit(&b, &pb)) { a->on = 0; hurt_player(max(DEF(a)->damage, 1)); }
            }
        }
    }
    swapPlayers();
    if (gone) { remove_actor(&actors[partner]); partner = 0; partnerWait = 120; }
    hudDirty |= other.hp != partnerHp;
    partnerHp = other.hp;
}

/* ------------------------------------------------------------ the cartridge's memory */
typedef struct { char name[4]; u32 score; } Best;
static struct {
    u32 magic;
    u16 game, level, coins, sum;
    u32 score;
    u8 lives, hp, weapon, keys, mapLevel, used, spare[2];
    u8 done[13], items[13];
    Best best[5];
    u16 got[104];
    Member team[TEAM];
    u8 teamN, here;                     /* here: saved inside a level, with the four below */
    s16 x, y;
    u8 gone[13], shown[13], rules[32];
    u8 found[13], pocket;               /* tricks.h */
} sram;
_Static_assert(sizeof(sram) <= 512, "the rooms are saved after this");

static u16 sramSum(void)
{
    const u8 *p = (const u8*)&sram;
    u16 i, s = 0x5A, keep = sram.sum;
    sram.sum = 0;
    for (i = 0; i < sizeof(sram); i++) s = (s << 1 | s >> 15) ^ p[i];
    sram.sum = keep;
    return s;
}

static void sramRead(void)
{
    static const char names[5][4] = { "ACE", "MAX", "ZOE", "KIM", "BOB" };
    u8 *p = (u8*)&sram;
    u16 i;
    if (g_cfg.flags & (CF_SAVE | CF_SCORES)) {
        SRAM_enableRO();
        for (i = 0; i < sizeof(sram); i++) p[i] = SRAM_readByte(i);
        SRAM_disable();
        if (sram.magic == 0x474D4B31 && sram.game == g_cfg.id && sram.sum == sramSum()) return;
    }
    memset(&sram, 0, sizeof(sram));
    sram.magic = 0x474D4B31; sram.game = g_cfg.id;
    for (i = 0; i < 5; i++) { memcpy(sram.best[i].name, names[i], 4); sram.best[i].score = (5 - i) * 500; }
}

static void sramWrite(void)
{
    const u8 *p = (const u8*)&sram;
    u16 i;
    if (!(g_cfg.flags & (CF_SAVE | CF_SCORES))) return;
    sram.sum = sramSum();
    SRAM_enable();
    for (i = 0; i < sizeof(sram); i++) SRAM_writeByte(i, p[i]);
    SRAM_disable();
}

static void saveRooms(void), saveMore(void);
static u8 saveSpot;

static void saveGame(u8 level)
{
    if (!(g_cfg.flags & CF_SAVE)) return;
    sram.used = 1; sram.level = level; sram.coins = game.coins; sram.score = game.score;
    sram.lives = game.lives; sram.hp = game.hp; sram.weapon = game.weapon; sram.mapLevel = mapLevel; sram.spare[0] = mapEntry; sram.spare[1] = hero;
    memcpy(sram.done, done, sizeof(done)); memcpy(sram.found, found, sizeof(found)); sram.pocket = pocket;
    memcpy(sram.items, items, sizeof(items));
    memcpy(sram.got, got, sizeof(got));
    memcpy(sram.team, team, sizeof(team)); sram.teamN = teamN;
    sram.here = saveSpot; sram.keys = game.keys;
    sramWrite();
    saveRooms();
    saveMore(); saveNumbers(); saveParty();
}

static u8 loadGame(void)
{
    game.coins = sram.coins; game.score = sram.score; game.lives = max(sram.lives, 1); game.hp = sram.hp; game.weapon = sram.weapon;
    mapLevel = sram.mapLevel; mapEntry = sram.spare[0]; hero = sram.spare[1]; byDoor = mapLevel != NONE8 && sram.level == mapLevel;
    memcpy(done, sram.done, sizeof(done)); memcpy(found, sram.found, sizeof(found)); pocket = sram.pocket;
    memcpy(items, sram.items, sizeof(items));
    memcpy(got, sram.got, sizeof(got));
    memcpy(team, sram.team, sizeof(team)); teamN = min(sram.teamN, TEAM);
    backHere = sram.here && sram.level < g_levelCount;
    return sram.level < g_levelCount ? sram.level : 0;
}

static void showScores(s8 mark)
{
    u16 i;
    blackScreen();
    center("HIGH SCORES", 5);
    for (i = 0; i < 5; i++) {
        number(i + 1, 1, 11, 9 + i * 3);
        text(sram.best[i].name, 15, 9 + i * 3);
        number(sram.best[i].score, 7, 21, 9 + i * 3);
        if (mark == (s8)i) text(">", 9, 9 + i * 3);
    }
    fadeIn();
    waitFrames(20);
    do frame(); while (!(joyNew & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)));
    fadeOut();
}

static void newScore(void)                      /* the player writes three letters */
{
    char name[4] = "AAA", c[2] = { 0, 0 };
    s16 at = 5, k;
    u8 pos = 0, wait = 0;
    if (!(g_cfg.flags & CF_SCORES) || !game.score) return;
    while (at && sram.best[at - 1].score < game.score) at--;
    if (at == 5) return;
    blackScreen();
    center("A NEW HIGH SCORE!", 7);
    number(game.score, 7, 16, 10);
    center("UP AND DOWN: LETTER   A: NEXT", 20);
    fadeIn();
    while (pos < 3) {
        for (k = 0; k < 3; k++) { c[0] = k == pos && (game.frames & 16) ? '_' : name[k]; text(c, 18 + k * 2, 14); }
        frame();
        if (wait) wait--;
        if ((joy & (BUTTON_UP | BUTTON_DOWN)) && !wait) {
            name[pos] += joy & BUTTON_UP ? 1 : -1;
            if (name[pos] > 'Z') name[pos] = 'A';
            if (name[pos] < 'A') name[pos] = 'Z';
            wait = 8;
        }
        if (!(joy & (BUTTON_UP | BUTTON_DOWN))) wait = 0;
        if (joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) { pos++; play_sound(g_cfg.sndSelect); }
    }
    for (k = 4; k > at; k--) sram.best[k] = sram.best[k - 1];
    memcpy(sram.best[at].name, name, 4);
    sram.best[at].score = game.score;
    sramWrite();
    fadeOut();
    showScores(at);
}

static u32 bestScore(void) { return g_cfg.flags & CF_SCORES ? sram.best[0].score : 0; }
