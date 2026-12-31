/* Puzzle levels: falling pairs, chain-reaction atoms and picture logic. The board is drawn straight on the plane of the
   level, with tiles of the project (app/puzzles.py), so the maker can redraw them. The hero stands beside it and cheers.
   Everything else in the level goes on as usual: time, rules, lives, the pause and minigames. */
enum { Z_PAIRS, Z_ATOMS, Z_PICTURE };
enum { Y_WELL, Y_FRUIT, Y_STONE = 6, Y_POP, Y_CELL, Y_ME, Y_FOE = 12, Y_FULL = 15, Y_CROSS, Y_CURSOR };      /* the tiles */
enum { S_NEXT, S_FALL, S_SETTLE, S_CHECK, S_POP, S_CLEAR };
#define BOARD 144
#define POP 16                                  /* a mark on a cell that is about to go */
typedef struct {
    u8 cell[BOARD];
    s8 x, y;                                    /* the pair: the first one, and the other one around it */
    u8 rot, a, b, nextA, nextB, state, t, chain, held;
    u16 off;                                    /* how far it has come towards the next cell, 1/16 pixels */
    u8 waste, tryNo, wantX, wantRot; s16 best;
    u8 bag[10], bagLeft, mood, moodT; s8 hop, hopBy; u16 seed;                  /* duel.h */
} Side;
static Side sides[2];
static const s8 aroundX[4] = {0, 1, 0, -1}, aroundY[4] = {-1, 0, 1, 0};
static u8 zTwo, zTurn, zWait, zMoves, zCheer, zPaint, zPairs, zX[2], zY[2];
static u16 zLeft;
static u8 zEnd, zLoser;                         /* the end of a duel: how long it still shows */
static u8 zMarks[BOARD], zStack[BOARD];

static void zTile(u8 who, s16 x, s16 y, u8 role)
{
    const u16 *q = lv->meta[pz->tiles[role]];
    u16 px = (pz->x[who] + x) << 1, py = (pz->y + y) << 1;
    HOLD
    VDP_setTileMapXY(BG_A, q[0] + frontTile, px, py); VDP_setTileMapXY(BG_A, q[1] + frontTile, px + 1, py);
    VDP_setTileMapXY(BG_A, q[2] + frontTile, px, py + 1); VDP_setTileMapXY(BG_A, q[3] + frontTile, px + 1, py + 1);
    FREE
}
static void zText(const char *s, u16 x, u16 y)
{
    HOLD while (*s) VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_FONT_INDEX + *s++ - 32), x++, y); FREE
}
static void zNumber(u16 v, u8 wide, u16 x, u16 y) { char b[8]; intToStr(v, b, 1); while (strlen(b) < wide) strcat(b, " "); zText(b, x, y); }

static u8 zRole(u8 v)                           /* the tile for what is in a cell */
{
    if (v & POP) return Y_POP;
    if (pz->kind == Z_PAIRS) return v;
    if (pz->kind == Z_PICTURE) return v == 1 ? Y_FULL : v ? Y_CROSS : Y_CELL;
    return v & 15 ? (v & 32 ? Y_FOE : Y_ME) + min(v & 15, 3) - 1 : Y_CELL;
}
static void zCell(u8 who, u8 i) { zTile(who, i % pz->w, i / pz->w, zRole(sides[who].cell[i])); }

/* directions that repeat when they are held */
static u16 zKeys(u16 keys, u16 fresh, u8 *held)
{
    if (!(keys & BUTTON_DIR)) *held = 0;
    else if (fresh & BUTTON_DIR) { *held = 1; return fresh & BUTTON_DIR; }
    else if (++*held >= 16) { *held = 12; return keys & BUTTON_DIR; }
    return 0;
}

static void zPoints(u16 n) { add_score(n); hudDirty = 1; }

/* ------------------------------------------------------------ falling pairs */
static u8 zFree(const Side *s, s16 x, s16 y) { return x >= 0 && x < pz->w && y < pz->h && (y < 0 || !s->cell[y * pz->w + x]); }
static u8 zFits(const Side *s, s16 x, s16 y, u8 rot)
{
    s16 bx = x + aroundX[rot], by = y + aroundY[rot];
    if (!zFree(s, x, y) || !zFree(s, bx, by)) return 0;
    return !s->off || (zFree(s, x, y + 1) && zFree(s, bx, by + 1));
}

