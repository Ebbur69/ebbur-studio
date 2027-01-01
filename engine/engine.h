/* Ebbur Studio engine - shared definitions.
   The editor turns a project into data.c, which fills in the tables below. */
#ifndef ENGINE_H
#define ENGINE_H
#include <genesis.h>

#define NONE8   255
#define NONE16  0xFFFF
#define HUD_H   16
#define HUD_TILES 26         /* small pictures for the status bar and effects, before the level's own */
#define VIEW_W  320
#define VIEW_H  208
#define MAX_ACTORS  128
#define FIRST_SHOT  100         /* slots 100..127 are for shots */

enum { TT_EMPTY, TT_SOLID, TT_ONEWAY, TT_HAZARD, TT_GOAL, TT_LADDER, TT_ICE, TT_BOOST, TT_SLOW, TT_SLOPE, TT_LOOPL, TT_LOOPR, TT_GRASS, TT_LEDGE, TT_WATER };
enum { MODE_PLATFORM, MODE_TOPDOWN, MODE_SHOOTER, MODE_SHOOTUP, MODE_BRAWL, MODE_RACE, MODE_SPORT, MODE_MAP, MODE_PUZZLE };
enum { K_PLAYER, K_STAND, K_WALK, K_FLY, K_CHASE,           /* player, enemies */
       K_COLLECT, K_KEY, K_DOOR, K_HEART, K_LIFE, K_GOAL, K_SPRING, K_PLATFORM,
       K_SIGN, K_CHECK, K_WEAPON, K_DECOR,
       K_CAR, K_BALL, K_MATE, K_RIVAL, K_BLOCK, K_SPOT,
       K_BOSS, K_ENTER, K_BUMPER, K_BREAK, K_SPIKES, K_ITEM, K_SHOP,
       K_FAN, K_CANNON, K_TUBE, K_BUTTON, K_CRUSHER, K_TRAP, K_SEESAW, K_FLIPPER, K_BUBBLES, K_BAR, K_POWER, K_GATE, K_ROLLER,   /* gadgets.h */
       K_CARRY, K_MOUNT, K_SWAP,                           /* carry.h, tricks.h */
       K_SHOT, K_ENEMYSHOT, K_FX };
enum { E_NONE, E_LEAP, E_SWOOP, E_BURST, E_GUARD, E_CHARGE, E_UP, E_LOB, E_ZAP, E_ORBIT, E_FLEE, E_BEHIND };       /* ObjDef.trick of an enemy */
#define STILL(k) ((k) == K_COLLECT || (k) == K_DECOR || (k) == K_KEY || (k) == K_HEART || (k) == K_LIFE || (k) == K_WEAPON)    /* only waits to be taken */
#define FOE_KIND(k) ((k) >= K_STAND && (k) <= K_CHASE)
#define HARMLESS(a) (lv->mode == MODE_PLATFORM && FOE(a) && (a)->kind != K_BOSS && DEF(a)->trick == E_FLEE && !(DEF(a)->flags & F_STOMP))
#define FOE(a) (((a)->kind >= K_STAND && (a)->kind <= K_CHASE) || (a)->kind == K_BOSS)
enum { B_WAIT, B_WALK, B_JUMP, B_CHARGE, B_SHOOT, B_FAN, B_RAIN, B_SPAWN, B_HOVER, B_VANISH, B_BOLT, B_BEAM, B_SPIN, B_SLAM, B_DIG, B_PULL,
       B_BOMBS, B_RING, B_DASH, B_CHAIN, B_DROP, B_QUAKE, B_OWN };     /* what a boss can do */
enum { AN_STAND, AN_WALK, AN_JUMP, AN_ATTACK, AN_UP, AN_DOWN, AN_HURT,
       AN_RUN, AN_SKID, AN_PUSH, AN_EDGE, AN_WAIT, AN_LOOK,
       AN_FALL, AN_TURN, AN_CHARGE, AN_HANG, AN_GASP, AN_LOSE, AN_CHEER, AN_SLEEP,
       AN_TWIRL, AN_PANIC, AN_CLIMB, AN_BORED, AN_FLY, AN_BLIMP, AN_PLUNGE, AN_REACH, AN_SWING, AN_ANGRY, AN_COUNT };

