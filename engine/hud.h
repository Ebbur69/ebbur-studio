/* The status bar at the top of the screen: two rows, one look for each kind of game. */

enum { HUD_JUMP, HUD_ADVENTURE, HUD_ARCADE, HUD_FIGHT, HUD_RACE, HUD_SPORT, HUD_MAP, HUD_SPEED, HUD_PUZZLE, HUD_OWN };      /* LevelDef.hud */
#define ICON (TILE_USER_INDEX + 10)
enum { I_HEAD, I_COIN, I_KEY, I_CLOCK, I_FULL, I_HALF, I_EMPTY, I_MARK, I_BIG };            /* I_BIG: four large digits, two patterns each */
#define LIVES_COUNT (lv->hud_ != HUD_RACE && lv->hud_ != HUD_SPORT && lv->hud_ != HUD_PUZZLE && !duel)      /* no lives in a match, a race or a puzzle */

static const u32 bigDigits[10][16] = {
    { 0xeeeeeeee, 0xefffffee, 0xfffffffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xeeeeeeee, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeeee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeffffffe, 0xffffffee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffffffee, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeffffffe, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeffffffe, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xeeeeeeee, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeeee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xffffffee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffffffee, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeffffffe, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xffffffee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffeeeeee, 0xffffffee, 0xfffffffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeeee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xfffffffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xfffffffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xefffffee, 0xeeeeeeee },
    { 0xeeeeeeee, 0xefffffee, 0xfffffffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xffeeeffe, 0xfffffffe, 0xeffffffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeeeeeffe, 0xeffffffe, 0xefffffee, 0xeeeeeeee }
};
static u16 hudWas[2][40];                       /* what is on the screen, so that only changes are written */
static u8 bigWas[4];
static u16 pushes;                              /* how many times a block was moved in this level */

static u32 bestScore(void);

static void ownPut(u16 x, u16 tile);

static void put(u16 x, u16 y, u16 tile)
{
    if (CLEAR) { ownPut(x, tile); return; }
    if (hudWas[y][x] == tile) return;
    hudWas[y][x] = tile;
    HOLD VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(PAL0, 1, 0, 0, tile), x, y); FREE
}

static void hudText(const char *s, u16 x, u16 y) { while (*s && x < 40) put(x++, y, TILE_FONT_INDEX + *s++ - 32); }
static void hudName(const char *s, u16 x, u16 y, u16 room, u8 right)        /* fills the whole room */
{
    u16 i, n = min(textLen(s), room), a = right ? room - n : 0;
    for (i = 0; i < room; i++) put(x + i, y, TILE_FONT_INDEX + (i >= a && i < a + n ? s[i - a] - 32 : 0));
}
static void hudGap(u16 x, u16 y, u16 n) { while (n--) put(x++, y, TILE_FONT_INDEX); }

static void hudNumber(u32 v, u16 digits, u16 x, u16 y)
{
    x += digits;
    if (v < 65536) {
        u16 w = v;
        while (digits--) { u32 q = divmodu(w, 10); put(--x, y, TILE_FONT_INDEX + 16 + (q >> 16)); w = q; }
    } else while (digits--) { put(--x, y, TILE_FONT_INDEX + 16 + v % 10); v /= 10; }
}

static void hudCount(u16 icon, u16 v, u16 digits, u16 x, u16 y)             /* a picture and how many */
{
    put(x, y, ICON + icon);
    hudText("x", x + 1, y);
    hudNumber(v, digits, x + 2, y);
}

#define OWN_SHOWN (g_own[0] != NONE8 && lv->hud_ != HUD_RACE && lv->hud_ != HUD_SPORT && lv->hud_ != HUD_SPEED && !duel && !(lv->flags & LF_BONUS))
#define COUNTS (tw && tw->aim >= AIM_COLLECT && tw->aim <= AIM_SCORE)      /* the level has something to count */
static void hudOwn(u16 x, u16 x2, u16 y)        /* the game's own things to collect; their pictures lie where the big digits are otherwise */
{
    if (COUNTS) { hudText("LEFT", x, y); hudNumber(aimLeft(), tw->aim == AIM_SCORE ? 4 : 3, x + 5 - (tw->aim == AIM_SCORE), y); return; }
    if (g_own[0] != NONE8) hudCount(I_BIG, got[g_own[0]], 3, x, y);
    if (g_own[1] != NONE8 && x2) hudCount(I_BIG + 1, got[g_own[1]], 3, x2, y);
}
static void hudTime(u16 x, u16 y)               /* what is left, or what has passed */
{
    u16 s = lv->time ? max((s16)lv->time - (s16)game.seconds, 0) : game.seconds, m;
    u32 q = divmodu(s, 60);
    m = min((u16)q, 99); s = q >> 16;
    if (m > 9) hudNumber(m, 2, x, y); else { hudGap(x, y, 1); hudNumber(m, 1, x + 1, y); }
    hudText(":", x + 2, y);
    hudNumber(s, 2, x + 3, y);
}

