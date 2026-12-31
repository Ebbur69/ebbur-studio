/* The bag, the shop, questions with answers, and scenes that play by themselves. */

/* powers: what the things in the bag let the player do */
static u8 lookAt;                               /* scenes: what the camera follows, dark screen; hurry = Start was pressed */

u8 has_item(u8 obj) { return obj < 104 && (items[obj >> 3] >> (obj & 7) & 1); }

static void bagChanged(void)
{
    u8 i;
    powers = gear = 0;
    for (i = 0; i < g_objCount && i < 104; i++) if (has_item(i)) { powers |= g_objs[i].flags; learnGear(i); }
    if (powers & F_SHOOTS) game.weapon = 1;
    powers &= F_DOUBLEJUMP | F_WALLJUMP | F_HOOK;
    hudDirty = 1;
}

static u8 rewarding;
static void collected(u8 obj, const ObjDef *d)          /* counts it, and gives what it gives at every so many */
{
    u16 *p = purse(obj), was = *p;
    if (p == &game.coins) add_coins(d->need); else *p = min(was + d->need, 999);
    if (d->rate <= 1 || divu(*p, d->rate) > divu(was, d->rate)) {
        u16 n = d->hp;
        switch (d->trick) {
        case G_HEAL: heal_player(n); break;
        case G_LIFE: game.lives = min(game.lives + n, 99); play_sound(g_cfg.sndGoal); break;
        case G_TIME: game.seconds -= min(game.seconds, n); break;
        case G_KEY: game.keys = min(game.keys + n, 99); break;
        case G_SHIELD: air.shield = 1; break;
        case G_STAR: air.star = n * 60; break;
        case G_SHOES: air.shoes = n * 60; break;
        case G_WEAPON: game.weapon = 1; break;
        default: collectTank(d->trick, n);
        }
        if (d->drop != NONE8 && !rewarding) { rewarding = 1; give_item(d->drop); rewarding = 0; }
    }
    on_collect(obj);
}

/* Works for everything that can be picked up. 0 = the player has no use for it. */
u8 give_item(u8 obj)
{
    const ObjDef *d = &g_objs[obj];
    switch (d->kind) {
    case K_ITEM: if (has_item(obj) || obj >= 104) return 0; items[obj >> 3] |= 1 << (obj & 7); bagChanged(); gearGot(obj);
        if (d->trick == X_MISSILE) collectTank(G_MOREAMMO, d->hp);
        break;
    case K_COLLECT: collected(obj, d); break;
    case K_POWER: usePower(d); break;
    case K_KEY: game.keys = min(game.keys + 1, 99); break;
    case K_HEART: if (game.hp >= game.maxHp && more.reserve >= more.maxReserve) return 0; heal_player(d->hp ? d->hp : 1); break;
    case K_LIFE: if (game.lives >= 99) return 0; game.lives++; break;
    case K_WEAPON: if (game.weapon) return 0; game.weapon = 1; break;
    default: return 0;
    }
    hudDirty = 1;
    return 1;
}

void take_item(u8 obj)
{
    if (!has_item(obj)) return;
    if (g_objs[obj].flags & F_SHOOTS) game.weapon = 0;
    items[obj >> 3] &= ~(1 << (obj & 7));
    bagChanged();
}

static void clearRows(u16 from, u16 n) { fillRows(from, n); }

/* Up and down move the arrow. 255 = B was pressed, when that is allowed. */
static void (*rowSeen)(u8 at);                   /* told which row is marked */
static u8 pickRow(u16 top, u8 n, u8 at, u8 canLeave)
{
    for (;;) {
        text(">", 3, top + at);
        if (rowSeen) rowSeen(at);
        do frame(); while (!joyNew);
        text(" ", 3, top + at);
        if (joyNew & BUTTON_UP) { at = at ? at - 1 : n - 1; play_sound(g_cfg.sndSelect); }
        if (joyNew & BUTTON_DOWN) { at = at + 1 < n ? at + 1 : 0; play_sound(g_cfg.sndSelect); }
        if (canLeave && (joyNew & (BUTTON_B | BUTTON_START))) return NONE8;
        if (joyNew & (BUTTON_A | BUTTON_C | (canLeave ? 0 : BUTTON_START))) return at;
    }
}

static void shortName(const char *s, u16 room, u16 x, u16 y)
{
    char b[20]; u8 i;
    for (i = 0; i < room && s[i]; i++) b[i] = s[i];
    b[i] = 0; text(b, x, y);
}

