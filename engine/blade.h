/* A hero with a blade: B strikes ahead, DOWN in the air strikes downwards and bounces on what it hits.
   Some blocks can only be broken this way. Part of engine.c. */
#define SWING 15
#define BLADE(d) (((d)->trick & 1) && (!((d)->flags & F_NEEDSWEAPON) || game.weapon))
typedef struct { u8 swing, down, bounce, safe; } Blade;       /* frames left; striking down; it hit something; frames without harm */
static Blade blade;
static void lootNone(void);

static void bladeReset(void) { memset(&blade, 0, sizeof(blade)); lootNone(); }

/* Treasure left behind: a beaten player loses a quarter of the coins, and can fetch them once where they last stood. */
#define TREASURE 2                      /* in the trick of the player */
static struct { u16 n; s16 x, y; u8 slot; } loot;

static void lootNone(void) { loot.slot = NONE8; loot.x = PX(player.x); loot.y = footY(&player); }

static void lootMark(void)              /* somewhere it can be reached again */
{
    if (player.ground && player.ride == NONE8) { loot.x = midX(&player); loot.y = footY(&player); }
}

static void lootLeave(void)
{
    u8 o;
    Actor *c;
    if (lv->mode != MODE_PLATFORM || !(DEF(&player)->trick & TREASURE)) return;
    if (loot.slot != NONE8) remove_actor(&actors[loot.slot]);           /* the treasure from the time before is gone */
    loot.slot = NONE8; loot.n = (game.coins + 3) >> 2;
    for (o = 0; o < g_objCount && (g_objs[o].kind != K_COLLECT || (g_objs[o].flags & C_OWN)); o++);
    if (!loot.n || o == g_objCount || !(c = spawn(o, loot.x - 8, loot.y - 24))) return;
    loot.slot = c - actors;
    game.coins -= loot.n; hudDirty = 1;
}

static u8 lootTake(Actor *a)            /* 1 = this was the treasure */
{
    if (loot.slot == NONE8 || a != &actors[loot.slot]) return 0;
    loot.slot = NONE8;
    game.coins = min(game.coins + loot.n, 999); hudDirty = 1;
    return 1;
}

static u8 bladeForce(void) { return max(DEF(&player)->damage, 1) + (gear >> X_STRONG & 1); }

static u8 bladeBlock(Actor *o)          /* the player runs into a block: 1 = the blade took care of it */
{
    if (!blade.down || goX || goY <= 0) return 0;
    damage(o, bladeForce());
    blade.bounce = 1;
    return 1;
}

static u8 bladeHits(const Rect16 *r, u8 below)      /* everything inside r is struck */
{
    Rect16 b;
    u8 k, any = 0;
    for (k = 0; k < nearCount; k++) {
        Actor *t = &actors[nearList[k]];
        if (!t->on || t->hidden || t->dying || t->kind == K_DOOR || HARMLESS(t)) continue;
        if (below && t->kind == K_BREAK) continue;              /* bladeBlock */
        box(t, &b);
        if (!hit(r, &b)) continue;
        any = 1;
        if (t->inv) continue;
        if (!below && FOE_KIND(t->kind) && DEF(t)->trick == E_GUARD && (midX(&player) < midX(t)) == t->left) {
            player.vx = t->left ? -600 : 600;                   /* safe behind its shield */
            pushed = 8; blade.safe = 8; t->inv = 12;
            play_sound(g_cfg.sndHit);
            continue;
        }
        damage(t, bladeForce());
    }
    return any;
}

static u8 bladeStep(const ObjDef *d)            /* after the player has moved; 1 = B was for the blade */
{
    Rect16 r;
    u8 k;
    if (!BLADE(d)) return 0;
    if (blade.safe) blade.safe--;
    if (player.ground || player.dying) blade.down = 0;
    else if (joyNew & BUTTON_DOWN && !dropping) { blade.down = 1; blade.swing = 0; }
    if ((joyNew & BUTTON_B) && !blade.swing && !((joy & BUTTON_UP) && (d->flags & F_SHOOTS))) {
        blade.swing = SWING; blade.down = 0;
        play_sound(g_cfg.sndShoot);
    }
    box(&player, &r);
    if (blade.swing) {
        if (--blade.swing >= 4 && blade.swing < SWING - 3) {
            if (player.left) { r.r = r.l + 4; r.l -= d->range; } else { r.l = r.r - 4; r.r += d->range; }
            bladeHits(&r, 0);
            for (k = FIRST_SHOT; k < MAX_ACTORS; k++) {         /* shots are knocked out of the air */
                Rect16 b;
                if (!actors[k].on || actors[k].kind != K_ENEMYSHOT) continue;
                box(&actors[k], &b);
                if (hit(&r, &b)) actors[k].on = 0;
            }
        }
    } else if (blade.down && player.vy > 0) {
        r.t = r.b - 8; r.b += 6;
        if (bladeHits(&r, 1)) blade.bounce = 1;
    }
    if (blade.bounce) {
        blade.bounce = 0; blade.down = 1; blade.safe = 10;
        player.vy = d->jump - (d->jump >> 2);
        player.wave = 1; player.ground = 0; player.ride = NONE8; coyote = 0; airJumps = 1;
    }
    return !((joy & BUTTON_UP) && (d->flags & F_SHOOTS));
}

static u8 bladePose(void)
{
    if (blade.swing) {
        const SpriteDef *s = SPR(&player);
        setAnim(&player, AN_ATTACK);
        if (player.anim == AN_ATTACK) { player.frame = divu((SWING - 1 - blade.swing) * s->len[AN_ATTACK], SWING); return 1; }
    } else if (blade.down) setAnim(&player, AN_PLUNGE);
    else return 0;
    animate(&player);
    return 1;
}