/* object flags */
#define F_VERTICAL   0x0001     /* moves up and down instead of sideways */
#define F_STOMP      0x0002     /* can be defeated by jumping on it */
#define F_EDGES      0x0004     /* turns around at edges */
#define F_DOUBLEJUMP 0x0008
#define F_SHOOTS     0x0010
#define F_NEEDSWEAPON 0x0020
#define F_AIM        0x0040     /* shots fly towards the player */
#define F_FLIES      0x0080     /* a chaser that ignores gravity and walls */
#define F_BLIMP      0x0080     /* player: UP in the air blows it up into a slow airship */
#define F_JET        0x2000     /* player: holding jump in the air flies while the fuel lasts */
#define F_MOMENTUM   0x0200     /* player: slopes, loops, rolling and spin starts */
#define F_COINS      0x0100     /* player: coins protect, and scatter when hit */

#define F_LASTBOSS   0x0400     /* boss: the level is finished when it is beaten */
#define F_FALLS      0x0800     /* platform: falls down a moment after the player steps on it */

#define F_WALLJUMP   0x4000     /* player: slides down walls and jumps off them */
#define F_SUPER      0x1000     /* player: UP in the air with 50 coins gives the super form */
#define F_HOOK       0x8000     /* player: C throws a hook to swing from */

#define CF_SAVE      1          /* settings: the cartridge remembers how far the player came */
#define CF_SCORES    2          /* settings: high score table */
#define CF_DROWN     8          /* no more than 20 seconds under water */
#define CF_COINLIFE  16         /* 100 coins give a life */
#define CF_CHAIN     32         /* more points for each enemy in one jump */
#define CF_BONUS     64         /* points for time and coins at the end of a level */
#define CF_FOLLOW    128        /* the computer plays the second player */
#define CF_COINS     4          /* settings: coins are money, so they are always shown */

typedef struct {
    u8 stream;                  /* one of a kind: only the picture being shown is in video memory */
    u8 frames, w, h, ftiles;    /* pixels; ftiles = tiles per frame */
    s8 bx, by; u8 bw, bh;       /* collision box */
    u8 speed;                   /* screen frames per animation frame */
    u8 start[AN_COUNT], len[AN_COUNT];
    u8 rot;                     /* first of the tilted walking frames (45, 90, 135 degrees), then the running ones, 0 = none */
    u8 pad_[128 - 11 - 2 * AN_COUNT];    /* a size the processor finds its way in quickly */
} SpriteDef;

typedef struct { u8 act, arg, when, open; u16 time; u8 go, pace, shots, aim, spread, fast, falls; } BossStep;      /* when: 0 always, 1 over half health, 2 under half, 3 the player is near, 4 far away. open: it can be hurt. The rest is for B_OWN, speeds in sixteenths of a pixel */
typedef struct { u8 obj, pad; u16 price; } Ware;
/* battles (battle.h) */
typedef struct { u8 c, lo, hi, weight; } Wild;
typedef struct { const char *name; u8 sprite, type, hp, att, def, spd, tp, xp, coins, catchRate, growAt, growInto; const u8 *moves; u8 moveCount, hero; } Creature;
typedef struct { const char *name; u8 type, power, cost, rate, effect, all; } FMove;
typedef struct { u8 obj, c, att, def, slot; } Gear;
typedef struct { u8 c[3], move; } Combo;              /* who must stand there, NONE8 = nobody more */
typedef struct { u8 on, front, song, healObj, healBy, netObj, catching, teamCount, team[6][2], gearCount, beside, rest, worn, comboCount; } FightCfg;
typedef struct { u8 c, level, hp, tp; u16 xp; } Member;
#define TEAM 6