/* how many of the same are joined, starting at one; they are left in zStack */
static u8 zGroup(const u8 *c, u8 i, u8 mark)
{
    u8 n = 1, at = 0, k, what = c[i];
    zStack[0] = i; zMarks[i] = mark;
    for (; at < n; at++) {
        u8 p = zStack[at], x = p % pz->w, y = p / pz->w;
        for (k = 0; k < 4; k++) {
            s16 a = x + aroundX[k], b = y + aroundY[k];
            u8 q = b * pz->w + a;
            if (a < 0 || a >= pz->w || b < 0 || b >= pz->h || c[q] != what || zMarks[q] == mark) continue;
            zMarks[q] = mark; zStack[n++] = q;
        }
    }
    return n;
}

static u8 zTop(const Side *s, u8 x) { u8 y; for (y = 0; y < pz->h && !s->cell[y * pz->w + x]; y++); return y; }     /* the first full row */

#include "duel.h"
#include "helpers.h"

/* the computer looks at one way of dropping the pair, and remembers the best */
static void zThink(Side *s)
{
    u8 rot = s->tryNo & 3, x = s->tryNo >> 2, a, b, ia, ib;
    s16 bx = x + aroundX[rot], v, ya, yb;
    if (x >= pz->w) return;
    s->tryNo++;
    if (bx < 0 || bx >= pz->w) return;
    ya = zTop(s, x) - 1; yb = zTop(s, bx) - 1;
    if (rot == 0) yb = ya - 1;
    if (rot == 2) ya = yb - 1;
    if (ya < 0 || yb < 0) return;
    ia = ya * pz->w + x; ib = yb * pz->w + bx;
    s->cell[ia] = s->a; s->cell[ib] = s->b;
    memset(zMarks, 0, sizeof(zMarks));
    a = zGroup(s->cell, ia, 1);
    b = zGroup(s->cell, ib, 2);
    s->cell[ia] = s->cell[ib] = 0;
    v = min(a, 7) * min(a, 7) * 3 + min(b, 7) * min(b, 7) * 3 + min(ya, yb) * 4 + (random() & (pz->rival == 1 ? 63 : pz->rival == 2 ? 15 : 3));
    if (ya < 3 || yb < 3) v -= 60;
    if (v > s->best) { s->best = v; s->wantX = x; s->wantRot = rot; }
}

static u8 zFruit(void) { return 1 + random() % pz->colors; }
static void zNext(u8 who)                       /* the pair that comes after this one */
{
    Side *s = &sides[who];
    if (pz->flags & ZF_FAIR) { s->nextA = zBag(s); s->nextB = zBag(s); } else { s->nextA = zFruit(); s->nextB = zFruit(); }
    zTile(who, pz->w + 1, 1, s->nextB); zTile(who, pz->w + 1, 2, s->nextA);
}

static void zLand(u8 who)
{
    Side *s = &sides[who];
    s16 by = s->y + aroundY[s->rot];
    if (s->y >= 0) { s->cell[s->y * pz->w + s->x] = s->a; zCell(who, s->y * pz->w + s->x); }
    if (by >= 0) { s->cell[by * pz->w + s->x + aroundX[s->rot]] = s->b; zCell(who, by * pz->w + s->x + aroundX[s->rot]); }
    s->state = S_SETTLE; s->t = 0; s->chain = 0;
    if (!who) play_sound(g_cfg.sndSelect);
}

