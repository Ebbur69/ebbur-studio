/* Two or three who strike as one (g_combos), and the pages of the team: one member with weapons and rest. */

/* the others who are needed for this one: 0 = not now. with[] = everybody who takes part, i first */
static u8 comboWith(u8 i, u8 n, u8 *with)
{
    const Combo *c = &g_combos[n];
    u8 own = i < 3 ? 0 : 3, k, j, used = 0, got = 0, mine = 0;
    for (j = 0; j < 3; j++) if (!mine && c->c[j] != NONE8 && isA(fs[i].c, c->c[j])) { mine = 1; with[got++] = i; used = 1 << j; }
    if (!mine || fs[i].tp < g_moves[c->move].cost) return 0;
    for (j = 0; j < 3; j++) {
        if (c->c[j] == NONE8 || used >> j & 1) continue;
        for (k = own; k < own + 3; k++) {
            const Fighter *f = &fs[k];
            u8 q, busy = 0;
            for (q = 0; q < got; q++) busy |= with[q] == k;
            if (busy || !f->on || f->hp <= 0 || f->acted || f->sleep || f->tp < g_moves[c->move].cost || !isA(f->c, c->c[j])) continue;
            with[got++] = k;
            break;
        }
        if (k == own + 3) return 0;
    }
    return got;
}

static u8 combosOf(u8 i, u8 *out, u8 most)      /* which ones can be done right now */
{
    u8 n = 0, k, with[3];
    for (k = 0; k < g_fight.comboCount && n < most; k++) if (comboWith(i, k, with)) out[n++] = k;
    return n;
}

static void useCombo(u8 i, u8 n, u8 t)
{
    const FMove *m = &g_moves[g_combos[n].move];
    u8 with[3], got = comboWith(i, n, with), k, q, kind = m->effect == FX_HEAL || m->effect == FX_BOOST;
    s16 own = fs[i].att, all = 0;
    if (!got) return;
    for (k = 0; k < got; k++) {
        Fighter *f = &fs[with[k]];
        f->tp -= m->cost; f->acted = 1; f->guard = 0;
        all += f->att;
        showFighter(with[k]);
    }
    tell(CRE(&fs[with[0]])->name, " AND ", got > 2 ? "FRIENDS TOGETHER!" : CRE(&fs[with[1]])->name);
    tell("TOGETHER: ", m->name, "!");
    for (q = 0; q < got; q++) {                  /* one after the other steps forward, then all strike */
        fa[with[q]].act = 40;
        play_sound(g_cfg.sndDash);
        for (k = 0; k < 8; k++) { lean[with[q]] = k * 3; fightFrame(); }
    }
    play_sound(g_cfg.sndShoot);
    for (k = 0; k < 6; k++) { PAL_setColor(0, k & 1 ? palBuf[0] : 0xEEE); fightFrame(); fightFrame(); }
    PAL_setColor(0, palBuf[0]);
    fs[i].att = min(all, 600);                   /* everybody's strength in one blow */
    if (m->all) {
        u8 side = (i < 3) == kind ? 0 : 3;
        for (k = side; k < side + 3; k++) if (ALIVE(k)) hitWith(i, k, m);
    } else {
        if (!ALIVE(t)) t = weakest(t < 3 ? 0 : 3);
        if (t != NONE8) hitWith(i, t, m);
    }
    fs[i].att = own;
    for (k = 8; k--;) { for (q = 0; q < got; q++) lean[with[q]] = k * 3; fightFrame(); }
}

static u8 thinkCombo(u8 i)                       /* the other side, and AUTO */
{
    u8 can[8], n = combosOf(i, can, 8), k, own = i < 3 ? 0 : 3, foe = 3 - own, e;
    if (!n || random() % 100 >= 45) return 0;
    k = can[random() % n];
    e = g_moves[g_combos[k].move].effect;
    if (e == FX_HEAL && fs[weakest(own)].hp * 2 > fs[weakest(own)].max) return 0;
    useCombo(i, k, e == FX_HEAL ? weakest(own) : e == FX_BOOST ? i : i < 3 ? weakest(foe) : anyone(foe));
    return 1;
}

/* ---- the pages of the team ---- */

static const char *const slotName[3] = {"WEAPON", "ARMOUR", "CHARM"};

static void blankPage(void) { clearWindow(); fillRows(0, 28); }

static void pageLine(const Member *m, u8 x, u8 y)
{
    text(CRE(m)->name, x, y);
    text("LV", x + 12, y); number(m->level, 2, x + 14, y);
    text("HP", x + 18, y); number(m->hp, 3, x + 20, y); text("/", x + 23, y); number(memberHp(m), 3, x + 24, y);
    text("TP", x + 28, y); number(m->tp, 3, x + 30, y);
}

