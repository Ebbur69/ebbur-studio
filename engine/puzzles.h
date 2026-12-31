/* The other two puzzles, and what all of them share (puzzle.h). */

/* ------------------------------------------------------------ atoms */
#define ATOMS (sides[0].cell)                   /* 32 = the other one's, and how many are in the cell */
static u8 zRoom(u8 i) { u8 x = i % pz->w, y = i / pz->w; return (x > 0) + (y > 0) + (x < pz->w - 1) + (y < pz->h - 1); }
static u8 zCount(u8 foe_) { u8 i, n = 0; for (i = 0; i < pz->w * pz->h; i++) if (ATOMS[i] & 15 && (ATOMS[i] & 32) == foe_) n += ATOMS[i] & 15; return n; }
static void zShowAtoms(void) { zNumber(zCount(0), 3, 10, 2); zNumber(zCount(32), 3, 28, 2); }

static u8 zBurst(void)                          /* every full cell bursts at the same time: 0 = none was full */
{
    u8 i, k, size = pz->w * pz->h, any = 0, foe_ = zTurn ? 32 : 0;
    memset(zMarks, 0, sizeof(zMarks));
    for (i = 0; i < size; i++) if ((ATOMS[i] & 15) >= zRoom(i)) {
        any = 1;
        for (k = 0; k < 4; k++) {
            s16 x = i % pz->w + aroundX[k], y = i / pz->w + aroundY[k];
            if (x >= 0 && x < pz->w && y >= 0 && y < pz->h) zMarks[y * pz->w + x]++;
        }
        ATOMS[i] -= zRoom(i);
        if (!(ATOMS[i] & 15)) ATOMS[i] = 0;
        zMarks[i] |= 128;
    }
    if (!any) return 0;
    for (i = 0; i < size; i++) if (zMarks[i]) {
        if (zMarks[i] & 127) ATOMS[i] = foe_ | ((ATOMS[i] & 15) + (zMarks[i] & 127));
        if (zMarks[i] & 128) zTile(0, i % pz->w, i / pz->w, Y_POP); else zCell(0, i);
    }
    play_lifted(g_cfg.sndHit, min(zPaint, 12));
    if (zPaint < 12) zPaint++;
    return 1;
}

static void zPick(void)                         /* where the computer puts its atom */
{
    u8 i, k;
    s16 best = -30000;
    for (i = 0; i < pz->w * pz->h; i++) {
        s16 v = random() & (pz->rival == 1 ? 63 : pz->rival == 2 ? 15 : 3);
        u8 room = zRoom(i), n = ATOMS[i] & 15, bursts = n + 1 >= room;
        if (n && !(ATOMS[i] & 32)) continue;
        v += (4 - room) * 6 + n * 2;
        for (k = 0; k < 4; k++) {
            s16 x = i % pz->w + aroundX[k], y = i / pz->w + aroundY[k];
            u8 q = y * pz->w + x;
            if (x < 0 || x >= pz->w || y < 0 || y >= pz->h || !(ATOMS[q] & 15) || ATOMS[q] & 32) continue;
            if (bursts) v += 8 + (ATOMS[q] & 15) * 8;                       /* takes it over */
            else if ((ATOMS[q] & 15) + 1 >= zRoom(q)) v -= 30;              /* would be taken over */
        }
        if (v > best) { best = v; sides[1].wantX = i % pz->w; sides[1].wantRot = i / pz->w; }
    }
}

