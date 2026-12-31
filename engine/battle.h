/* Turn-based battles: a team of heroes and creatures against wild creatures or a trainer.
   A battle is drawn on a hidden level (the arena) that builder.py adds: it only holds a
   picture and the sprites of everyone who can take part. */

enum { FX_NONE, FX_HEAL, FX_POISON, FX_SLEEP, FX_DRAIN, FX_WEAK, FX_BOOST };
#define HITS NONE8                       /* the plain attack everybody knows */

typedef struct {
    u8 c, level, slot;                   /* slot = place in the team, NONE8 for the other side */
    u8 on, spd, guard, poison, sleep, acted, weak, boost;
    s16 hp, max, tp, maxTp, att, def;
} Fighter;

static Fighter fs[6];                    /* 0-2 our side, 3-5 the others */
static Actor fa[6];
static s8 lean[6];                       /* a step forward while attacking */
static u8 wildFight, autoFight;

static u8 combosOf(u8 i, u8 *out, u8 most), thinkCombo(u8 i);     /* together.h */
static void useCombo(u8 i, u8 n, u8 t), memberPage(u8 at), restPage(u8 at);

static u8 canFight(void)
{
    u8 i;
    if (g_fight.on && lv->arena != NONE8) for (i = 0; i < teamN; i++) if (team[i].hp) return 1;
    return 0;
}

/* ---- the picture ---- */

static void fightFrame(void)
{
    u16 m = 0;
    s8 i;
    slotNow++;
    sat = &vdpSpriteCache[0];
    for (i = 5; i >= 0; i--) {
        Actor *a = &fa[i];
        const SpriteDef *s;
        s16 x, y, own = i < 3, k = own ? i : i - 3;
        if (!fs[i].on || a->sprite == NONE8) continue;
        s = SPR(a);
        if (a->stun) a->stun--;
        if (a->act) { a->act--; setAnim(a, AN_ATTACK); } else setAnim(a, AN_STAND);
        animate(a);
        if ((a->stun & 4) || (a->dying && (a->dying-- & 2))) { if (a->dying == 1) fs[i].on = 0; continue; }
        x = own ? 100 - k * 36 : 220 + k * 36;
        y = 106 + k * 17;
        x += own ? lean[i] : -lean[i];
        x -= own ? s->bx + (s->bw >> 1) : s->w - s->bx - s->bw + (s->bw >> 1);
        m = putSprite(m, a, s, x, y - s->by - s->bh, s->start[a->anim] + a->frame, !own, 0);
    }
    if (m) VDP_setSpriteLink(m - 1, 0);
    lastSpriteCount = max(m, 1);
    if (!m) VDP_setSpritePosition(0, -128, -128);
    VDP_updateSprites(lastSpriteCount, DMA_QUEUE);
    frame();
}

static void pauseFight(u8 n)             /* a button makes it shorter */
{
    while (n--) { fightFrame(); if (joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) { if (joyNew & BUTTON_B) autoFight = 0; break; } }
}

static void barAt(u8 own, u8 x, u8 y, s16 v, s16 most)
{
    s16 px = most > 0 ? (v * 64) / most : 0;
    u8 i;
    if (v > 0 && !px) px = 1;
    HOLD
    for (i = 0; i < 8; i++, px -= 8) {
        u8 k = px <= 0 ? 0 : px >= 7 ? 7 : px;
        VDP_setTileMapXY(own ? WINDOW : BG_A, TILE_ATTR_FULL(PAL0, 1, 0, 0, ICON + k), x + i, y);
    }
    FREE
}

static void showFighter(u8 i)
{
    Fighter *f = &fs[i];
    char b[5];
    u8 own = i < 3, y = own ? 19 + i : i - 2;
    if (own) {
        fillRows(y, 1);
        if (!f->on) return;
        text(CRE(f)->name, 2, y);
        text("LV", 13, y); number(f->level, 2, 15, y);
        number(max(f->hp, 0), 3, 19, y); text("/", 22, y); number(f->max, 3, 23, y);
        barAt(1, 27, y, f->hp, f->max);
        text(f->poison ? "P" : f->sleep ? "Z" : " ", 1, y);
        number(f->tp, 3, 36, y);
        return;
    }
    HOLD VDP_clearTileMapRect(BG_A, 14, y, 26, 1); FREE
    if (!f->on) return;
    HOLD
    VDP_drawText(CRE(f)->name, 15, y);
    intToStr(f->level, b, 1);
    VDP_drawText("LV", 26, y); VDP_drawText(b, 28, y);
    if (f->poison || f->sleep) VDP_drawText(f->poison ? "P" : "Z", 39, y);
    FREE
    barAt(0, 31, y, f->hp, f->max);
}