static void hudBar(u16 x, u16 y, u16 n, u16 v, u16 all)
{
    u16 i, half = divu((u32)min(v, all) * (n << 1) + all - 1, max(all, 1));
    for (i = 0; i < n; i++) { put(x + i, y, ICON + (half > 1 ? I_FULL : half ? I_HALF : I_EMPTY)); half = half > 1 ? half - 2 : 0; }
}

static void hudBarLeft(u16 x, u16 y, u16 n, u16 v, u16 all)                 /* the same, emptied towards the right */
{
    u16 i, full = divu((u32)min(v, all) * n + all - 1, max(all, 1));
    for (i = 0; i < n; i++) put(x + i, y, ICON + (i >= n - full ? I_FULL : I_EMPTY));
}

static void hudBig(u16 slot, u16 digit, u16 x)  /* digit 10 = empty */
{
    u16 t = ICON + I_BIG + (slot << 1);
    if (digit > 9) { hudGap(x, 0, 1); hudGap(x, 1, 1); return; }
    if (bigWas[slot] != digit) { bigWas[slot] = digit; HOLD VDP_loadTileData(bigDigits[digit], t, 2, CPU); FREE }
    put(x, 0, t); put(x, 1, t + 1);
}

static void hudHearts(u16 x, u16 y)
{
    u16 i;
    if (more.tanks) { hudBar(x, y, 8, game.hp, game.maxHp); return; }      /* with larger tanks */
    for (i = 0; i < 8; i++) put(x + i, y, i < game.hp ? TILE_USER_INDEX : i < game.maxHp ? TILE_USER_INDEX + 1 : TILE_FONT_INDEX);
}

static void hudKeys(u16 x, u16 y) { if (game.keys) hudCount(I_KEY, game.keys, 2, x, y); else hudGap(x, y, 4); }

static void hudFoe(u16 n, u16 x, u16 w)         /* the name and strength of an enemy */
{
    const Actor *a = &actors[n];
    if (!n || !a->on || a->dying) { hudGap(x, 0, w); hudGap(x, 1, w); return; }
    hudName(DEF(a)->name, x, 0, w, 1);
    hudBarLeft(x, 1, w, a->hp, DEF(a)->hp);
}

static void hudBonus(void)
{
    u16 n = game.coins - bonusFrom;
    put(2, 0, ICON + I_COIN);
    /* the digits start right after the picture */
    if (n > 99) { hudBig(0, n / 100 % 10, 4); hudBig(1, n / 10 % 10, 5); hudBig(2, n % 10, 6); }
    else if (n > 9) { hudBig(0, n / 10, 4); hudBig(1, n % 10, 5); hudBig(2, 10, 6); }
    else { hudBig(0, n, 4); hudBig(1, 10, 5); hudBig(2, 10, 6); }
    hudText("GET", 9, 0); hudNumber(lv->need, 2, 13, 0); hudText(g_cfg.coin, 16, 0);
    hudBar(9, 1, 20, n, lv->need);
    hudNumber(game.score, 7, 31, 0);
}

static void hudDuel(void)
{
    u8 side, i;
    for (side = 0; side < 2; side++) {
        const Actor *a = side ? &actors[duel] : &player;
        hudName(versus ? (side ? "PLAYER 2" : "PLAYER 1") : DEF(a)->name, side ? 27 : 2, 0, 11, side);
        if (side) hudBarLeft(24, 1, 14, a->hp, DEF(a)->hp);
        else hudBar(2, 1, 14, game.hp, game.maxHp);
        for (i = 0; i < 2; i++) put(side ? 24 + i : 15 - i, 0, rounds[side] > i ? ICON + I_MARK : TILE_FONT_INDEX + '.' - 32);
    }
    if (lv->time) {
        u16 s = max((s16)lv->time - (s16)game.seconds, 0);
        hudBig(0, s / 10 % 10, 19); hudBig(1, s % 10, 20);
    }
}

