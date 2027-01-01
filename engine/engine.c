/* Ebbur Studio game engine. Everything about the game itself comes from data.c. */
#include "engine.h"

Actor actors[MAX_ACTORS];
Game game;

static const LevelDef *lv;
static u16 mapTile, freeTile;               /* VRAM positions */
static const Puzzle *pz;                        /* the puzzle of this level (puzzle.h) */
static void puzzleStep(void); static u16 puzzleSprites(u16 n); static void zRival(Actor *a);
static u16 frontTile; static u8 deep;       /* the level's own tiles; something is behind them (deep.h) */
static u16 spriteAttr[256], spriteRom[256]; /* where each sprite is, with its palette; 0 = not loaded */
/* When all pictures of a level do not fit in video memory they share the part that is left, in blocks of four patterns. */
#define PICTURES 640
#define BLOCKS 254
#define NOBODY 0xFFFF
static u8 pooled[256], poolAt[PICTURES], poolTime[PICTURES];           /* the first block of a picture + 1, and when it was last on the screen */
static u16 poolFirst[256], poolOwner[BLOCKS], poolTile, poolCount, poolWork;
static u8 poolBlocks, poolHand, poolSeen, slotNow;
static u8 spriteShown[256];                 /* streamed sprites: the picture in video memory + 1 */
static s32 camFx;                           /* auto scroll position */
static s16 camX, camY, maxCamX, maxCamY;
static s16 drawnCol, drawnRow;
static u16 joy, joyNew;
static u16 count[256];
static u8 ruleDone[256], ruleGoneSeen[256];
static u8 backHere;                                            /* the next level goes on where "Save the game" was done */
static void saveHere(void);
static u8 spotSaved(u8 i, u8 *shown);
static void arriveSaved(void);
static u8 flipped;                                             /* tricks.h: the switch blocks have changed places */
static u8 doors[64], doorCount, plats[40], platCount;
static Actor *doorAt[64];                       /* the same doors, and the room one can take at most round its corner, to pass by the far ones quickly */
static s16 doorL, doorT, doorR, doorB;
static u8 nearList[64], nearCount;
static s16 checkX, checkY;
static u8 nextState, nextLevel;             /* what happens after this frame */
static u8 goalWas, goalSaid;                    /* the goal is still shut; moments until it says so again */
static void effect(s16 x, s16 y);
static s16 midX(const Actor *a), midY(const Actor *a);
static u8 coyote, jumpBuf, airJumps, climbing, shootWait, touchSign, dropping;
static u16 deadTimer;
static u8 hudDirty;
static u16 lastSpriteCount;
static u16 palBuf[64];
static Actor *bumped;                       /* the door or block that was in the way */
static u8 held, holdT, move, dash, tapT, goT, foesWere;             /* fighting: who is held, which blow, running, "GO" */
static u8 combo, comboT, foe, foesSeen, clearAll;                         /* fighting */
static u8 boost, place_, carsHome, countdown;                   /* racing */
static u16 bonusFrom;                                           /* coins at the start of a bonus road */
static u8 ball, owner, lastKick, kickT, goals[2], chaser[2];    /* sports */
static s16 goalX[2], goalMid, goalTop, goalBottom;
static u8 hasSlopes;
static u16 joy2, joy2New;
static u8 partner, partnerWait, partnerHp, joined, versus, swapped;     /* second player: its place in the list, 0 = not there */
static u8 duel, rounds[2], roundWait;                           /* one against one: the opponent, rounds won, pause between rounds */
static u8 bossNo, pushed;                                       /* the boss that is awake; frames after a sideways spring */
static s8 goX, goY;                                             /* which way the player is being moved */
static u8 done[13], found[13], items[13], taken[64][13];                   /* finished levels, the bag, things picked up in each level */
static u8 mapLevel = NONE8, mapEntry, entryName = NONE8, entryT, enterWait, fromLevel, byDoor;
static u8 pushT, pushHeld, solveCheck, hasBlocks;               /* blocks */

enum { ST_PLAY, ST_NEXT, ST_GOTO, ST_WIN, ST_OVER, ST_TITLE };
volatile u8 beatenLevel;                                        /* 1 + the last level that was finished: the editor looks at it */

__attribute__((weak)) void on_level_start(u16 level) {}
__attribute__((weak)) void on_frame(void) {}
__attribute__((weak)) void on_hurt(void) {}
__attribute__((weak)) void on_pickup(Actor *a) {}
__attribute__((weak)) void on_collect(u8 obj) {}
u16 got[104];
u16 *purse(u8 obj)
{
    return obj < 104 && g_objs[obj].kind == K_COLLECT && (g_objs[obj].flags & C_OWN) ? &got[obj] : &game.coins;
}

#define DEF(a) (&g_objs[(a)->obj])
#define SPR(a) (&g_sprites[(a)->sprite])
#define PX(v)  ((s16)((v) >> 8))
#define FX(v)  ((s32)(v) << 8)

static void die(Actor *a);
static void damage(Actor *a, u8 n);
static u8 smash(Actor *o);
static u8 needsTool(const Actor *o), useTool(Actor *o), wrongTime(u8 when), nightNow(void);        /* adventure.h */
static void toolMissing(const Actor *o), clockSet(u8 when), lightPal(void);
static void playerStep(const ObjDef *d);
static void blackScreen(void);
static void playerTiles(void);
static void swapPlayers(void);
static void roundOver(u8 who);
static void drawSprites(void);
static void pushBlock(Actor *o, s16 dx, s16 dy);
static u8 racePlace(void);
static void center(const char *s, u16 y);
static void fire(u8 trig, u8 obj);
static void moveCamera(u8 jumpTo);
static void setScroll(void);
static s16 shakeY;                              /* the ground shakes */
static void wake(u8 all);
static void setAnim(Actor *a, u8 an);
static void animate(Actor *a);
static void lines(const char *s, u16 y);
static void say(const char *s, u8 stay);
static u8 ask(const RuleAct *q);
static void look(u8 obj);
static void walkTo(u8 obj, s8 dx, s8 dy);
static void curtain(u8 up);
static u8 faded;
static void story(const char *s);
static void sceneFrame(void);
static void sceneEnd(void);
static void shop(Actor *a, const ObjDef *d);
static u16 powers;
typedef struct { u8 tanks, ammo, maxAmmo, reserve, maxReserve, spare[3]; } More;       /* explore.h */
static More more;
static u8 been[8], called[13];                  /* levels that have been played; hidden things that a rule has brought out */
static u8 gear, gearObj[8], keepBall;           /* abilities from the bag, and the things that give them */
#define ICES 6
static u8 ices[ICES];                           /* the frozen enemies */
static u8 hurry;
static const Twist *tw; static s16 grav;        /* the level's own rules (minigame.h), and how fast things fall here */
static u8 miniOn, miniAsk, miniTo, miniLost, resume;        /* a minigame is played, or wanted; resume: 1 it was lost, 2 won, 3 it could not be played */
static const ObjDef *twisted(const ObjDef *d);
static void aimStep(void);
static u16 aimLeft(void), beat;
static const Road *road;                        /* a 3D race is on */
static void roadSwap(void);
static void drawRoad(void);
static void roadScroll(void);
static void playerRoad(const ObjDef *d);
static void roadActor(Actor *a, const ObjDef *d);
static u16 drawFar(u16 n, const Actor *a);
static VDPSprite *sat;                          /* where the next sprite goes in the list */

/* The 3D road writes to the video chip in the middle of the picture. Other writing must not be cut in two. */
#define HOLD { u16 mask_ = SYS_getAndSetInterruptMaskLevel(7);
#define FREE SYS_setInterruptMaskLevel(mask_); }

/* ------------------------------------------------------------ basics */
/* the processor's own multiplication: the compiler calls a slow function for many of these */
static inline u32 mulw(u16 a, u16 b) { u32 r = a; asm("mulu.w %1,%0" : "+d"(r) : "dm"(b) : "cc"); return r; }
static inline s32 mulsw(s16 a, s16 b) { s32 r = a; asm("muls.w %1,%0" : "+d"(r) : "dm"(b) : "cc"); return r; }
static inline s16 divsw(s32 a, s16 b) { asm("divs.w %1,%0" : "+d"(a) : "dm"(b) : "cc"); return a; }
/* an actor's number: a division by 48, and dividing by three is a multiplication when nothing is left over */
_Static_assert(sizeof(Actor) == 48 && sizeof(SpriteDef) == 128 && sizeof(ObjDef) == 64, "sizes the engine counts on");
static inline u8 idx(const Actor *a) { return mulw((u16)((u16)(u32)a - (u16)(u32)actors) >> 4, 0xAAAB); }
/* seen from the left or from above: is a place (1/256 pixel) at least from and less than from + size? */
#define OUTSIDE(v, from, size) ((u32)((v) - (from)) >= (u32)(size))

static void frame(void)
{
    u16 j;
    SYS_doVBlankProcess();
    roadSwap();
    game.frames++;
    j = JOY_readJoypad(JOY_1);
    joyNew = j & ~joy;
    joy = j;
    j = JOY_readJoypad(JOY_2);
    joy2New = j & ~joy2;
    joy2 = j;
}

u16 buttons(void) { return joy; }

static void waitFrames(u16 n) { while (n--) frame(); }

static void hideSprites(void)
{
    VDP_resetSprites();
    VDP_updateSprites(80, DMA_QUEUE);
}

static void fadeOut(void)
{
    PAL_fadeOutAll(12, TRUE);
    waitFrames(14);
}

static void fadeIn(void)
{
    PAL_fadeInAll(palBuf, 12, TRUE);
    waitFrames(14);
}

static void text(const char *s, u16 x, u16 y) { HOLD VDP_drawTextBG(WINDOW, s, x, y); FREE }

static void fillRows(u16 y, u16 n) { HOLD VDP_fillTileMapRect(WINDOW, TILE_ATTR_FULL(PAL0, 1, 0, 0, TILE_FONT_INDEX), 0, y, 40, n); FREE }

static u8 labels;                               /* the words of the status bar are on screen */

static void number(u32 v, u16 digits, u16 x, u16 y)
{
    char b[12];
    b[digits] = 0;
    if (v < 65536) {
        u16 w = v;
        while (digits--) { u32 q = divmodu(w, 10); b[digits] = '0' + (q >> 16); w = q; }
    } else while (digits--) { b[digits] = '0' + (v % 10); v /= 10; }
    text(b, x, y);
}

static u16 textLen(const char *s) { u16 n = 0; while (s[n]) n++; return n; }

static u8 deepMask; static const LevelDef *deepLv; static void deepMasks(u16 rows);
#define CLEAR (lv && lv->hud_ == 9)             /* no black bar: the status lies on the picture (hudown.h) */
static u16 hudTile, winRows;
static void windowRows(u16 rows)                /* 2 = only the status bar */
{
    u16 i;
    if (CLEAR && rows == 2) rows = 0;
    if (CLEAR && rows > winRows) {              /* what the box covers */
        for (i = 0; i < 28 && i < lastSpriteCount; i++)
            if ((vdpSpriteCache[i].attribut & TILE_INDEX_MASK) - hudTile < 72 && vdpSpriteCache[i].y < 128 + (rows << 3)) vdpSpriteCache[i].y = 0;
        VDP_updateSprites(lastSpriteCount, DMA_QUEUE);
    }
    winRows = rows;
    if (deep && lv == deepLv && lastSpriteCount > deepMask + 13) { deepMasks(rows); VDP_updateSprites(lastSpriteCount, DMA_QUEUE); }
    HOLD VDP_setWindowOnTop(rows); FREE
}

static void clearWindow(void)
{
    labels = 0;
    fillRows(0, 28);
}

/* ------------------------------------------------------------ HUD and messages */
static Member team[TEAM]; static u8 teamN, calm = 3;      /* who fights the turn-based battles (battle.h) */
static u8 beating;
static u8 fight(const u8 *pairs, u8 n, u8 wild), joinTeam(u8 c, u8 level);
static void healTeam(void), resetTeam(void), wildStep(void), teamScreen(void), meetFoe(Actor *a, const ObjDef *d), saveParty(void), loadParty(void);
static void gearGot(u8 obj), shopHelp(u8 obj, u16 y), shopWear(u8 obj, u16 top);      /* party.h */
static u8 shopGear(u8 obj);
#include "numbers.h"
#include "hud.h"

void show_message(const char *s) { say(s, 0); }

static void say(const char *s, u8 stay)         /* stay = leave the last page on the screen */
{
    u16 row = 3, col = 2, held = 1, n = 0;
    char c[2] = { 0, 0 };
    if (!s || !*s) return;
    windowRows(9);
    fillRows(2, 7);
    play_sound(g_cfg.sndSelect);
    for (;;) {
        u8 page = (*s == '\f' || !*s);
        if (page) {
            if (!*s && stay) return;
            n = 0;
            do {
                text((n++ & 16) ? " " : ">", 37, 7);
                frame();
            } while (!(joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)));
            if (!*s) break;
            fillRows(2, 7);
            row = 3; col = 2; s++; held = 1;
            continue;
        }
        if (*s == '\n') { row++; col = 2; s++; continue; }
        c[0] = *s++;
        text(c, col++, row);
        if (joyNew & (BUTTON_A | BUTTON_B | BUTTON_C)) held = 0;     /* skip the typing */
        if (held) frame();
    }
    windowRows(2);
    joyNew = 0;
}

/* ------------------------------------------------------------ map drawing */
#define ROWS (CLEAR ? 30 : 28)                  /* two more when there is no black bar */
#define TOPROW ((camY >> 3) - (CLEAR ? 3 : 1))
static u16 cell(s16 cx, s16 cy)
{
    u16 m;
    if (cy < 0) cy = 0;
    if (cx < 0 || cx >= (s16)(lv->w << 1) || cy >= (s16)(lv->h << 1)) return 0;
    m = lv->map[mulw(cy >> 1, lv->w) + (cx >> 1)];
    return lv->meta[m][((cy & 1) << 1) | (cx & 1)] + frontTile;
}

static void drawCol(s16 cx)
{
    s16 y;
    if (cx < 0 || cx >= (s16)(lv->w << 1)) {
        for (y = drawnRow; y < drawnRow + ROWS; y++) VDP_setTileMapXY(BG_A, 0, cx & 63, y & 31);
        return;
    }
    VDP_setAutoInc(128);                        /* straight down one column, in at most two parts */
    for (y = drawnRow; y < drawnRow + ROWS; ) {
        s16 end = min(drawnRow + ROWS, (y | 31) + 1);
        *((vu32 *)VDP_CTRL_PORT) = VDP_WRITE_VRAM_ADDR(VDP_BG_A + ((((y & 31) << 6) | (cx & 63)) << 1));
        while (y < end) {                       /* two rows for each tile of the map */
            const u16 *m;
            if (y < 0 || (y & 1) || y + 1 >= end || y + 1 >= (s16)(lv->h << 1)) { *((vu16 *)VDP_DATA_PORT) = cell(cx, y++); continue; }
            for (m = &lv->map[mulw(y >> 1, lv->w) + (cx >> 1)]; y + 1 < end && y + 1 < (s16)(lv->h << 1); y += 2, m += lv->w) {
                const u16 *t = lv->meta[*m] + (cx & 1);
                *((vu16 *)VDP_DATA_PORT) = t[0] + frontTile;
                *((vu16 *)VDP_DATA_PORT) = t[2] + frontTile;
            }
        }
    }
    VDP_setAutoInc(2);
}

static void drawRow(s16 cy)
{
    s16 x, y_ = cy;
    s16 w = lv->w << 1, last = drawnCol + 42;
    const u16 *row;
    u16 half;
    if (cy < 0) cy = 0;                         /* the top row is repeated above the level */
    row = cy < (s16)(lv->h << 1) ? lv->map + mulw(cy >> 1, lv->w) : NULL;
    half = (cy & 1) << 1;
    VDP_setAutoInc(2);
    for (x = drawnCol; x < last; ) {
        s16 end = min(last, (x | 63) + 1);
        *((vu32 *)VDP_CTRL_PORT) = VDP_WRITE_VRAM_ADDR(VDP_BG_A + ((((y_ & 31) << 6) | (x & 63)) << 1));
        if (row && x >= 0 && !(x & 1)) {        /* two for each tile of the map */
            const u16 *m = row + (x >> 1);
            s16 n = (min(end, w) - x) >> 1;
            for (; n > 0; n--, x += 2) {
                const u16 *t = &lv->meta[*m++][half];
                *((vu16 *)VDP_DATA_PORT) = t[0] + frontTile;
                *((vu16 *)VDP_DATA_PORT) = t[1] + frontTile;
            }
        }
        for (; x < end; x++)
            *((vu16 *)VDP_DATA_PORT) = row && x >= 0 && x < w ? lv->meta[row[x >> 1]][half | (x & 1)] + frontTile : 0;
    }
}

static void drawAll(void)
{
    s16 y;
    if (road) { drawRoad(); return; }
    drawnCol = (camX >> 3) - 1;
    drawnRow = TOPROW;
    for (y = drawnRow; y < drawnRow + ROWS; y++) drawRow(y);
}

static void drawBack(void)
{
    u16 i;
    const u16 *b = lv->back;
    VDP_setAutoInc(2);
    *((vu32 *)VDP_CTRL_PORT) = VDP_WRITE_VRAM_ADDR(VDP_BG_B);
    for (i = 0; i < 64 * 32; i++) *((vu16 *)VDP_DATA_PORT) = b ? b[i] + mapTile : mapTile;
}

static void stream(void)
{
    s16 c = (camX >> 3) - 1, r = TOPROW;
    s16 dx = c - drawnCol, dy = r - drawnRow;
    if (road) return;
    if (dx > 8 || dx < -8 || dy > 8 || dy < -8) { drawAll(); return; }
    while (drawnCol < c) { drawnCol++; drawCol(drawnCol + 41); }
    while (drawnCol > c) { drawnCol--; drawCol(drawnCol); }
    while (drawnRow < r) { drawnRow++; drawRow(drawnRow + ROWS - 1); }
    while (drawnRow > r) { drawnRow--; drawRow(drawnRow); }
}

static u32 lineScroll[224];                     /* both planes, for every line of the screen: the 3D road */
#define scrollA ((u32 *)lineScroll)             /* the strips keep the planes apart, one number for all of plane A */
#define scrollB ((s16 *)lineScroll + 224)
static u8 newA;                                 /* the lines of plane A must be written */
static s16 stripAt[16];                         /* how far each strip has drifted, 1/16 pixel */

#define RIPPLE 0,0,1,1,2,2,2,1, 1,0,0,-1,-1,-2,-2,-1, 0,1,1,2,1,1,0,-1, -2,-2,-2,-1,-1,0,0,0
static const s16 ripples[40] = { RIPPLE, 0,0,1,1,2,2,2,1 };     /* the first eight again, to read eight at a time */
static u16 rippleAt;

/* Eight lines at a time. at: whole pixels in the upper word, what is left over in the lower. */
static s16 *slant(s16 *p, s32 at, s32 step, u16 eights)
{
    u16 n = eights - 1, whole = at >> 16, part = at, up = step >> 16, bit = step;
    #define L_ "move.w %2,(%0)+\n\tadd.w %5,%3\n\taddx.w %4,%2\n\t"
    asm volatile("1:\n\t" L_ L_ L_ L_ L_ L_ L_ L_ "dbra %1,1b" : "+a"(p), "+d"(n), "+d"(whole), "+d"(part) : "d"(up), "d"(bit) : "cc", "memory");
    return p;
}
static void ripple8(s16 *p, const s16 *r, s32 at, s32 step)
{
    u16 whole = at >> 16, part = at, up = step >> 16, bit = step, t;
    #define R_ "move.w %3,%2\n\tsub.w (%1)+,%2\n\tmove.w %2,(%0)+\n\tadd.w %6,%4\n\taddx.w %5,%3\n\t"
    asm volatile(R_ R_ R_ R_ R_ R_ R_ R_ : "+a"(p), "+a"(r), "=&d"(t), "+d"(whole), "+d"(part) : "d"(up), "d"(bit) : "cc", "memory");
}