static void tell(const char *a, const char *b, const char *c)
{
    char s[40];
    const char *p[3];
    u8 n = 0, i;
    p[0] = a; p[1] = b; p[2] = c;
    for (i = 0; i < 3; i++) { const char *q = p[i]; while (q && *q && n < 36) s[n++] = *q++; }
    s[n] = 0;
    fillRows(23, 4);
    text(s, 2, 24);
    pauseFight(autoFight ? 34 : 60);
}

static const char *word(u16 v) { static char b[7]; intToStr(v, b, 1); return b; }

/* choose one of up to 8 words in two columns, NONE8 = back */
static u8 pickMany(const char **t, u8 n, u8 at)
{
    u8 i;
    fillRows(23, 4);
    for (i = 0; i < n; i++) text(t[i], i & 1 ? 23 : 5, 23 + (i >> 1));
    if (at >= n) at = 0;
    joyNew = 0;
    for (;;) {
        u8 was = at;
        text(">", at & 1 ? 21 : 3, 23 + (at >> 1));
        fightFrame();
        if (joyNew & (BUTTON_A | BUTTON_C | BUTTON_START)) { play_sound(g_cfg.sndSelect); return at; }
        if (joyNew & BUTTON_B) return NONE8;
        if (joyNew & (BUTTON_LEFT | BUTTON_RIGHT)) at ^= 1;
        if ((joyNew & BUTTON_UP) && at >= 2) at -= 2;
        if (joyNew & BUTTON_DOWN) at += 2;
        if (at >= n) at = was;
        if (at != was) text(" ", was & 1 ? 21 : 3, 23 + (was >> 1));
    }
}

/* ---- the fighters ---- */

static void gearOf(u8 c, u8 *att, u8 *def)
{
    u8 i;
    *att = *def = 0;
    for (i = 0; i < g_fight.gearCount; i++) {
        const Gear *g = &g_gear[i];
        if ((g->c != NONE8 && g->c != c) || !has_item(g->obj)) continue;
        *att = max(*att, g->att); *def = max(*def, g->def);
    }
}

static void setFighter(u8 i, u8 c, u8 level)
{
    Fighter *f = &fs[i];
    const Creature *k = &g_creatures[c];
    memset(f, 0, sizeof(*f)); memset(&fa[i], 0, sizeof(Actor));
    f->c = c; f->level = level; f->on = 1; f->slot = NONE8;
    f->hp = f->max = stat(k->hp, level); f->tp = f->maxTp = stat(k->tp, level);
    f->att = stat(k->att, level); f->def = stat(k->def, level); f->spd = stat(k->spd, level);
    fa[i].sprite = k->sprite; fa[i].on = 1; fa[i].kind = K_FX; fa[i].tick = i * 3;
    lean[i] = 0;
}

static void enterFighter(u8 i, u8 slot)
{
    const Member *m = &team[slot];
    u8 a, d;
    setFighter(i, m->c, m->level);
    fs[i].slot = slot; fs[i].hp = m->hp; fs[i].tp = m->tp;
    if (g_fight.worn & WORN_ON) wornBy(slot, &a, &d); else gearOf(m->c, &a, &d);
    fs[i].att += a; fs[i].def += d;
}

static void keepFighter(u8 i)
{
    Fighter *f = &fs[i];
    if (i < 3 && f->on && f->slot != NONE8) { team[f->slot].hp = max(f->hp, 0); team[f->slot].tp = f->tp; }
}

static u8 onBench(u8 slot)
{
    u8 i;
    for (i = 0; i < 3; i++) if (fs[i].on && fs[i].slot == slot) return 0;
    return slot < teamN && team[slot].hp;
}