static void atomStep(void)
{
    u8 robot = zTurn && !zTwo, i, *x = &zX[zTurn], *y = &zY[zTurn];
    u16 keys = zTurn ? joy2 : joy, fresh = zTurn ? joy2New : joyNew, dir;
    if (sides[0].state) {                       /* the atoms are moving */
        if (++zWait < 14) return;
        zWait = 0;
        for (i = 0; i < pz->w * pz->h; i++) if (zMarks[i] & 128) zCell(0, i);
        if (zMoves > 1 && !zCount(zTurn ? 0 : 32)) {
            zShowAtoms();
            if (!zTurn) { zCheer = 60; zPoints(1000); wonLevel(zTwo ? "PLAYER 1 WINS" : "YOU WIN!"); }
            else lostTry(zTwo ? "PLAYER 2 WINS" : "YOU LOSE");
            return;
        }
        if (zBurst()) return;
        zShowAtoms();
        sides[0].state = 0; zTurn ^= 1; zPaint = 0;
        if (zTurn && !zTwo) zPick();
        return;
    }
    if (robot) {
        fresh = dir = 0;
        if (++zWait < 8) return;
        zWait = 0;
        if (*x != sides[1].wantX) dir = *x < sides[1].wantX ? BUTTON_RIGHT : BUTTON_LEFT;
        else if (*y != sides[1].wantRot) dir = *y < sides[1].wantRot ? BUTTON_DOWN : BUTTON_UP;
        else fresh = BUTTON_A;
    } else dir = zKeys(keys, fresh, &sides[zTurn].held);
    if (dir & BUTTON_LEFT && *x) --*x;
    if (dir & BUTTON_RIGHT && *x < pz->w - 1) ++*x;
    if (dir & BUTTON_UP && *y) --*y;
    if (dir & BUTTON_DOWN && *y < pz->h - 1) ++*y;
    if (!(fresh & (BUTTON_A | BUTTON_B | BUTTON_C))) return;
    i = *y * pz->w + *x;
    if (ATOMS[i] & 15 && (ATOMS[i] & 32) != (zTurn ? 32 : 0)) { play_sound(g_cfg.sndHurt); return; }
    ATOMS[i] = (zTurn ? 32 : 0) | ((ATOMS[i] & 15) + 1);
    zCell(0, i);
    play_sound(g_cfg.sndSelect);
    if (zMoves < 2) zMoves++;
    zWait = 0; memset(zMarks, 0, sizeof(zMarks));
    sides[0].state = 1;
}

/* ------------------------------------------------------------ picture logic */
static u8 zAsk(u8 line, u8 down, u8 real, u8 *out)     /* the lengths of the runs in one line, in the answer or on the board */
{
    u8 n = 0, run = 0, i, len = down ? pz->h : pz->w;
    for (i = 0; i <= len; i++) {
        u8 x = down ? line : i, y = down ? i : line;
        if (i < len && (real ? pz->rows[y] >> x & 1 : sides[0].cell[y * pz->w + x] == 1)) run++;
        else if (run) { out[n++] = run; run = 0; }
    }
    if (!n) out[n++] = 0;
    return n;
}

static void zClue(u8 v, u16 x, u16 y) { char b[2] = {v > 9 ? '`' : '0' + v, 0}; zText(b, x, y); }     /* ` is a narrow 10 (builder.py) */
static void zAsked(void)                        /* the numbers around the picture */
{
    u8 i, k, n, r[8], left = 1, up = 1;
    for (i = 0; i < pz->h; i++) left = max(left, zAsk(i, 0, 1, r));
    for (i = 0; i < pz->w; i++) up = max(up, zAsk(i, 1, 1, r));
    up++;
    HOLD
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_FONT_INDEX), (pz->x[0] - left) << 1, pz->y << 1, left << 1, pz->h << 1);
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_FONT_INDEX), pz->x[0] << 1, (pz->y << 1) - up, pz->w << 1, up);
    FREE
    for (i = 0; i < pz->h; i++) {
        s16 x = pz->x[0] << 1;
        n = zAsk(i, 0, 1, r);
        for (k = n; k; k--) { zClue(r[k - 1], x - 1, ((pz->y + i) << 1) + 1); x -= 2; }
    }
    for (i = 0; i < pz->w; i++) {
        n = zAsk(i, 1, 1, r);
        for (k = 0; k < n; k++) zClue(r[k], ((pz->x[0] + i) << 1) + 1, (pz->y << 1) - n + k);
    }
}

static u8 zSame(u8 line, u8 down)
{
    u8 a[8], b[8], n = zAsk(line, down, 1, a), k;
    if (zAsk(line, down, 0, b) != n) return 0;
    for (k = 0; k < n; k++) if (a[k] != b[k]) return 0;
    return 1;
}