/* the same number on n lines */
static s16 *level(s16 *p, s16 v, s16 n)
{
    u32 two = (u32)(u16)v << 16 | (u16)v;
    s16 k = (n >> 4) - 1;
    if (k >= 0) asm volatile("1:\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tmove.l %2,(%0)+\n\tdbra %1,1b"
                    : "+a"(p), "+d"(k) : "d"(two) : "cc", "memory");
    k = (n & 15) - 1;
    if (k >= 0) asm volatile("1:\n\tmove.w %2,(%0)+\n\tdbra %1,1b" : "+a"(p), "+d"(k) : "d"(two) : "cc", "memory");
    return p;
}

static __attribute__((noinline)) void fallWater(void)                     /* the next frame of the waterfalls in the background */
{
    static u8 t;
    if (!(++t & 3))
        DMA_queueDma(DMA_VRAM, (void *)(g_tiles + ((u32)(lv->fall + mulu(t >> 2 & 7, lv->falls)) << 3)), (mapTile + lv->fallAt) << 5, lv->falls << 4, 2);
}

static inline __attribute__((always_inline)) void setStrips(s16 by, s16 front)    /* in the loop itself: a call costs time every picture */
{
    s16 *p = scrollB, v = 0, line = 0;
    u8 i;
    for (i = 0; i < lv->stripCount; i++) {
        const Strip *t = &lv->strips[i];
        s16 end = min((s16)t->end - by + HUD_H, 224);
        stripAt[i] += t->drift;
        v = -(s16)((mulsw(camX, t->speed) + stripAt[i]) >> 4);
        if (t->speed2 != t->speed || t->ripple) {               /* water and floors: every line has its own speed */
            s16 top = (i ? (s16)lv->strips[i - 1].end : 0) - by + HUD_H, high = max(end, (s16)t->end - by + HUD_H) - top;
            s32 at = (mulsw(camX, t->speed) + stripAt[i]) << 4, step = 0;
            u8 wave = (u8)(line - top + (rippleAt >> 2));
            if (t->speed2 != t->speed && high > 0) {
                step = divs(mulsw(camX, t->speed2 - t->speed), high) << 4;
                if (line > top) at += step * (line - top);
            }
            at = -at << 8; step = -step << 8;                   /* whole pixels in the upper word */
            if (t->ripple) {
                #define LINE *p++ = (s16)(at >> 16) - *r++; at += step;
                #define CALM *p++ = x - *r++;
                for (; line < end; wave += 8) {
                    const s16 *r = &ripples[wave & 31];
                    if (line + 8 > end) { while (line < end) { LINE line++; } break; }
                    line += 8;
                    if (step) { ripple8(p, r, at, step); p += 8; at += step << 3; }
                    else { s16 x = at >> 16; CALM CALM CALM CALM CALM CALM CALM CALM }
                }
            }
            else {
                s16 n = (s16)(end - line) >> 3;
                if (n > 0) { p = slant(p, at, step, n); at += step * (n << 3); line += n << 3; }
                for (; line < end; line++, at += step) *p++ = at >> 16;
            }
            continue;
        }
        if (line < end) { p = level(p, v, end - line); line = end; }
    }
    if (line < 224) level(p, v, 224 - line);
    rippleAt++;
    v = front;
    if (newA || *(s16 *)scrollA != v) {
        register u32 a0_ asm("d0") = (u32)(u16)v << 16 | (u16)v;
        u32 *q = scrollA + 112;
        u16 n = 448 / 28 - 1;
        asm volatile("move.l %2,%%d2\n\tmove.l %2,%%d3\n\tmove.l %2,%%d4\n\tmove.l %2,%%d5\n\tmove.l %2,%%d6\n\tmove.l %2,%%d7\n"
            "1:\tmovem.l %%d0/%%d2-%%d7,-(%0)\n\tdbra %1,1b" : "+a"(q), "+d"(n) : "d"(a0_) : "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory");
        newA = 0;
    }
    DMA_queueDma(DMA_VRAM, scrollA, VDP_HSCROLL_TABLE, 224, 4);
    DMA_queueDma(DMA_VRAM, scrollB, VDP_HSCROLL_TABLE + 2, 224, 4);
}

static void scrollMode(void)
{
    newA = 1;
    VDP_setScrollingMode(lv->stripCount || road ? HSCROLL_LINE : HSCROLL_PLANE, VSCROLL_PLANE);
}

static void setScroll(void)
{
    s16 bx = 0, by = 0;
    if (road) { roadScroll(); return; }
    if (lv->parallax == 1) bx = camX >> 2;
    else if (lv->parallax == 2) bx = camX >> 1;
    else if (lv->parallax == 3) bx = camX;
    if (lv->parallax == 3) by = camY;
    else if (CLEAR) by = 16 + (maxCamY <= 32 ? camY : (s16)divu((u32)camY << 5, maxCamY));     /* its top is at the top of the screen */
    else if (maxCamY) by = maxCamY <= 48 ? camY : (s16)divu((u32)camY * 48, maxCamY);
    if (lv->falls) fallWater();
    if (lv->stripCount) setStrips(by, -camX);
    else {
        VDP_setHorizontalScrollVSync(BG_A, -camX);
        VDP_setHorizontalScrollVSync(BG_B, -bx);
    }
    VDP_setVerticalScrollVSync(BG_A, camY + shakeY - HUD_H);
    VDP_setVerticalScrollVSync(BG_B, by + shakeY - HUD_H);
}

/* ------------------------------------------------------------ collisions */
static u8 rawType(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= (s16)lv->w) return TT_SOLID;
    if (ty < 0) return lv->mode == MODE_PLATFORM ? TT_EMPTY : TT_SOLID;
    if (ty >= (s16)lv->h) return lv->mode == MODE_PLATFORM ? TT_EMPTY : TT_SOLID;
    return lv->metaType[lv->map[mulw(ty, lv->w) + tx]];
}

static u8 tileType(s16 tx, s16 ty)              /* ice and speed pads are floor in platform levels */
{
    u8 t = rawType(tx, ty);
    if (t < TT_ICE) return t;
    if (t == TT_GRASS) return TT_EMPTY;
    if (lv->mode == MODE_PLATFORM && t >= TT_SLOPE) return t == TT_SLOPE ? TT_SLOPE : t == TT_LEDGE ? TT_ONEWAY : TT_EMPTY;
    return (lv->mode == MODE_PLATFORM && t != TT_SLOW) || t >= TT_SLOPE ? TT_SOLID : TT_EMPTY;
}

/* the hero has a raft, and this is water */
#define FLOATS(a, tx, ty) ((a) == &player && gear >> X_RAFT & 1 && rawType(tx, ty) == TT_WATER)

/* is there a slope at this pixel, and is the pixel solid? 0 no slope, 1 above it, 2 inside */
static u8 slopeAt(s16 x, s16 y)
{
    u16 m;
    if (tileType(x >> 4, y >> 4) != TT_SLOPE) return 0;
    m = lv->map[mulw(y >> 4, lv->w) + (x >> 4)];
    return 1 + ((g_shapes[lv->metaShape[m]][y & 15] >> (15 - (x & 15))) & 1);
}

u16 tile_at(s16 x, s16 y) { return tileType(x >> 4, y >> 4); }

typedef struct { s16 l, t, r, b; } Rect16;

static void box(const Actor *a, Rect16 *o)
{
    const SpriteDef *s = SPR(a);
    o->l = PX(a->x) + s->bx; o->t = PX(a->y) + s->by;
    o->r = o->l + s->bw - 1; o->b = o->t + s->bh - 1;
}

static u8 hit(const Rect16 *a, const Rect16 *b)
{
    return a->l <= b->r && a->r >= b->l && a->t <= b->b && a->b >= b->t;
}

static u8 gateOpen(const Actor *o);
static void unlock(Actor *d);
static u8 useReserve(void);
static void noBall(void);
static void tryDoor(Actor *d)
{
    u8 need = DEF(d)->need;
    if (d->kind == K_BREAK || d->kind == K_BLOCK) return;       /* needs a tool: adventure.h */
    if (d->kind == K_DOOR && DEF(d)->trick) {   /* a lock of another kind (explore.h) */
        if (DEF(d)->trick == LOCK_ITEM && has_item(DEF(d)->drop)) unlock(d);
        return;
    }
    if (d->kind >= K_FAN || !need || game.keys < need) return;
    game.keys -= need;
    hudDirty = 1;
    play_sound(DEF(d)->sound != NONE8 ? DEF(d)->sound : g_cfg.sndDoor);
    fire(T_TOUCH, d->obj);
    remove_actor(d);
}

static u8 doorHit(Actor *a, const Rect16 *b, Rect16 *d)
{
    Actor **at = doorAt, **end = doorAt + doorCount;
    s32 l = FX(b->l - doorR), r = FX(b->r - doorL + 1), top = FX(b->t - doorB), low = FX(b->b - doorT + 1);
    while (at < end) {
        Actor *o = *at++;
        if (o->x < l || o->x >= r || o->y < top || o->y >= low) continue;
        if (!o->on || o->hidden || o->dying || o == a) continue;
        if (o->kind == K_GATE && a == &player && gateOpen(o)) continue;
        if (o->kind == K_SWAP && !o->act) continue;
        box(o, d);
        if (hit(b, d)) {
            bumped = o;
            if (a == &player) { tryDoor(o); end = doorAt + doorCount; if (!o->on || (o->kind == K_BREAK && smash(o) == 2)) continue; }
            return 1;
        }
    }
    return 0;
}

static u8 standOnIce(Actor *a, const SpriteDef *s, const Rect16 *b, s16 oldB);
static u8 moveX(Actor *a, s16 v)
{
    const SpriteDef *s = SPR(a);
    Rect16 b, d;
    s16 tx, ty, px;
    if (!v) return 0;
    if (a != &player && (!doorCount || ((game.frames ^ a->homeX) & 3))) {      /* still in the same column: nothing new to meet. Doors that stand between two columns are looked for now and then */
        s16 edge = s->bx + (v > 0 ? s->bw - 1 : 0), old = PX(a->x + (v > 0 ? 255 : 0)) + edge;
        a->x += v;
        if ((s16)((PX(a->x + (v > 0 ? 255 : 0)) + edge) ^ old) >> 4 == 0) return 0;
    } else a->x += v;
    px = v > 0 ? PX(a->x + 255) : PX(a->x);
    b.l = px + s->bx; b.r = b.l + s->bw - 1;
    b.t = PX(a->y) + s->by; b.b = b.t + s->bh - 1;
    tx = (v > 0 ? b.r : b.l) >> 4;
    if (hasSlopes) {        /* the slope may have climbed into the tile above: then the full tile below it is no wall */
        s16 mx = (b.l + b.r) >> 1;
        if (slopeAt(mx, b.b) || slopeAt(mx, b.b + 1) || slopeAt(mx, b.b - 8)) b.b = max(b.b - 16, b.t);
    }
    for (ty = b.t >> 4; ty <= b.b >> 4; ty++)
        if (tileType(tx, ty) == TT_SOLID && !FLOATS(a, tx, ty)) {
            a->x = FX(v > 0 ? (tx << 4) - s->bw - s->bx : ((tx + 1) << 4) - s->bx);
            return 1;
        }
    goX = v > 0 ? 1 : -1; goY = 0;
    if (doorCount && doorHit(a, &b, &d)) {
        a->x = FX(v > 0 ? d.l - s->bw - s->bx : d.r + 1 - s->bx);
        if (a == &player && bumped->kind == K_BLOCK) pushBlock(bumped, v > 0 ? 1 : -1, 0);
        return 1;
    }
    return 0;
}

static u8 moveY(Actor *a, s16 v)
{
    const SpriteDef *s = SPR(a);
    Rect16 b, d;
    s16 tx, ty, py, oldB = PX(a->y + 255) + s->by + s->bh - 1;
    u8 i;
    if (!v) return 0;
    a->y += v;
    py = v > 0 ? PX(a->y + 255) : PX(a->y);
    b.l = PX(a->x) + s->bx; b.r = b.l + s->bw - 1;
    b.t = py + s->by; b.b = b.t + s->bh - 1;
    if (hasSlopes && v > 0) {
        s16 mx = (b.l + b.r) >> 1, y = b.b, reach = v <= grav ? 8 : 0, n;
        if (tileType(mx >> 4, y >> 4) == TT_SOLID && slopeAt(mx, (y & ~15) - 1) == 2) y = (y & ~15) - 1;  /* a slope stands on this tile */
        if (tileType(mx >> 4, y >> 4) == TT_SLOPE || tileType(mx >> 4, (y + 8) >> 4) == TT_SLOPE) {
            for (n = 0; n <= reach && slopeAt(mx, y) != 2; n++, y++);
            if (n <= reach) {
                while (slopeAt(mx, y - 1) == 2 && y > b.t) y--;
                if (tileType(mx >> 4, (y - 1) >> 4) != TT_SOLID) { a->y = FX(y - s->bh - s->by); return 1; }
            } else if (slopeAt(mx, b.b)) return 0;
        }
    }
    ty = (v > 0 ? b.b : b.t) >> 4;
    for (tx = b.l >> 4; tx <= b.r >> 4; tx++) {
        u8 t = tileType(tx, ty);
        if (t == TT_ONEWAY && v < 0 && lv->mode == MODE_TOPDOWN) t = TT_SOLID;     /* a ledge: only down */
        if (v > 0 && lv->mode == MODE_PLATFORM && oldB < (ty << 4)
            && !(a == &player && dropping)
            && (t == TT_ONEWAY || (t == TT_LADDER && tileType(tx, ty - 1) != TT_LADDER))) t = TT_SOLID;
        if (t == TT_SOLID && !FLOATS(a, tx, ty)) {
            a->y = FX(v > 0 ? (ty << 4) - s->bh - s->by : ((ty + 1) << 4) - s->by);
            return 1;
        }
    }
    goX = 0; goY = v > 0 ? 1 : -1;
    if (doorCount && doorHit(a, &b, &d)) {
        a->y = FX(v > 0 ? d.t - s->bh - s->by : d.b + 1 - s->by);
        if (a == &player && bumped->kind == K_BLOCK) pushBlock(bumped, 0, v > 0 ? 1 : -1);
        return 1;
    }
    if (v > 0 && a == &player && !dropping)
        for (i = 0; i < platCount; i++) {
            Actor *p = &actors[plats[i]];
            if (!p->on || p->hidden) continue;
            box(p, &d);
            if (b.r < d.l || b.l > d.r) continue;
            if (oldB <= d.t + 4 && b.b >= d.t - (a->ride == plats[i] ? 4 : 0)) {
                a->y = FX(d.t - s->bh - s->by);
                a->ride = plats[i];
                return 1;
            }
        }
    return v > 0 && a == &player && ices[0] && standOnIce(a, s, &b, oldB);
}

/* ------------------------------------------------------------ actors */
static u8 awake[FIRST_SHOT] __attribute__((aligned(4)));                    /* close enough to the picture to matter */
static u8 shotCount;
static u8 listed[FIRST_SHOT] __attribute__((aligned(4))), wakeTurn, list[FIRST_SHOT], listN;     /* the same as a short list */

static void wake(u8 all)                        /* an eighth of the objects is looked at in each frame */
{
    const Actor *a;
    u8 i, step = all ? 1 : 8, now, news = all;
    s32 fromX = FX(camX - 159), fromY = FX(camY - 159);
    if (lv->mode == MODE_SPORT && !all) return;     /* everyone on the field is always awake */
    wakeTurn = (wakeTurn + 1) & 7;
    for (i = all ? 0 : wakeTurn, a = &actors[i]; i < FIRST_SHOT; i += step, a += step) {
        s16 x, y;
        if (!a->on) { if (awake[i]) { awake[i] = 0; news = 1; } continue; }
        if (!OUTSIDE(a->x, fromX, FX(VIEW_W + 287)) && !OUTSIDE(a->y, fromY, FX(VIEW_H + 287)) && !road) {
            if (!awake[i]) { awake[i] = 1; news = 1; }
            continue;
        }
        x = PX(a->x) - camX; y = PX(a->y) - camY;
        if (road) { y = PX(player.y - a->y); now = !i || a->kind == K_CAR || (y > -100 && y < 1250); }
        else now = !i || lv->mode == MODE_SPORT || (lv->scroll && (lv->mode == MODE_SHOOTUP ? y > -160 : x < VIEW_W + 128)) || (a->kind >= K_CAR && a->kind <= K_SPOT) || i == bossNo || i == partner;
        if (now != awake[i]) { awake[i] = now; news = 1; }
    }
    if (news)
        for (listN = i = 0; i < FIRST_SHOT; ) {
            if (!(*(u32 *)&listed[i] = *(u32 *)&awake[i])) { i += 4; continue; }     /* four at a time where all sleep */
            do if (awake[i]) list[listN++] = i; while (++i & 3);
        }
}

static void initActor(Actor *a, u8 obj, s16 x, s16 y)
{
    const ObjDef *d = &g_objs[obj];
    memset(a, 0, sizeof(Actor));
    a->on = 1; a->obj = obj; a->kind = d->kind; a->sprite = d->sprite;
    a->hp = d->hp ? d->hp : 1;
    a->x = FX(x); a->y = FX(y);
    a->homeX = x; a->homeY = y;
    if (d->kind == K_SPRING && d->speed < 0) a->left = 1;
    a->text = NONE16; a->ride = NONE8; a->spot = NONE8;
    a->timer = d->rate;
    a->left = (d->kind == K_WALK || d->kind == K_FLY || d->kind == K_STAND || d->kind == K_CHASE);
    if (d->kind == K_WALK || d->kind == K_FLY || d->kind == K_PLATFORM) {
        s16 v = a->left ? -d->speed : d->speed;
        if (d->flags & F_VERTICAL) a->vy = v; else a->vx = v;
    }
    count[obj]++;
    {
        u8 i = idx(a);
        if (i < FIRST_SHOT) { awake[i] = 1; if (!listed[i]) { listed[i] = 1; list[listN++] = i; } }
    }
}

static u8 place(u8 obj, s16 x, s16 y)
{
    u8 i, k = g_objs[obj].kind;
    for (i = 1; i < FIRST_SHOT; i++) if (!actors[i].on) {
        initActor(&actors[i], obj, x, y);
        if ((k == K_DOOR || k == K_BLOCK || k == K_BREAK || k == K_CRUSHER || k == K_GATE || k == K_SWAP) && doorCount < 64) {
            const SpriteDef *s = SPR(&actors[i]);
            doorL = min(doorL, s->bx); doorR = max(doorR, s->bx + s->bw); doorT = min(doorT, s->by); doorB = max(doorB, s->by + s->bh);
            doorAt[doorCount] = &actors[i]; doors[doorCount++] = i;
        }
        if (k == K_SWAP) actors[i].act = flipped ^ (g_objs[obj].trick & 1) ^ 1;
        if (k == K_PLATFORM && platCount < 40) plats[platCount++] = i;
        return i;
    }
    return NONE8;
}

Actor *spawn(u8 obj, s16 x, s16 y)
{
    u8 i;
    if (obj >= g_objCount) return NULL;
    i = place(obj, x, y);
    return i == NONE8 ? NULL : &actors[i];
}