static void hudRace(void)
{
    static const char ends[4][3] = { "ST", "ND", "RD", "TH" };
    u16 p = racePlace(), v = max(-player.vy >> 2, 0), i, at;
    hudBig(0, min(p, 9), 2);
    hudText(ends[min(p, 4) - 1], 3, 0);
    hudText("TOP", 3, 1); hudNumber(min(lv->need, 9), 1, 7, 1);
    hudNumber(v, 3, 11, 0); hudText("KM/H", 15, 0);
    hudBar(11, 1, 8, v, max(DEF(&player)->speed >> 2, 1));
    at = mulw(lv->h - min(PX(player.y) >> 4, lv->h), 11) / lv->h;
    for (i = 0; i < 11; i++) put(21 + i, 1, i == at ? ICON + I_HEAD : TILE_FONT_INDEX + '-' - 32);
    hudText("GOAL", 28, 0);
    hudText("TIME", 35, 0);
    hudTime(34, 1);
}

static void hudSport(void)
{
    u8 side;
    hudName(versus ? "PLAYER 1" : "HOME", 3, 0, 10, 1);
    hudName(versus ? "PLAYER 2" : "AWAY", 27, 0, 10, 0);
    for (side = 0; side < 2; side++) {
        u16 n = goals[side], x = side ? 24 : 14;
        hudBig(side << 1, n > 9 ? n / 10 % 10 : side ? n : 10, x);
        hudBig((side << 1) + 1, n > 9 || !side ? n % 10 : 10, x + 1);
    }
    hudTime(17, 0);
    hudText("TO", 18, 1); if (lv->need > 9) hudNumber(lv->need, 2, 21, 1); else hudNumber(lv->need, 1, 21, 1);
}

static void hudSpeed(u8 rich)
{
    u16 n = game.coins;
    put(2, 0, ICON + I_COIN);
    /* the digits start right after the picture */
    if (n > 99) { hudBig(0, n / 100 % 10, 4); hudBig(1, n / 10 % 10, 5); hudBig(2, n % 10, 6); }
    else if (n > 9) { hudBig(0, n / 10, 4); hudBig(1, n % 10, 5); hudBig(2, 10, 6); }
    else { hudBig(0, n, 4); hudBig(1, 10, 5); hudBig(2, 10, 6); }
    if (!rich) hudHearts(9, 1);
    hudKeys(9, 0);
    if (bossNo) hudFoe(bossNo, 14, 12);
    else { hudText("TIME", 18, 0); hudTime(17, 1); }
    hudText("SCORE", 33, 0); hudNumber(game.score, 7, 31, 1);
    hudCount(I_HEAD, game.lives, 2, 27, 0);
}

static void hudPuzzle(void)
{
    u8 i, k, all = 0, done = 0;
    for (i = 1; i < FIRST_SHOT; i++) {
        const Actor *s = &actors[i];
        if (!s->on || s->kind != K_SPOT) continue;
        all++;
        for (k = 1; k < FIRST_SHOT; k++)
            if (actors[k].on && actors[k].kind == K_BLOCK && abs(PX(actors[k].x - s->x)) < 8 && abs(PX(actors[k].y - s->y)) < 8) { done++; break; }
    }
    hudText("PUZZLE", 2, 0); hudNumber(game.level + 1, 2, 9, 0);
    hudName(lv->name, 2, 1, 16, 0);
    for (i = 0; i < min(all, 8); i++) put(20 + i, 0, i < done ? ICON + I_MARK : TILE_FONT_INDEX + '.' - 32);
    hudNumber(done, 1, 20, 1); hudText("OF", 22, 1); hudNumber(all, 1, 25, 1);
    hudText("PUSHES", 28, 0); hudNumber(pushes, 3, 35, 0);
    hudText("TIME", 28, 1); hudTime(34, 1);
}

#include "hudown.h"