static void gearPage(u8 at, u8 slot)             /* what is in the bag for this place */
{
    u8 list[16], n = 0, i, k;
    blankPage();
    center(slotName[slot], 2);
    text(CRE(&team[at])->name, 5, 4);
    for (i = 0; i < g_fight.gearCount && n < 16; i++)
        if (g_gear[i].slot == slot && has_item(g_gear[i].obj) && gearFor(g_gear[i].obj, team[at].c) == i) list[n++] = i;
    for (i = 0; i < n; i++) {
        const Gear *g = &g_gear[list[i]];
        shortName(g_objs[g->obj].name, 13, 5, 6 + i);
        gearFigures(g, 19, 6 + i);
        for (k = 0; k < teamN; k++) if (wear[k][slot] && g_gear[wear[k][slot] - 1].obj == g->obj) shortName(CRE(&team[k])->name, 6, 34, 6 + i);
    }
    text("NOTHING", 5, 6 + n);
    if (!n) center("NOTHING IN THE BAG FOR THIS", 25);
    i = pickRow(6, n + 1, 0, 1);
    if (i == NONE8) return;
    if (i < n) putOn(at, list[i]); else wear[at][slot] = 0;
    play_sound(g_cfg.sndGoal);
}

static void restPage(u8 at)                      /* who rests at home: changes place with team[at], or joins when there is room */
{
    u8 i;
    if (!restN) return;
    blankPage();
    center("RESTING", 2);
    for (i = 0; i < restN; i++) pageLine(&rest[i], 5, 5 + i);
    center(at < teamN ? "A - CHANGE PLACES    B - BACK" : "A - JOINS THE TEAM   B - BACK", 25);
    i = pickRow(5, restN, 0, 1);
    if (i == NONE8) return;
    if (at < teamN) {
        Member m = team[at];
        team[at] = rest[i]; rest[i] = m;
        memset(wear[at], 0, 3);
    } else if (teamN < TEAM) comeBack(i);
    else { fillRows(25, 1); center("THE TEAM IS FULL", 25); joyNew = 0; do frame(); while (!joyNew); return; }
    play_sound(g_cfg.sndGoal);
}

static u8 healOne(u8 at)
{
    Member *m = &team[at];
    if (g_fight.healObj == NONE8 || !*purse(g_fight.healObj) || m->hp >= memberHp(m)) return 0;
    --*purse(g_fight.healObj);
    m->hp = min(memberHp(m), m->hp + g_fight.healBy);
    play_sound(g_cfg.sndGoal);
    return 1;
}

static void memberPage(u8 at)
{
    u8 row = 0;
    for (;;) {
        u8 what[8], n = 0, i, a, d, y = 9;
        const Member *m = &team[at];
        const Creature *c = CRE(m);
        blankPage();
        center(c->name, 2);
        pageLine(m, 4, 4);
        if (g_fight.worn & WORN_ON) wornBy(at, &a, &d); else gearOf(m->c, &a, &d);
        text("STRENGTH", 4, 6); number(stat(c->att, m->level) + a, 3, 13, 6);
        text("PROTECTION", 20, 6); number(stat(c->def, m->level) + d, 3, 31, 6);
        if (g_fight.worn & WORN_ON) for (i = 0; i < 3; i++) {
            u8 g = wear[at][i];
            text(slotName[i], 5, y + n);
            if (g && has_item(g_gear[g - 1].obj)) { shortName(g_objs[g_gear[g - 1].obj].name, 13, 13, y + n); gearFigures(&g_gear[g - 1], 27, y + n); }
            else text("-", 13, y + n);
            what[n++] = i;
        }
        if (g_fight.healObj != NONE8 && *purse(g_fight.healObj)) { text("USE", 5, y + n); text(g_objs[g_fight.healObj].name, 9, y + n); what[n++] = 3; }
        if (at) { text("PUT FIRST", 5, y + n); what[n++] = 4; }
        if (g_fight.rest && !c->hero) {
            if (restN) { text("CHANGE WITH ONE WHO RESTS", 5, y + n); what[n++] = 5; }
            if (teamN > 1 && restN < g_fight.rest) { text("GO HOME AND REST", 5, y + n); what[n++] = 6; }
        }
        center("B - BACK", 25);
        if (!n) { joyNew = 0; do frame(); while (!joyNew); return; }
        row = pickRow(y, n, min(row, n - 1), 1);
        if (row == NONE8) return;
        play_sound(g_cfg.sndSelect);
        if (what[row] < 3) gearPage(at, what[row]);
        else if (what[row] == 3) healOne(at);
        else if (what[row] == 4) { teamFirst(at); return; }
        else if (what[row] == 5) restPage(at);
        else { goHome(at); return; }
    }
}
