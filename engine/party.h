/* The team of the battles: who is in it, who rests at home, and what everybody wears.
   People ("heroes") always belong to the team and stand in front; caught creatures fill the places beside them.
   Everything beyond the plain team is off until the game asks for it (FightCfg: beside, rest, worn). */

#define CRE(f) (&g_creatures[(f)->c])
#define REST 12                                 /* the most that can rest at home */
#define PARTY_AT 2176                           /* in the cartridge memory, after NUMS_AT (numbers.h) */
enum { WORN_ON = 1, WORN_SHOW = 2 };            /* g_fight.worn: put on by one at a time, the shop shows figures */

static Member rest[REST];
static u8 restN;
static u8 wear[TEAM][3];                        /* weapon, armour, charm: number in g_gear + 1, 0 = nothing */

static u8 stat(u8 base, u8 level) { return min(250, base + (u16)base * level / 8); }
static u8 memberHp(const Member *m) { return stat(CRE(m)->hp, m->level); }
static u8 memberTp(const Member *m) { return stat(CRE(m)->tp, m->level); }

static void healTeam(void)
{
    u8 i;
    for (i = 0; i < teamN; i++) { team[i].hp = memberHp(&team[i]); team[i].tp = memberTp(&team[i]); }
    for (i = 0; i < restN; i++) { rest[i].hp = memberHp(&rest[i]); rest[i].tp = memberTp(&rest[i]); }
}

/* ---- the order of the team ---- */

static void teamFirst(u8 at)                    /* everybody before moves one step down */
{
    Member m = team[at];
    u8 w[3], i;
    memcpy(w, wear[at], 3);
    for (i = at; i; i--) { team[i] = team[i - 1]; memcpy(wear[i], wear[i - 1], 3); }
    team[0] = m; memcpy(wear[0], w, 3);
}

static void teamLeave(u8 at)                    /* what it wore goes back in the bag */
{
    u8 i;
    for (i = at; i + 1 < teamN; i++) { team[i] = team[i + 1]; memcpy(wear[i], wear[i + 1], 3); }
    teamN--;
    memset(wear[teamN], 0, 3);
}

static u8 goHome(u8 at)
{
    if (restN >= g_fight.rest || teamN < 2 || CRE(&team[at])->hero) return 0;
    rest[restN++] = team[at];
    teamLeave(at);
    return 1;
}

static void comeBack(u8 at)                     /* from the rest to the team */
{
    team[teamN++] = rest[at];
    for (restN--; at < restN; at++) rest[at] = rest[at + 1];
}

static Member *newest;                          /* who joined last */

static u8 joinTeam(u8 c, u8 level)              /* 0 = no room, 1 = in the team, 2 = rests at home */
{
    Member *m;
    u8 i, way = 1;
    if (c == NONE8) return 0;
    if (teamN == TEAM) {
        if (restN >= g_fight.rest) return 0;
        way = 2;
        if (g_creatures[c].hero) for (i = TEAM; i--;) if (goHome(i)) { way = 1; break; }       /* a creature makes room for people */
    }
    m = way == 1 ? &team[teamN++] : &rest[restN++];
    m->c = c; m->level = level; m->xp = 0;
    m->hp = memberHp(m); m->tp = memberTp(m);
    newest = m;
    return way;
}

static void resetTeam(void)
{
    u8 i;
    teamN = restN = 0;
    memset(wear, 0, sizeof(wear));
    for (i = 0; i < g_fight.teamCount; i++) joinTeam(g_fight.team[i][0], g_fight.team[i][1]);
    calm = 3;
}

/* ---- people first, creatures beside them ---- */

static u8 people(void)                          /* does this team have heroes at all? */
{
    u8 i;
    for (i = 0; i < teamN; i++) if (CRE(&team[i])->hero) return 1;
    return 0;
}

static u8 isA(u8 c, u8 who)                     /* the creature itself, or what it has grown into */
{
    u8 i;
    for (i = 0; i < 6 && who != NONE8; i++) {
        if (who == c) return 1;
        who = g_creatures[who].growAt ? g_creatures[who].growInto : NONE8;
    }
    return 0;
}

/* ---- weapons, armour and charms ---- */

static u8 wearer(u8 g)                          /* who has it on, NONE8 = nobody */
{
    u8 i, s;
    for (i = 0; i < teamN; i++) for (s = 0; s < 3; s++) if (wear[i][s] == g + 1) return i;
    return NONE8;
}

static u8 suits(u8 g, u8 c) { return g_gear[g].c == NONE8 || isA(c, g_gear[g].c); }

static void putOn(u8 slot, u8 g)
{
    u8 i, s, k = g_gear[g].slot;
    for (i = 0; i < teamN; i++) for (s = 0; s < 3; s++)         /* the same thing, also when it is another line in the list */
        if (wear[i][s] && g_gear[wear[i][s] - 1].obj == g_gear[g].obj) wear[i][s] = 0;
    wear[slot][k] = g + 1;
}

static void wornBy(u8 slot, u8 *att, u8 *def)
{
    u16 a = 0, d = 0;
    u8 s;
    for (s = 0; s < 3; s++) if (wear[slot][s]) {
        const Gear *g = &g_gear[wear[slot][s] - 1];
        if (!has_item(g->obj)) continue;                        /* a rule has taken it away */
        a += g->att; d += g->def;
    }
    *att = min(a, 200); *def = min(d, 200);
}