void remove_actor(Actor *a)
{
    u8 i, n = idx(a);
    if (!a->on) return;
    a->on = 0;
    if (a->kind == K_SHOT || a->kind >= K_ENEMYSHOT) return;
    if (a->spot != NONE8 && nextState == ST_PLAY && game.level < 64 && (!FOE(a) || (a->kind == K_BOSS && lv->roomX != NONE8))) taken[game.level][a->spot >> 3] |= 1 << (a->spot & 7);
    if (count[a->obj]) count[a->obj]--;
    if (a->kind == K_DOOR || a->kind == K_BLOCK || a->kind == K_BREAK || a->kind == K_CRUSHER || a->kind == K_GATE || a->kind == K_SWAP)
        for (i = 0; i < doorCount; i++) if (doors[i] == n) { doors[i] = doors[--doorCount]; doorAt[i] = doorAt[doorCount]; break; }
    if (a->kind == K_PLATFORM)
        for (i = 0; i < platCount; i++) if (plats[i] == n) { plats[i] = plats[--platCount]; break; }
}

/* what to show when a figure has no pictures of its own for it */
static u8 twirl;                                 /* thrown up by a spring */
static const u8 instead[AN_COUNT - AN_FALL] = { AN_UP, AN_WALK, AN_JUMP, AN_UP, AN_UP, AN_HURT, AN_STAND, AN_WAIT, AN_UP, AN_EDGE, AN_HANG, AN_WAIT, AN_UP, AN_UP, AN_DOWN, AN_JUMP, AN_JUMP, AN_STAND };

static void setAnim(Actor *a, u8 an)
{
    const SpriteDef *s = SPR(a);
    if (a == &player && a->dying && s->len[AN_LOSE]) an = AN_LOSE;
    else
    if (s->len[AN_HURT] && (a->dying || a->stun || a->inv > (a == &player ? 66 : 0))
        && !(lv->mode == MODE_BRAWL && (a->z || a->dying))) an = AN_HURT;
    if (an >= AN_FALL && !s->len[an]) an = instead[an - AN_FALL];
    if (!s->len[an]) an = an >= AN_EDGE ? AN_STAND : an >= AN_UP ? AN_WALK : AN_STAND;
    if (!s->len[an]) an = AN_STAND;
    if (a->anim != an) { a->anim = an; a->frame = 0; a->tick = 0; }
}

static void animate(Actor *a)
{
    const SpriteDef *s = SPR(a);
    if (s->len[a->anim] > 1 && ++a->tick >= s->speed) {
        a->tick = 0;
        if (++a->frame >= s->len[a->anim]) a->frame = 0;
    }
}

static void beaten(Actor *a)                    /* a beaten fighter: lies down if it has a picture for it */
{
    u8 n = SPR(a)->len[AN_LOSE];
    if (n && !a->z) { a->anim = AN_LOSE; a->frame = n - 1; a->tick = 0; }
    else setAnim(a, AN_JUMP);
}

static void shotEnds(Actor *a)                  /* a shot that has hit something: its Attack pictures, if any, show the sparks */
{
    const SpriteDef *s = SPR(a);
    if (!s->len[AN_ATTACK]) { a->on = 0; return; }
    a->kind = K_FX; a->anim = AN_ATTACK; a->frame = a->tick = a->act = 0;
    a->timer = s->len[AN_ATTACK] * s->speed;
}

static u8 ownShot(void);
static Actor *shoot(Actor *a, u8 kind)
{
    const ObjDef *d = DEF(a);
    const SpriteDef *s, *o = SPR(a);
    u8 i, obj = a->obj;
    Actor *b;
    if (kind == K_SHOT && a == &player && d->kind == K_PLAYER && ownShot() != NONE8) { obj = ownShot(); d = &g_objs[obj]; }
    if (d->shot == NONE8) return NULL;
    for (i = FIRST_SHOT; i < MAX_ACTORS; i++) if (!actors[i].on) break;
    shotCount = 1;
    if (i == MAX_ACTORS) return NULL;
    b = &actors[i];
    s = &g_sprites[d->shot];
    memset(b, 0, sizeof(Actor));
    b->on = 1; b->kind = kind; b->sprite = d->shot; b->obj = obj;
    b->ride = NONE8; b->text = NONE16; b->hp = 1;
    b->x = a->x + FX(((s16)o->w - s->w) >> 1);
    b->y = a->y + FX(((s16)o->h - s->h) >> 1);
    b->left = a->left;
    b->homeY = PX(a->y) + o->h;                 /* the floor below the shot (fighting) */
    b->y -= a->z;
    b->timer = kind == K_SHOT && d->range ? (s16)divu((u32)d->range << 8, d->shotSpeed ? d->shotSpeed : 1) : 180;
    if (kind == K_ENEMYSHOT && (d->flags & F_AIM)) {
        s16 dx = PX(player.x - b->x), dy = PX(player.y - b->y);
        s16 m = max(abs(dx), abs(dy));
        if (!m) m = 1;
        b->vx = divs((s32)dx * d->shotSpeed, m);
        b->vy = divs((s32)dy * d->shotSpeed, m);
    } else if (a->face == 1) { b->vy = -d->shotSpeed; b->y -= FX(o->h >> 1); }
    else if (a->face == 2) { b->vy = d->shotSpeed; b->y += FX(o->h >> 1); }
    else {
        b->vx = a->left ? -d->shotSpeed : d->shotSpeed;
        b->x += FX(a->left ? -(o->w >> 1) : (o->w >> 1));
    }
    a->act = 12;
    play_sound(g_cfg.sndShoot);
    return b;
}

/* ------------------------------------------------------------ score, health */
void add_score(u16 n) { game.score += n; if (game.score > 9999999) game.score = 9999999; hudDirty = 1; }

void heal_player(u8 n)
{
    u8 room = game.maxHp - game.hp;
    if (n > room) { more.reserve = min(more.reserve + n - room, more.maxReserve); n = room; }     /* the rest fills the reserve tank */
    game.hp += n;
    hudDirty = 1;
}

/* what a player hangs on */
typedef struct { s16 x, y; u16 len; u8 hook, reel, wall, lock; s8 dx, dy, away;
    u8 held, heldT, shield, chain, superOn, drain, seen[13]; s16 tx, ty; u16 star, shoes, breath;    /* gadgets.h */
    u8 jet, blimp, fuel; u16 gas;               /* moves.h: flying */
    u8 ball;                                    /* explore.h */
    u8 hop; s16 hopY;                           /* adventure.h: on the way down from a ledge */
    u8 spinJ, carry, carryT, mount, mountT;     /* tricks.h, carry.h: in a spin jump, what is held, what is ridden */
    u8 roll, lookT, lag, br; u16 shake; s16 brL, brR, brX, brY, brD;    /* roll zone, looking up and down, rope bridge */
    struct { u8 st, who, t, safe; s8 dx, dy; s16 x, y, len, a, w; } arm;       /* arms.h */
    u8 own; u16 ownT;                           /* ownpower.h: the thing that gave the power + 1, frames left */
} Air;
static Air air;
enum { ARM_IN, ARM_OUT, ARM_BACK, ARM_PULL, ARM_HOLD, ARM_SPIN, ARM_COMET };
#define OWNP(n) (&g_powers[g_objs[(n) - 1].plan])
#define OWNHAS(f) (air.own && (OWNP(air.own)->flags & (f)))
static u8 ownOver(u8 force), ownHit(void);
static s16 gravP;                               /* how fast the player falls: grav, unless a power changes it */
static u8 pocket, secretTo = NONE8;             /* tricks.h: the saved thing + 1, where a secret way out leads */
static void getOff(u8 lost), pocketDrop(void), tricksOff(void);
static u16 putSprite(u16 n, const Actor *a, const SpriteDef *s, s16 x, s16 y, u16 fr, u8 flipH, u8 flipV);
static u8 coinLives;                            /* lives given for coins so far */
static u8 rolling, spin;

static u8 quick(void) { return air.shoes || air.superOn; }
static void noPowers(void) { ownOver(1); air.held = air.shield = air.chain = air.superOn = 0; air.star = air.shoes = air.breath = 0; air.jet = air.blimp = 0; }

static void add_coins(u16 n)                    /* so many coins can give a life */
{
    game.coins = min(game.coins + n, 999);
    hudDirty = 1;
    if ((g_cfg.flags & CF_COINLIFE) && divu(game.coins, g_cfg.lifeCoins) > coinLives) {
        coinLives++;
        game.lives = min(game.lives + 1, 99);
        play_sound(g_cfg.sndGoal);
    }
}

static u16 chained(u16 points)                  /* each enemy in the same jump is worth more */
{
    static const u16 more[4] = { 100, 200, 500, 1000 };
    if (!(g_cfg.flags & CF_CHAIN) || lv->mode != MODE_PLATFORM || (player.ground && !rolling && !spin)) return points;
    if (air.chain < 200) air.chain++;
    return max(points, more[min(air.chain, 4) - 1]);
}
static u8 hero;                                 /* the figure that was chosen */

static void fellOut(void);
static void roomSave(void);
static u16 checkSeen;                           /* when the player last stood on a checkpoint */

static void killPlayer(void)
{
    if (player.dying) return;
    air.hook = air.wall = air.lock = 0;
    tricksOff();
    noPowers();
    game.hp = 0;
    hudDirty = 1;
    player.dying = 1;
    setAnim(&player, AN_STAND);
    player.vx = 0;
    player.vy = lv->mode == MODE_PLATFORM ? -1100 : 0;
    deadTimer = 80;
    play_sound(g_cfg.sndHurt);
}

static void scatter(void)                   /* the coins protect the player and fly away */
{
    static const s16 vx[8] = { -300, 300, -600, 600, -160, 160, -450, 450 };
    u8 o, i, n = min(game.coins, 8);
    for (o = 0; o < g_objCount && (g_objs[o].kind != K_COLLECT || (g_objs[o].flags & C_OWN)); o++);
    for (i = 0; i < n && o < g_objCount; i++) {
        Actor *c = spawn(o, PX(player.x), PX(player.y));
        if (!c) break;
        c->vx = vx[i]; c->vy = i & 4 ? -1100 : -800;
        c->brain = 1; c->timer = 200;
    }
    game.coins = 0;
    hudDirty = 1;
    player.inv = 90;
    on_hurt();
    play_sound(g_cfg.sndLost);
}

static u8 difficulty = 1, halfHurt;             /* 0 easy, 1 normal, 2 hard: the player's harm is halved or doubled */
static u16 harm(u16 n)
{
    if (difficulty == 1) return n;
    if (difficulty) return n << 1;
    n += halfHurt; halfHurt = n & 1;
    return n >> 1;
}

void hurt_player(u8 n)
{
    if (player.inv || player.dying || !n || air.star || air.superOn || OWNHAS(OP_SAFE)) return;
    if (tw && (tw->flags & TW_ONEHIT) && !duel) { on_hurt(); killPlayer(); return; }
    if (air.blimp) { air.blimp = 0; air.gas = 0; player.inv = g_cfg.safe; play_sound(g_cfg.sndHurt); return; }     /* only the airship pops */
    if (air.mount) { getOff(1); player.inv = g_cfg.safe; player.vy = -700; play_sound(g_cfg.sndHurt); return; }      /* the animal is frightened */
    if (air.shield) { air.shield = 0; player.inv = g_cfg.safe; play_sound(g_cfg.sndHurt); pocketDrop(); return; }
    if (air.own && ownHit()) return;
    if ((DEF(&player)->flags & F_COINS) && game.coins) { scatter(); return; }
    on_hurt();
    hudDirty = 1;
    if (!duel) { u16 all = harm(n); n = min(all, 255); }      /* min is a macro: harm must run once only */
    if (gear >> X_SUIT & 1) n = (n + 1) >> 1;
    if (n >= game.hp && useReserve()) return;
    if (n >= game.hp) { if (duel) { game.hp = 0; roundOver(1); return; } killPlayer(); return; }
    game.hp -= n;
    player.inv = g_cfg.safe;
    play_sound(g_cfg.sndHurt);
    if (pocket) pocketDrop();
}

void go_to_level(u8 n) { nextState = ST_GOTO; nextLevel = n; }
void win_game(void) { nextState = ST_WIN; }
void end_game(void) { nextState = ST_OVER; }

static void die(Actor *a)                   /* an enemy is defeated */
{
    a->dying = 40;
    a->vy = -600;
    if (FOE(a)) beat++;
    if (DEF(a)->drop != NONE8) {
        const SpriteDef *q = &g_sprites[g_objs[DEF(a)->drop].sprite];
        Actor *c = spawn(DEF(a)->drop, PX(a->x) + ((SPR(a)->w - q->w) >> 1), PX(a->y) + SPR(a)->h - q->h);
        if (c && lv->mode == MODE_PLATFORM && !FOE(c)) { c->brain = 2; c->vy = -900; c->timer = 20; }
    }
    if (a->kind == K_BOSS) {
        a->dying = 150; a->hidden = 0;
        add_score(DEF(a)->points);
        play_sound(DEF(a)->sound != NONE8 ? DEF(a)->sound : g_cfg.sndHit);
        fire(T_DEFEAT, a->obj);
        return;
    }
    setAnim(a, AN_STAND);
    if (g_cfg.boom != NONE8 && lv->mode != MODE_BRAWL) {        /* a puff of smoke instead of falling */
        const SpriteDef *s = SPR(a), *e = &g_sprites[g_cfg.boom];
        a->x += FX(((s16)s->w - e->w) >> 1); a->y += FX(((s16)s->h - e->h) >> 1);
        a->sprite = g_cfg.boom; a->anim = a->frame = a->tick = 0;
        a->dying = min(e->len[0] * e->speed, 200);
    }
    add_score(chained(DEF(a)->points));
    play_sound(DEF(a)->sound != NONE8 ? DEF(a)->sound : g_cfg.sndHit);
    fire(T_DEFEAT, a->obj);
}

static u8 bossSafe(Actor *a);
static void damage(Actor *a, u8 n)
{
    if (FOE(a) && DEF(a)->wareCount && !beating) return;     /* these are met in a battle */
    if (a->inv || a->dying || (!beating && bossSafe(a))) return;
    if (needsTool(a)) { play_sound(g_cfg.sndHit); return; }
    if (a->hp <= n) { if (duel) { a->hp = 0; hudDirty = 1; roundOver(0); return; } die(a); return; }
    a->hp -= n;
    a->inv = a->kind == K_BOSS ? 32 : 12;
    if (a->kind == K_BOSS) hudDirty = 1;
    play_sound(g_cfg.sndHit);
    fire(T_HIT, a->obj);
}

/* ------------------------------------------------------------ rules */
static void sceneHere(u8 n), openMenu(u8 n), curtain(u8 up);
static void appear(u8 obj)
{
    u8 i;
    for (i = 1; i < FIRST_SHOT; i++)
        if (actors[i].on && actors[i].obj == obj) {
            u8 s = actors[i].spot;
            actors[i].hidden = 0;
            if (s < 104) { called[s >> 3] |= 1 << (s & 7); actors[i].hidden = wrongTime(lv->places[s].hidden); }     /* comes when its time does */
        }
}

static u8 allowed(const Rule *q) { return numberFits(q) && (q->has == NONE8 || has_item(q->has)) && (q->lacks == NONE8 || !has_item(q->lacks)); }

static void runActs(u16 first, u16 count)
{
    u16 i, k;
    for (i = 0; i < count; i++) {
        const RuleAct *a = &g_acts[first + i];
        switch (a->act) {
        case A_MESSAGE: if (hudDirty) drawHud(); show_message(g_texts[a->n]); break;
        case A_SCORE: add_score(a->n); break;
        case A_HEAL: heal_player(a->n); break;
        case A_HURT: hurt_player(a->n); break;
        case A_LIFE: game.lives = min(game.lives + a->n, 99); hudDirty = 1; break;
        case A_KEY: game.keys = min(game.keys + a->n, 99); hudDirty = 1; break;
        case A_REMOVE:
            for (k = 1; k < FIRST_SHOT; k++)
                if (actors[k].on && actors[k].obj == a->obj) remove_actor(&actors[k]);
            break;
        case A_APPEAR: appear(a->obj); break;
        case A_NEXT: nextState = ST_NEXT; break;
        case A_GOTO: go_to_level(a->n); break;
        case A_WIN: win_game(); break;
        case A_GAMEOVER: end_game(); break;
        case A_SOUND: play_sound(a->n); break;
        case A_MUSIC: play_music(a->n); break;
        case A_WEAPON: game.weapon = 1; break;
        case A_GIVE: if (a->obj != NONE8) give_item(a->obj); break;
        case A_TAKE: take_item(a->obj); break;
        case A_COINS: game.coins = min(game.coins + a->n, 999); hudDirty = 1; break;
        case A_PAY: game.coins -= min(game.coins, a->n); hudDirty = 1; break;
        case A_ASK: {
            u8 n = a->obj, at = ask(a), q;
            hurry = 0;
            for (q = 0; q < n; q++) {
                const RuleAct *b = &g_acts[first + ++i];
                if (q == at) runActs(first + i + 1, b->obj);
                i += b->obj;
            }
            break;
        }
        case A_WAIT: for (k = a->n; k && !hurry; k--) sceneFrame(); break;
        case A_WALK: walkTo(a->obj, (s8)(a->n >> 8), (s8)a->n); break;
        case A_LOOK: look(a->obj); break;
        case A_FADE: curtain(a->n != 0); break;
        case A_SHAKE: air.shake = a->n; break;
        case A_BATTLE: fight(g_troops + a->n * 2, a->obj, 0); if (nextState != ST_PLAY) return; break;
        case A_JOIN: joinTeam(a->obj, a->n); break;
        case A_REST: healTeam(); break;
        case A_SAVE: saveHere(); break;
        case A_SPEND: { u16 *p = purse(a->obj); *p -= min(*p, a->n); hudDirty = 1; break; }
        case A_STORY: story(g_texts[a->n]); hurry = 0; if (i + 1 < count && a[1].act != A_STORY && a[1].act != A_FADE && a[1].act != A_SCENE) curtain(1); break;
        case A_SCENE: sceneHere(a->n); if (i + 1 < count && a[1].act != A_STORY && a[1].act != A_FADE && a[1].act != A_SCENE) curtain(1); break;
        case A_MENU: openMenu(a->n); if (nextState != ST_PLAY) return; break;
        case A_TITLE: nextState = ST_TITLE; break;
        case A_NSET: case A_NADD: case A_NTAKE: numberAct(a->act, a->obj, a->n); break;
        case A_CLOCK: clockSet(a->n); break;
        case A_PLAY: if (!miniOn && a->n < g_levelCount) { miniAsk = 1; miniTo = a->n; nextState = ST_GOTO; return; } break;
        }
    }
}

static void runRule(u8 r)
{
    static u8 inside;
    const Rule *q = &g_rules[r];
    if (ruleDone[r] && !q->repeat) return;
    ruleDone[r] = 1;
    inside++;
    runActs(q->first, q->count);
    if (!--inside) sceneEnd();
}

static void fire(u8 trig, u8 obj)
{
    u8 r, go[32];                               /* first find which ones apply, then run them: a rule can change the bag */
    memset(go, 0, sizeof(go));
    for (r = 0; r < g_ruleCount; r++) {
        const Rule *q = &g_rules[r];
        if (q->trig == trig && q->obj == obj && (q->level == NONE8 || q->level == game.level) && allowed(q)) go[r >> 3] |= 1 << (r & 7);
    }
    for (r = 0; r < g_ruleCount; r++) if (go[r >> 3] >> (r & 7) & 1) runRule(r);
}

static void wonLevel(const char *s);