/* With people in the team: may this one stand beside them now? Without: everybody may. */
static u8 mayStand(u8 slot)
{
    u8 i, all = 0, n = 0;
    if (CRE(&team[slot])->hero || !people()) return 1;
    for (i = 0; i < 3; i++) if (fs[i].on) { all++; n += !CRE(&fs[i])->hero; }
    return n < g_fight.beside || !all;
}

static u8 nextIn(u8 i)                           /* who takes the empty place: the same sort first, NONE8 = nobody */
{
    u8 k, same;
    for (same = fs[i].max ? 2 : 1; same--;) for (k = 0; k < teamN; k++)
        if (onBench(k) && mayStand(k) && (!same || CRE(&team[k])->hero == CRE(&fs[i])->hero)) return k;
    return NONE8;
}

#define ALIVE(i) (fs[i].on && fs[i].hp > 0)

static u8 living(u8 side) { u8 i, n = 0; for (i = side; i < side + 3; i++) n += ALIVE(i); return n; }

static u8 weakest(u8 side)
{
    u8 i, best = NONE8;
    for (i = side; i < side + 3; i++) if (ALIVE(i) && (best == NONE8 || fs[i].hp < fs[best].hp)) best = i;
    return best;
}

static u8 anyone(u8 side)
{
    u8 n = random() % max(living(side), 1), i;
    for (i = side; i < side + 3; i++) if (ALIVE(i) && !n--) return i;
    return weakest(side);
}

static u8 knownMoves(u8 c, u8 level, u8 *out)    /* the latest four */
{
    const Creature *k = &g_creatures[c];
    u8 i, n = 0;
    for (i = 0; i < k->moveCount; i++) {
        if (k->moves[i * 2 + 1] > level) continue;
        if (n == 4) { out[0] = out[1]; out[1] = out[2]; out[2] = out[3]; n = 3; }
        out[n++] = k->moves[i * 2];
    }
    return n;
}

static void falls(u8 i)
{
    keepFighter(i);
    tell(CRE(&fs[i])->name, " IS BEATEN", 0);
    fa[i].dying = 30;
    pauseFight(31);
    fa[i].dying = 0; fs[i].on = 0;
    showFighter(i);
}

static void hurt(u8 i, s16 n)
{
    fs[i].hp = max(fs[i].hp - n, 0);
    showFighter(i);
    fa[i].stun = 32;
    play_sound(g_cfg.sndHit);
}

static void cure(u8 i, s16 n) { fs[i].hp = min(fs[i].hp + n, fs[i].max); showFighter(i); play_sound(g_cfg.sndGoal); }

static void hitWith(u8 i, u8 t, const FMove *m)
{
    Fighter *f = &fs[i], *g = &fs[t];
    u8 type = m ? m->type : 0, power = m ? m->power : 6, own = CRE(g)->type;
    u8 effect = m ? m->effect : FX_NONE;
    if (effect == FX_HEAL) { cure(t, power * 2 + f->att / 2); tell(CRE(g)->name, " FEELS BETTER", 0); return; }
    if (effect == FX_BOOST) { if (g->boost < 3) g->boost++; tell(CRE(g)->name, " GROWS STRONGER", 0); return; }
    if (m && random() % 100 >= m->rate) { tell(CRE(f)->name, " MISSES", 0); return; }
    if (power) {
        s32 d = (s32)f->att * (4 + f->boost) / 4 * power / ((g->def * (4 - g->weak)) / 4 + 4);
        const char *say = " LOSES ";
        d += random() % (d / 4 + 1);
        if (g_strong[type & 7] >> own & 1) { d += d >> 1; say = " - STRONG HIT! "; }
        else if (g_strong[own & 7] >> type & 1) { d >>= 1; say = " - WEAK HIT. "; }
        if (!(random() & 15)) { d <<= 1; say = " - PERFECT HIT! "; }
        if (g->guard) d >>= 1;
        if (t < 3) d = harm(min(d, 9999));      /* the difficulty */
        d = max(d, 1);
        if (g->sleep) g->sleep = 0;
        hurt(t, min(d, 999));
        tell(CRE(g)->name, say, word(d));
        if (effect == FX_DRAIN) cure(i, max(d >> 1, 1));
        if (g->hp <= 0) { falls(t); return; }
    }
    if (effect == FX_POISON && !g->poison) { g->poison = 1; showFighter(t); tell(CRE(g)->name, " IS POISONED", 0); }
    else if (effect == FX_SLEEP && !g->sleep) { g->sleep = 1; showFighter(t); tell(CRE(g)->name, " FALLS ASLEEP", 0); }
    else if (effect == FX_WEAK) { if (g->weak < 2) g->weak++; tell(CRE(g)->name, " IS LESS PROTECTED", 0); }
}