typedef struct {
    u8 kind, sprite, hp, damage;
    u16 points, flags;
    s16 speed, jump;            /* 1/256 pixel per frame */
    u16 range;                  /* pixels */
    u8 rate, shot, sound, need; /* frames between shots, shot sprite, sound, keys needed */
    s16 shotSpeed;
    u8 drop, stepCount;         /* object left behind; a boss's plan */
    const BossStep *steps;
    const char *name;
    const Ware *wares; u8 wareCount;    /* shop */
    u8 trick;                           /* how a platform moves, what an enemy or a machine does (gadgets.h) */
    u8 pickUp, brake, slow, roll;       /* a fast runner: gains, brakes, stops by itself, loses in a roll; 1/256 pixel per frame */
    u8 plan;                            /* a boss: 1 warns before it attacks, 2 takes its moves in any order */
    u8 pad_[23];                        /* a size the processor finds its way in quickly */
} ObjDef;

typedef struct { u16 x, y; u8 obj, hidden; u16 text; } Place;     /* hidden: 1 until a rule shows it, 2 only by day, 4 only at night */

typedef struct { u8 sprite, pal; u16 rom, share; } LevelSprite;    /* rom = first pattern in g_spriteTiles; share = it is only in video memory while it is seen */
typedef struct { u16 end; s8 speed, drift, speed2; u8 ripple; } Strip;         /* last line + 1; 1/16 of the camera, 1/16 pixel per frame */

typedef struct { u8 w, h; u16 at; } Mip;                    /* one size of a thing beside a 3D road; at = first pattern */
typedef struct {                /* a race level seen from the driver's seat; the tables have one entry per row */
    const u16 *plane;           /* 64 x 32 patterns: the road, drawn straight */
    const u16 *lane;            /* the middle of the road, 1/8 pixels */
    const s16 *curve;           /* the same, enlarged for the eye */
    const s8 *hill;
    const Mip (*mips)[7];       /* for each of the level's sprites */
    u16 half, pull;             /* half the width of the road; how hard curves push outwards */
} Road;

enum { LF_DUEL = 1, LF_BONUS = 2 };    /* LevelDef.flags: one against one; a bonus road where coins are collected */

/* A puzzle (puzzle.h): what kind, the size of the board, where it is, and the tiles it is drawn with. */
typedef struct {
    u8 kind, w, h, x[2], y, colors, speed, rival, strict;
    u16 goal;                   /* pieces to clear, 0 = against a rival */
    const char *name;           /* said when a picture is found */
    const u16 *rows;            /* the picture, a bit for each cell */
    u16 tiles[18];
    u8 style, flags, help;      /* how the computer plays, the extra rules (duel.h, helpers.h), what the figures do */
} Puzzle;

typedef struct { u8 what, x, y, w; const char *text; } HudItem;     /* a piece of a status bar without a black bar (hudown.h) */

typedef struct {
    const char *name;
    u16 w, h;
    const u16 *map;
    const u16 *back;            /* 64 x 32 patterns */
    const u16 (*meta)[4];       /* the tiles this level uses, made of 2 x 2 patterns */
    const u8 *metaType;
    const u16 *metaShape;
    const u16 *runs;            /* patterns to load: first, count, ..., 0, 0 */
    u16 patterns;
    const u16 *pal;             /* 64 colours */
    const u32 *hud;             /* 18 patterns in this level's colours */
    const LevelSprite *sprites;
    const Strip *strips;        /* parts of the background that move at their own speed */
    u8 spriteCount, stripCount;
    const Place *places;
    u16 placeCount, sky;
    u8 mode, music, parallax, camera;
    s16 scroll;
    u8 need; u16 time;          /* place to reach or goals to win; seconds, 0 = no limit */
    u8 flags, weather;
    const Road *road;           /* only in 3D races */
    u8 roomX, roomY;            /* place on the map of rooms, 255 = not a room */
    u8 hud_;                    /* which status bar (hud.h) */
    u8 ownCount;                /* the pieces of an own one, and its pictures without black */
    const HudItem *own;
    const u32 *hudClear;
    u8 arena, wildChance, wildCount, wildMax, wildEverywhere;   /* battles (battle.h), arena 255 = none here */
    const Wild *wild;
    u8 goalObj; u16 goalLeft, goalText;    /* the goal is shut until this many are left; 254 all enemies, 255 always open */
    u8 light;                   /* adventure.h: 1 day and night, 2 always night, 3 always evening */
    u8 twist;                   /* its own rules: a number in g_twists, 255 = none */
    const Puzzle *puzzle;       /* only in puzzle levels */
    u16 fall, fallAt, falls;    /* waterfalls behind it: the first pattern in g_tiles, its place in the level, patterns in each of 8 frames */
} LevelDef;