static u8 goalWaits(void)                       /* something has to be done before the goal opens */
{
    u8 i;
    if (tw && tw->aim > AIM_GOAL) return 1;     /* the level is won in another way */
    if (lv->goalObj == NONE8) return 0;
    if (lv->goalObj != 254) return count[lv->goalObj] > lv->goalLeft;
    for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && !actors[i].dying && FOE(&actors[i]) && !HARMLESS(&actors[i])) return 1;
    return 0;
}

static u8 goalShut(void)                        /* the same when the player is there: says what is missing, once */
{
    if (!goalWaits()) return 0;
    if (tw && tw->aim > AIM_GOAL) return 1;
    if (!goalSaid) { goalSaid = 180; if (hudDirty) drawHud(); show_message(g_texts[lv->goalText]); }
    goalSaid = 180;
    return 1;
}

static void pollRules(void)
{
    u8 r, second = everyStep();
    if (goalSaid) goalSaid--;
    aimStep();
    if (goalWas && !(game.frames & 15) && !goalWaits()) {       /* open now: a sound and a spark */
        goalWas = 0; play_sound(g_cfg.sndDoor);
        for (r = 1; r < FIRST_SHOT; r++) if (actors[r].on && actors[r].kind == K_GOAL) effect(midX(&actors[r]), midY(&actors[r]));
    }
    if (clearAll && !(game.frames & 15) && nextState == ST_PLAY && !player.dying
        && (lv->mode == MODE_BRAWL || (lv->scroll && (lv->mode == MODE_SHOOTUP ? camY <= 0 : camX >= maxCamX)))) {
        for (r = 1; r < FIRST_SHOT; r++) if (actors[r].on && (lv->mode == MODE_BRAWL || awake[r]) && FOE(&actors[r])) break;
        if (r == FIRST_SHOT) { clearAll = 0; wonLevel("ALL CLEAR!"); return; }
    }
    const Rule *q = g_rules;
    for (r = 0; r < g_ruleCount; r++, q++) {
        u8 ok = 0;
        if (q->trig == T_TOUCH || q->trig == T_START) continue;     /* these come by fire() and at the start */
        if (q->repeat && (q->trig == T_EVERY || (q->trig == T_NUMBER && nums[q->obj & (NUMS - 1)] < q->n))) ruleDone[r] = 0;
        if (ruleDone[r] || (q->level != NONE8 && q->level != game.level)) continue;
        switch (q->trig) {
        case T_GONE:
            if (count[q->obj]) ruleGoneSeen[r] = 1;
            else ok = ruleGoneSeen[r];
            break;
        case T_SCORE: ok = game.score >= q->n; break;
        case T_TIME: ok = game.seconds >= q->n; break;
        case T_EVERY: ok = second && !modu(everySecond, q->n); break;
        case T_NUMBER: ok = nums[q->obj & (NUMS - 1)] >= q->n; break;
        case T_KEYS: ok = game.keys >= q->n; break;
        case T_HAS: ok = has_item(q->obj); break;
        case T_COUNT: ok = *purse(q->obj) >= q->n; break;
        case T_END: ok = lv->mode == MODE_SHOOTUP || lv->mode == MODE_RACE ? camY <= 0 : camX >= maxCamX; break;
        }
        if (ok && allowed(q)) { runRule(r); ruleDone[r] = 1; }
    }
}

/* ------------------------------------------------------------ player */
static u8 onLadder(void)
{
    Rect16 b;
    s16 cx;
    box(&player, &b);
    cx = (b.l + b.r) >> 5;
    return tileType(cx, (b.b - 2) >> 4) == TT_LADDER || tileType(cx, (b.t + b.b) >> 5) == TT_LADDER;
}

static void playerShoot(const ObjDef *d, u16 btn)
{
    if (shootWait) shootWait--;
    if (!(d->flags & F_SHOOTS) || ((d->flags & F_NEEDSWEAPON) && !game.weapon)) return;
    if (!shootWait && ((joyNew & btn) || ((lv->mode == MODE_SHOOTER || lv->mode == MODE_SHOOTUP) && (joy & btn)))) {
        shoot(&player, K_SHOT);
        shootWait = d->rate;
    }
}

#include "genres.h"
static void touch(Actor *a, const ObjDef *d, const Rect16 *pb, const Rect16 *ab);
#include "road.h"
static u8 hookStep(const ObjDef *d), armsStep(const ObjDef *d);
static u8 flyStep(const ObjDef *d, u8 *jump);
static u8 wallJump(const ObjDef *d, u8 jump);
static void wallTouch(const ObjDef *d, s8 dir);
u8 has_item(u8 obj);
u8 give_item(u8 obj);
static u8 gadgetHold(const ObjDef *d);
static void usePower(const ObjDef *d);
static u8 enemyTrick(Actor *a, const ObjDef *d);
static void platformTrick(Actor *a, const ObjDef *d);
#include "momentum.h"
#include "moves.h"
#include "blade.h"
#include "arms.h"
#include "extras.h"
#include "gadgets.h"
#include "explore.h"
#include "carry.h"
#include "tricks.h"
#include "adventure.h"
#include "ownpower.h"

static void playerPlatform(const ObjDef *d)
{
    s16 want = 0, acc = d->speed / 10 + 1;
    u8 floor_ = TT_EMPTY, wet;
    u8 jump, hold = 0;
    u8 ball = gear && ballStep();
    if (!ball && !air.mount && hookStep(d)) return;
    jump = !ball && (joyNew & (((d->flags | powers) & F_HOOK) || gear >> X_MISSILE & 1 ? BUTTON_A : BUTTON_A | BUTTON_C)) != 0;
    if (((d->flags & (F_JET | F_BLIMP))) && flyStep(d, &jump)) return;
    if (air.lock) hold = air.lock--;
    if (!hold && (joy & BUTTON_LEFT)) { want = -d->speed; player.left = 1; }
    if (!hold && (joy & BUTTON_RIGHT)) { want = d->speed; player.left = 0; }
    if (want == 0) acc = d->speed / 8 + 1;
    wet = rawType(midX(&player) >> 4, (PX(player.y) + (SPR(&player)->h >> 1)) >> 4) == TT_SLOW;
    lootMark();
    if (player.ground) floor_ = rawType(midX(&player) >> 4, (footY(&player) + 2) >> 4);
    if (floor_ == TT_ICE || (tw && tw->flags & TW_SLIP)) acc = (acc >> 3) + 2;
    if (pushed) { pushed--; acc = 0; want = 0; }
    if (hold) acc = 0;
    if (wet) want -= want >> 2;
    if (quick()) want += want >> 1;
    if (floor_ == TT_BOOST) {
        if (abs(player.vx) < 1000) play_sound(g_cfg.sndShoot);
        player.vx = player.left ? -1280 : 1280;
    }
    if ((want > 0 && player.vx > want) || (want < 0 && player.vx < want)) acc = 10;    /* keeps extra speed */
    if (player.vx < want) player.vx = min(player.vx + acc, want);
    else if (player.vx > want) player.vx = max(player.vx - acc, want);
    if (dropping) dropping--;

    if (climbing) {
        blade.swing = blade.down = 0;
        if (!onLadder()) climbing = 0;
        else {
            Rect16 b;
            player.vx = want >> 1;
            player.vy = (joy & BUTTON_UP) ? -d->speed : (joy & BUTTON_DOWN) ? d->speed : 0;
            moveX(&player, player.vx);
            dropping = 2;
            if (moveY(&player, player.vy) && player.vy > 0) climbing = 0;
            box(&player, &b);
            if (player.vy < 0 && tileType((b.l + b.r) >> 5, (b.b + 1) >> 4) != TT_LADDER) climbing = 0;
            airJumps = 1; coyote = 0; player.ground = 0;
            if (jump) { climbing = 0; player.vy = d->jump; play_sound(g_cfg.sndJump); }
            setAnim(&player, SPR(&player)->len[AN_UP] ? AN_UP : AN_WALK);
            if (player.vy || player.vx) animate(&player);
            return;
        }
    }
    if ((joy & BUTTON_UP) && !ball && !air.mount && onLadder()) { climbing = 1; player.vy = 0; return; }
    if (joyNew & BUTTON_DOWN && player.ground) {
        Rect16 b;
        u8 t;
        box(&player, &b);
        t = tileType((b.l + b.r) >> 5, (b.b + 1) >> 4);
        if (t == TT_LADDER && !air.mount) { climbing = 1; dropping = 8; player.y += FX(4); return; }
        if (t == TT_ONEWAY) dropping = 8;
    }

    if (player.ground || wet) { coyote = g_cfg.coyote + 1; airJumps = 1; }
    else if (coyote) coyote--;
    if (jump) jumpBuf = g_cfg.buffer + 1; else if (jumpBuf) jumpBuf--;
    if (!coyote && wallJump(d, jump)) jump = 0;
    if (jumpBuf) {
        if (coyote) {
            player.vy = d->jump; coyote = 0; jumpBuf = 0; play_sound(g_cfg.sndJump);
            if ((d->trick & 8) && !air.mount && !air.carry && !ball && (joy & BUTTON_A)) { air.spinJ = 1; player.vy -= player.vy >> 3; }
        } else if (jump && airJumps && ((d->flags | powers) & F_DOUBLEJUMP)) {
            player.vy = d->jump; airJumps = 0; jumpBuf = 0; play_sound(g_cfg.sndJump);
        }
    }
    if (player.vy < -g_cfg.jumpCut && !player.wave && !(joy & (BUTTON_A | BUTTON_C))) player.vy = -g_cfg.jumpCut;
    if (player.vy >= 0) player.wave = 0;            /* wave: thrown up by a spring */
    player.vy = wet ? min(player.vy + (gravP >> 1), 420) : min(player.vy + gravP, g_cfg.maxFall);

    if (player.ride != NONE8) {
        Actor *p = &actors[player.ride];
        if (p->on && !p->hidden && player.ground) { moveX(&player, p->vx); if (p->vy < 0) player.y += p->vy; }
        else player.ride = NONE8;
    }
    if (moveX(&player, player.vx)) { if (want) wallTouch(d, want > 0 ? 1 : -1); player.vx = 0; }
    {
        u8 ride = player.ride, landed = moveY(&player, player.vy);
        player.ground = landed && player.vy > 0;
        if (landed) player.vy = 0;
        if (!player.ground || ride != player.ride) { if (!player.ground) player.ride = NONE8; }
    }
    if (air.spinJ == 2) { air.spinJ = 1; player.vy = g_cfg.bounce; player.wave = 1; player.ground = 0; }      /* through a block */
    if (air.mount) {                            /* the animal is the one that shoots */
        u8 me = player.obj;
        player.obj = actors[air.mount].obj; playerShoot(d, BUTTON_B); player.obj = me;
    } else if (!ball) { if (!bladeStep(d) && !ARMS(d)) playerShoot(d, BUTTON_B); missileStep(); }
    if (bladePose() || armPose()) ;
    else if (player.act) { player.act--; setAnim(&player, SPR(&player)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND); }
    else setAnim(&player, air.jet ? AN_FLY : air.spinJ && SPR(&player)->len[AN_TWIRL] ? AN_TWIRL : !player.ground ? AN_JUMP : want ? AN_WALK : AN_STAND);
    if (!blade.swing && !blade.down && !air.arm.st) animate(&player);
    if (PX(player.y) > (s16)(lv->h << 4)) fellOut();
}

static void playerTopdown(const ObjDef *d)
{
    s16 vx = 0, vy = 0, sp = d->speed;
    u16 dirs = joy & (BUTTON_LEFT | BUTTON_RIGHT), dv = joy & (BUTTON_UP | BUTTON_DOWN);
    u8 on = rawType(midX(&player) >> 4, (footY(&player) - 4) >> 4);
    if (ledgeHop()) return;
    if (on == TT_SLOW) sp >>= 1;
    if (on == TT_BOOST) sp += sp >> 1;
    if (dirs && dv) sp = sp - (sp >> 2);
    if (joy & BUTTON_LEFT) vx = -sp;
    if (joy & BUTTON_RIGHT) vx = sp;
    if (joy & BUTTON_UP) vy = -sp;
    if (joy & BUTTON_DOWN) vy = sp;
    if (vx) player.left = vx < 0;
    if (vx && !(vy && player.face)) player.face = 0;
    else if (vy) player.face = vy < 0 ? 1 : 2;
    if (on == TT_ICE) { vx = towards(player.vx, vx, 14); vy = towards(player.vy, vy, 14); }
    player.vx = vx; player.vy = vy;
    {
        /* caught on a corner: slide into the opening instead of stopping */
        u8 hx = moveX(&player, vx), hy = moveY(&player, vy);
        Rect16 b;
        s16 cx, cy, off;
        box(&player, &b);
        cx = (b.l + b.r) >> 1; cy = (b.t + b.b) >> 1;
        if (hy && !vx && tileType(cx >> 4, (vy < 0 ? b.t - 2 : b.b + 2) >> 4) != TT_SOLID) {
            off = (cx & 15) - 7;
            if (off) moveX(&player, off > 0 ? -256 : 256);
        } else if (hx && !vy && tileType((vx < 0 ? b.l - 2 : b.r + 2) >> 4, cy >> 4) != TT_SOLID) {
            off = (cy & 15) - 7;
            if (off) moveY(&player, off > 0 ? -256 : 256);
        }
    }
    if (lv->mode != MODE_MAP) { playerShoot(d, gear >> X_MISSILE & 1 ? BUTTON_A | BUTTON_B : BUTTON_A | BUTTON_B | BUTTON_C); missileStep(); }
    if (player.act) { player.act--; setAnim(&player, SPR(&player)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND); }
    else if (vx || vy) setAnim(&player, player.face ? AN_STAND + (player.face == 1 ? AN_UP : AN_DOWN) : AN_WALK);
    else if (player.face) { setAnim(&player, player.face == 1 ? AN_UP : AN_DOWN);
        if (player.anim >= AN_UP) { player.frame = 0; return; } setAnim(&player, AN_STAND); }
    else setAnim(&player, AN_STAND);
    animate(&player);
}

static void playerShooter(const ObjDef *d)
{
    const SpriteDef *s = SPR(&player);
    s16 vx = 0, vy = 0, x;
    u8 blocked = 0;
    if (camX < maxCamX) blocked = moveX(&player, lv->scroll);
    if (joy & BUTTON_LEFT) vx = -d->speed;
    if (joy & BUTTON_RIGHT) vx = d->speed;
    if (joy & BUTTON_UP) vy = -d->speed;
    if (joy & BUTTON_DOWN) vy = d->speed;
    moveX(&player, vx);
    moveY(&player, vy);
    x = PX(player.x);
    if (x + s->bx < camX) {
        if (blocked) killPlayer();
        player.x = FX(camX - s->bx);
    }
    if (x + s->w > camX + VIEW_W) player.x = FX(camX + VIEW_W - s->w);
    playerShoot(d, BUTTON_A | BUTTON_B | BUTTON_C);
    setAnim(&player, vy < 0 ? AN_UP : vy > 0 ? AN_DOWN : AN_STAND);
    if (!s->len[AN_UP] && player.anim == AN_WALK) setAnim(&player, AN_STAND);
    animate(&player);
}

static void playerTiles(void)               /* spikes and goal tiles */
{
    Rect16 b;
    s16 x, y;
    if (lv->mode == MODE_RACE || lv->mode == MODE_SPORT || player.z > 0) return;
    box(&player, &b);
    for (y = (b.t + 3) >> 4; y <= (b.b - 2) >> 4; y++)
        for (x = (b.l + 2) >> 4; x <= (b.r - 2) >> 4; x++) {
            u8 t = tileType(x, y);
            if (t == TT_HAZARD) {
                if (!player.inv && lv->mode == MODE_PLATFORM) player.vy = -900;
                hurt_player(1);
            }
            if (t == TT_GOAL && nextState == ST_PLAY && !goalShut()) { nextState = ST_NEXT; play_sound(g_cfg.sndGoal); }
        }
}

static void playerStep(const ObjDef *d)
{
    u16 keys = joy;
    if (pz) { puzzleStep(); return; }
    gravP = grav;
    if (tw) d = twisted(d);
    if (air.own) d = ownPower(d);
    if (lv->mode == MODE_PLATFORM) { if (gadgetHold(d)) { joy = keys; return; } d = trickPlayer(d); }
    if (lv->mode == MODE_PLATFORM && (d->flags & F_MOMENTUM)) playerMomentum(d);
    else if (lv->mode == MODE_PLATFORM) playerPlatform(d);
    else if (lv->mode == MODE_TOPDOWN || lv->mode == MODE_MAP) playerTopdown(d);
    else if (lv->mode == MODE_SHOOTER) playerShooter(d);
    else if (lv->mode == MODE_SHOOTUP) playerShootUp(d);
    else if (lv->mode == MODE_BRAWL) playerBrawl(d);
    else if (road) playerRoad(d);
    else if (lv->mode == MODE_RACE) playerRace(d);
    else playerSport(d);
    joy = keys;                                 /* what is really held */
}

static void respawn(void)
{
    u8 i;
    timedOver(); tricksOff();
    noBall();
    player.dying = 0; player.inv = 60; player.vx = player.vy = 0; player.ride = NONE8;
    player.act = 0; player.wave = 0; climbing = 0; dropping = 0; noPowers();
    game.hp = game.maxHp;
    hudDirty = 1;
    player.z = 0; player.vz = 0; player.stun = 0; air.hop = 0;
    if (lv->mode == MODE_BRAWL) { player.inv = 150; return; }
    if (lv->mode == MODE_SHOOTER || lv->mode == MODE_SHOOTUP) {
        s16 y;
        if (lv->mode == MODE_SHOOTER) player.x = FX(camX + 32);
        else { player.x = FX(camX + VIEW_W / 2 - 16); player.y = FX(camY + VIEW_H - 48); }
        for (y = PX(player.y) >> 4; y > 1; y--) {       /* find free space */
            Rect16 b;
            s16 tx, ty; u8 bad = 0;
            box(&player, &b);
            for (ty = b.t >> 4; ty <= b.b >> 4; ty++) for (tx = b.l >> 4; tx <= (b.r >> 4) + 2; tx++)
                if (tileType(tx, ty) == TT_SOLID) bad = 1;
            if (!bad) break;
            player.y -= FX(16);
        }
        return;
    }
    fadeOut();
    lootLeave();
    player.x = FX(checkX); player.y = FX(checkY);
    for (i = 1; i < MAX_ACTORS; i++) {
        Actor *a = &actors[i];
        if (!a->on) continue;
        if (i >= FIRST_SHOT) { a->on = 0; continue; }
        if (a->kind == K_BOSS && !a->dying) { a->brain = 0; a->hp = DEF(a)->hp; a->hidden = 0; if (bossNo) { bossNo = 0; labels = 0; clearWindow(); hudDirty = 1; maxCamX = max((s16)(lv->w << 4) - VIEW_W, 0); } }
        if (FOE(a) && !a->dying) {
            a->x = FX(a->homeX); a->y = FX(a->homeY); if (a->kind == K_CHASE) a->vx = 0;
            if (DEF(a)->trick) { a->act = 0; a->brain = 0; a->vy = 0; a->timer = DEF(a)->rate; }
        }
    }
}