static void useMove(u8 i, u8 mv, u8 t)
{
    const FMove *m = mv == HITS ? 0 : &g_moves[mv];
    u8 kind = m && (m->effect == FX_HEAL || m->effect == FX_BOOST), side, k;
    if (m) fs[i].tp = max(fs[i].tp - m->cost, 0);
    showFighter(i);
    tell(CRE(&fs[i])->name, m ? " USES " : " ATTACKS", m ? m->name : 0);
    fa[i].act = 24;
    for (k = 0; k < 12; k++) { lean[i] = k * 2; fightFrame(); }
    play_sound(g_cfg.sndShoot);
    if (m && m->all) {
        side = (i < 3) == kind ? 0 : 3;
        for (k = side; k < side + 3; k++) if (ALIVE(k)) hitWith(i, k, m);
    } else if (ALIVE(t)) hitWith(i, t, m);
    else { t = weakest(t < 3 ? 0 : 3); if (t != NONE8) hitWith(i, t, m); }
    for (k = 12; k--;) { lean[i] = k * 2; fightFrame(); }
}

static void think(u8 i)                          /* the other side, and AUTO */
{
    u8 mv[4], n = knownMoves(fs[i].c, fs[i].level, mv), own = i < 3 ? 0 : 3, foe = 3 - own, k, w = weakest(own);
    if (g_fight.comboCount && thinkCombo(i)) return;
    for (k = n; k--;) {
        const FMove *m = &g_moves[mv[k]];
        if (m->cost > fs[i].tp) continue;
        if (m->effect == FX_HEAL) { if (fs[w].hp * 3 < fs[w].max) { useMove(i, mv[k], w); return; } continue; }
        if (m->effect == FX_BOOST && fs[i].boost) continue;
        if (random() % 100 < (n > 1 ? 32 : 45)) { useMove(i, mv[k], m->effect == FX_BOOST ? i : i < 3 ? weakest(foe) : anyone(foe)); return; }
    }
    useMove(i, HITS, i < 3 ? weakest(foe) : anyone(foe));
}

/* ---- the player's turn: 1 = turn used, 2 = got away, 3 = caught one ---- */

static u8 pickTarget(u8 side)
{
    const char *t[3];
    u8 at[3], n = 0, i;
    for (i = side; i < side + 3; i++) if (ALIVE(i)) { t[n] = CRE(&fs[i])->name; at[n++] = i; }
    if (n < 2) return n ? at[0] : NONE8;
    for (;;) {                                   /* the chosen one blinks */
        static u8 last;
        i = pickMany(t, n, last);
        if (i == NONE8) return NONE8;
        last = i;
        return at[i];
    }
}

static u8 pickMove(u8 i)
{
    u8 mv[8], n = knownMoves(fs[i].c, fs[i].level, mv), own = n, k, t = i, both;
    static char line[8][18];
    const char *w[8];
    n += combosOf(i, mv + n, 8 - n);             /* what can be done together stands last, with a plus */
    if (!n) { tell("NO SPECIAL MOVES YET", 0, 0); return 0; }
    for (k = 0; k < n; k++) {
        const FMove *m = &g_moves[k < own ? mv[k] : g_combos[mv[k]].move];
        u8 at = 0; const char *p = m->name;
        if (k >= own) line[k][at++] = '+';
        while (*p && at < 13) line[k][at++] = *p++;
        line[k][at++] = ' ';
        intToStr(m->cost, line[k] + at, 1);
        w[k] = line[k];
    }
    k = pickMany(w, n, 0);
    if (k == NONE8) return 0;
    both = k >= own;
    k = mv[k];
    if (!both && g_moves[k].cost > fs[i].tp) { tell("NOT ENOUGH POWER", 0, 0); return 0; }
    if (!g_moves[both ? g_combos[k].move : k].all) {
        u8 e = g_moves[both ? g_combos[k].move : k].effect;
        t = pickTarget(e == FX_HEAL || e == FX_BOOST ? 0 : 3);
        if (t == NONE8) return 0;
    }
    if (both) useCombo(i, k, t); else useMove(i, k, t);
    return 1;
}