/* The own rules of a level (minigame.h). speed and jump: 256 = as always. on, off: abilities, F_ */
enum { TW_MINI = 1, TW_ONEHIT = 2, TW_RUN = 4, TW_NOJUMP = 8, TW_NOHIT = 16, TW_MIRROR = 32, TW_SLIP = 64 };
enum { AIM_GOAL, AIM_SURVIVE, AIM_COLLECT, AIM_DEFEAT, AIM_SCORE };
typedef struct { s16 grav, speed, jump; u16 on, off; u8 flags, aim, obj; u16 n, text; } Twist;

/* A power-up of the game's own (ownpower.h); the plan of the thing is its number. Its abilities are the flags of the thing,
   its shot is the shot of the thing. speed, jump, grav: 256 = as always. look: another picture for the hero, 255 = none */
enum { OP_SHIELD = 1, OP_SAFE = 2, OP_RAM = 4, OP_MAGNET = 8 };
enum { END_TIME, END_HIT, END_LEVEL, END_NOW };
typedef struct { s16 speed, jump, grav; u8 flags, ends, look, heal, rate; } OwnPower;

enum { T_START, T_GONE, T_TOUCH, T_DEFEAT, T_SCORE, T_TIME, T_KEYS, T_END, T_SOLVED, T_HAS, T_COUNT, T_HIT, T_EVERY, T_NUMBER, T_NIGHT, T_DAY, T_WON, T_LOST, T_CLEARED };
enum { A_MESSAGE, A_SCORE, A_HEAL, A_HURT, A_LIFE, A_KEY, A_REMOVE, A_APPEAR, A_NEXT, A_GOTO,
       A_WIN, A_GAMEOVER, A_SOUND, A_MUSIC, A_WEAPON,
       A_GIVE, A_TAKE, A_COINS, A_PAY, A_ASK, A_ANSWER, A_WAIT, A_WALK, A_LOOK, A_FADE, A_STORY, A_SHAKE, A_SPEND, A_BATTLE, A_JOIN, A_REST, A_SAVE, A_SCENE, A_MENU, A_TITLE, A_NSET, A_NADD, A_NTAKE, A_CLOCK, A_PLAY };
/* repeat 2 at a level's start: only the first time in a game */
typedef struct { u8 trig, obj, level, repeat, has, lacks; u16 n, first, count; u8 test, num; u16 than; } Rule;     /* test: 1 num is at least than, 2 below, 3 exactly */
typedef struct { u8 act, obj; u16 n; } RuleAct;

typedef struct { u16 tone; u8 vol, noise; } SfxStep;
typedef struct { u16 pitch; u8 cut, ctl; } FmStep;     /* ctl: 1 strike, 2 let go, 4 swap sides */    /* vol 0 loud..15 off, noise = type<<4 | vol */
typedef struct { const SfxStep *steps; u16 len; u8 sample; const u8 *fm; const FmStep *notes; u16 fmLen; } Sfx;      /* sample 255 = none */
typedef struct { const u8 *data; u32 len; } Sample;     /* 8-bit signed, 16 kHz, whole 256-byte blocks */
typedef struct {
    const u8 *patterns;         /* 32 steps x 4 tracks each */
    const u8 *order;
    u8 orderLen, loop;
    u16 speed;                  /* steps per frame, 8.8 fixed point */
    const u8 *inst[3];
    const u8 *echo;             /* the melody again, quieter and later; NULL = off */
    u8 kit;                     /* first of the five drum samples, 255 = the chip's own drums */
} Song;