static u8 gearFor(u8 obj, u8 c)                 /* the line in the list for this thing and this creature */
{
    u8 i;
    for (i = 0; i < g_fight.gearCount; i++) if (g_gear[i].obj == obj && suits(i, c)) return i;
    return NONE8;
}

static void gearGot(u8 obj)                     /* found: the first one with an empty hand puts it on */
{
    u8 i, g;
    if (!(g_fight.worn & WORN_ON)) return;
    for (i = 0; i < teamN; i++) if ((g = gearFor(obj, team[i].c)) != NONE8 && !wear[i][g_gear[g].slot]) {
        if (wearer(g) == NONE8) putOn(i, g);
        return;
    }
}

static void plus(s16 v, u16 x, u16 y)           /* +5, -3 or = */
{
    char b[8];
    if (!v) { text("=", x, y); return; }
    b[0] = v < 0 ? '-' : '+';
    intToStr(abs(v), b + 1, 1);
    text(b, x, y);
}

static void gearFigures(const Gear *g, u16 x, u16 y)
{
    if (g->att) { text("ATT", x, y); plus(g->att, x + 3, y); x += 7; }
    if (g->def) { text("DEF", x, y); plus(g->def, x + 3, y); }
}

static u8 shopGear(u8 obj)                      /* a line in the list for a thing that the shop explains */
{
    u8 i;
    if (g_fight.on && (g_fight.worn & WORN_SHOW)) for (i = 0; i < g_fight.gearCount; i++) if (g_gear[i].obj == obj) return i;
    return NONE8;
}

/* what the marked thing would do for everybody in the team: three rows from y */
static void shopHelp(u8 obj, u16 y)
{
    u8 i, g = shopGear(obj);
    clearRows(y, 4);
    if (g == NONE8) return;
    gearFigures(&g_gear[g], 5, y);
    for (i = 0; i < teamN; i++) {
        u8 k = gearFor(obj, team[i].c), old, x = i & 1 ? 22 : 5;
        s16 a, d;
        shortName(CRE(&team[i])->name, 9, x, y + 1 + (i >> 1));
        if (k == NONE8) { text("-", x + 10, y + 1 + (i >> 1)); continue; }
        a = g_gear[k].att; d = g_gear[k].def;
        old = g_fight.worn & WORN_ON ? wear[i][g_gear[k].slot] : 0;
        if (old && has_item(g_gear[old - 1].obj)) { a -= g_gear[old - 1].att; d -= g_gear[old - 1].def; }
        plus(a, x + 10, y + 1 + (i >> 1));
        plus(d, x + 14, y + 1 + (i >> 1));
    }
}

static void shopWear(u8 obj, u16 top)           /* bought: who puts it on? */
{
    u8 at[TEAM], g[TEAM], n = 0, i;
    if (!(g_fight.worn & WORN_ON) || shopGear(obj) == NONE8) return;
    for (i = 0; i < teamN; i++) if ((g[n] = gearFor(obj, team[i].c)) != NONE8) at[n++] = i;
    if (!n) return;
    windowRows(top + n + 3);
    clearRows(top, n + 3);
    text("WHO PUTS IT ON?", 5, top);
    for (i = 0; i < n; i++) text(CRE(&team[at[i]])->name, 5, top + 1 + i);
    text("NOBODY", 5, top + 1 + n);
    i = pickRow(top + 1, n + 1, 0, 1);
    if (i < n) putOn(at[i], g[i]);
    else if (i != NONE8) for (g[0] = 0; g[0] < TEAM * 3; g[0]++) {
        u8 *w = &wear[g[0] / 3][g[0] % 3];
        if (*w && g_gear[*w - 1].obj == obj) *w = 0;
    }
    joyNew = 0;
}

/* ---- in the cartridge memory ---- */

typedef struct { u32 magic; u16 game; u8 restN, pad; Member rest[REST]; u8 wear[TEAM][3]; u16 sum; } PartySave;
static PartySave partySave;

static u16 partySum(void)
{
    const u8 *p = (const u8*)&partySave;
    u16 t = 0x5A17, i;
    for (i = 0; i < sizeof(partySave) - 2; i++) t = (t << 1 | t >> 15) ^ p[i];
    return t;
}

static void saveParty(void)
{
    const u8 *p = (const u8*)&partySave;
    u16 i;
    if (!g_fight.on) return;
    partySave.magic = 0x50415254; partySave.game = g_cfg.id; partySave.restN = restN; partySave.pad = 0;
    memcpy(partySave.rest, rest, sizeof(rest)); memcpy(partySave.wear, wear, sizeof(wear));
    partySave.sum = partySum();
    SRAM_enable();
    for (i = 0; i < sizeof(partySave); i++) SRAM_writeByte(PARTY_AT + i, p[i]);
    SRAM_disable();
}

static void loadParty(void)                     /* a game saved before this had a rest: nobody there, nothing on */
{
    u8 *p = (u8*)&partySave, s;
    u16 i;
    if (!g_fight.on) return;
    restN = 0; memset(wear, 0, sizeof(wear));
    SRAM_enableRO();
    for (i = 0; i < sizeof(partySave); i++) p[i] = SRAM_readByte(PARTY_AT + i);
    SRAM_disable();
    if (partySave.magic != 0x50415254 || partySave.game != g_cfg.id || partySave.sum != partySum()) return;
    restN = min(partySave.restN, g_fight.rest);
    memcpy(rest, partySave.rest, sizeof(rest));
    for (i = 0; i < TEAM; i++) for (s = 0; s < 3; s++) if (partySave.wear[i][s] <= g_fight.gearCount) wear[i][s] = partySave.wear[i][s];
}