static u8 throwNet(void)
{
    u8 t;
    Fighter *g;
    u16 *p = g_fight.netObj == NONE8 ? 0 : purse(g_fight.netObj);
    u16 chance;
    if (teamN == TEAM && restN >= g_fight.rest) { tell("YOUR TEAM IS FULL", 0, 0); return 0; }
    if (p && !*p) { tell("NOTHING LEFT TO CATCH WITH", 0, 0); return 0; }
    t = pickTarget(3);
    if (t == NONE8) return 0;
    g = &fs[t];
    if (!CRE(g)->catchRate) { tell(CRE(g)->name, " CAN'T BE CAUGHT", 0); return 0; }
    if (p) --*p;
    play_sound(g_cfg.sndShoot);
    chance = (u32)CRE(g)->catchRate * (3 * g->max - 2 * g->hp) / (3 * g->max);
    if (g->poison || g->sleep) chance += chance >> 1;
    fa[t].stun = 60; tell("WILL IT WORK", "...", 0); fa[t].stun = 0;
    if (random() % 100 >= chance) { tell(CRE(g)->name, " BREAKS FREE", 0); return 1; }
    chance = joinTeam(g->c, g->level);
    newest->hp = g->hp;
    play_sound(g_cfg.sndGoal);
    g->on = 0; showFighter(t);
    tell(CRE(g)->name, chance == 2 ? " GOES HOME TO REST" : " JOINS YOUR TEAM!", 0);
    return 1;
}

static u8 swapIn(u8 i, u8 must)
{
    const char *t[TEAM];
    u8 at[TEAM], n = 0, k;
    if (must) { at[0] = nextIn(i); n = at[0] != NONE8; }
    else for (k = 0; k < teamN; k++) if (onBench(k) && (!people() || CRE(&team[k])->hero == CRE(&fs[i])->hero)) { t[n] = CRE(&team[k])->name; at[n++] = k; }
    if (!n) { if (!must) tell("NOBODY ELSE IS READY", 0, 0); return 0; }
    if (must) k = 0;
    else { k = pickMany(t, n, 0); if (k == NONE8) return 0; }
    keepFighter(i);
    enterFighter(i, at[k]);
    showFighter(i);
    tell(CRE(&fs[i])->name, " STEPS IN", 0);
    return 1;
}

static u8 myTurn(u8 i)
{
    enum { M_HIT, M_MOVE, M_GUARD, M_HEAL, M_CATCH, M_SWAP, M_AUTO, M_RUN };
    static u8 at;
    u16 *bag = g_fight.healObj == NONE8 ? 0 : purse(g_fight.healObj);
    at = 0;
    for (;;) {
        const char *w[8];
        u8 what[8], n = 0, t;
        w[n] = "ATTACK"; what[n++] = M_HIT;
        w[n] = "MOVES"; what[n++] = M_MOVE;
        w[n] = "GUARD"; what[n++] = M_GUARD;
        if (bag) { w[n] = "HEAL"; what[n++] = M_HEAL; }
        if (wildFight && g_fight.catching) { w[n] = "CATCH"; what[n++] = M_CATCH; }
        if (teamN > living(0)) { w[n] = "SWAP"; what[n++] = M_SWAP; }
        w[n] = "AUTO"; what[n++] = M_AUTO;
        if (wildFight) { w[n] = "RUN"; what[n++] = M_RUN; }
        fillRows(22, 1);
        text(CRE(&fs[i])->name, 2, 22);
        lean[i] = 10;
        t = pickMany(w, n, at);
        fillRows(22, 1);
        if (t == NONE8) { lean[i] = 0; continue; }
        at = t;
        lean[i] = 0;
        switch (what[t]) {
        case M_HIT: t = pickTarget(3); if (t == NONE8) break; useMove(i, HITS, t); return 1;
        case M_MOVE: if (pickMove(i)) return 1; break;
        case M_GUARD: fs[i].guard = 1; fs[i].tp = min(fs[i].tp + 2, fs[i].maxTp); showFighter(i); tell(CRE(&fs[i])->name, " IS ON GUARD", 0); return 1;
        case M_HEAL:
            if (!*bag) { tell("YOU HAVE NONE LEFT", 0, 0); break; }
            t = pickTarget(0); if (t == NONE8) break;
            --*bag; fs[t].poison = 0;
            cure(t, g_fight.healBy); tell(CRE(&fs[t])->name, " FEELS BETTER", 0);
            return 1;
        case M_CATCH: if (throwNet()) return 1; break;
        case M_SWAP: if (swapIn(i, 0)) return 1; break;
        case M_AUTO: autoFight = 1; think(i); return 1;
        case M_RUN: {
            s16 c = 50 + 5 * (fs[i].level - fs[3].level);
            if (random() % 100 < clamp(c, 25, 90)) { play_sound(g_cfg.sndDash); tell("YOU GOT AWAY", 0, 0); return 2; }
            tell("NO WAY OUT!", 0, 0);
            return 1;
        }
        }
    }
}

