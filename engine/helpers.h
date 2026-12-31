/* Falling gems for one player: a hint for beginners, an endless game that gets harder, and figures that help. puzzle.h plays
   the game. Off until the level asks for it (Puzzle.flags and Puzzle.help, see app/puzzles.py). */
enum { ZF_HINT = 16, ZF_ENDLESS = 32, ZF_HELP = 64 };                           /* flags, after those of duel.h */
enum { ZH_NONE, ZH_SWEEP, ZH_PAINT, ZH_BREAK };                                 /* what a figure does: two bits each in Puzzle.help */
#define HELP_AT 24                              /* so many gems before somebody comes */
#define LEVEL_AT 30                             /* and before the endless game gets harder */
static struct { u8 n, a, b, ready; s16 best; } zTip;
static struct { u8 many, turn, left, acting, actT, kept, level, hop[3]; u16 got; } zAid;
#define HELPS (pz->flags & ZF_HELP && zAid.many)
#define SIDE_COL ((pz->x[0] + pz->w + 1) << 1)

/* ------------------------------------------------------------ the hint: where the pair would do most good */
static void zTipStart(void) { zTip.n = zTip.ready = 0; zTip.best = -30000; }
static void zTipStep(Side *s)                   /* two ways of dropping the pair in each frame */
{
    u8 k, a, b, ia = 0, ib = 0;
    s16 high, v;
    if (!(pz->flags & ZF_HINT) || zTip.ready) return;
    for (k = 0; k < 2; k++, zTip.n++) {
        if (zTip.n >= pz->w << 2) { zTip.ready = zTip.best > -30000; return; }
        high = zSpot(s, zTip.n, &ia, &ib);
        if (high < 0) continue;
        s->cell[ia] = s->a; s->cell[ib] = s->b;
        memset(zMarks, 0, pz->w * pz->h);
        a = zGroup(s->cell, ia, 1); b = zGroup(s->cell, ib, 2);
        s->cell[ia] = s->cell[ib] = 0;
        v = min(a, 4) * min(a, 4) * 4 + min(b, 4) * min(b, 4) * 4 + high * 5;
        if (a > 3 || b > 3) v += 60;
        if (high < 3) v -= 90;
        if (high < 7 && (ia % pz->w == (pz->w - 1) >> 1 || ib % pz->w == (pz->w - 1) >> 1)) v -= (7 - high) * 20;    /* the way in stays free */
        if (v > zTip.best) { zTip.best = v; zTip.a = ia; zTip.b = ib; }
    }
}
static u8 zTipShown(const Side *s) { return zTip.ready && s->state == S_FALL && s->y < min(zTip.a, zTip.b) / pz->w; }

/* ------------------------------------------------------------ what is written beside the board */
static void zShowAid(void)
{
    if (pz->flags & ZF_ENDLESS) { zText("LEVEL", SIDE_COL, 8); zNumber(zAid.level, 3, SIDE_COL, 9); }
    if (!HELPS) return;
    zText("HELP", SIDE_COL, 14);
    if (zAid.left) zNumber(zAid.left, 4, SIDE_COL, 15); else zText("UP! ", SIDE_COL, 15);
}

static const char *zHowFar(void)                 /* said when the endless game is over */
{
    static char s[24] = "YOU GOT TO LEVEL ";
    intToStr(zAid.level, s + 17, 1);
    return s;
}

static void zAidStart(void)
{
    memset(&zAid, 0, sizeof(zAid));
    zAid.left = HELP_AT; zAid.level = 1; zTip.ready = 0;
}

static void zAidGot(Side *s, u16 n)             /* the player cleared n gems */
{
    if (HELPS && zAid.left) {
        zAid.left = zAid.left > n ? zAid.left - n : 0;
        if (!zAid.left) play_lifted(g_cfg.sndGoal, 7);
    }
    if (pz->flags & ZF_ENDLESS) {
        zAid.got += n;
        if (zAid.got >= LEVEL_AT) {             /* faster, and some stones */
            zAid.got -= LEVEL_AT;
            if (zAid.level < 99) zAid.level++;
            if (zAid.level > 2) s->waste += min(zAid.level - 1, pz->w);
            zPoints(100);
        }
    }
    zShowAid();
}

/* ------------------------------------------------------------ a figure does its work. The pair waits, and comes again from the top */
static void zPaintOver(Side *s)                 /* the rarest colour becomes the commonest */
{
    u8 many[Y_STONE] = {0}, i, size = pz->w * pz->h, few = 0, most = 0;
    for (i = 0; i < size; i++) if (s->cell[i] < Y_STONE) many[s->cell[i]]++;
    for (i = Y_FRUIT; i < Y_STONE; i++) if (many[i] && (!most || many[i] > many[most])) most = i;
    for (i = Y_FRUIT; i < Y_STONE; i++) if (many[i] && i != most && (!few || many[i] < many[few])) few = i;
    if (few) for (i = 0; i < size; i++) if (s->cell[i] == few) { s->cell[i] = most; zCell(0, i); }
}

static void zAidCall(Side *s)
{
    u8 job = pz->help >> (zAid.turn << 1) & 3, i, x, n = 0, size = pz->w * pz->h;
    if (!HELPS || zAid.left || !zHeap(s)) return;
    zAid.acting = zAid.turn; zAid.actT = 64; zAid.kept = 1;
    zAid.turn = (zAid.turn + 1) % zAid.many;
    zAid.left = HELP_AT;
    s->state = S_SETTLE; s->t = s->chain = 0;
    if (job == ZH_PAINT) zPaintOver(s);
    else {
        if (job == ZH_SWEEP) { for (i = size - pz->w * 2; i < size; i++) if (s->cell[i]) s->cell[i] |= POP; }      /* the two lowest rows */
        else {                                  /* every stone, and what lies on top in each column */
            for (i = 0; i < size; i++) if (s->cell[i] == Y_STONE) s->cell[i] |= POP;
            for (x = 0; x < pz->w; x++) { i = zTop(s, x); if (i < pz->h) s->cell[i * pz->w + x] |= POP; }
        }
        for (i = 0; i < size; i++) if (s->cell[i] & POP) { zCell(0, i); n++; }
        s->state = S_POP;
        zPoints(n * 10);
    }
    play_sound(g_cfg.sndGoal);
    zShowAid();
}

static void zHelper(Actor *a)                   /* an enemy on the map is a friend here: it waits, hops when it is ready, and works */
{
    u8 i, me = 0, mood, was;
    for (i = 1; &actors[i] != a; i++) if (actors[i].on && FOE_KIND(actors[i].kind)) me++;
    if (me > 2) me = 2;
    if (zAid.many <= me) { zAid.many = me + 1; zShowAid(); }
    mood = zAid.actT && zAid.acting == me ? ZM_ROAR : !zAid.left && zAid.turn == me ? ZM_HAPPY : zHeap(&sides[0]) > pz->w * pz->h * 5 / 8 ? ZM_AFRAID : ZM_CALM;
    was = zAid.hop[me];
    i = game.frames & 15;
    zAid.hop[me] = mood == ZM_HAPPY ? (i < 8 ? i : 15 - i) : 0;
    a->left = a->homeX > pz->x[0] << 4; a->vx = a->vy = 0; a->inv = 0;
    a->y += (s32)(was - zAid.hop[me]) << 8;
    setAnim(a, zPose(SPR(a), mood));
    animate(a);
}