static void pictureStep(void)
{
    Side *s = &sides[0];
    u16 dir = zKeys(joy, joyNew, &s->held);
    u8 i, was, press = joyNew & (BUTTON_A | BUTTON_B | BUTTON_C) ? 1 : 0;
    if (dir & BUTTON_LEFT) zX[0] = zX[0] ? zX[0] - 1 : pz->w - 1;
    if (dir & BUTTON_RIGHT) zX[0] = zX[0] < pz->w - 1 ? zX[0] + 1 : 0;
    if (dir & BUTTON_UP) zY[0] = zY[0] ? zY[0] - 1 : pz->h - 1;
    if (dir & BUTTON_DOWN) zY[0] = zY[0] < pz->h - 1 ? zY[0] + 1 : 0;
    i = zY[0] * pz->w + zX[0]; was = s->cell[i];
    if (press) zPaint = joyNew & BUTTON_A ? (was == 1 ? 0 : 1) : was == 2 ? 0 : 2;
    else if (!dir || !(joy & (BUTTON_A | BUTTON_B | BUTTON_C))) return;     /* held: the same in the next cell */
    if (was == zPaint || (!press && was && zPaint)) return;
    s->cell[i] = zPaint;
    if (pz->strict && zPaint == 1 && !(pz->rows[zY[0]] >> zX[0] & 1)) {     /* wrong: it costs a heart */
        s->cell[i] = 2;
        zCell(0, i);
        play_sound(g_cfg.sndHurt);
        hudDirty = 1;
        if (game.hp <= 1) { game.hp = 0; lostTry("TOO MANY MISTAKES"); return; }
        game.hp--;
        return;
    }
    zCell(0, i);
    play_sound(g_cfg.sndSelect);
    if (!zSame(zY[0], 0) || !zSame(zX[0], 1)) return;
    for (i = 0; i < pz->h; i++) if (!zSame(i, 0)) return;
    for (i = 0; i < pz->w; i++) if (!zSame(i, 1)) return;
    for (i = 0; i < pz->w * pz->h; i++) if (s->cell[i] == 2) { s->cell[i] = 0; zCell(0, i); }
    zX[0] = NONE8;                              /* no cursor on the finished picture */
    zCheer = 60; zPoints(1000);
    drawAll();                                  /* and it shows in the colours of the map */
    drawSprites();
    frame();
    wonLevel(pz->name ? pz->name : "WELL DONE!");
}

/* ------------------------------------------------------------ all of them */
static void puzzleStart(void)
{
    u8 who, i, k;
    pz = lv->puzzle;
    if (!pz) return;
    memset(sides, 0, sizeof(sides));
    zTwo = zTurn = zWait = zMoves = zCheer = zPaint = zPairs = 0;
    zLeft = pz->goal;
    zAidStart();
    zX[0] = pz->kind == Z_PICTURE ? 0 : (pz->w - 1) >> 1; zX[1] = pz->w >> 1;
    zY[0] = zY[1] = pz->kind == Z_PICTURE ? 0 : pz->h >> 1;
    if (pz->kind != Z_PICTURE) for (who = 0; who < 2; who++)            /* what lies on the board in the map */
        for (i = 0; i < pz->w * pz->h; i++) {
            u16 m = lv->map[(pz->y + i / pz->w) * lv->w + pz->x[who] + i % pz->w];
            for (k = Y_FRUIT; k < Y_FULL && pz->tiles[k] != m; k++);
            if (pz->kind == Z_PAIRS) { if (k <= Y_STONE) sides[who].cell[i] = k; }
            else if (k >= Y_ME && k < Y_FULL) zMoves = 2, sides[who].cell[i] = k >= Y_FOE ? 32 | (k - Y_FOE + 1) : k - Y_ME + 1;
        }
    zEnd = 0;
    sides[0].seed = sides[1].seed = random();
    for (who = 0; who < 2; who++) {
        Side *s = &sides[who];
        if (pz->flags & ZF_FAIR) { s->nextA = zBag(s); s->nextB = zBag(s); } else { s->nextA = zFruit(); s->nextB = zFruit(); }
    }
}