/* ---- after a win ---- */

static void learn(u8 slot, u16 xp)
{
    Member *m = &team[slot];
    if (m->level >= 50) return;
    m->xp += xp;
    while (m->level < 50 && m->xp >= 8 * m->level) {
        const Creature *k = CRE(m);
        u8 was = memberHp(m), i;
        m->xp -= 8 * m->level; m->level++;
        m->hp = min(memberHp(m), m->hp + memberHp(m) - was);
        play_sound(g_cfg.sndGoal);
        tell(k->name, " REACHES LEVEL ", word(m->level));
        for (i = 0; i < k->moveCount; i++) if (k->moves[i * 2 + 1] == m->level) tell(k->name, " LEARNS ", g_moves[k->moves[i * 2]].name);
        if (k->growAt && m->level >= k->growAt && k->growInto != NONE8) {
            const char *old = k->name;
            m->c = k->growInto; m->hp = memberHp(m); m->tp = memberTp(m);
            tell(old, " BECOMES ", CRE(m)->name);
        }
    }
}

/* ---- the whole battle: 0 = none, 1 = won, 2 = ran, 3 = lost ---- */

static u8 fight(const u8 *pairs, u8 n, u8 wild)
{
    const LevelDef *host = lv;
    s16 keepX = camX, keepY = camY, keepMax = maxCamY;
    u16 xp = 0, coins = 0;
    u8 i, k, end = 0, front = clamp(g_fight.front, 1, 3);
    if (!canFight() || !n) return 0;
    n = min(n, 3);
    wildFight = wild; autoFight = 0;
    play_sound(g_cfg.sndDoor);
    for (i = 0; i < 4; i++) { u8 j; for (j = 0; j < 4; j++) frame(); PAL_setColor(0, i & 1 ? palBuf[0] : 0xEEE); }
    fadeOut(); roadOff(); hideSprites();
    lv = &g_levels[host->arena];
    blackScreen();
    palBuf[0] = lv->sky;
    loadGraphics();
    camX = camY = maxCamY = 0;
    memset(stripAt, 0, sizeof(stripAt));
    drawBack();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_B, 0); VDP_setVerticalScroll(BG_B, 64);
    VDP_setHorizontalScroll(BG_A, 0); VDP_setVerticalScroll(BG_A, 0);
    VDP_clearPlane(BG_A, TRUE);
    if (lv->w >= 20) {              /* the ground that they stand on */
        u16 row[40]; u8 x;
        for (i = 10; i < 18; i++) {
            for (x = 0; x < 40; x++) row[x] = cell(x, i) & 0x7FFF;
            HOLD VDP_setTileMapDataRect(BG_A, row, 0, i, 40, 1, 40, CPU); FREE
        }
    }
    VDP_setTextPlane(BG_A);
    windowRows(0);
    clearWindow();
    fillRows(18, 10);
    HOLD VDP_setWindowOnBottom(10); FREE
    memset(fs, 0, sizeof(fs));
    if (people()) {                 /* people in front, then the creatures that may stand beside them */
        for (i = k = 0; i < teamN && k < front; i++) if (team[i].hp && CRE(&team[i])->hero) enterFighter(k++, i);
        for (i = 0; i < teamN && k < front; i++) if (team[i].hp && !CRE(&team[i])->hero && mayStand(i)) enterFighter(k++, i);
    } else for (i = k = 0; i < teamN && k < front; i++) if (team[i].hp) enterFighter(k++, i);
    for (i = 0; i < n; i++) setFighter(3 + i, pairs[i * 2], max(pairs[i * 2 + 1], 1));
    for (i = 0; i < 6; i++) showFighter(i);
    play_music(g_fight.song != NONE8 ? g_fight.song : host->music);
    fightFrame();
    fadeIn();
    tell(CRE(&fs[3])->name, n > 1 ? " AND FRIENDS APPEAR" : wild ? " APPEARS" : " WANTS TO FIGHT", 0);
    while (!end) {
        for (i = 0; i < 6; i++) fs[i].acted = 0;
        for (;;) {
            u8 best = NONE8; u16 top = 0;
            Fighter *f;
            for (i = 0; i < 6; i++) if (ALIVE(i) && !fs[i].acted) {
                u16 v = fs[i].spd * 4 + (random() & 15) + 1;
                if (v > top) { top = v; best = i; }
            }
            if (best == NONE8) break;
            f = &fs[best];
            f->acted = 1; f->guard = 0;
            if (f->sleep && random() % 100 < 40) { f->sleep = 0; showFighter(best); tell(CRE(f)->name, " WAKES UP", 0); }
            if (f->sleep) tell(CRE(f)->name, " IS ASLEEP", 0);
            else if (best < 3 && !autoFight) { if (myTurn(best) == 2) end = 2; }
            else think(best);
            if (end) break;
            if (ALIVE(best) && fs[best].poison) {
                hurt(best, max(fs[best].max / 10, 1)); tell(CRE(&fs[best])->name, " IS HURT BY POISON", 0);
                if (fs[best].hp <= 0) falls(best);
            }
            for (i = 0; i < 3; i++) if (!fs[i].on && i < front) {      /* the next one in the team */
                if (nextIn(i) != NONE8 && living(3)) { if (swapIn(i, 1)) fs[i].acted = 1; }
            }
            if (!living(3)) { end = 1; break; }
            if (!living(0)) { end = 3; break; }
        }
    }
    for (i = 0; i < 3; i++) keepFighter(i);
    if (end == 1) {
        for (i = 0; i < n; i++) {
            const Creature *c = &g_creatures[pairs[i * 2]];
            xp += (u16)c->xp * max(pairs[i * 2 + 1], 1) / 3 + 1; coins += c->coins;
        }
        play_sound(g_cfg.sndGoal);
        tell("YOU WIN!  EXPERIENCE ", word(xp), 0);
        if (coins) { add_coins(coins); tell("YOU FIND ", word(coins), " COINS"); }
        for (i = 0; i < teamN; i++) if (team[i].hp) {
            for (k = 0; k < 3 && !(fs[k].on && fs[k].slot == i); k++);
            learn(i, k < 3 ? xp : xp >> 1);
        }
    } else if (end == 3) {
        autoFight = 0;
        play_sound(g_cfg.sndLost);
        tell("YOUR TEAM IS BEATEN...", 0, 0);
        healTeam();
        game.coins >>= 1;
        go_to_level(game.level);
    }
    fadeOut();
    hideSprites();
    VDP_clearPlane(BG_A, TRUE);
    lv = host; camX = keepX; camY = keepY; maxCamY = keepMax;
    windowRows(0);
    blackScreen();
    if (end != 3) {
        palBuf[0] = lv->sky;
        lightPal();
        loadGraphics();
        memset(stripAt, 0, sizeof(stripAt));
        scrollMode(); drawBack(); drawAll(); setScroll();
        clearWindow(); drawHud(); windowRows(2);
        drawSprites();
        play_music(lv->music);
        fadeIn();
    }
    hudDirty = 1; joyNew = 0; calm = 4;
    return end;
}