static void zFall(u8 who)
{
    Side *s = &sides[who];
    u16 keys = who ? joy2 : joy, fresh = who ? joy2New : joyNew, dir;
    u16 speed = 6 + pz->speed * 4 + (pz->flags & ZF_ENDLESS ? min((zAid.level - 1) * 4, 60) : min(zPairs >> 3, 24));
    u8 robot = who && !zTwo, turn = 0, ready = 0;
    if (robot) {
        u8 k;
        keys = fresh = 0;
        if (pz->style) { zPlan(s); for (k = 0; k < 2 && zT.phase != ZP_RUN; k++) zPlan(s); ready = zT.phase == ZP_DONE; }
        else { for (k = 0; k < 2; k++) zThink(s); ready = s->tryNo >> 2 >= pz->w; }
        if (ready && !(++s->t % (pz->rival == 1 ? pz->style ? 14 : 24 : pz->rival == 2 ? pz->style ? 7 : 12 : pz->style ? 4 : 6))) {
            if (s->rot != s->wantRot) fresh = pz->style && s->wantRot == 3 && !s->rot ? BUTTON_B : BUTTON_A;
            else if (s->x != s->wantX) fresh = s->x < s->wantX ? BUTTON_RIGHT : BUTTON_LEFT;
        }
        if (s->rot == s->wantRot && s->x == s->wantX && ready && (pz->rival > 1 || pz->style == ZS_RUSH)) speed += pz->rival < 3 && pz->style != ZS_RUSH ? 16 : 48;
        dir = fresh;
    } else {
        dir = zKeys(keys, fresh, &s->held);
        if (!who) { zTipStep(s); if (fresh & BUTTON_UP && HELPS && !zAid.left) { zAidCall(s); if (s->state != S_FALL) return; } }
    }
    if (dir & BUTTON_LEFT && zFits(s, s->x - 1, s->y, s->rot)) s->x--;
    if (dir & BUTTON_RIGHT && zFits(s, s->x + 1, s->y, s->rot)) s->x++;
    if (fresh & (BUTTON_A | BUTTON_C)) turn = 1;
    if (fresh & BUTTON_B) turn = 3;
    if (turn) {
        u8 r = (s->rot + turn) & 3;
        if (zFits(s, s->x, s->y, r)) s->rot = r;
        else if (zFits(s, s->x - aroundX[r], s->y, r)) { s->x -= aroundX[r]; s->rot = r; }       /* away from the wall */
        else if (r == 2 && zFits(s, s->x, s->y - 1, r)) { s->y--; s->rot = r; }
        else if (zFits(s, s->x, s->y, (r + turn) & 3)) s->rot = (r + turn) & 3;
        if (!who) play_sound(g_cfg.sndJump);
    }
    if (keys & BUTTON_DOWN) speed = 80;
    if (!s->off && !(zFree(s, s->x, s->y + 1) && zFree(s, s->x + aroundX[s->rot], s->y + aroundY[s->rot] + 1))) {
        if (++s->chain > 24 || keys & BUTTON_DOWN || (robot && s->rot == s->wantRot && s->x == s->wantX)) zLand(who);     /* chain: how long it has rested */
        return;
    }
    s->off += speed;
    if (s->off >= 256) { s->off = 0; s->y++; s->chain = 0; }
}

static u8 zSettle(u8 who)                       /* everything loose falls one step: 0 = nothing did */
{
    Side *s = &sides[who];
    u8 moved = 0;
    s16 i;
    for (i = (pz->h - 1) * pz->w - 1; i >= 0; i--)
        if (s->cell[i] && !s->cell[i + pz->w]) {
            s->cell[i + pz->w] = s->cell[i]; s->cell[i] = 0;
            zCell(who, i); zCell(who, i + pz->w);
            moved = 1;
        }
    return moved;
}

static u16 zFind(u8 who)                        /* marks groups of four or more; how many went */
{
    Side *s = &sides[who];
    u8 i, k, n, size = pz->w * pz->h;
    u16 all = 0;
    memset(zMarks, 0, sizeof(zMarks));
    for (i = 0; i < size; i++) {
        if (!s->cell[i] || s->cell[i] >= Y_STONE || zMarks[i]) continue;
        n = zGroup(s->cell, i, 1);
        if (n < 4) continue;
        all += n;
        for (k = 0; k < n; k++) zMarks[zStack[k]] = 2;
    }
    if (!all) return 0;
    for (i = 0; i < size; i++) if (s->cell[i] == Y_STONE)           /* stones beside them go too */
        for (k = 0; k < 4; k++) {
            s16 x = i % pz->w + aroundX[k], y = i / pz->w + aroundY[k];
            if (x >= 0 && x < pz->w && y >= 0 && y < pz->h && zMarks[y * pz->w + x] == 2) zMarks[i] = 3;
        }
    for (i = 0; i < size; i++) if (zMarks[i] >= 2) { s->cell[i] |= POP; zCell(who, i); }
    return all;
}

static void zShowLeft(void) { zShowAid(); if (pz->goal) { zText("LEFT", (pz->x[0] + pz->w + 1) << 1, 8); zNumber(zLeft, 4, (pz->x[0] + pz->w + 1) << 1, 9); } }

static void zSend(u8 who, u16 send)              /* stones for the other one, after what was on its way here */
{
    u16 own = min(send, sides[who].waste);
    sides[who].waste -= own;
    sides[!who].waste = min(sides[!who].waste + send - own, 60);
    if (!who && send > own) zMood(1, send - own >= pz->w ? ZM_GASP : ZM_ANGRY, 70);
    if (who && send) zMood(1, ZM_ROAR, 64);
    zWarn(0); zWarn(1);
}

static void zFinish(u8 who)                     /* this side has lost */
{
    if (!who && pz->flags & ZF_ENDLESS) lostTry(zHowFar());
    else if (!who) lostTry(pz->rival ? zTwo ? "PLAYER 2 WINS" : "YOU LOSE" : "THE PILE IS TOO HIGH");
    else { zCheer = 60; zPoints(1000); wonLevel(zTwo ? "PLAYER 1 WINS" : "YOU WIN!"); }
}