static void puzzleDraw(void)                    /* the whole board, after the level itself */
{
    u8 who, i;
    if (!pz) return;
    for (who = 0; who < (pz->kind == Z_PAIRS && pz->rival ? 2 : 1); who++) {
        for (i = 0; i < pz->w * pz->h; i++) zCell(who, i);
        if (pz->kind == Z_PAIRS) { zText("NEXT", (pz->x[who] + pz->w + 1) << 1, 1); zTile(who, pz->w + 1, 1, sides[who].nextB); zTile(who, pz->w + 1, 2, sides[who].nextA); }
    }
    if (pz->kind == Z_PAIRS) zShowLeft();
    if (pz->kind == Z_ATOMS) { zText(" YOU ", 9, 1); zText("RIVAL", 27, 1); zShowAtoms(); }
    if (pz->kind == Z_PICTURE) zAsked();
}

static u16 zSprite(u16 n, s16 x, s16 y, u8 role)
{
    const u16 *q = lv->meta[pz->tiles[role]];
    u8 k;
    for (k = 0; k < 4; k++, n++) VDP_setSpriteFull(n, x + (k & 1 ? 8 : 0) - camX, y + (k & 2 ? 8 : 0) - camY + HUD_H, SPRITE_SIZE(1, 1), q[k] + frontTile, n + 1);
    return n;
}

static u16 puzzleSprites(u16 n)                 /* the falling pairs, or the cursor */
{
    u8 who;
    if (pz->kind != Z_PAIRS) {
        who = pz->kind == Z_ATOMS ? zTurn : 0;
        if (zX[who] == NONE8 || (pz->kind == Z_ATOMS && sides[0].state)) return n;
        return zSprite(n, (pz->x[0] + zX[who]) << 4, (pz->y + zY[who]) << 4, Y_CURSOR);
    }
    for (who = 0; who < (pz->rival ? 2 : 1); who++) {
        Side *s = &sides[who];
        s16 x = (pz->x[who] + s->x) << 4, y = ((pz->y + s->y) << 4) + (s->off >> 4);
        if (s->state != S_FALL) continue;
        if (!who && zTipShown(s) && game.frames & 32) {                 /* the hint: marks and the gems by turns */
            n = zSprite(n, (pz->x[0] + zTip.a % pz->w) << 4, (pz->y + zTip.a / pz->w) << 4, game.frames & 16 ? s->a : Y_CURSOR);
            n = zSprite(n, (pz->x[0] + zTip.b % pz->w) << 4, (pz->y + zTip.b / pz->w) << 4, game.frames & 16 ? s->b : Y_CURSOR);
        }
        n = zSprite(n, x, y, s->a);
        n = zSprite(n, x + (aroundX[s->rot] << 4), y + (aroundY[s->rot] << 4), s->b);
    }
    return n;
}

static void puzzleStep(void)
{
    u8 an = AN_STAND, i;
    if (pz->rival && joy2New && !zTwo) { zTwo = 1; joy2New = 0; if (pz->kind == Z_ATOMS) zText("2UP  ", 27, 1); }     /* a friend takes over from the computer */
    if (zEnd) {                                                         /* the board of the one who lost turns to stone */
        if (zEnd > 19 && !(zEnd & 3)) for (i = 0; i < pz->w; i++) { u8 q = (20 - (zEnd >> 2)) * pz->w + i; if (q < pz->w * pz->h && sides[zLoser].cell[q]) zTile(zLoser, i, q / pz->w, Y_STONE); }
        if (!--zEnd) { zFinish(zLoser); return; }
    } else if (pz->kind == Z_PAIRS) {
        pairStep(0);
        if (pz->rival && nextState == ST_PLAY && !zEnd) pairStep(1);
        zBlink(0); zBlink(1);
    } else if (pz->kind == Z_ATOMS) atomStep();
    else pictureStep();
    if (zAid.actT) zAid.actT--;
    if (zCheer) { zCheer--; if (SPR(&player)->len[AN_CHEER]) an = AN_CHEER; }
    if (pz->flags & ZF_MOODS && pz->rival) {
        zMoodStep(0); zMoodStep(1);
        if (sides[0].mood || sides[0].moodT) an = zPose(SPR(&player), sides[0].mood);
    }
    player.inv = 0;
    setAnim(&player, an);
    animate(&player);
}