/* ---- where battles start ---- */

static void wildStep(void)               /* walking in tall grass */
{
    static s16 lastX, lastY; static u8 walked;
    s16 x = midX(&player), y = footY(&player), d = abs(x - lastX) + abs(y - lastY);
    u8 foes[6], n, i;
    lastX = x; lastY = y;
    if (!lv->wildCount || d > 16 || !canFight()) return;
    if (!lv->wildEverywhere && rawType(x >> 4, (y - 4) >> 4) != TT_GRASS) return;
    walked += d;
    if (walked < 16) return;
    walked = 0;
    if (calm) { calm--; return; }
    if (random() % 100 >= lv->wildChance) return;
    n = 1 + random() % max(lv->wildMax, 1);
    for (i = 0; i < n; i++) {
        u16 all = 0, r; u8 k;
        for (k = 0; k < lv->wildCount; k++) all += lv->wild[k].weight;
        r = random() % max(all, 1);
        for (k = 0; k + 1 < lv->wildCount && r >= lv->wild[k].weight; k++) r -= lv->wild[k].weight;
        foes[i * 2] = lv->wild[k].c;
        foes[i * 2 + 1] = lv->wild[k].lo + random() % (max(lv->wild[k].hi - lv->wild[k].lo, 0) + 1);
    }
    fight(foes, n, 1);
}

