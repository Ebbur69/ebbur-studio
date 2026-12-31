/* Duels with falling gems: how the computer thinks in its different styles, the same gems for both sides, the warning for
   stones that are on their way, the bonus for an empty board and a rival that shows how it feels. puzzle.h plays the game.
   Everything here is off until the level asks for it (Puzzle.style and Puzzle.flags, see app/puzzles.py). */
enum { ZS_PLAIN, ZS_BUILD, ZS_EDGE, ZS_RUSH, ZS_CAREFUL };                      /* style */
enum { ZF_WARN = 1, ZF_FAIR = 2, ZF_CLEAR = 4, ZF_MOODS = 8 };                  /* flags */
enum { ZM_CALM, ZM_HAPPY, ZM_HURT, ZM_AFRAID, ZM_ANGRY, ZM_ROAR, ZM_GASP, ZM_SAD };
enum { ZP_PLACE, ZP_RUN, ZP_PICK, ZP_LOOK, ZP_DONE };
#define PLACES 32
static struct { u8 phase, back, n, chain, col, color, looks, full; s16 pot, score[PLACES]; } zT;    /* one computer, one thought */
static u8 zTry[BOARD], zBase[BOARD];

/* ------------------------------------------------------------ the thinking: a little in each frame */
static u8 zHeap(const Side *s) { u8 i, n = 0; for (i = 0; i < pz->w * pz->h; i++) if (s->cell[i]) n++; return n; }

/* where the pair ends up when it is dropped in way n (turned n & 3, in column n >> 2): the higher of the two, -1 = it can't */
static s16 zSpot(const Side *s, u8 n, u8 *ia, u8 *ib)
{
    u8 rot = n & 3, x = n >> 2;
    s16 bx = x + aroundX[rot], ya, yb, i;
    if (bx < 0 || bx >= pz->w) return -1;
    for (i = s->x; i != x; i += i < x ? 1 : -1) if (zTop(s, i) < 3) return -1;              /* too high a pile on the way */
    ya = zTop(s, x) - 1; yb = zTop(s, bx) - 1;
    if (rot == 0) yb = ya - 1;
    if (rot == 2) ya = yb - 1;
    if (ya < 0 || yb < 0) return -1;
    *ia = ya * pz->w + x; *ib = yb * pz->w + bx;
    return min(ya, yb);
}

/* one step of a chain on the board zTry: what would vanish does, and the rest falls. 0 = nothing did */
static u8 zRun(void)
{
    u8 i, k, n, x, any = 0, size = pz->w * pz->h;
    s16 y, to;
    memset(zMarks, 0, size);
    for (i = 0; i < size; i++) {
        if (!zTry[i] || zTry[i] >= Y_STONE || zMarks[i]) continue;
        n = zGroup(zTry, i, 1);
        if (n < 4) continue;
        any = 1;
        for (k = 0; k < n; k++) {
            u8 p = zStack[k], c = p % pz->w;
            zMarks[p] = 2;
            if (c && zTry[p - 1] == Y_STONE) zMarks[p - 1] = 2;
            if (c < pz->w - 1 && zTry[p + 1] == Y_STONE) zMarks[p + 1] = 2;
            if (p >= pz->w && zTry[p - pz->w] == Y_STONE) zMarks[p - pz->w] = 2;
            if (p + pz->w < size && zTry[p + pz->w] == Y_STONE) zMarks[p + pz->w] = 2;
        }
    }
    if (!any) return 0;
    for (x = 0; x < pz->w; x++) {
        to = size - pz->w + x;
        for (y = to; y >= 0; y -= pz->w) {
            u8 v = zTry[y];
            if (!v || zMarks[y] == 2) continue;
            zTry[to] = v; to -= pz->w;
        }
        for (; to >= 0; to -= pz->w) zTry[to] = 0;
    }
    return 1;
}

static void zPlanStart(const Side *s)
{
    zT.phase = ZP_PLACE; zT.n = zT.looks = 0;
    zT.full = zHeap(s) + min(s->waste, 24);
}
static u8 zDanger(void) { return zT.full > 28 + pz->rival * 2 - (pz->colors - 4) * 6; }

static void zPlanEnd(Side *s)
{
    u8 i;
    for (i = 0; i < pz->w << 2; i++) if (zT.score[i] > s->best) { s->best = zT.score[i]; s->wantX = i >> 2; s->wantRot = i & 3; }
    zT.phase = ZP_DONE;
}