static void showBag(u8 top)                     /* on the pause screen */
{
    u8 i, n = 0;
    for (i = 0; i < g_objCount && i < 104 && n < 16; i++) if (has_item(i)) {
        if (!(n & 1)) { windowRows(top + 2 + (n >> 1)); clearRows(top + (n >> 1), 2); }
        text(g_objs[i].name, n & 1 ? 22 : 4, top + (n >> 1));
        n++;
    }
    for (i = 0; i < g_objCount && i < 104 && n < 16; i++) if (got[i]) {         /* and what was collected */
        u16 x = n & 1 ? 22 : 4;
        if (!(n & 1)) { windowRows(top + 2 + (n >> 1)); clearRows(top + (n >> 1), 2); }
        number(got[i], 3, x, top + (n >> 1));
        shortName(g_objs[i].name, 13, x + 4, top + (n >> 1));
        n++;
    }
}

static const ObjDef *shopOf;
static void shopRow(u8 at) { shopHelp(shopOf->wares[at].obj, shopOf->wareCount + 8); }

static void shop(Actor *a, const ObjDef *d)
{
    u8 i, at = 0, n = d->wareCount, help = 0, cur = n ? d->wares[0].pad : NONE8;      /* what it is paid with */
    u16 *p = purse(cur);
    const char *coin = cur < g_objCount ? g_objs[cur].name : g_cfg.coin;
    if (a->text != NONE16) show_message(g_texts[a->text]);
    if (!n) return;
    for (i = 0; i < n; i++) if (shopGear(d->wares[i].obj) != NONE8) help = 5;      /* weapons and armour: what they do, and for whom */
    shopOf = d;
again:
    windowRows(n + 8 + help);
    clearRows(2, n + 6 + help);
    text(d->name, 5, 3);
    for (i = 0; i < 12 && coin[i]; i++);
    shortName(coin, 12, 32 - i, 3);
    text("A BUY   B LEAVE", 5, n + 6);
    for (;;) {
        number(*p, 3, 33, 3);
        for (i = 0; i < n; i++) {
            const Ware *w = &d->wares[i];
            text(g_objs[w->obj].name, 5, 5 + i);
            if (has_item(w->obj)) text("YOURS", 31, 5 + i); else number(w->price, 3, 33, 5 + i);
        }
        if (help) rowSeen = shopRow;
        at = pickRow(5, n, at, 1);
        rowSeen = 0;
        if (at == NONE8) break;
        clearRows(n + 6, 1);
        if (has_item(d->wares[at].obj)) text("YOU ALREADY HAVE IT", 5, n + 6);
        else if (*p < d->wares[at].price) { text("NOT ENOUGH", 5, n + 6); shortName(coin, 16, 16, n + 6); play_sound(g_cfg.sndHurt); }
        else if (!give_item(d->wares[at].obj)) text("YOU DO NOT NEED IT NOW", 5, n + 6);
        else {
            *p -= min(*p, d->wares[at].price);
            text("THANK YOU!      B LEAVE", 5, n + 6);
            play_sound(d->sound != NONE8 ? d->sound : g_cfg.sndDoor);
            if (help && (g_fight.worn & 1) && shopGear(d->wares[at].obj) != NONE8) { shopWear(d->wares[at].obj, n + 8); goto again; }
        }
    }
    windowRows(2);
    drawHud();
    joyNew = 0;
}

/* The answers come after the question: each with its own actions behind it. */
static u8 ask(const RuleAct *q)
{
    const RuleAct *a = q + 1;
    u8 i, at;
    if (hudDirty) drawHud();
    say(g_texts[q->n], 1);
    windowRows(9 + q->obj);
    clearRows(7, q->obj + 2);
    for (i = 0; i < q->obj; i++) { text(g_texts[a->n], 5, 7 + i); a += a->obj + 1; }
    at = pickRow(7, q->obj, 0, 0);
    play_sound(g_cfg.sndSelect);
    windowRows(2);
    joyNew = 0;
    return at;
}

/* ------------------------------------------------------------ scenes */
static u8 freeCamera(void) { return lv->mode == MODE_PLATFORM || lv->mode == MODE_TOPDOWN || lv->mode == MODE_BRAWL || lv->mode == MODE_MAP; }