static void meetFoe(Actor *a, const ObjDef *d)   /* somebody on the map with a team of their own */
{
    u8 foes[6], n = min(d->wareCount, 3), i;
    for (i = 0; i < n; i++) { foes[i * 2] = d->wares[i].obj; foes[i * 2 + 1] = d->wares[i].price; }
    i = fight(foes, n, 0);
    if (i == 1) { beating = 1; a->inv = 0; damage(a, 250); beating = 0; player.inv = 40; }
    else player.inv = 120;
}

static void teamScreen(void)             /* from the pause */
{
    u8 at = 0, i, pages = g_fight.rest || (g_fight.worn & WORN_ON), rows;
    windowRows(28);
    do {
        const char *t = "TEAM";
        clearWindow(); fillRows(0, 28);
        center(t, 2);
        for (i = 0; i < teamN; i++) {
            Member *m = &team[i];
            u8 y = 5 + i * 2;
            text(CRE(m)->name, 5, y);
            text("LV", 17, y); number(m->level, 2, 19, y);
            text("HP", 23, y); number(m->hp, 3, 25, y); text("/", 28, y); number(memberHp(m), 3, 29, y);
            text("TP", 33, y); number(m->tp, 3, 35, y);
        }
        rows = teamN;
        if (restN) { text("RESTING", 5, 6 + teamN * 2); number(restN, 2, 13, 6 + teamN * 2); rows++; }
        at = min(at, rows - 1);
        center("C - PUT FIRST     B - BACK", 25);
        if (pages) center("A - LOOK AND CHANGE", 23);
        else if (g_fight.healObj != NONE8 && *purse(g_fight.healObj)) center("A - USE", 23), text(g_objs[g_fight.healObj].name, 25, 23);
        for (;;) {
            text(">", 3, 5 + at * 2 + (at == teamN));
            frame();
            i = at;
            if ((joyNew & BUTTON_UP) && at) at--;
            if ((joyNew & BUTTON_DOWN) && at + 1 < rows) at++;
            if (i != at) text(" ", 3, 5 + i * 2 + (i == teamN));
            if (joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) break;
        }
        if (joyNew & BUTTON_C) {
            if (at < teamN) teamFirst(at);
            at = 0;
            play_sound(g_cfg.sndSelect);
        } else if ((joyNew & BUTTON_A) && pages) {
            if (at < teamN) memberPage(at); else restPage(NONE8);
            joyNew = 0;
        } else if ((joyNew & BUTTON_A) && g_fight.healObj != NONE8 && *purse(g_fight.healObj) && team[at].hp < memberHp(&team[at])) {
            --*purse(g_fight.healObj);
            team[at].hp = min(memberHp(&team[at]), team[at].hp + g_fight.healBy);
            play_sound(g_cfg.sndGoal);
        }
    } while (!(joyNew & (BUTTON_B | BUTTON_START)));
    joyNew = 0;
    windowRows(2);
    clearWindow();
    drawHud();
    hudDirty = 1;
}