/* ------------------------------------------------------------ objects */
static void enemy(Actor *a, const ObjDef *d)
{
    u8 walks = lv->mode == MODE_PLATFORM && a->kind != K_FLY && !(d->flags & F_FLIES);
    u8 moving = 0;
    s16 dx = PX(player.x - a->x), dy = PX(player.y - a->y);
    if (d->trick && enemyTrick(a, d)) return;
    switch (a->kind) {
    case K_WALK:
        moving = 1;
        if (d->flags & F_VERTICAL && !walks) {
            if (moveY(a, a->vy)) a->vy = -a->vy;
            else if (d->range && ((PX(a->y) > a->homeY + (s16)d->range && a->vy > 0) ||
                                  (PX(a->y) < a->homeY - (s16)d->range && a->vy < 0))) a->vy = -a->vy;
            a->face = a->vy < 0 ? 1 : 2;
        } else {
            u8 turn = moveX(a, a->vx);
            if (!turn && d->range) {
                s16 off = PX(a->x) - a->homeX;
                turn = (off > (s16)d->range && a->vx > 0) || (off < -(s16)d->range && a->vx < 0);
            }
            if (!turn && walks && a->ground && (d->flags & F_EDGES)) {
                Rect16 b;
                u8 t;
                box(a, &b);
                t = tileType((a->vx > 0 ? b.r : b.l) >> 4, (b.b + 1) >> 4);
                turn = t != TT_SOLID && t != TT_ONEWAY && t != TT_LADDER && t != TT_SLOPE
                       && tileType((a->vx > 0 ? b.r : b.l) >> 4, (b.b + 9) >> 4) != TT_SLOPE;
            }
            if (turn) a->vx = -a->vx;
            a->left = a->vx < 0;
        }
        break;
    case K_FLY:
        moving = 1;
        a->wave += 2;
        if (d->flags & F_VERTICAL) {
            a->y += a->vy;
            if (d->range) {
                s16 off = PX(a->y) - a->homeY;
                if ((off > (s16)d->range && a->vy > 0) || (off < -(s16)d->range && a->vy < 0)) a->vy = -a->vy;
            }
            if (lv->mode == MODE_SHOOTER) {     /* stays in front of the player until it is beaten */
                s16 stop = camX + VIEW_W - 24 - SPR(a)->w;
                if (PX(a->x) > stop) a->x -= 128;
                if (PX(a->x) < stop) a->x = FX(stop);
            }
            else a->left = dx < 0;
        } else {
            a->x += a->vx;
            if (d->range) {
                s16 off = PX(a->x) - a->homeX;
                if ((off > (s16)d->range && a->vx > 0) || (off < -(s16)d->range && a->vx < 0)) a->vx = -a->vx;
            }
            a->y = FX(a->homeY) + ((s32)sinFix16((u16)a->wave << 2) << 6);     /* +-16 pixels */
            a->left = a->vx < 0;
        }
        break;
    case K_CHASE:
        if (abs(dx) < (s16)d->range && abs(dy) < (s16)d->range) {
            s16 v = abs(dx) < 3 ? 0 : dx < 0 ? -d->speed : d->speed;
            moving = 1;
            if (v) a->left = v < 0;
            if (d->flags & F_FLIES) {
                a->x += v;
                a->y += abs(dy) < 3 ? 0 : dy < 0 ? -d->speed : d->speed;
            } else {
                u8 stuck = moveX(a, v);
                if (!walks) moveY(a, abs(dy) < 3 ? 0 : dy < 0 ? -d->speed : d->speed);
                else if (stuck && a->ground) a->vy = -1100;         /* hop over the obstacle */
            }
        }
        break;
    default:
        if (lv->mode != MODE_SHOOTER) a->left = dx < 0;
    }
    if (walks && !(a->ground && ((a->homeX >> 4) ^ game.frames) & 1)) {     /* on the ground: every other frame */
        a->vy = min(a->vy + grav, g_cfg.maxFall);
        a->ground = 0;
        if (moveY(a, a->vy)) { if (a->vy > 0) a->ground = 1; a->vy = 0; }
        if (PX(a->y) > (s16)(lv->h << 4) + 16) { remove_actor(a); return; }
    }
    if (d->rate && d->shot != NONE8 && --a->timer <= 0) {
        a->timer = d->rate;
        if (!d->range || a->kind != K_STAND || (abs(dx) < (s16)d->range && abs(dy) < (s16)d->range)) {
            u8 face = a->face;
            Actor *b;
            if (!(d->flags & F_VERTICAL)) a->face = 0;
            if (d->trick == E_UP) a->face = 1;
            b = shoot(a, K_ENEMYSHOT);
            if (b && d->trick == E_LOB) { b->vy = -900; b->vx = clamp(dx * 6, -800, 800); }
            a->face = face;
        }
    }
    if (a->act) { a->act--; setAnim(a, SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND); }
    else setAnim(a, walks && !a->ground ? AN_JUMP : moving ? (a->face ? a->face + AN_UP - 1 : AN_WALK) : AN_STAND);
}

static void platform(Actor *a, const ObjDef *d)
{
    s16 off, r = d->range;
    if (d->flags & F_FALLS) {                   /* shakes, falls, and comes back later */
        u8 n = idx(a);
        if (!a->brain && ((player.ground && player.ride == n) || (partner && actors[partner].ground && actors[partner].ride == n))) { a->brain = 1; a->act = 0; }
        if (a->brain && a->brain < 30) { a->brain++; a->x += a->brain & 2 ? 256 : -256; if (a->brain == 30) a->vy = 0; return; }
        if (a->brain) {
            a->vy = min(a->vy + 48, 1400);
            if (a->act < 60) a->y += a->vy; else if (a->act == 60) a->hidden = 1;
            if (++a->act == 200) { a->x = FX(a->homeX); a->y = FX(a->homeY); a->hidden = 0; a->brain = 0; a->act = 0; a->vy = d->flags & F_VERTICAL ? d->speed : 0; }
            return;
        }
    }
    if (d->trick) { platformTrick(a, d); return; }
    if (d->flags & F_VERTICAL) {
        a->y += a->vy; off = PX(a->y) - a->homeY;
        if ((off >= r && a->vy > 0) || (off <= -r && a->vy < 0)) a->vy = -a->vy;
    } else {
        a->x += a->vx; off = PX(a->x) - a->homeX;
        if ((off >= r && a->vx > 0) || (off <= -r && a->vx < 0)) a->vx = -a->vx;
    }
}

static void touch(Actor *a, const ObjDef *d, const Rect16 *pb, const Rect16 *ab)
{
    u8 snd = d->sound;
    if (a->brain == 2 && a->timer > 0 && ((a->kind >= K_COLLECT && a->kind <= K_WEAPON) || a->kind == K_ITEM || a->kind == K_POWER)) return;    /* just dropped */
    if (a->ice && FOE(a)) return;
    switch (a->kind) {
    case K_CAR: bump(a); return;
    case K_STAND: case K_WALK: case K_FLY: case K_CHASE: case K_BOSS:
        if (d->wareCount) { if (!player.inv) meetFoe(a, d); return; }
        if (lv->mode == MODE_BRAWL) return;
        if (lv->mode == MODE_RACE) {
            if (!player.inv) { player.vy >>= 1; player.act = 40; player.inv = 80; play_sound(g_cfg.sndHurt); fire(T_TOUCH, a->obj); }
            return;
        }
        if (HARMLESS(a) || blade.safe) return;
        fire(T_TOUCH, a->obj);
        if (air.star || air.superOn || OWNHAS(OP_RAM)) { damage(a, 2); return; }
        if (ZAPPING(a)) {
            if (!player.inv) { player.vy = -500; player.vx = pb->l < ab->l ? -500 : 500; }
            hurt_player(max(d->damage, 1));
            return;
        }
        if (spinOver(pb, ab)) { if (d->flags & F_STOMP) damage(a, 2); return; }
        if (d->trick == E_GUARD && lv->mode == MODE_PLATFORM && pb->b > ab->t + 10 && (midX(&player) < midX(a)) == a->left) {
            player.vx = a->left ? -700 : 700; if (!player.ground) player.vy = -400;       /* it is safe from the front */
            gsp = player.vx; if (!BALL) hurt_player(d->damage);
            return;
        }
        if (lv->mode == MODE_PLATFORM && (DEF(&player)->flags & F_MOMENTUM) && BALL) {
            if (a->inv) return;
            damage(a, 1);
            if (a->kind == K_BOSS) { player.vx = -(player.vx >> 1); if (!player.ground) player.vy = player.vy > 0 ? min(-(player.vy >> 1), -700) : 400; else { gsp = player.vx; seenVx = player.vx; } player.stun = !player.ground; return; }
            if (!player.ground) {
                player.vy = player.vy > 0 ? max(-player.vy, -1100) : player.vy + 256;
                player.stun = 1; player.wave = 0;       /* stays a ball */
            }
            return;
        }
        if (lv->mode == MODE_PLATFORM && (d->flags & F_STOMP) && player.vy > 0 && !player.ground
            && pb->b < ab->t + 10) {
            damage(a, 1);
            player.vy = g_cfg.bounce; player.wave = 1;
        } else if (d->damage && !player.inv) {
            if (lv->mode == MODE_PLATFORM) { player.vy = -500; player.vx = pb->l < ab->l ? -500 : 500; }
            hurt_player(d->damage);
        }
        return;
    case K_COLLECT:
        if (a->brain == 1 && a->timer > 160) return;
        if (!lootTake(a)) give_item(a->obj);
        break;
    case K_ITEM: give_item(a->obj); break;
    case K_KEY: game.keys = min(game.keys + 1, 99); break;
    case K_HEART: if (!pocketTake(a)) heal_player(d->hp ? d->hp : 1); break;
    case K_LIFE: game.lives = min(game.lives + 1, 99); break;
    case K_WEAPON: game.weapon = 1; break;
    case K_POWER: if (!pocketTake(a)) usePower(d); break;
    case K_GOAL:
        if (nextState == ST_PLAY && !a->act && !goalShut()) {
            secretTo = (d->trick & 1) && a->text != NONE16 ? a->text : NONE8;
            if (SPR(a)->len[AN_ATTACK]) {       /* something that opens first */
                a->act = d->shot != NONE8 && (d->flags & F_SHOOTS) ? 140 : 100;
                setAnim(a, AN_ATTACK);
                fire(T_TOUCH, a->obj);
                play_sound(snd != NONE8 ? snd : g_cfg.sndGoal);
                return;
            }
            fire(T_TOUCH, a->obj);
            if (nextState == ST_PLAY) nextState = ST_NEXT;
            play_sound(snd != NONE8 ? snd : g_cfg.sndGoal);
        }
        return;
    case K_SPRING:
        springPush(a, d);
        twirl = 1;
        return;
    case K_BUMPER: bumper(a, d); return;
    case K_ENTER: enter(a); return;
    case K_SPIKES: if (a->act && !spinOver(pb, ab)) hurt_player(max(d->damage, 1)); return;
    case K_SIGN:
        if (!touchSign) {
            touchSign = 2;
            play_sound(snd);
            if (a->text != NONE16) { if (hudDirty) drawHud(); show_message(g_texts[a->text]); }
            fire(T_TOUCH, a->obj);
        } else touchSign = 2;
        return;
    case K_SHOP:
        if (!touchSign) { if (hudDirty) drawHud(); shop(a, d); fire(T_TOUCH, a->obj); }
        touchSign = 2;
        return;
    case K_CHECK:
        if (!a->act) {
            u8 i;
            for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_CHECK) actors[i].act = 0;
            a->act = 1;
            checkX = PX(a->x);
            checkY = PX(a->y) + SPR(a)->h - STANDING->h;
            play_sound(snd);
            roomSave();
            fire(T_TOUCH, a->obj);
        } else if (lv->roomX != NONE8 && (u16)(game.frames - checkSeen) > 30) { play_sound(snd); roomSave(); }     /* back on it */
        checkSeen = game.frames;
        return;
    default:
        if (a->kind >= K_CARRY && a->kind <= K_SWAP) trickTouch(a, d, pb, ab); else gadgetTouch(a, d, pb, ab);
        return;
    }
    /* things that are picked up */
    play_sound(snd);
    add_score(d->points);
    on_pickup(a);
    remove_actor(a);
    fire(T_TOUCH, a->obj);
}

static void shots(void)
{
    u8 i, k;
    Rect16 b, e, pb;
    if (!shotCount) return;
    shotCount = 0;
    box(&player, &pb);
    for (i = FIRST_SHOT; i < MAX_ACTORS; i++) {
        Actor *a = &actors[i];
        s16 x;
        if (!a->on) continue;
        shotCount = 1;
        if (a->kind == K_FX) {
            animate(a);
            if (--a->timer <= 0) a->on = 0;
            else if (a->act) {                          /* a freed bird: beats its wings at its own pace */
                if (!((a->timer + a->act) & 3)) a->tick += a->act & 1;
                a->vy += (a->timer + a->act * 9) & 16 ? 14 : -16;
                a->x += a->vx; a->y += a->vy;
            }
            continue;
        }
        if (a->kind == K_ENEMYSHOT && (a->brain || (DEF(a)->trick == E_LOB && FOE_KIND(DEF(a)->kind)))) a->vy += 40;
        a->x += a->vx; a->y += a->vy;
        x = PX(a->x);
        if (--a->timer <= 0 || x < camX - 32 || x > camX + VIEW_W
            || PX(a->y) < camY - 32 || PX(a->y) > camY + VIEW_H) { a->on = 0; continue; }
        animate(a);
        box(a, &b);
        if (tileType((b.l + b.r) >> 5, (lv->mode == MODE_BRAWL ? a->homeY - 2 : (b.t + b.b) >> 1) >> 4) == TT_SOLID && rawType((b.l + b.r) >> 5, (b.t + b.b) >> 5) != TT_WATER
            || (hasSlopes && slopeAt((b.l + b.r) >> 1, (b.t + b.b) >> 1) == 2)) { shotEnds(a); continue; }
        if (a->kind == K_ENEMYSHOT) {
            if (lv->mode == MODE_BRAWL ? !player.dying && player.z < 24 * 256 && abs(midX(a) - midX(&player)) < 14
                                         && abs(a->homeY - footY(&player)) < 11
                                       : !player.dying && hit(&b, &pb)) { shotEnds(a); hurt_player(max(DEF(a)->damage, 1)); }
            continue;
        }
        for (k = 0; k < nearCount; k++) {
            Actor *t = &actors[nearList[k]];
            if (!t->on || t->dying || HARMLESS(t)) continue;
            box(t, &e);
            if (lv->mode == MODE_BRAWL ? abs(midX(a) - midX(t)) < 16 && abs(a->homeY - footY(t)) < 12 : hit(&b, &e)) {
                if (lv->mode == MODE_BRAWL) { foe = nearList[k]; hudDirty = 1; knock(t, a->vx < 0, 350); }
                if (!shotMeets(a, t)) damage(t, max(DEF(a)->damage, 1) + stronger(a));
                shotEnds(a); break; }
        }
    }
}

static void meet(Actor *a, const ObjDef *d)      /* does the player touch this thing? */
{
    Rect16 pb, b;
    s16 x, y;
    if (player.dying || a->kind == K_DECOR || a->kind == K_DOOR || a->kind == K_PLATFORM || a->kind == K_BREAK || a == &actors[partner]) return;
    x = PX(a->x) - PX(player.x); y = PX(a->y) - PX(player.y);
    /* a fast runner finishes when passing the goal, however high up */
    if (a->kind == K_GOAL && (DEF(&player)->flags & F_MOMENTUM) && lv->mode == MODE_PLATFORM) {
        s16 px = midX(&player), gx = midX(a);
        if (px >= gx && px - (player.vx >> 8) - 1 < gx && player.vx > 0) { touch(a, d, &pb, &b); return; }
    }
    if (x > 72 || x < -72 || y > 72 || y < -72) return;
    box(a, &b);
    box(&player, &pb);
    if (hit(&pb, &b)) touch(a, d, &pb, &b);
}

static void roam(Actor *a, const ObjDef *d)    /* things to collect that do not keep still */
{
    s16 dx = PX(player.x) - PX(a->x), dy = PX(player.y) - PX(a->y);
    u8 pulled = OWNHAS(OP_MAGNET);
    if (!pulled && d->damage == D_BOB) {
        u16 t = (game.frames + a->homeX) & 63;
        if (t > 31) t = 63 - t;
        a->y = (s32)(a->homeY + (s16)(t >> 2) - 4) << 8;
    } else if (pulled || d->damage == D_MAGNET) {
        if ((u16)(dx + 72) > 144 || (u16)(dy + 72) > 144) return;
        if (dx > 3) a->x += 0x380; else if (dx < -3) a->x -= 0x380;
        if (dy > 3) a->y += 0x380; else if (dy < -3) a->y -= 0x380;
    } else if ((u16)(dx + 56) <= 112 && (u16)(dy + 40) <= 80 && abs(PX(a->x) - a->homeX) < 160) {
        a->left = dx > 0;
        moveX(a, dx > 0 ? -0x140 : 0x140);
    }
}