static u8 pan(s16 step)                         /* 1 = the camera has arrived */
{
    const Actor *a = &actors[lookAt];
    s16 tx = clamp(PX(a->x) + (SPR(a)->w >> 1) - VIEW_W / 2, 0, maxCamX), ty = clamp(PX(a->y) + (SPR(a)->h >> 1) - VIEW_H / 2 - 8, 0, maxCamY);
    if (!lookAt && !lv->camera && lv->mode == MODE_PLATFORM) tx = clamp(tx + (player.left ? -24 : 24), 0, maxCamX);
    if (!lookAt && lv->camera == 1) { s16 x = camX, y = camY; moveCamera(1); tx = camX; ty = camY; camX = x; camY = y; }
    camX += clamp(tx - camX, -step, step);
    camY += clamp(ty - camY, -step, step);
    return camX == tx && camY == ty;
}

static void sceneFrame(void)                    /* the world stands still, but is alive */
{
    u8 i;
    if (hurry) return;
    frame();
    if (joyNew & BUTTON_START) hurry = 1;
    wake(0);
    for (i = 0; i < listN; i++) if (actors[list[i]].on) animate(&actors[list[i]]);
    if (freeCamera() && lookAt != NONE8) pan(5);
    stream();
    setScroll();
    drawSprites();
    if (hudDirty) drawHud();
}

static void look(u8 obj)
{
    u8 i, t = 250;
    if (!freeCamera()) return;
    lookAt = 0;
    if (obj != NONE8) for (i = 1; i < FIRST_SHOT; i++) if (actors[i].on && actors[i].obj == obj) { lookAt = i; break; }
    while (--t && !hurry && !pan(0)) sceneFrame();
    if (hurry) { pan(32000); stream(); }
}

static void walkTo(u8 obj, s8 dx, s8 dy)
{
    u8 i, axis, first = obj == NONE8 ? 0 : 1, last = obj == NONE8 ? 1 : FIRST_SHOT;
    s16 step = clamp(obj == NONE8 ? DEF(&player)->speed : abs(g_objs[obj].speed), 192, 768);
    for (axis = 0; axis < 2; axis++) {
        s32 left = FX((s16)(axis ? dy : dx) << 4);
        while (left) {
            s16 v = left > step ? step : left < -step ? -step : left;
            for (i = first; i < last; i++) {
                Actor *a = &actors[i];
                if (!a->on || (obj != NONE8 && a->obj != obj)) continue;
                if (axis) { a->y += v; if (lv->mode != MODE_PLATFORM) a->face = v < 0 ? 1 : 2; }
                else { a->x += v; a->left = v < 0; a->face = 0; }
                setAnim(a, a->face ? a->face + AN_UP - 1 : AN_WALK);
            }
            left -= v;
            sceneFrame();
        }
    }
    for (i = first; i < last; i++) {
        Actor *a = &actors[i];
        if (!a->on || (obj != NONE8 && a->obj != obj)) continue;
        if (i) { a->homeX = PX(a->x); a->homeY = PX(a->y); }
        else { a->vx = a->vy = 0; gsp = 0; }
        setAnim(a, AN_STAND);
    }
}

static void curtain(u8 up)
{
    if (faded == !up) return;
    if (up) { setScroll(); drawSprites(); frame(); fadeIn(); } else fadeOut();
    faded = !up;
}

static void story(const char *s)                /* white text on black, page by page */
{
    static u16 keep[64];
    char page[160];
    curtain(0);
    memcpy(keep, palBuf, sizeof(keep));
    do {
        u16 n = 0, rows = 1;
        while (*s && *s != '\f') { if (*s == '\n') rows++; if (n < sizeof(page) - 1) page[n++] = *s; s++; }
        page[n] = 0;
        blackScreen();
        lines(page, 13 - (rows >> 1));
        fadeIn();
        n = 0;
        do { text((n++ & 16) ? " " : ">", 37, 25); frame(); } while (!(joyNew & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)));
        fadeOut();
    } while (*s++);
    memcpy(palBuf, keep, sizeof(keep));
    clearWindow();
    drawHud();
    windowRows(2);
    drawSprites();
    joyNew = 0;
}

static void sceneEnd(void)                      /* after the last action of a rule */
{
    if (nextState != ST_PLAY) { lookAt = NONE8; return; }
    if (lookAt != NONE8 && lookAt) look(NONE8);
    lookAt = NONE8;
    hurry = 0;
    curtain(1);
}