static void zGone(u8 who, u16 n)
{
    Side *s = &sides[who];
    s->chain++;
    if (!who) {
        zPoints(n * 10 * s->chain);
        zLeft = zLeft > n ? zLeft - n : 0;
        zAidGot(s, n);
        zShowLeft();
        if (s->chain > 1) zCheer = 60;
    }
    if (s->chain > 1) { zText("x", (pz->x[who] + pz->w + 1) << 1, 12); zNumber(s->chain, 1, ((pz->x[who] + pz->w + 1) << 1) + 1, 12); }
    play_lifted(g_cfg.sndGoal, min(s->chain * 2, 12));
    if (s->chain > 1) zMood(who, ZM_HAPPY, 64);
    if (pz->rival) zSend(who, n - 4 + (s->chain - 1) * pz->w);
}

static void pairStep(u8 who)
{
    Side *s = &sides[who];
    u8 i;
    u16 n;
    switch (s->state) {
        case S_NEXT:
            HOLD VDP_clearTileMapRect(BG_A, (pz->x[who] + pz->w + 1) << 1, 12, 3, 1); FREE
            s->x = (pz->w - 1) >> 1; s->y = 0; s->rot = 0; s->off = 0; s->chain = 0; s->t = 0;
            if (s->cell[s->x]) {
                if (pz->flags & ZF_MOODS) { zLoser = who; zEnd = 80; zMood(who, who ? ZM_SAD : ZM_HURT, 99); zMood(!who, ZM_HAPPY, 99); }
                else zFinish(who);
                return;
            }
            if (!who && zAid.kept) zAid.kept = 0;       /* the one that waited while a figure worked (helpers.h) */
            else { s->a = s->nextA; s->b = s->nextB; zNext(who); }
            if (!who) zTipStart();
            s->tryNo = 0; s->best = -30000; s->wantX = s->x; s->wantRot = 0;
            if (who) zPlanStart(s);
            if (!who && zPairs < 255) zPairs++;
            s->state = S_FALL;
            break;
        case S_FALL: zFall(who); break;
        case S_SETTLE:
            if (++s->t & 1) break;
            if (!zSettle(who)) s->state = S_CHECK;
            break;
        case S_CHECK:
            n = zFind(who);
            if (n) { zGone(who, n); s->state = S_POP; s->t = 0; break; }
            if (s->chain && pz->flags & ZF_CLEAR && !zHeap(s)) {          /* nothing left on the board */
                zText("ALL CLEAR!", (pz->x[who] << 1) + pz->w - 5, 11);
                if (!who) { zPoints(2000); zCheer = 60; }
                play_sound(g_cfg.sndGoal); zMood(who, ZM_HAPPY, 64);
                if (pz->rival) zSend(who, pz->w);
                s->state = S_CLEAR; s->t = s->chain = 0;
                break;
            }
            if (s->waste) {
                u8 mid = (pz->w - 1) >> 1, full = s->cell[mid] && s->cell[mid + pz->w];       /* already up to the top before they come */
                n = min(s->waste, pz->w * 2); s->waste -= n;
                zWarn(who); zMood(who, ZM_HURT, 40);
                if (pz->flags & ZF_FAIR) {      /* whole rows, and the rest anywhere */
                    u8 k = random() % pz->w;
                    if (n >= pz->w) for (i = pz->w; i < pz->w * 2; i++, n--) if (!s->cell[i]) { s->cell[i] = Y_STONE; zCell(who, i); }
                    for (i = 0; i < pz->w && n; i++, k = (k + (pz->w == 6 ? 5 : 3)) % pz->w) if (!s->cell[k]) { s->cell[k] = Y_STONE; zCell(who, k); n--; }
                    n = 0;
                }
                for (i = 0; i < pz->w * 2 && n; i++) if (!s->cell[i]) { s->cell[i] = Y_STONE; zCell(who, i); n--; }
                if (!who) play_sound(g_cfg.sndHurt);
                s->state = full ? S_NEXT : S_SETTLE;
                s->chain = 0;
                break;
            }
            if (!who && pz->goal && !zLeft) { zCheer = 60; wonLevel("WELL DONE!"); return; }
            s->state = S_NEXT;
            break;
        case S_POP:
            if (++s->t < 20) break;
            for (i = 0; i < pz->w * pz->h; i++) if (s->cell[i] & POP) { s->cell[i] = 0; zCell(who, i); }
            s->state = S_SETTLE; s->t = 0;
            break;
        case S_CLEAR:
            if (++s->t < 50) break;
            for (i = 0; i < pz->w; i++) zCell(who, 5 * pz->w + i);
            s->state = S_CHECK;
    }
}