static void updateActors(void)
{
    /* what only waits to be taken, in levels seen from the side (1) and from above (2) */
    static const u8 waits[K_FX + 1] = { [K_COLLECT] = 3, [K_DECOR] = 3, [K_KEY] = 3, [K_HEART] = 3, [K_LIFE] = 3, [K_WEAPON] = 3, [K_ITEM] = 2, [K_SIGN] = 2 };
    u8 i, k, wait = lv->mode == MODE_PLATFORM ? 1 : lv->mode == MODE_TOPDOWN ? 2 : 0, mode = lv->mode, pulled = 0, look = 1;
    s32 nearX = 0, nearY = 0;
    if (lv->mode == MODE_BRAWL && !duel) {      /* all beaten: show the way on */
        if (foesSeen) { foesWere = 1; if (goT) { goT = 0; hudDirty = 1; } }
        else if (foesWere) { foesWere = 0; goT = 160; }
        if (goT && !(--goT & 15)) hudDirty = 1;
    }
    nearCount = 0; foesSeen = 0;
    if (ices[0]) iceStep();
    for (i = 0; i < platCount; i++) {
        Actor *a = &actors[plats[i]];
        const ObjDef *d = DEF(a);
        if (d->trick >= G_BRIDGE && !awake[plats[i]]) continue;     /* these only need to move while they can be seen */
        if (!a->hidden || a->brain) platform(a, d);
    }
    if (touchSign) touchSign--;
    if (enterWait) enterWait--;
    if (entryT && !--entryT) { entryName = NONE8; labels = 0; hudDirty = 1; }
    wake(0);
    for (k = 0; k < listN; k++) {
        Actor *a;
        const ObjDef *d;
        s16 x, y;
        i = list[k];
        if (!i || i == partner) continue;
        a = &actors[i];
        if (!a->on || (a->hidden && (a->kind != K_BOSS || !a->brain))) continue;
        if (waits[a->kind] & wait && !a->brain && !a->dying && !a->inv && !a->ice) {
            if ((k ^ game.frames) & 1) { animate(a); if (SPR(a)->speed > 1) a->tick++; }      /* animated every second frame */
            if (a->kind == K_DECOR) continue;
            if (look) { nearX = FX(PX(player.x) - 72); nearY = FX(PX(player.y) - 72); pulled = OWNHAS(OP_MAGNET); look = 0; }
            if (a->kind == K_COLLECT && (pulled || DEF(a)->damage)) roam(a, DEF(a));
            if (OUTSIDE(a->x, nearX, FX(145)) || OUTSIDE(a->y, nearY, FX(145))) continue;
            meet(a, DEF(a));
            if (nextState != ST_PLAY) return;
            look = 1;
            continue;
        }
        look = 1;                               /* from here on something may move the player */
        if (pz && FOE_KIND(a->kind) && pz->flags & 72) { zRival(a); continue; }          /* the other side of a duel, or a helper */
        if (road) { roadActor(a, DEF(a)); if (nextState != ST_PLAY) return; continue; }
        if (a->ice && !a->dying) {
            if (a->inv) a->inv--;
            if (nearCount < 64) nearList[nearCount++] = i;
            continue;
        }
        if (a->brain == 1 && a->kind == K_COLLECT && lv->mode == MODE_PLATFORM) {      /* scattered coins: a short way of their own, they come many at a time */
            if (--a->timer <= 0) { remove_actor(a); continue; }
            a->vy += grav >> 1;
            a->x += a->vx;
            if (a->vy < 0 || ((i ^ a->timer) & 3)) a->y += a->vy;       /* they take turns to look for the ground */
            else if (moveY(a, a->vy)) a->vy = -(a->vy - (a->vy >> 2));
            if ((i ^ a->timer) & 1) { animate(a); if (SPR(a)->speed > 1) a->tick++; continue; }
            if (a->timer > 160) continue;
            x = PX(a->x) - PX(player.x); if ((u16)(x + 72) > 144) continue;
            y = PX(a->y) - PX(player.y); if ((u16)(y + 72) > 144) continue;
            meet(a, DEF(a));
            if (nextState != ST_PLAY) return;
            continue;
        }
        x = PX(a->x) - camX; y = PX(a->y) - camY;
        if ((a->kind >= K_CAR && a->kind <= K_SPOT) || (a->kind == K_BOSS && a->brain)) ;        /* these never sleep */
        else if (mode == MODE_SHOOTUP) {
            if (y < -SPR(a)->h) continue;
            if (y > VIEW_H + 8 && lv->scroll) { if (a->kind != K_CHECK) remove_actor(a); continue; }
        } else if (mode == MODE_SHOOTER) {
            if (x > VIEW_W) continue;
            if (x < -48 && lv->scroll) { if (a->kind != K_CHECK) remove_actor(a); continue; }
        } else if (x < -96 || x > VIEW_W + 64 || y < -96 || y > VIEW_H + 64) continue;
        if (a->kind == K_BREAK && mode == MODE_PLATFORM && !a->dying) {      /* a block that waits for a hit: there can be many */
            if (a->inv) a->inv--;
            if (nearCount < 64) nearList[nearCount++] = i;
            animate(a);
            continue;
        }
        d = DEF(a);
        if (a->dying) {
            if (a->kind == K_BOSS && lv->mode != MODE_BRAWL) {
                if (!(a->dying & 7)) { effect(PX(a->x) + (random() % SPR(a)->w), PX(a->y) + (random() % SPR(a)->h)); if (!(a->dying & 31)) play_sound(g_cfg.sndHit); }
                a->hidden = 0; a->inv = 6;
                if (SPR(a)->len[AN_LOSE]) { u8 n = SPR(a)->len[AN_LOSE]; a->anim = AN_LOSE; a->frame = min((150 - a->dying) * n / 100, n - 1); }   /* falls and stays down */
                if (!--a->dying) { bossGone(a, d); if (a->on) remove_actor(a); if (nextState != ST_PLAY) return; }
                continue;
            }
            if (lv->mode == MODE_BRAWL) { lift(a); if (a->z || a->dying > 30) moveX(a, a->vx); beaten(a); }
            else if (a->sprite == g_cfg.boom) animate(a);
            else { a->vy += 60; a->y += a->vy; }
            if (!--a->dying) { if (a->kind == K_BOSS) bossGone(a, d); if (a->on) remove_actor(a); if (nextState != ST_PLAY) return; }
            continue;
        }
        if (a->inv) a->inv--;
        if (a->kind == K_PLATFORM) { animate(a); continue; }
        if (FOE(a)) {
            if (duel && versus && i == duel) brawlPad(a, d); else if (lv->mode == MODE_BRAWL) { u8 two = partner && (i & 1) && !actors[partner].dying; if (two) swapPlayers(); enemyBrawl(a, d, i); if (two) swapPlayers(); if (x > -8 && x < VIEW_W - 24) foesSeen++; }
            else if (a->kind == K_BOSS) boss(a, d);
            else if (lv->mode == MODE_SHOOTUP) enemyShootUp(a, d);
            else enemy(a, d);
            if (!a->on) continue;
            if (a->hidden) continue;
            if (nearCount < 64) nearList[nearCount++] = i;
        } else if (a->kind == K_CAR) {
            if (a->inv) a->inv--;
            car(a, d);
            if (a->hidden) continue;
        } else if (a->kind == K_MATE || a->kind == K_RIVAL) {
            athlete(a, d, i);
        } else if (a->kind == K_BLOCK) {
            blockFrame(a);
            continue;
        } else if (a->kind == K_BALL) {
            continue;
        } else if (a->kind == K_GOAL && a->act) {
            game.seconds -= game.seconds && !(a->act & 63);     /* the clock stands still */
            player.inv = max(player.inv, 2);
            if ((d->flags & F_SHOOTS) && d->shot != NONE8 && a->act <= 132 && a->act > 76 && !(a->act & 7)) setFree(a, d->shot, (132 - a->act) >> 3);
            if (!--a->act && nextState == ST_PLAY) nextState = ST_NEXT;
            if (!a->act) a->act = 1;
            if (a->frame == SPR(a)->len[AN_ATTACK] - 1) continue;       /* stays open */
        } else if (a->kind == K_BREAK || (a->kind == K_DOOR && d->trick && lv->mode != MODE_BRAWL)) {
            if (nearCount < 64) nearList[nearCount++] = i;
        } else if (a->kind == K_SPIKES) {
            u16 r = d->rate, t = r ? modu(game.frames, r * 2) : 0;
            a->act = !r || t < r;
            setAnim(a, a->act ? AN_STAND : SPR(a)->len[AN_DOWN] ? AN_DOWN : AN_STAND);
        } else if (a->kind == K_ENTER) {
            setAnim(a, !entryOpen(a) && SPR(a)->len[AN_JUMP] ? AN_JUMP : a->text != NONE16 && isDone(a->text) && SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
        } else if (a->brain && a->kind != K_PLATFORM && ((a->kind >= K_COLLECT && a->kind <= K_WEAPON) || a->kind == K_ITEM || a->kind == K_POWER)) {      /* scattered coins, things left behind */
            a->vy += grav >> 1;
            if ((i ^ a->timer) & 1) { if (moveX(a, a->vx << 1)) a->vx = -a->vx; }   /* half of them per frame */
            if (a->vy < 0) a->y += a->vy;
            else if (moveY(a, a->vy)) a->vy = -(a->vy - (a->vy >> 2));
            if (a->brain == 2) { if (a->timer > 0) a->timer--; if (abs(a->vy) < 200 && a->vy < 0) a->vy = 0; }
            else if (--a->timer <= 0) { remove_actor(a); continue; }
        } else if (a->kind >= K_CARRY && a->kind <= K_SWAP) {
            trickStep(a, d);
            if (!a->on || a->hidden) continue;
        } else if (a->kind >= K_FAN && a->kind < K_SHOT) { gadgetStep(a, d);
        } else if (a->kind == K_SPOT) {
            setAnim(a, a->act && SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
        } else if (a->kind == K_SPRING || a->kind == K_BUMPER || a->kind == K_CHECK) {
            if (a->kind == K_SPRING && air.held == idx(a) && SPR(a)->len[AN_CHARGE]) {
                a->anim = AN_CHARGE; a->frame = (air.heldT * SPR(a)->len[AN_CHARGE]) >> 8; a->tick = 0;
            } else setAnim(a, a->act && SPR(a)->len[AN_ATTACK] ? AN_ATTACK : AN_STAND);
            if (a->kind != K_CHECK && a->act) a->act--;
        }
        animate(a);
        if ((STILL(a->kind) || a->kind == K_ITEM || a->kind == K_POWER || a->kind == K_SPRING || a->kind == K_BUMPER || a->kind == K_SPIKES)
            && ((u16)(PX(a->x) - PX(player.x) + 160) > 320 || (u16)(PX(a->y) - PX(player.y) + 160) > 320)) continue;     /* still things far away */
        if (a->kind == K_COLLECT && (d->damage || OWNHAS(OP_MAGNET)) && !a->brain && !a->dying) roam(a, d);
        meet(a, d);
        if (nextState != ST_PLAY) return;
    }
}

/* ------------------------------------------------------------ camera and drawing */
static s16 approach(s16 from, s16 to)
{
    s16 d = to - from;
    if (!g_cfg.smooth) return to;
    if (d > 64 || d < -64) return from + (d >> 2);
    if (d >= 4) return from + (d >> 2 > 7 ? 7 : d >> 2);
    if (d <= -4) return from + (d >> 2 < -7 ? -7 : d >> 2);
    return from;
}

static void moveCamera(u8 jumpTo)
{
    const SpriteDef *s = SPR(&player);
    s16 cx = PX(player.x) + (s->w >> 1), cy = PX(player.y) + (s->h >> 1), tx, ty;
    if (air.arm.st == ARM_SPIN) { cx = air.arm.x; cy = air.arm.y; }     /* a calm picture while the hero spins */
    if (lv->mode == MODE_SHOOTER) {
        if (jumpTo) { camFx = 0; camY = 0; }
        else camFx += lv->scroll;
        camX = clamp(PX(camFx), 0, maxCamX);
        if (camX == maxCamX) camFx = FX(maxCamX);
        camY = clamp(jumpTo ? cy - VIEW_H / 2 : approach(camY, clamp(cy - VIEW_H / 2, 0, maxCamY)), 0, maxCamY);
        return;
    }
    if (lv->mode == MODE_SHOOTUP) {
        if (jumpTo) camFx = FX(maxCamY);
        else camFx = max(camFx - lv->scroll, 0);
        camY = PX(camFx);
        camX = clamp(jumpTo ? cx - VIEW_W / 2 : approach(camX, clamp(cx - VIEW_W / 2, 0, maxCamX)), 0, maxCamX);
        return;
    }
    if (lv->mode == MODE_RACE) {
        tx = clamp(cx - VIEW_W / 2, 0, maxCamX);
        camY = clamp(cy - 150, 0, maxCamY);
        camX = jumpTo ? tx : approach(camX, tx);
        return;
    }
    if (lv->mode == MODE_SPORT && ball) { cx = midX(&actors[ball]); cy = footY(&actors[ball]); }
    if (lv->camera == 1) {
        tx = divu(max(cx, 0), VIEW_W) * VIEW_W;
        ty = divu(max(cy, 0), VIEW_H) * VIEW_H;
    } else {
        tx = cx - VIEW_W / 2 + (lv->mode == MODE_PLATFORM ? (player.left ? -24 : 24) : 0);
        ty = cy - VIEW_H / 2 - (lv->mode == MODE_PLATFORM ? 8 : 0);
    }
    if (!jumpTo) {
        shakeY = 0;
        if (air.shake) { air.shake--; shakeY = air.shake & 2 ? 2 : -2; }
        if (lv->mode == MODE_PLATFORM) {        /* standing still with up or down held: a look around */
            u16 k = joy & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT);
            if (player.ground && !player.vx && !spin && (k == BUTTON_UP || k == BUTTON_DOWN)) {
                if (air.lookT < 120) air.lookT++;
                else ty += k == BUTTON_UP ? -56 : 80;
            } else air.lookT = 0;
        }
    } else shakeY = 0;
    tx = clamp(tx, 0, maxCamX);
    ty = clamp(ty, 0, maxCamY);
    if (jumpTo) { camX = tx; camY = ty; return; }
    if (lv->mode == MODE_BRAWL) {               /* stays while there are enemies to beat */
        if (!foesSeen || tx < camX) camX = approach(camX, tx);
        camY = approach(camY, ty);
        return;
    }
    if (lv->camera == 1) {
        camX += clamp(tx - camX, -8, 8);
        camY += clamp(ty - camY, -8, 8);
        return;
    }
    if (air.lag) air.lag--;                     /* a spin dash gets a head start on the camera */
    if (air.lag < 9) camX = approach(camX, tx);
    camY = approach(camY, ty);
    /* never lose the player */
    if (cy - camY > VIEW_H - 40) camY = min(cy - VIEW_H + 40, maxCamY);
    if (cy - camY < 32) camY = max(cy - 32, 0);
    if (cx - camX > VIEW_W - 64) camX = min(cx - VIEW_W + 64, maxCamX);
    if (cx - camX < 64) camX = max(cx - 64, 0);
}

#include "story.h"

/* Sprites wider or higher than 32 pixels are made of up to four parts. */

/* Where in video memory picture fr is, counted from the shared part. If it is not there, it takes the place of
   pictures that have not been on the screen for a while. -1: no room, or enough has been moved in this frame. */
static s16 poolPlace(u8 sprite, const SpriteDef *s, u16 fr)
{
    static const u8 rests[3] = { 24, 1, 0 };
    u16 e = poolFirst[sprite] + (s->stream ? 0 : fr), i, at = 0;
    u8 len = (s->ftiles + 3) >> 2, run, pass;
    if (poolSeen != slotNow) { poolSeen = slotNow; poolWork = 0; }
    if (poolAt[e]) {
        at = poolAt[e] - 1; poolTime[e] = slotNow;
        if (!s->stream || spriteShown[sprite] == fr + 1) return at << 2;
    } else {
        if (poolWork && poolWork + s->ftiles > 160) return -1;
        for (pass = 0; pass < 3; pass++) {
            u8 rest = rests[pass];
            at = poolHand; run = 0;
            for (i = poolBlocks + len; i; i--) {
                u16 o;
                if (at >= poolBlocks) { at = 0; run = 0; }
                o = poolOwner[at++];
                if (o != NOBODY && (u8)(slotNow - poolTime[o]) <= rest) run = 0;
                else if (++run == len) break;
            }
            if (i) break;
        }
        if (pass == 3) return -1;
        poolHand = at; at -= len;
        for (i = at; i < at + len; i++) {
            u16 o = poolOwner[i];
            if (o != NOBODY) {                  /* the old picture loses all its places */
                u16 k = poolAt[o] - 1;
                while (k < poolBlocks && poolOwner[k] == o) poolOwner[k++] = NOBODY;
                poolAt[o] = 0;
            }
            poolOwner[i] = e;
        }
        poolAt[e] = at + 1; poolTime[e] = slotNow;
    }
    if (s->stream) spriteShown[sprite] = fr + 1;
    poolWork += s->ftiles;
    DMA_queueDma(DMA_VRAM, (void *)(g_spriteTiles + ((u32)(spriteRom[sprite] + mulw(fr, s->ftiles)) << 3)),
                 (poolTile + (at << 2)) << 5, s->ftiles << 4, 2);
    return at << 2;
}

static u16 putSprite(u16 n, const Actor *a, const SpriteDef *s, s16 x, s16 y, u16 fr, u8 flipH, u8 flipV)
{
    u8 sprite = a->sprite, w = s->w, h = s->h, px, py;
    u16 attr = spriteAttr[sprite];
    if (!attr) return n;
    if (pooled[sprite]) {
        s16 at = poolPlace(sprite, s, fr);
        if (at < 0) return n;
        attr += at;
    } else if (s->stream) {
        if (spriteShown[sprite] != fr + 1) {
            spriteShown[sprite] = fr + 1;
            DMA_queueDma(DMA_VRAM, (void *)(g_spriteTiles + ((u32)(spriteRom[sprite] + mulw(fr, s->ftiles)) << 3)),
                         (attr & 0x7FF) << 5, s->ftiles << 4, 2);
        }
    } else attr += mulw(fr, s->ftiles);
    if (flipH) attr |= TILE_ATTR_HFLIP_MASK;
    if (flipV) attr |= TILE_ATTR_VFLIP_MASK;
    x += 128; y += 128;
    if (w <= 32 && h <= 32) {
        VDPSprite *p = sat++;
        p->y = y; p->size_link = SPRITE_SIZE(w >> 3, h >> 3) << 8 | (n + 1);
        p->attribut = attr; p->x = x;
        return n + 1;
    }
    {
        VDPSprite *p = sat;
        for (px = 0; px < w; px += 32) {
            u8 pw = min(32, w - px), wide = pw >> 3;
            s16 sx = x + (flipH ? w - px - pw : px);
            u8 seen = sx > 128 - pw && sx < VIEW_W + 128;
            if (!seen) { attr += mulw(wide, h >> 3); continue; }
            for (py = 0; py < h; py += 32) {
                u8 ph = min(32, h - py), high = ph >> 3;
                if (n < 80) {
                    p->y = y + (flipV ? h - py - ph : py); p->size_link = ((wide - 1) << 2 | (high - 1)) << 8 | (n + 1);
                    p->attribut = attr; p->x = sx;
                    p++; n++;
                }
                attr += high == 4 ? wide << 2 : (u16)mulw(wide, high);
            }
        }
        sat = p;
    }
    return n;
}

#include "deep.h"
#include "puzzle.h"

/* The lowest on the screen first, those on the same line as they came. They hardly change places from one frame to the next,
   so the order of the last frame is where the sorting starts. */
static u16 sortByFoot(Actor **order, u16 total)
{
    static u8 last[MAX_ACTORS], lastN;          /* who stood where */
    static u32 key[MAX_ACTORS];                 /* by actor: how high up, and the place it came in. 0 = not here */
    static u32 sorted[MAX_ACTORS];
    static Actor *who[MAX_ACTORS];
    u16 i, k, n = 0;
    for (i = 0; i < total; i++) {
        Actor *a = order[i];
        s16 y = a->kind == K_ENTER && DEF(a)->trick == 2 ? -32000 : footY(a);
        key[idx(a)] = (u32)(u16)(32767 - y) << 16 | (i + 1);
    }
    #define SORTIN(a, at) { u32 v = key[at]; key[at] = 0; for (k = n; k && sorted[k - 1] > v; k--) { sorted[k] = sorted[k - 1]; who[k] = who[k - 1]; } sorted[k] = v; who[k] = a; n++; }
    for (i = 0; i < lastN; i++) if (key[last[i]]) SORTIN(&actors[last[i]], last[i])
    if (n < total) for (i = 0; i < total; i++) { u8 at = idx(order[i]); if (key[at]) SORTIN(order[i], at) }
    for (i = 0; i < n; i++) { order[i] = who[i]; last[i] = idx(who[i]); }
    lastN = n;
    return n;
}

static void drawSprites(void)
{
    static Actor *order[MAX_ACTORS];            /* who is in front */
    u16 i, k, n = 0, total = 0, back = 0, backEnd = 0, top = 0;
    s32 fromX, fromY;
    u8 cull, plat = lv->mode == MODE_PLATFORM;
    camY += shakeY;
    deepT++;
    if (CLEAR) n = ownHudSprites();
    if (deep) { deepMask = n; n += MASKS * 2; deepMasks(winRows); top = n; }
    if (lv->mode == MODE_SPORT && player.on) {
        VDP_setSpriteFull(n, midX(&player) - 4 - camX, PX(player.y) - camY + HUD_H - 9, SPRITE_SIZE(1, 1),
                          TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_USER_INDEX + 5), n + 1);
        n++;
    }
    if (lv->mode == MODE_PLATFORM) {
        n = drawRope(n, &player, &air);
        if (partner) { n = drawRope(n, &actors[partner], &other.air); n = drawPowers(n, &actors[partner], &other.air); }
        n = drawPowers(n, &player, &air);
        n = drawChains(n);
    }
    if (ices[0]) n = drawIce(n);
    if (pz) n = puzzleSprites(n);
    cull = plat || lv->mode == MODE_TOPDOWN;
    fromX = FX(camX - 95); fromY = FX(camY - 95);
    for (i = 0; i < listN; i++) {
        Actor *a = &actors[list[i]];
        if (cull && (OUTSIDE(a->x, fromX, FX(VIEW_W + 95)) || (!a->z && OUTSIDE(a->y, fromY, FX(VIEW_H + 95 + 32))))) continue;    /* fewer to sort and to draw */
        if (road && a != &player) {
            s16 y = (player.y - a->y) >> 8;
            if (y < -20 || y > 1230) continue;
        }
        if (a->on && !a->hidden && a->kind != K_SPOT && !(a->kind == K_DECOR && a->wave) && !(a->kind == K_SWAP && !a->act && !SPR(a)->len[AN_DOWN])) order[total++] = a;
    }
    for (i = shotCount ? FIRST_SHOT : MAX_ACTORS; i < MAX_ACTORS; i++) if (actors[i].on) order[total++] = &actors[i];
    if (lv->mode == MODE_BRAWL || lv->mode == MODE_SPORT || lv->mode == MODE_TOPDOWN || road) {
        total = sortByFoot(order, total);
    }
    if (hasBlocks) for (i = 0; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_SPOT) order[total++] = &actors[i];
    slotNow++;
    sat = &vdpSpriteCache[n];
    if (pocket && lv->mode == MODE_PLATFORM) n = drawPocket(n);
    if (plat) { if (air.arm.st) n = drawArms(n, &player, &air, 0); if (partner && other.air.arm.st) n = drawArms(n, &actors[partner], &other.air, 0); }
    if (air.carry) for (k = 1; k < total; k++) if (order[k] == &actors[air.carry]) {      /* in front of the one who carries it */
        for (; k; k--) order[k] = order[k - 1];
        order[0] = &actors[air.carry];
        break;
    }
    if (deepN) n = deepDraw(n, 1);
    for (k = 0; k < total && n < 80; k++) {
        Actor *a = order[k];
        const SpriteDef *s;
        s16 x = PX(a->x) - camX, y;
        u8 flipH, flipV;
        u16 fr;
        if (road && a != &player) { n = drawFar(n, a); continue; }
        if (x <= -96 || x >= VIEW_W) continue;
        y = PX(a->y) - camY;
        if (a->z) y = PX(a->y - a->z) - camY;
        if (road) { x = (VIEW_W - SPR(a)->w) >> 1; y = HORIZON + CAR_LINE - HUD_H - SPR(a)->h; }
        if (y <= -96 || y >= VIEW_H) continue;
        if (a->dying && a->dying < 24 && lv->mode == MODE_BRAWL && (a->dying & 4)) continue;
        if (a->inv && !a->dying && (a->inv & 4)) continue;
        s = SPR(a);
        flipV = a->dying && plat && a->sprite != g_cfg.boom && !s->len[AN_HURT]; flipH = a->left;
        fr = a->kind == K_DECOR && s->stream ? decorFrame(a, s) : s->start[a->anim] + a->frame;
        if (cull && a != &player && !FOE(a) && !(partner && a == &actors[partner])) { n = putSprite(n, a, s, x, y + HUD_H, fr, flipH, flipV); continue; }      /* nothing more to it */
        if (a == &player && s->rot && (a->anim == AN_WALK || a->anim == AN_RUN) && ang) {      /* tilted on hills and in loops */
            u8 o = ((u8)(ang + 16) >> 5) & 7;
            if (flipH) o = (8 - o) & 7;
            if (o & 4) { flipH ^= 1; flipV ^= 1; o &= 3; }
            if (o) fr = s->rot + (a->anim == AN_RUN ? 3 * s->len[AN_WALK] : 0) + (o - 1) * s->len[a->anim] + a->frame;
        }
        if (a == &player && air.spinJ && game.frames & 4) flipH ^= 1;
        if (a == &player && air.arm.st) fr = armFrame(s, &air, fr, &flipH, &flipV);
        else if (partner && a == &actors[partner] && other.air.arm.st) fr = armFrame(s, &other.air, fr, &flipH, &flipV);
        n = putSprite(n, a, s, x, y + HUD_H, fr, flipH, flipV);
        if (plat && a == &player) { if (air.arm.st) n = drawArms(n, a, &air, 1); }
        else if (plat && partner && other.air.arm.st && a == &actors[partner]) n = drawArms(n, a, &other.air, 1);
        if (a == &player && air.mount) n = drawRider(n, a, &air, x, y);
        if (a == &player && gear >> X_RAFT & 1) n = drawRaft(n, x, y);
        else if (partner && a == &actors[partner] && other.air.mount) n = drawRider(n, a, &other.air, x, y);
        if (FOE(a) && !a->dying && DEF(a)->shot != NONE8 && ORBITING(a)) {
            static Actor orb;
            const SpriteDef *o = &g_sprites[DEF(a)->shot];
            u8 q;
            orb.sprite = DEF(a)->shot;
            for (q = 0; q < ORBS && n < 78; q++) {
                orbAt(a, q, &x, &y);
                x -= camX + (o->w >> 1); y -= camY + (o->h >> 1);
                if (x > -32 && x < VIEW_W && y > -32 && y < VIEW_H) n = putSprite(n, &orb, o, x, y + HUD_H, o->start[AN_STAND] + (o->len[AN_STAND] > 1 && (game.frames & 8)), 0, 0);
            }
        }
    }
    if (deep) { back = n; n = backEnd = deepDraw(n, 0); }
    if (lv->mode == MODE_BRAWL)
        for (k = 0; k < total && n < 80; k++) {     /* shadows, behind everything */
            Actor *a = order[k];
            s16 x, y;
            if (a->hidden || a->kind == K_DECOR || a->kind == K_DOOR) continue;
            x = midX(a) - 12 - camX; y = (a->kind >= K_SHOT ? a->homeY : footY(a)) - 5 - camY;
            if (x <= -24 || x >= VIEW_W || y < 0 || y >= VIEW_H) continue;
            VDP_setSpriteFull(n, x, y + HUD_H, SPRITE_SIZE(3, 1), TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_USER_INDEX + 2), n + 1);
            n++;
        }
    n = drawWeather(n);
    if (deep) for (i = 0; i < n; i++) if ((i < back || i >= backEnd) && (i < deepMask || i >= top)) vdpSpriteCache[i].attribut |= TILE_ATTR_PRIORITY_MASK;
    if (n) VDP_setSpriteLink(n - 1, 0);
    else VDP_setSpriteFull(0, 0, -64, 0, 0, 0);
    lastSpriteCount = max(n, 1);
    camY -= shakeY;
    VDP_updateSprites(lastSpriteCount, DMA_QUEUE);
}