/* what a way of dropping the pair is worth before anybody looks further */
static s16 zWorth(s16 high, u8 a, u8 b)
{
    s16 v = (random() & (pz->rival == 1 ? 63 : pz->rival == 2 ? 15 : 3)) + min(a, 4) * min(a, 4) * 3 + min(b, 4) * min(b, 4) * 3 + high * 5;
    u8 x = zT.n >> 2, bx = x + aroundX[zT.n & 3];
    if (high < 3) v -= 90;
    if (high < 7 && (x == (pz->w - 1) >> 1 || bx == (pz->w - 1) >> 1)) v -= (7 - high) * 40;       /* the way in stays free */
    if (pz->style == ZS_BUILD) { v += high * 5; if (zDanger()) v += min(a, 4) * min(a, 4) * 3 + min(b, 4) * min(b, 4) * 3; }
    if (pz->style == ZS_EDGE && !zDanger()) v += (abs((x << 1) - pz->w + 1) + abs((bx << 1) - pz->w + 1)) * 7;
    if (pz->style == ZS_RUSH && zT.full > 23) v += high * 14;
    if (pz->style == ZS_CAREFUL) v += high * 5;
    return v;
}

static void zPlan(Side *s)
{
    u8 ia = 0, ib = 0, a, b, i;
    s16 high;
    switch (zT.phase) {
        case ZP_PLACE:
            if (zT.n >= pz->w << 2) { if (pz->style == ZS_BUILD && !zDanger()) zT.phase = ZP_PICK; else zPlanEnd(s); return; }
            high = zSpot(s, zT.n, &ia, &ib);
            if (high < 0) { zT.score[zT.n++] = -30000; return; }
            memcpy(zTry, s->cell, pz->w * pz->h);
            zTry[ia] = s->a; zTry[ib] = s->b;
            memset(zMarks, 0, pz->w * pz->h);
            a = zGroup(zTry, ia, 1); b = zGroup(zTry, ib, 2);
            zT.score[zT.n] = zWorth(high, a, b) & ~1;
            if (a > 3 || b > 3) { zT.phase = ZP_RUN; zT.back = ZP_PLACE; zT.chain = 0; }
            else zT.n++;
            return;
        case ZP_RUN:                            /* a chain, one step at a time */
            if (zRun()) { zT.chain++; return; }
            zT.phase = zT.back;
            if (zT.back == ZP_LOOK) { zT.pot = max(zT.pot, zT.chain); return; }
            if (pz->style != ZS_BUILD || zDanger()) zT.score[zT.n] += (pz->style == ZS_BUILD ? 140 : 40) + zT.chain * 60;
            else zT.score[zT.n] += zT.chain < 2 ? zT.full < 20 ? -70 : 0 : zT.chain * zT.chain * 40;        /* it does not waste what could be a chain */
            zT.n++;
            return;
        case ZP_PICK:                           /* the best ways are looked at again: which chain could the next gem start? */
            if (zT.looks++ >= pz->rival * 3 || s->y > 2) { zPlanEnd(s); return; }
            for (a = NONE8, i = 0; i < pz->w << 2; i++) if (zT.score[i] > -20000 && !(zT.score[i] & 1) && (a == NONE8 || zT.score[i] > zT.score[a])) a = i;
            if (a == NONE8) { zPlanEnd(s); return; }
            zT.n = a; zT.pot = 0; zT.col = 0; zT.color = 1; zT.phase = ZP_LOOK;
            zSpot(s, a, &ia, &ib);
            memcpy(zBase, s->cell, pz->w * pz->h);
            zBase[ia] = s->a; zBase[ib] = s->b;
            return;
        case ZP_LOOK:
            for (; zT.col < pz->w; zT.col++, zT.color = 1) {
                s16 p = zT.col + (pz->h - 1) * pz->w;
                while (p >= 0 && zBase[p]) p -= pz->w;
                if (p < 0) continue;
                if (zT.color <= pz->colors) {
                    zBase[p] = zT.color++;
                    memset(zMarks, 0, pz->w * pz->h);
                    a = zGroup(zBase, p, 1);
                    if (a > 3) { memcpy(zTry, zBase, pz->w * pz->h); zT.phase = ZP_RUN; zT.back = ZP_LOOK; zT.chain = 0; }
                    zBase[p] = 0;
                    return;
                }
            }
            zT.score[zT.n] = (zT.score[zT.n] + zT.pot * zT.pot * 24) | 1;                /* odd: it has been looked at */
            zT.phase = ZP_PICK;
    }
}