typedef struct {
    s16 gravity, maxFall, jumpCut;
    u8 coyote, buffer, lives, maxHp, startLevel, skipTitle, smooth, titleSong, winSong, overSong;
    u8 sndJump, sndShoot, sndHurt, sndHit, sndDoor, sndSelect, sndGoal, sndSpin, sndDash, sndSplash, sndSkid, sndLost;
    const char *author, *winText, *overText;
    u16 titleTiles;
    u8 titlePal, boom;          /* palette for the title; sprite shown where an enemy is defeated */
    u8 partner, flags;          /* object for the second player; CF_ */
    const char *coin, *coinBonus;       /* what coins are called: five letters, and the line of the bonus */
    u16 id;                     /* so that a saved game is not used by another game */
    u8 continues;               /* times to go on after GAME OVER */
    u8 intro, pauseMenu;        /* pages before the title, menu that is part of the pause; 255 = none */
    u8 titlePic, titleMove, titleRows, titleX;      /* picture behind the title, how it moves, its rows and where they start */
    u8 options;                 /* what can be changed: 1 difficulty, 2 lives, 4 sound test */
    u8 titleLevel;              /* whose background is behind the title */
    u16 superCoins, lifeCoins, air;     /* coins for the super form and for a life, frames of air under water */
    s16 bounce;                 /* up from an enemy that was jumped on */
    u8 safe;                    /* frames without harm after a hit */
    u16 dayStep;                /* frames for each of the 256 steps of a day (adventure.h) */
} GameCfg;

/* Full pages (scenes.h). A picture is patterns, a plane of 64x32 and one palette. */
enum { MV_STILL, MV_LEFT, MV_RIGHT, MV_UP, MV_DOWN };
typedef struct { const u16 *runs, *map, *pal; u16 sky; u8 rows; } Screen;
typedef struct { u8 screen, move, place, crawl; u16 text, time; } ScenePage;    /* place: 0 below, 1 in the middle, 2 above; time in frames, 0 = until a button */
typedef struct { const ScenePage *pages; u8 count, song; } SceneDef;
typedef struct { u8 screen, count, leave; u16 title, first; } MenuDef;          /* first: the rows, written as answers in g_acts */
enum { R_CONTINUE, R_START, R_SCORES, R_OPTIONS, R_SCENE };
typedef struct { u8 what, n; const char *name; } TitleRow;
extern const Screen g_screens[];
extern const SceneDef g_scenes[];
extern const MenuDef g_menus[];
extern const TitleRow g_titleRows[];
extern const u8 g_sceneCount, g_menuCount;

extern const GameCfg g_cfg;
extern const u16 g_titlePal[16];
extern const u32 g_font[], g_clearFont[], g_tiles[], g_spriteTiles[], g_titleGfx[], g_big[];
extern const u16 g_titleMap[4][40];
extern const u8 g_shapeAngle[];
extern const u16 g_shapes[][16];    /* one bit per pixel: solid where it is drawn */
extern const SpriteDef g_sprites[];
extern const ObjDef g_objs[];
extern const LevelDef g_levels[];
extern const Twist g_twists[];
extern const OwnPower g_powers[];
extern const Creature g_creatures[];
extern const FMove g_moves[];
extern const Gear g_gear[];
extern const Combo g_combos[];
extern const u8 g_troops[], g_strong[8];
extern const FightCfg g_fight;
extern const Rule g_rules[];
extern const RuleAct g_acts[];
extern const char *const g_texts[];
extern const Sfx g_sfx[];
extern const Sample g_samples[];
extern const u8 g_sampleCount;
extern const Song g_songs[];
extern const u8 g_heroes[], g_heroCount;    /* figures to choose from when the game starts */
extern const u16 g_numStart[8]; extern const u8 g_numLevel;     /* the maker's own numbers (numbers.h) */
extern const u8 g_objCount, g_levelCount, g_ruleCount, g_sfxCount, g_songCount;

