/* A level's own rules, aims to win it by, and minigames: a level that is played in the middle of another. Included by engine.c. */

/* ------------------------------------------------------------ own rules */
static u32 aimFrom;                             /* what the player had when the level began */
static u16 beat, aimSeen;                       /* enemies beaten in this level; the number that the status bar shows */

static void twistStart(void)                    /* a level begins */
{
    if (tw && tw->off) bagChanged();            /* what the last level took away comes back */
    tw = lv->twist != NONE8 ? &g_twists[lv->twist] : NULL;
    grav = tw ? tw->grav : g_cfg.gravity;
    beat = 0; aimSeen = 0xFFFF;
    aimFrom = !tw ? 0 : tw->aim == AIM_SCORE ? game.score : tw->aim == AIM_COLLECT ? *purse(tw->obj) : 0;
}

/* the figure with other legs, and the buttons as this level wants them */
static const ObjDef *twisted(const ObjDef *d)
{
    static ObjDef own;
    own = *d;
    own.speed = mulsw(d->speed, tw->speed) >> 8;
    own.jump = mulsw(d->jump, tw->jump) >> 8;
    if (d->flags & F_MOMENTUM) own.pickUp = max(mulsw(d->pickUp, tw->speed) >> 8, 1);
    own.flags = (d->flags & ~tw->off) | tw->on;
    if (tw->off) powers &= ~tw->off;
    if (tw->flags & TW_MIRROR) {
        u16 k = joy & (BUTTON_LEFT | BUTTON_RIGHT), m = joyNew & (BUTTON_LEFT | BUTTON_RIGHT);
        if (k == BUTTON_LEFT || k == BUTTON_RIGHT) joy ^= BUTTON_LEFT | BUTTON_RIGHT;
        if (m == BUTTON_LEFT || m == BUTTON_RIGHT) joyNew ^= BUTTON_LEFT | BUTTON_RIGHT;
    }
    if (tw->flags & TW_RUN) { joy = (joy & ~BUTTON_LEFT) | BUTTON_RIGHT; joyNew &= ~(BUTTON_LEFT | BUTTON_RIGHT); }
    if (tw->flags & TW_NOJUMP) {
        u16 k = lv->mode == MODE_PLATFORM ? BUTTON_A | BUTTON_C : lv->mode == MODE_BRAWL ? BUTTON_C : 0;
        joy &= ~k; joyNew &= ~k;
    }
    if (tw->flags & TW_NOHIT) {
        u16 k = lv->mode == MODE_BRAWL ? BUTTON_A | BUTTON_B : BUTTON_B;
        joy &= ~k; joyNew &= ~k;
    }
    return &own;
}

/* ------------------------------------------------------------ aims */
static u16 aimLeft(void)                        /* how much there is left to do */
{
    u32 now;
    u16 k = 0;
    u8 i;
    if (tw->aim == AIM_DEFEAT) {
        if (tw->n) return tw->n > beat ? tw->n - beat : 0;
        for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && !actors[i].dying && FOE(&actors[i]) && !HARMLESS(&actors[i])) k++;
        return k;
    }
    now = tw->aim == AIM_SCORE ? game.score : *purse(tw->obj);
    if (now < aimFrom) aimFrom = now;           /* what was lost must not count against the player */
    now -= aimFrom;
    return now < tw->n ? tw->n - now : 0;
}

static void aimStep(void)
{
    u16 n;
    if (!tw || tw->aim < AIM_COLLECT || tw->aim > AIM_SCORE || (game.frames & 7) || nextState != ST_PLAY || player.dying) return;
    n = aimLeft();
    if (n != aimSeen) { aimSeen = n; hudDirty = 1; }
    if (!n) wonLevel("WELL DONE!");
}

/* ------------------------------------------------------------ minigames */
/* All that the engine remembers is put aside, the minigame is played, and everything is put back. So the player
   returns to the same place, and nothing in the level has moved. The marks are the ends of what engine.o has in
   memory: that is why it is compiled with -fno-data-sections (builder.py), which keeps it in two pieces. */
static u8 zeroEnd[2] __attribute__((section(".bss.zz"), used, aligned(2)));
static u8 dataEnd[2] __attribute__((section(".data.zz"), used, aligned(2))) = {1, 1};
static u8 *stash;
#define NOTHING_KEPT asm volatile("" : : : "memory")        /* the compiler must not remember any value across the copy */

static void ramCopy(u8 back)
{
    u8 *a, *b;
    u16 na, nb;
    asm volatile("lea .bss,%0" : "=a"(a));
    asm volatile("lea .data,%0" : "=a"(b));
    na = zeroEnd - a; nb = dataEnd - b;
    if (!back && !(stash = MEM_alloc(na + nb))) return;
    {
        u8 *p = stash;                          /* itself one of the things that are copied */
        NOTHING_KEPT;
        if (back) { memcpy(a, p, na); memcpy(b, p + na, nb); } else { memcpy(p, a, na); memcpy(p + na, b, nb); }
        NOTHING_KEPT;
        if (back) MEM_free(p);
    }
}

static __attribute__((noinline)) u8 putAside(void)
{
    miniAsk = 0;
    nextState = ST_PLAY;
    ramCopy(0);
    return stash != NULL;
}

static __attribute__((noinline)) void putBack(u8 won)       /* what was won in the minigame is kept */
{
    u16 coins = game.coins, keys = joy, own[104], numbers[NUMS];
    u32 score = game.score;
    u8 bag[sizeof(items)], lives = game.lives;
    memcpy(own, got, sizeof(got)); memcpy(bag, items, sizeof(items)); memcpy(numbers, nums, sizeof(numbers));
    ramCopy(1);
    stash = NULL;
    if (won) {
        game.score = score; game.coins = coins; game.lives = lives;
        memcpy(got, own, sizeof(got)); memcpy(items, bag, sizeof(items));
        bagChanged();
    }
    memcpy(nums, numbers, sizeof(numbers));
    joy = keys; joyNew = 0;
    labels = 0; hudDirty = 1;
    resume = won ? 2 : 1;
}

static u8 miniTurn(u8 *n, u8 r)                 /* after a level: is a minigame about to begin, or over? 1 = play level n now */
{
    if (miniAsk) {
        *n = miniTo;
        if (!putAside()) { *n = game.level; resume = 3; return 1; }
        miniOn = 1; miniLost = 0;
        byDoor = byRoom = inRooms = backHere = 0; mapLevel = saveRoom = NONE8;
        game.hp = 0;
        noPowers();
        return 1;
    }
    if (!miniOn) return 0;
    if (r == ST_TITLE) { MEM_free(stash); miniOn = 0; return 0; }
    if (r == ST_GOTO && !miniLost && nextLevel < g_levelCount) { *n = nextLevel; return 1; }      /* a minigame of several levels */
    putBack(r == ST_NEXT || r == ST_WIN);
    *n = game.level;
    return 1;
}

static u8 miniLevel(u8 n) { return g_levels[n].twist != NONE8 && (g_twists[g_levels[n].twist].flags & TW_MINI); }