static void drawHud(void)
{
    u8 rich = (DEF(&player)->flags & F_COINS) != 0, pay = !rich && (g_cfg.flags & CF_COINS), boss_ = bossNo;
    hudDirty = 0;
    if (CLEAR) { drawOwnHud(rich, pay); return; }
    if (!labels) {
        labels = 1;
        memsetU16(hudWas[0], TILE_FONT_INDEX, 80);
        memset(bigWas, 0xFF, sizeof(bigWas));
        fillRows(0, 2);
    }
    if (duel) { hudDuel(); return; }
    if (lv->flags & LF_BONUS) { hudBonus(); return; }
    switch (lv->hud_) {
    case HUD_RACE: hudRace(); return;
    case HUD_SPORT: hudSport(); return;
    case HUD_SPEED: hudSpeed(rich); return;
    case HUD_PUZZLE: hudPuzzle(); hudOwn(13, 0, 0); return;
    case HUD_MAP:
        hudCount(I_HEAD, game.lives, 2, 2, 0);
        if (pay || rich) hudCount(I_COIN, game.coins, 3, 2, 1);
        hudName(entryName != NONE8 ? g_levels[entryName].name : "", 8, 1, 30, 1);
        hudNumber(game.score, 7, 31, 0);
        hudOwn(10, 16, 0);
        return;
    case HUD_ARCADE:
        hudText("1UP", 2, 0);
        hudNumber(game.score, 7, 2, 1);
        if (!boss_) hudOwn(8, 23, 0);
        if (boss_) hudFoe(boss_, 12, 14);
        else if (lv->time) { put(18, 0, ICON + I_CLOCK); hudTime(16, 1); }
        else { u32 b = bestScore(); hudText("HIGH", 17, 0); hudNumber(max(b, game.score), 7, 15, 1); }
        hudCount(I_HEAD, game.lives, 2, 34, 0);
        if (rich) hudCount(I_COIN, game.coins, 3, 29, 1);
        else if (!pz || pz->strict) { hudBar(30, 1, 8, game.hp, game.maxHp); if (pay) hudCount(I_COIN, game.coins, 3, 28, 0); }
        return;
    case HUD_FIGHT:
        hudName(DEF(&player)->name, 2, 0, 12, 0);
        if (rich) hudCount(I_COIN, game.coins, 3, 2, 1);
        else hudBar(2, 1, 12, game.hp, game.maxHp);
        hudCount(I_HEAD, game.lives, 2, 15, 0);
        if (lv->time) hudTime(20, 0);
        else if (pay) hudCount(I_COIN, game.coins, 3, 20, 0);
        hudNumber(game.score, 7, 16, 1);
        if (boss_ || foe || (g_own[0] == NONE8 && !COUNTS)) hudFoe(boss_ ? boss_ : foe, 26, 12); else { hudGap(31, 0, 1); hudGap(26, 1, 12); hudOwn(26, 32, 0); }
        if (goT & 16) hudText("GO >>", 33, 0);
        return;
    case HUD_ADVENTURE:
        if (rich) hudCount(I_COIN, game.coins, 3, 2, 1);
        else { hudText("LIFE", 2, 0); hudHearts(2, 1); if (pay) hudCount(I_COIN, game.coins, 3, 12, 0); }
        hudKeys(12, 1);
        hudCount(I_HEAD, game.lives, 2, 34, 0);
        if (boss_) { hudFoe(boss_, 19, 14); return; }
        if (lv->time) { put(20, 0, ICON + I_CLOCK); hudTime(21, 0); }
        if (g_own[0] != NONE8 || COUNTS) hudOwn(19, 26, 1); else hudName(lv->name, 18, 1, 20, 1);
        return;
    default:
        hudCount(I_HEAD, game.lives, 2, 2, 0);
        if (rich) hudCount(I_COIN, game.coins, 3, 2, 1); else hudHearts(2, 1);
        if (pay) hudCount(I_COIN, game.coins, 3, 13, 0);
        hudKeys(13, 1);
        if (more.maxAmmo) { hudText("M", 7, 0); hudNumber(more.ammo, 2, 8, 0); }
        if (more.maxReserve) { hudText("R", 10, 0); hudNumber(more.reserve, 2, 11, 0); }
        hudNumber(game.score, 7, 31, 0);
        if (lv->time) { put(22, 0, ICON + I_CLOCK); hudTime(23, 0); }
        if (boss_) { hudText("BOSS", 19, 1); hudBarLeft(24, 1, 14, actors[boss_].hp, DEF(&actors[boss_])->hp); }
        else if (g_own[0] != NONE8 || COUNTS) hudOwn(19, 26, 1);
    }
}