/* ---- things your own code may use ---- */
typedef struct {
    s32 x, y;                   /* top left corner, 1/256 pixel */
    s16 vx, vy;                 /* 1/256 pixel per frame */
    s16 homeX, homeY;           /* start position, pixels */
    u16 text;
    s16 timer;
    u8 on, hidden, obj, kind, sprite;
    u8 hp, inv, dying;          /* health, frames of invincibility, defeat animation */
    u8 left, face;              /* looks left; 0 side 1 up 2 down */
    u8 anim, frame, tick, act;
    u8 ground, spot, ride, wave;
    s32 z; s16 vz;              /* height above the floor (fighting) */
    u8 stun, brain, near2, ice;     /* ice: frames left as frozen (explore.h) */
} Actor;

typedef struct {
    u32 score;
    u16 level, frames, seconds, coins;
    u8 lives, hp, maxHp, keys, weapon, mode;
} Game;

extern Actor actors[MAX_ACTORS];
extern Game game;
#define player (actors[0])

void show_message(const char *text);        /* pauses the game until a button is pressed */
void add_score(u16 points);
void heal_player(u8 hearts);
void hurt_player(u8 hearts);
void play_lifted(u8 number, u8 lift);       /* the same sound, higher: lift 0-12 */
void play_sound(u8 number);                 /* number in the Sound tab, from 0 */
void play_music(u8 number);                 /* number in the Music tab, from 0; 255 = stop */
void go_to_level(u8 number);                /* from 0 */
void win_game(void);
void end_game(void);
Actor *spawn(u8 object, s16 x, s16 y);      /* object number from 0; NULL if there is no room */
void remove_actor(Actor *a);
u8 has_item(u8 object);                     /* is it in the bag? */
u8 give_item(u8 object);                    /* anything that can be picked up; 0 = no use for it */
void take_item(u8 object);
u16 tile_at(s16 x, s16 y);                  /* tile type at a pixel position in the level */
u16 buttons(void);                          /* held buttons: BUTTON_A, BUTTON_LEFT ... */

/* hooks: write any of these in the Code tab */
void on_level_start(u16 level);
void on_frame(void);
void on_hurt(void);
void on_pickup(Actor *a);
void on_collect(u8 obj);                /* after a coin, or something of your own to collect */
/* Things to collect. need = what one is worth, trick = what it gives, hp = how much of that, rate = at every how many,
   drop = something else that is given then, damage = how it moves. */
#define C_OWN 0x4000                    /* has a counter of its own, got[object] */
#define C_SHOW 0x8000                   /* and it is shown in the status bar */
enum { G_NOTHING, G_HEAL, G_LIFE, G_TIME, G_KEY, G_SHIELD, G_STAR, G_SHOES, G_WEAPON, G_TANK, G_AMMO, G_MOREAMMO, G_RESERVE };
enum { X_NONE, X_BALL, X_MISSILE, X_FREEZE, X_STRONG, X_SUIT, X_RAFT };      /* ObjDef.trick of a thing for the bag (explore.h) */
enum { LOCK_KEYS, LOCK_SHOT, LOCK_MISSILE, LOCK_FREEZE, LOCK_ITEM };  /* ObjDef.trick of a door */
enum { D_STILL, D_BOB, D_MAGNET, D_FLEE };
extern u16 got[104];                    /* how many the player has of each */
extern const u8 g_own[2];               /* the two in the status bar, 255 = none */
u16 *purse(u8 obj);                     /* where they are counted: got[obj] or game.coins */

void snd_init(void);
void snd_tick(void);
#endif