/* ------------------------------------------------------------ screens */
static void blackScreen(void)
{
    hideSprites();
    windowRows(28);
    clearWindow();
    frame();
    PAL_setColors(0, palette_black, 64, CPU);
    memcpy(palBuf, lv ? lv->pal : g_levels[0].pal, sizeof(palBuf));
    palBuf[0] = 0;
}

static void center(const char *s, u16 y)
{
    u16 n = textLen(s);
    if (n > 40) n = 40;
    text(s, (40 - n) >> 1, y);
}

static void lines(const char *s, u16 y)     /* centred text with line breaks */
{
    char b[41];
    while (*s) {
        u16 n = 0;
        while (*s && *s != '\n' && *s != '\f') { if (n < 40) b[n++] = *s; s++; }
        b[n] = 0;
        center(b, y++);
        if (*s) s++;
    }
}

/* Puts a sprite in video memory, or gives it a share of the part that is left. The fixed ones come first in the list. */
static void loadSprite(u8 n, u8 pal, u16 rom, u8 share)
{
    const SpriteDef *s = &g_sprites[n];
    u16 size = s->stream ? s->ftiles : s->frames * s->ftiles;
    pooled[n] = 0;
    spriteRom[n] = rom;
    spriteShown[n] = 0;
    if (share) {
        u16 pictures = s->stream ? 1 : s->frames;
        if (!poolBlocks) {
            poolTile = freeTile;
            poolBlocks = min((TILE_FONT_INDEX - freeTile) >> 2, BLOCKS);
        }
        if (poolCount + pictures > PICTURES) return;
        pooled[n] = 1;
        poolFirst[n] = poolCount; poolCount += pictures;
        spriteAttr[n] = TILE_ATTR_FULL(pal, 0, 0, 0, poolTile);
        return;
    }
    if (road && !s->stream && g_objs[player.obj].sprite != n) {     /* the smaller versions follow after it */
        const Mip *m = &road->mips[mipOf[n]][6];
        size = m->at + ((u16)(m->w * m->h) >> 6);
    }
    if (freeTile + size > TILE_FONT_INDEX) return;
    spriteAttr[n] = TILE_ATTR_FULL(pal, 0, 0, 0, freeTile);
    if (!s->stream) VDP_loadTileData(g_spriteTiles + ((u32)rom << 3), freeTile, size, DMA);
    freeTile += size;
}

static void loadTiles(void)
{
    const u16 *r = lv->runs;
    u16 at = mapTile;
    VDP_loadTileData(lv->hud, TILE_USER_INDEX, 18, DMA);
    if (OWN_SHOWN) VDP_loadTileData(lv->hud + 18 * 8, ICON + I_BIG, 2, DMA);
    for (; r[1]; r += 2) { VDP_loadTileData(g_tiles + ((u32)r[0] << 3), at, r[1], DMA); at += r[1]; }
    freeTile = at;
    if (CLEAR) { hudTile = at; freeTile += 72; }
}

static void loadGraphics(void)
{
    u16 i;
    loadTiles();
    memset(spriteAttr, 0, sizeof(spriteAttr));
    memset(poolAt, 0, sizeof(poolAt));
    memset(poolOwner, 0xFF, sizeof(poolOwner));
    poolBlocks = poolHand = 0; poolCount = 0;
    for (i = 0; i < lv->spriteCount; i++) loadSprite(lv->sprites[i].sprite, lv->sprites[i].pal, lv->sprites[i].rom, lv->sprites[i].share);
}

static u8 isHero(u8 obj)
{
    u8 i;
    for (i = 0; i < g_heroCount; i++) if (g_heroes[i] == obj) return 1;
    return 0;
}

#include "rooms.h"
#include "party.h"
#include "battle.h"
#include "together.h"
#include "scenes.h"

#include "minigame.h"
#include "puzzles.h"
#include "pace.h"

static void loadLevel(u8 n)
{
    u16 i;
    lv = &g_levels[n];
    road = lv->road;
    game.level = n;
    game.mode = lv->mode;
    game.seconds = 0; pushes = 0;
    memset(actors, 0, sizeof(actors));
    memset(count, 0, sizeof(count));
    memset(listed, 0, sizeof(listed)); listN = 0;
    memset(ruleDone, 0, sizeof(ruleDone)); memset(called, 0, sizeof(called));
    memset(ruleGoneSeen, 0, sizeof(ruleGoneSeen));
    doorCount = platCount = nearCount = flipped = 0;
    doorL = doorT = doorR = doorB = 0;
    numbersLevel(byDoor || (INROOM(n) && (inRooms || byRoom)));
    if (!byDoor && !(INROOM(n) && (inRooms || byRoom))) game.keys = 0;
    if (!byDoor && !INROOM(n) && n < 64) memset(taken[n], 0, 13);
    partner = partnerWait = bossNo = pushed = entryT = 0; entryName = NONE8; enterWait = 3;
    for (i = 0; i < lv->placeCount; i++) {
        const Place *p = &lv->places[i];
        u8 shown = 0;
        if (n < 64 && taken[n][i >> 3] >> (i & 7) & 1) continue;
        if (backHere && spotSaved(i, &shown)) continue;
        if (g_objs[p->obj].kind == K_ITEM && has_item(p->obj)) continue;
        if (g_objs[p->obj].kind == K_PLAYER) {
            if (!player.on) {
                const SpriteDef *s = &g_sprites[g_objs[p->obj].sprite], *t = s;
                u8 obj = p->obj;
                if (hero != NONE8 && isHero(obj)) { obj = g_heroes[hero]; t = &g_sprites[g_objs[obj].sprite]; }
                initActor(&player, obj, max(p->x + ((s->w - t->w) >> 1), 0), max(p->y + s->h - t->h, 0));
            }
        } else {
            u8 a = place(p->obj, p->x, p->y);
            if (a != NONE8) { if (shown) called[i >> 3] |= 1 << (i & 7); actors[a].hidden = ((p->hidden & 1) && !shown) || wrongTime(p->hidden); actors[a].text = p->text; actors[a].spot = i; }
        }
    }
    lookAt = NONE8; faded = hurry = 0;
    bagChanged();
    game.maxHp = max(DEF(&player)->hp, 1) + more.tanks;
    if (!game.hp || game.hp > game.maxHp) game.hp = game.maxHp;
    if (byDoor) {                               /* arrive at the door that leads back */
        u8 from = lv->mode == MODE_MAP ? mapEntry : fromLevel;
        for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_ENTER && actors[i].text == from) {
            player.x = FX(midX(&actors[i]) - (SPR(&player)->w >> 1)); player.y = FX(footY(&actors[i]) - SPR(&player)->h);
            break;
        }
    }
    byDoor = 0;
    twistStart();
    puzzleStart();
    memset(ices, 0, sizeof(ices));
    if (byRoom) ballAgain();
    keepBall = 0;
    roomArrive(n);
    if (backHere) arriveSaved();
    if (gear) squeezed();
    checkX = PX(player.x); checkY = PX(player.y);
    maxCamX = max((s16)(lv->w << 4) - VIEW_W, 0);
    maxCamY = max((s16)(lv->h << 4) - VIEW_H, 0);
    nextState = ST_PLAY;
    coyote = jumpBuf = climbing = shootWait = touchSign = dropping = 0;
    bladeReset(); memset(&air.arm, 0, sizeof(air.arm));
    airJumps = 1;
    if (byRoom) { climbing = keepClimb; byRoom = 0; }
    goalWas = goalWaits(); goalSaid = 0;
    combo = comboT = foe = foesSeen = held = holdT = move = dash = tapT = goT = foesWere = 0;
    clearAll = 0;
    if (lv->mode == MODE_BRAWL || lv->mode == MODE_SHOOTUP || lv->mode == MODE_SHOOTER) {
        /* beat everybody (or fly to the end) to finish, unless there is a goal */
        clearAll = lv->mode != MODE_BRAWL;
        for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && FOE(&actors[i])) clearAll = 1;
        for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_GOAL) clearAll = 0;
    }
    boost = place_ = carsHome = 0;
    countdown = lv->mode == MODE_RACE ? 180 : 0;
    pushT = pushHeld = solveCheck = hasBlocks = 0;
    ang = side = rolling = locked = spin = 0; gsp = seenVx = seenVy = 0;
    memset(&air, 0, sizeof(air));
    timedT = 0; secretTo = NONE8;
    coinLives = divu(game.coins, g_cfg.lifeCoins);
    bonusFrom = game.coins;
    hasSlopes = 0;
    for (i = 0; i < lv->w && !hasSlopes; i++) {
        u16 k;
        for (k = 0; k < lv->h; k++) if ((u8)(lv->metaType[lv->map[mulw(k, lv->w) + i]] - TT_SLOPE) <= TT_LOOPR - TT_SLOPE) { hasSlopes = 1; break; }
    }
    for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].kind == K_BLOCK) hasBlocks = 1;
    ball = 0;
    if (lv->mode == MODE_SPORT) sportInit();
    duelInit();
    deepInit();
    moveCamera(1);
    weatherInit();
    wake(1);
}

/* Big letters, 16 x 16. They are loaded one by one from pattern at on; long lines are split at a space. */
static u8 bigPal = PAL1;

static u16 bigText(VDPPlane plane, const char *s, u16 y, u16 at)
{
    while (*s) {
        u16 n = 0, i, cut = 0, x;
        for (; s[n] && n < 20; n++) if (s[n] == ' ') cut = n;
        if (s[n] && s[n] != ' ' && cut) n = cut;
        x = 20 - n;
        for (i = 0; i < n; i++, x += 2, at += 4) {
            u8 c = s[i] - 32;
            if (c >= 64) c -= 32;
            if (!c || c >= 64) continue;
            HOLD
            VDP_loadTileData(g_big + ((u16)c << 5), at, 4, CPU);
            VDP_fillTileMapRectInc(plane, TILE_ATTR_FULL(bigPal, 1, 0, 0, at), x, y, 2, 1);
            VDP_fillTileMapRectInc(plane, TILE_ATTR_FULL(bigPal, 1, 0, 0, at + 2), x, y + 1, 2, 1);
            FREE
        }
        s += n; y += 2;
        while (*s == ' ') s++;
    }
    return at;
}

static void cardScroll(s16 a, s16 b)
{
    HOLD VDP_setHorizontalScroll(BG_A, a); VDP_setHorizontalScroll(BG_B, b); FREE
}

static void cardPlanes(void)
{
    HOLD
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_clearPlane(BG_A, TRUE); VDP_clearPlane(BG_B, TRUE);
    VDP_setVerticalScroll(BG_A, 0); VDP_setVerticalScroll(BG_B, 0);
    FREE
    memcpy(palBuf + 16, g_titlePal, 32);
}

/* The name of the level runs in from the right over a band of speed stripes, and out to the left. */
static void levelCard(u8 n)
{
    char b[12] = "LEVEL 00";
    const char *name = g_levels[n].name;
    u16 band = TILE_USER_INDEX + HUD_TILES, x, len = textLen(name);
    s16 a = 320, k = 0;
    u8 wait_ = 0;
    b[6] = '0' + (n + 1) / 10; b[7] = '0' + (n + 1) % 10;
    cardPlanes();
    HOLD
    VDP_loadTileData(g_big + (64 << 5), band, 2, CPU);
    VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL1, 0, 0, 0, band), 0, 11, 64, 6);
    for (x = 0; x < 64; x++) if (x & 7) {
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL1, 0, 0, 0, band + 1), x, 17);
        if ((x + 3) & 7) VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL1, 0, 1, 0, band + 1), x, 10);
    }
    VDP_setTextPlane(BG_A);
    VDP_drawText(b, 16, 8);
    FREE
    bigText(BG_A, name, len > 20 ? 12 : 13, band + 2);
    cardScroll(a, 0);
    windowRows(0);
    memcpy(&palBuf[0], g_levels[n].pal, 32); palBuf[0] = 0;
    PAL_setColors(0, palBuf, 64, DMA_QUEUE);
    while (a > -320) {
        if (a > 0) { a -= (a >> 2) + 1; if (a < 0) a = 0; }
        else if (wait_ < 50) wait_++;
        else a -= 8 + ((-a) >> 2);
        cardScroll(max(a, -320), k -= 6);
        frame();
    }
    PAL_setColors(0, palette_black, 64, CPU);
    cardPlanes();
    cardScroll(0, 0);
}

/* the level is done: the hero shows how that feels */
static void cheer(void)
{
    u16 n;
    u8 on = lv->mode == MODE_PLATFORM && player.on && SPR(&player)->len[AN_CHEER];
    for (n = on ? 64 : 40; n; n--) {
        if (on) {
            player.inv = 0;
            setAnim(&player, AN_CHEER);
            if (player.frame < SPR(&player)->len[AN_CHEER] - 1 || (n & 15) > 7) animate(&player);
            drawSprites();
        }
        frame();
    }
}