/* ------------------------------------------------------------ the same gems for both, in bags so that no colour is missing for long */
static u8 zBag(Side *s)
{
    u8 i, k, v;
    if (!s->bagLeft) {
        for (i = 0; i < pz->colors * 2; i++) s->bag[i] = 1 + i % pz->colors;
        for (i = pz->colors * 2 - 1; i; i--) {
            s->seed = s->seed * 25173 + 13849;
            k = (s->seed >> 8) % (i + 1);
            v = s->bag[i]; s->bag[i] = s->bag[k]; s->bag[k] = v;
        }
        s->bagLeft = pz->colors * 2;
    }
    return s->bag[--s->bagLeft];
}

/* ------------------------------------------------------------ what can be seen of it */
static void zWarn(u8 who)                       /* a stone and how many there are, under the next pair */
{
    u16 x = (pz->x[who] + pz->w + 1) << 1;
    if (!(pz->flags & ZF_WARN) || !pz->rival) return;
    HOLD VDP_clearTileMapRect(BG_A, x, sides[who].waste ? 10 : 8, 4, sides[who].waste ? 1 : 3); FREE
    if (!sides[who].waste) return;
    zTile(who, pz->w + 1, 4, Y_STONE);
    zNumber(sides[who].waste, sides[who].waste > 9 ? 2 : 1, x + (sides[who].waste < 10), 10);
}
static void zBlink(u8 who)                      /* a whole row or more: it blinks */
{
    if (!(pz->flags & ZF_WARN) || sides[who].waste < pz->w || game.frames & 7) return;
    zTile(who, pz->w + 1, 4, game.frames & 8 ? Y_POP : Y_STONE);
}

static void zMood(u8 who, u8 mood, u8 long_) { if (pz->flags & ZF_MOODS) { sides[who].mood = mood; sides[who].moodT = long_; } }

static void zMoodStep(u8 who)
{
    Side *s = &sides[who];
    s8 was = s->hop;
    if (s->moodT) {
        if (!--s->moodT && who && s->mood == ZM_HURT) zMood(who, ZM_ANGRY, 90);                  /* the rival wants to get even */
    } else if (!(game.frames & 15)) {
        u16 full = pz->w * pz->h, mine = zHeap(s) + s->waste, other = zHeap(&sides[!who]) + sides[!who].waste;
        s->mood = mine > full * 5 / 8 ? ZM_AFRAID : who && other > full / 2 && other > mine + pz->w * 2 ? ZM_HAPPY : ZM_CALM;
    }
    s->hop = s->mood == ZM_HAPPY ? ((s->moodT & 15) < 8 ? s->moodT & 7 : 7 - (s->moodT & 7)) : 0;
    s->hopBy = was - s->hop;
}

static u8 zPose(const SpriteDef *q, u8 mood)    /* the best picture the figure has for how it feels */
{
    static const u8 poses[8][4] = {{AN_STAND, AN_WAIT, AN_WALK, AN_STAND}, {AN_CHEER, AN_JUMP, AN_ATTACK, AN_STAND},
                                   {AN_HURT, AN_PANIC, AN_DOWN, AN_STAND}, {AN_PANIC, AN_EDGE, AN_WALK, AN_STAND},
                                   {AN_ANGRY, AN_STAND, AN_WAIT, AN_STAND}, {AN_ATTACK, AN_CHEER, AN_JUMP, AN_STAND},
                                   {AN_GASP, AN_LOOK, AN_PANIC, AN_STAND}, {AN_LOSE, AN_HURT, AN_DOWN, AN_STAND}};
    u8 i;
    for (i = 0; i < 3 && !q->len[poses[mood][i]]; i++);
    return poses[mood][i];
}

static void zHelper(Actor *a);
static void zRival(Actor *a)                    /* an enemy in a duel belongs to the other side: it stands there and feels */
{
    Side *s = &sides[1];
    if (!pz->rival) { zHelper(a); return; }
    a->left = 1; a->vx = a->vy = 0; a->inv = 0;
    a->y += (s32)s->hopBy << 8;
    a->x = (s32)(a->homeX + ((s->mood == ZM_HURT || s->mood == ZM_AFRAID) && game.frames & 2)) << 8;     /* shakes */
    setAnim(a, zPose(SPR(a), s->mood));
    animate(a);
}