static u8 playLevel(u8 n)
{
    u8 tick = 0, i;
    blackScreen();
    if (!resume) {
        if (!g_cfg.skipTitle && !byRoom && !(inRooms && INROOM(n))) levelCard(n);
        loadLevel(n);
    }
    blackScreen();
    palBuf[0] = lv->sky;
    lightPal(); wasNight = nightNow();
    roadTables();
    loadGraphics();
    memset(stripAt, 0, sizeof(stripAt));
    scrollMode();
    drawBack();
    drawAll();
    puzzleDraw();
    setScroll();
    clearWindow();
    drawHud();
    windowRows(2);
    drawSprites();
    roadOn();
    play_music(lv->music);
    fadeIn();
    if (resume) {                               /* back from a minigame */
        u8 how = resume;
        resume = 0;
        if (how < 3) { fire(how == 2 ? T_WON : T_LOST, miniTo); if (nextState == ST_PLAY) fire(how == 2 ? T_WON : T_LOST, NONE8); }
    } else {
    if (tw && tw->text != NONE16) banner(g_texts[tw->text], 100);
    for (i = 0; i < g_ruleCount; i++)
        if (g_rules[i].trig == T_START && (g_rules[i].level == NONE8 || g_rules[i].level == n) && allowed(&g_rules[i]) &&
            !(n < 64 && been[n >> 3] >> (n & 7) & 1 && (g_rules[i].repeat == 2 || (lv->roomX != NONE8 && g_rules[i].has == NONE8 && g_rules[i].lacks == NONE8)))) runRule(i);
    if (n < 64) been[n >> 3] |= 1 << (n & 7);
    on_level_start(n);
    }
    paired = 0; paceVb = mulw(vtimer, LINES);
    while (nextState == ST_PLAY) {
        paceStart();
        if (road) {
            static u32 shown;
            if (hudDirty) drawHud();            /* while the sky is drawn */
            if (vtimer - shown < 2) SYS_doVBlankProcess();
            shown = vtimer;
            game.frames++;
            if (countdown % 60 > 1) countdown--;
            tick++;
        }
        if (joyNew & BUTTON_START && lv->roomX != NONE8) mapScreen();
        if ((joyNew & BUTTON_START) && g_cfg.pauseMenu != NONE8 && !miniOn) pauseMenu();
        else if (joyNew & BUTTON_START) {
            windowRows(5);
            fillRows(2, 3);
            center(miniOn ? "PAUSE - PRESS B TO GIVE UP" : hasBlocks ? "PAUSE - PRESS A TO TRY AGAIN" : teamN ? "PAUSE - PRESS C FOR YOUR TEAM" : "PAUSE", 3);
            showBag(5);
            do frame(); while (!(joyNew & (BUTTON_START | (miniOn ? BUTTON_B : 0) | (hasBlocks ? BUTTON_A : 0) | (teamN ? BUTTON_C : 0))));
            if ((joyNew & BUTTON_C) && teamN) teamScreen();
            if (joyNew & BUTTON_A) go_to_level(n);
            if ((joyNew & BUTTON_B) && miniOn) { miniLost = 1; nextState = ST_OVER; }
            joyNew = 0;
            windowRows(2);
            clearRows(2, 14);
            hudDirty = 1;
        }
        if (countdown) {
            if (countdown % 60 == 0) {
                char c[2] = { '0' + countdown / 60, 0 };
                windowRows(5);
                fillRows(2, 3);
                center(c, 3);
                play_sound(g_cfg.sndSelect);
            }
            if (!--countdown) { windowRows(2); play_sound(g_cfg.sndGoal); }
        } else if (++tick >= 60) {
            tick = 0; game.seconds++;
            hudDirty = 1;
            if (lv->time && game.seconds >= lv->time && !player.dying) {
                if (duel) { if (!roundWait) roundOver(game.hp * DEF(&actors[duel])->hp < actors[duel].hp * game.maxHp); }
                else if (tw && tw->aim == AIM_SURVIVE) wonLevel("YOU MADE IT!");
                else if (lv->mode != MODE_SPORT) lostTry("TIME IS UP");
                else if (goals[0] != goals[1]) matchOver();
                else if (game.seconds == lv->time) banner("A DRAW - THE NEXT GOAL WINS", 90);
                if (nextState != ST_PLAY) break;
            }
        }
        if (pushHeld) pushHeld--; else pushT = 0;
        if (player.dying) {
            animate(&player);
            if (lv->mode == MODE_PLATFORM) { player.vy = min(player.vy + grav, g_cfg.maxFall); player.y += player.vy; }
            else player.inv = 0, player.hidden = (deadTimer >> 2) & 1;
            if (!--deadTimer) {
                player.hidden = 0;
                if (miniOn) { miniLost = 1; nextState = ST_OVER; break; }
                if (LIVES_COUNT) {
                    if (game.lives <= 1) { game.lives = 0; drawHud(); nextState = ST_OVER; break; }
                    game.lives--;
                }
                if (roomBack()) break;
                respawn();
                if (lv->mode != MODE_SHOOTER && lv->mode != MODE_SHOOTUP && lv->mode != MODE_BRAWL) {
                    moveCamera(1); wake(1); drawAll(); setScroll(); drawSprites(); frame(); fadeIn();
                }
            }
        } else {
            if (player.inv) player.inv--;
            s16 vx = player.vx;
            playerStep(DEF(&player));
            if (bossNo && lv->mode == MODE_PLATFORM && PX(player.x) > maxCamX + VIEW_W - SPR(&player)->w) player.x = FX(maxCamX + VIEW_W - SPR(&player)->w);
            if (!player.dying) playerTiles();
            if (!player.dying && nextState == ST_PLAY && lv->arena != NONE8) wildStep();
            if (!player.dying && lv->roomX != NONE8 && nextState == ST_PLAY) roomStep(vx);
        }
        if (!player.dying) partnerFrame();
        updateActors();
        trickFrame();
        if (lv->mode == MODE_SPORT) sportFrame();
        versusFrame();
        if (solveCheck && nextState == ST_PLAY) checkSolved();
        shots();
        clockStep();
        pollRules();
        on_frame();
        if (!player.dying || lv->mode == MODE_SHOOTER || lv->mode == MODE_SHOOTUP) moveCamera(0);
        if (NOPICTURE) continue;
        stream();
        setScroll();
        drawSprites();
        if (hudDirty) drawHud();
    }
    if (hudDirty) drawHud();
    if (nextState != ST_OVER && !miniAsk) beatenLevel = game.level + 1;
    if (nextState == ST_NEXT) { cheer(); if (!miniOn) endBonus(); }
    fadeOut();
    roadOff();
    return nextState;
}

static __attribute__((noinline)) void titleStrips(void) { setStrips(HUD_H, 0); }

static u8 titleScreen(void)              /* 1 = go on with the saved game, 2 = show the title again */
{
    const Screen *pic = g_cfg.titlePic == NONE8 ? NULL : &g_screens[g_cfg.titlePic];
    u16 x, y, n = 0;
    blackScreen();
    play_music(g_cfg.titleSong);
    lv = &g_levels[g_cfg.titleLevel];
    memcpy(palBuf, lv->pal, sizeof(palBuf));
    memcpy(&palBuf[g_cfg.titlePal << 4], g_titlePal, 32);
    palBuf[0] = lv->sky;
    maxCamY = 0; camX = camY = 0;
    if (pic) showScreen(pic);
    else loadTiles();
    VDP_loadTileData(g_titleGfx, freeTile, g_cfg.titleTiles, DMA);
    if (!pic) drawBack();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_clearPlane(BG_A, TRUE);
    if (g_cfg.titleTiles) for (y = 0; y < 4; y++) for (x = 0; x < 40; x++)
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(g_cfg.titlePal, 1, 0, 0, freeTile + g_titleMap[y][x]), x, 7 + y);
    VDP_setTextPlane(BG_A);
    VDP_drawText(g_cfg.author, (40 - min(textLen(g_cfg.author), 40)) >> 1, 13);
    windowRows(0);
    if (!pic && lv->stripCount) { VDP_setVerticalScroll(BG_B, 0); newA = 1; VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE); titleStrips(); }
    fadeIn();
    for (;;) {
        const TitleRow *list[8], *r;
        u8 count_ = 0, k, at = 0, cont = sram.used && (g_cfg.flags & CF_SAVE), left = g_cfg.titleX, top, step;
        for (k = 0; k < g_cfg.titleRows; k++) if (g_titleRows[k].what != R_CONTINUE || cont) list[count_++] = &g_titleRows[k];
        step = count_ > 5 ? 1 : 2; top = count_ > 5 ? 27 - count_ : 18;
        for (;;) {
            if (count_ > 1) for (k = 0; k < count_; k++) {
                VDP_drawText(k == at ? ">" : " ", left - 2, top + k * step);
                VDP_drawText(list[k]->name ? list[k]->name : cont ? "NEW GAME" : "START", left, top + k * step);
            }
            else if (!(n & 63)) VDP_drawText(" PRESS START ", 13, 20);
            else if ((n & 63) == 40) VDP_clearTileMapRect(BG_A, 13, 20, 13, 1);
            n++;
            if (pic) drift(pic, g_cfg.titleMove, n);
            else if (lv->stripCount) { camX = (camX + 2) & 8191; titleStrips(); }      /* 8192 / 16 is the width of the picture */
            else if (lv->parallax != 0) VDP_setHorizontalScroll(BG_B, -(s16)(n >> 1));
            if (!pic && lv->falls) fallWater();
            frame();
            if ((joyNew & BUTTON_DOWN) && at + 1 < count_) { at++; play_sound(g_cfg.sndSelect); }
            if ((joyNew & BUTTON_UP) && at) { at--; play_sound(g_cfg.sndSelect); }
            if (joyNew & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)) break;
        }
        play_sound(g_cfg.sndSelect);
        fadeOut();
        camX = 0;
        VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
        VDP_clearPlane(BG_A, TRUE);
        if (pic) dry();
        r = list[at];
        if (r->what == R_SCORES) { showScores(-1); return 2; }
        if (r->what == R_OPTIONS) { optionScreen(); return 2; }
        if (r->what == R_SCENE) { playScene(r->n); return 2; }
        return r->what == R_CONTINUE;
    }
}

/* The figures stand in a row; the chosen one walks. */
static void band(u8 y) { VDP_drawText("                                        ", 0, y); }

static void chooseHero(u8 n)            /* the whole picture lies in shadow, but for a beam of light on the one to be chosen */
{
    u8 i, k, at = 0, gap;
    hero = NONE8;
    if (g_heroCount < 2) return;
    for (; n < g_levelCount; n++) {
        for (i = 0; i < g_levels[n].placeCount; i++) if (isHero(g_levels[n].places[i].obj)) break;
        if (i < g_levels[n].placeCount) break;
    }
    if (n == g_levelCount) return;
    lv = &g_levels[n];
    blackScreen();
    palBuf[0] = lv->sky;
    loadGraphics();
    camX = camY = maxCamY = 0;
    drawBack();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_B, 0); VDP_setVerticalScroll(BG_B, 0);
    VDP_setHorizontalScroll(BG_A, 0); VDP_setVerticalScroll(BG_A, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_setTextPlane(BG_A);
    for (i = 1; i < 4; i++) band(i);
    for (i = 21; i < 26; i++) band(i);
    VDP_drawText("CHOOSE YOUR HERO", 12, 2);
    memset(actors, 0, sizeof(actors));
    memset(listed, 0, sizeof(listed)); listN = 0;
    for (i = 0; i < g_heroCount; i++) initActor(&actors[i], g_heroes[i], 0, 0);
    gap = 320 / g_heroCount;
    windowRows(0);
    VDP_setHilightShadow(1);
    for (k = 1;;) {
        u16 m = 0;
        slotNow++;
        sat = &vdpSpriteCache[0];
        for (i = 0; i < g_heroCount; i++) {
            Actor *a = &actors[i];
            const SpriteDef *s = SPR(a);
            setAnim(a, i == at ? AN_WALK : AN_STAND);
            if (i == at || a->anim == AN_STAND) animate(a);
            m = putSprite(m, a, s, gap * i + (gap >> 1) - (s->bx + (s->bw >> 1)), 144 - s->by - s->bh, s->start[a->anim] + a->frame, 0, 0);
        }
        if (m) VDP_setSpriteLink(m - 1, 0);
        lastSpriteCount = max(m, 1);
        VDP_updateSprites(lastSpriteCount, DMA_QUEUE);
        if (k) {
            const char *name = DEF(&actors[at])->name;
            u8 len = min(textLen(name), 20), mid = (gap * at + (gap >> 1)) >> 3;
            s16 left = clamp(mid - (len >> 1), 1, 39 - len);
            band(23);
            VDP_drawText(name, left, 23);
            for (i = 0; i < 40; i++)
                VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, i + 4 >= mid && i < mid + 4, 0, 0, 0), i, 4, 1, 17);
        }
        if (k == 1) fadeIn();
        k = 0;
        frame();
        if ((joyNew & BUTTON_RIGHT) && at + 1 < g_heroCount) { at++; k = 2; }
        if ((joyNew & BUTTON_LEFT) && at) { at--; k = 2; }
        if (k) play_sound(g_cfg.sndSelect);
        if (joyNew & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)) break;
    }
    hero = at;
    play_sound(g_cfg.sndDoor);
    fadeOut();
    VDP_setHilightShadow(0);
    hideSprites();
    VDP_clearPlane(BG_A, TRUE);
}

static void endScreen(const char *title, const char *msg, u8 song)
{
    blackScreen();
    cardPlanes();
    play_music(song);
    memcpy(palBuf + 16, g_titlePal, 32);
    bigText(WINDOW, title, 8, TILE_USER_INDEX + HUD_TILES);
    lines(msg, 12);
    text("SCORE", 14, 19);
    number(game.score, 7, 20, 19);
    fadeIn();
    waitFrames(30);
    do frame(); while (!(joyNew & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)));
    fadeOut();
}

/* GAME OVER, but there are tries left: the hero waits while the seconds run out. 1 = go on */
static u8 continueScreen(u8 left)
{
    char b[24] = "TRIES LEFT ";
    u16 k = 10 * 50, m, at;
    s16 x = 160;
    u8 go = 0, i;
    Actor *a = &actors[0];
    const SpriteDef *s;
    lv = &g_levels[game.level];
    blackScreen();
    loadGraphics();
    cardPlanes();
    camX = camY = 0;
    intToStr(left, b + 11, 1);
    VDP_setTextPlane(BG_A);
    VDP_drawText(b, 14, 22);
    VDP_drawText("PRESS START", 14, 24);
    cardScroll(0, 0);
    for (i = 0; i < lv->placeCount && g_objs[lv->places[i].obj].kind != K_PLAYER; i++);
    memset(actors, 0, sizeof(actors));
    if (i < lv->placeCount) initActor(a, hero != NONE8 && g_heroCount ? g_heroes[hero] : lv->places[i].obj, 0, 0);
    if (a->on && ((spriteAttr[a->sprite] >> 13) & 3) == PAL1) {                 /* the hero keeps the colours */
        bigPal = PAL2;
        memcpy(palBuf + 16, lv->pal + 16, 32); memcpy(palBuf + 32, g_titlePal, 32);
    }
    at = bigText(BG_A, "CONTINUE?", 6, mapTile);
    windowRows(0);
    play_music(g_cfg.overSong);
    for (;; ) {
        if (!go && !(k % 50)) {
            b[0] = '0' + min(k / 50, 9); b[1] = 0;
            if (k <= 450) { bigText(BG_A, b, 9, at); play_sound(g_cfg.sndSelect); }
        }
        slotNow++;
        m = 0;
        sat = &vdpSpriteCache[0];
        if (a->on) {
            s = SPR(a);
            setAnim(a, go ? (s->len[AN_RUN] ? AN_RUN : AN_WALK) : AN_SLEEP);
            animate(a);
            m = putSprite(0, a, s, x - (s->bx + (s->bw >> 1)), 168 - s->by - s->bh, s->start[a->anim] + a->frame, 0, 0);
        }
        if (m) VDP_setSpriteLink(m - 1, 0);
        lastSpriteCount = max(m, 1);
        VDP_updateSprites(lastSpriteCount, DMA_QUEUE);
        if (k == 500) fadeIn();
        frame();
        if (go) { x += 5; if (x > 340) break; continue; }
        if (!--k) break;
        if (k < 480 && (joyNew & BUTTON_START)) { go = 1; play_sound(g_cfg.sndDoor); }
    }
    fadeOut();
    bigPal = PAL1;
    hideSprites();
    play_music(NONE8);
    VDP_clearPlane(BG_A, TRUE);
    return go;
}

int main(bool hard)
{
    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    PAL_setColors(0, palette_black, 64, CPU);
    VDP_loadFontData(g_font, FONT_LEN, CPU);
    mapTile = TILE_USER_INDEX + HUD_TILES;
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL0);
    snd_init();
    SYS_setVIntCallback(roadTick);
    sramRead();
    optLives = g_cfg.lives;
    if (!g_cfg.skipTitle && g_cfg.intro != NONE8) playScene(g_cfg.intro);
    for (;;) {
        u8 n = g_cfg.startLevel, go_on = 0, tries;
        if (!g_cfg.skipTitle) while ((go_on = titleScreen()) == 2);
        memset(&game, 0, sizeof(game));
        pocket = 0; memset(found, 0, sizeof(found));
        memset(done, 0, sizeof(done)); memset(items, 0, sizeof(items)); memset(got, 0, sizeof(got)); resetTeam(); memset(taken, 0, sizeof(taken));
        memset(seenCells, 0, sizeof(seenCells)); memset(been, 0, sizeof(been)); saveRoom = NONE8; byRoom = inRooms = 0;
        mapLevel = NONE8; byDoor = 0; joined = versus = 0;
        memset(&more, 0, sizeof(more)); gear = 0; dayT = 0; numbersNew();
        game.lives = optLives;
        tries = g_cfg.continues;
        hero = NONE8;
        if (go_on) { n = loadGame(); loadRooms(n); loadMore(); loadNumbers(); loadParty(); }
        else if (!g_cfg.skipTitle) chooseHero(n);
        for (;;) {
            u8 r = playLevel(n), i;
            if (miniTurn(&n, r)) continue;
            if (r == ST_NEXT) {
                done[n >> 3] |= 1 << (n & 7);
                if (secretTo != NONE8) found[secretTo >> 3] |= 1 << (secretTo & 7);
                if (mapLevel != NONE8 && n != mapLevel) {           /* back to the map, or on when all of it is finished */
                    const LevelDef *m = &g_levels[mapLevel];
                    u8 left = 0;
                    for (i = 0; i < m->placeCount; i++)
                        if (g_objs[m->places[i].obj].kind == K_ENTER && m->places[i].text != NONE16 && !isDone(m->places[i].text)
                            && !((g_objs[m->places[i].obj].trick & 1) && !isFound(m->places[i].text))) left = 1;
                    if (left) { n = mapLevel; mapEntry = game.level; byDoor = 1; r = ST_PLAY; }
                    else {
                        for (i = mapLevel + 1; i < g_levelCount && g_levels[i].mode != MODE_MAP; i++);
                        mapLevel = NONE8;
                        r = i < g_levelCount ? ST_PLAY : ST_WIN;
                        n = i;
                    }
                } else if (secretTo != NONE8 && secretTo < g_levelCount) {
                    n = secretTo; r = ST_PLAY;
                } else {
                    u8 room = INROOM(n);                                /* the goal of a world of rooms leads out of it */
                    do n++; while (n < g_levelCount && ((room && INROOM(n)) || miniLevel(n)));
                    r = n >= g_levelCount ? ST_WIN : ST_PLAY;
                }
                if (r == ST_PLAY) saveGame(n);
            }
            else if (r == ST_GOTO) {
                n = nextLevel; r = n < g_levelCount ? ST_PLAY : ST_WIN;
                if (r == ST_PLAY && mapLevel == NONE8 && !INROOM(n) && !(g_levels[n].mode == MODE_MAP)) saveGame(n);
            }
            if (r == ST_TITLE) break;
            if (r == ST_WIN) { sram.used = 0; sramWrite(); endScreen("THE END", g_cfg.winText, g_cfg.winSong); newScore(); break; }
            if (r == ST_OVER && tries && continueScreen(tries)) { tries--; n = game.level; game.lives = optLives; game.score = 0; r = ST_PLAY; if (roomBack()) n = saveRoom; continue; }
            if (r == ST_OVER) { endScreen("GAME OVER", g_cfg.overText, g_cfg.overSong); newScore(); break; }
        }
        play_music(NONE8);
    }
    return 0;
}
