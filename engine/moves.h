/* Extra moves: jumping between walls and swinging from a hook. Also rain, snow and choosing a figure. */

static void effect(s16 x, s16 y);
static s16 bodyX(void), bodyY(void);

static u8 grips(s16 x, s16 y)                   /* something the hook can hold on to */
{
    u8 t = tileType(x >> 4, y >> 4);
    return t == TT_SOLID || t == TT_ONEWAY || (t >= TT_SLOPE && solidPix(x, y));
}

static u16 root(u32 v)
{
    u32 r = 0, bit = 1UL << 24;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; } else r >>= 1;
        bit >>= 2;
    }
    return r;
}

/* Pressing towards a wall in the air slows the fall. */
static void wallTouch(const ObjDef *d, s8 dir)
{
    if (!((d->flags | powers) & F_WALLJUMP) || player.ground) return;
    air.wall = 7; air.away = -dir;
    if (player.vy > 256) player.vy = 256;
}

/* Flying. The jet only pushes: gravity and walls work as usual. The airship moves on its own; 1 = nothing else moves the player. */
#define FUEL 110
#define GAS  540
static u8 balloonHits(s16 dx, s16 dy)            /* the balloon is bigger than the figure in it */
{
    u8 hit;
    bothSides = !dx;                            /* the whole roof of a loop is hard, but its sides can be flown through */
    hit = solidPix(bodyX() + dx, bodyY() + dy);
    bothSides = 0;
    return hit;
}

static u8 flyStep(const ObjDef *d, u8 *jump)
{
    u16 held = BUTTON_A | BUTTON_C | ((d->flags & (F_SHOOTS | F_MOMENTUM)) == F_MOMENTUM ? BUTTON_B : 0);
    s16 want = 0, rise;
    s32 oldX = player.x, oldY = player.y;
    u8 inside;
    if (player.ground || player.ride != NONE8 || climbing) { air.jet = air.blimp = 0; air.fuel = FUEL; air.gas = GAS; return 0; }
    if (!air.blimp) {
        if ((d->flags & F_BLIMP) && (joyNew & BUTTON_UP) && air.gas && !onLadder()) {
            air.blimp = 1; air.jet = 0; coyote = 0; jumpBuf = 0;
            effect(bodyX(), bodyY());
            play_sound(g_cfg.sndDoor);
        } else {
            if (!(d->flags & F_JET)) return 0;
            if (*jump && !coyote && air.fuel && !air.wall) {
                *jump = 0; air.jet = 1; rolling = 0; player.wave = 0;
                if (player.vy > 0) player.vy >>= 1;
                play_sound(g_cfg.sndShoot);
            }
            if (air.jet) {
                if (!(joy & held) || !air.fuel) air.jet = 0;
                else {
                    air.fuel--;
                    if (bodyY() < 44) { if (player.vy < 0) player.vy >>= 1; }       /* not out of the picture */
                    else if (player.vy > -640) player.vy -= gravP + 36;
                }
            }
            return 0;
        }
    }
    if (*jump || !--air.gas) {                      /* back to its own shape, with a little hop */
        air.blimp = 0; *jump = 0; air.gas = 0;
        player.vy = -700;
        effect(bodyX(), bodyY());
        play_sound(g_cfg.sndJump);
        return 0;
    }
    if (joy & BUTTON_LEFT) { want = -384; player.left = 1; }
    if (joy & BUTTON_RIGHT) { want = 384; player.left = 0; }
    rise = (joy & BUTTON_UP) ? -300 : (joy & BUTTON_DOWN) ? 300 : (game.frames & 32) ? 40 : -40;
    inside = balloonHits(0, -20) | (balloonHits(player.vx < 0 ? -20 : 20, -4) << 1);     /* blown up in a narrow place: let it out */
    if (rise < 0 && bodyY() < 52) rise = 0;
    if (bodyY() < 40) rise = 200;
    if ((inside & 1) && rise < 300) rise = 300;                         /* under a sloping roof: slide down along it */
    player.vx += clamp(want - player.vx, -24, 24);
    player.vy += clamp(rise - player.vy, -40, (inside & 1) ? 400 : 40);
    if (moveX(&player, player.vx)) player.vx = 0;
    if (moveY(&player, player.vy)) {
        if (player.vy > 0 && (joy & BUTTON_DOWN)) { air.blimp = 0; player.ground = 1; }
        player.vy = 0;
    }
    if (player.vy < 0 && !(inside & 1) && balloonHits(0, -20)) { player.y = oldY; player.vy = 0; }
    if (player.vx && !(inside & 2) && balloonHits(player.vx < 0 ? -20 : 20, -4)) { player.x = oldX; player.vx = 0; }
    playerShoot(d, BUTTON_B);
    if (player.act) player.act--;
    setAnim(&player, AN_BLIMP);
    if (air.gas > 90 || (air.gas & 8)) animate(&player);        /* the propeller stutters when the gas runs out */
    return 1;
}

static u8 wallJump(const ObjDef *d, u8 jump)
{
    if (player.ground) air.wall = 0;
    if (!air.wall) return 0;
    air.wall--;
    if (!jump) return 0;
    player.vy = d->jump;
    player.vx = max(d->speed, 640);
    if (air.away < 0) player.vx = -player.vx;
    player.left = air.away < 0;
    player.wave = 0;
    air.wall = 0; air.lock = 10; jumpBuf = 0; coyote = 0;
    play_sound(g_cfg.sndJump);
    return 1;
}

/* C throws the hook. Left and right swing, up and down climb, A lets go with a jump. */
static u8 hookStep(const ObjDef *d)
{
    const SpriteDef *s = SPR(&player);
    s16 ox = s->bx + (s->bw >> 1), oy = s->h >> 1, dx, dy, far;
    u16 dist;
    if (armsStep(d)) return 1;
    if (!((d->flags | powers) & F_HOOK)) return 0;
    if (!air.hook) {
        if (!(joyNew & BUTTON_C) || (gear >> X_MISSILE & 1 && !(joy & BUTTON_UP))) return 0;
        air.hook = 1; air.x = PX(player.x) + ox; air.y = PX(player.y) + oy;
        air.dx = (joy & BUTTON_UP) && !(joy & (BUTTON_LEFT | BUTTON_RIGHT)) ? 0 : player.left ? -7 : 7;
        air.dy = air.dx ? -8 : -10;
        play_sound(g_cfg.sndShoot);
        return 0;
    }
    if (air.hook == 1) {
        air.x += air.dx; air.y += air.dy;
        dx = air.x - PX(player.x) - ox; dy = air.y - PX(player.y) - oy;
        if (air.y > 0 && grips(air.x, air.y)) {
            air.hook = 2; air.reel = 10; climbing = 0;
            air.len = root((s32)dx * dx + (s32)dy * dy);
            play_sound(g_cfg.sndHit);
        } else if (abs(dx) > 130 || abs(dy) > 130 || air.y <= 0) air.hook = 0;
        return 0;
    }
    if (joyNew & (BUTTON_A | BUTTON_C)) {
        air.hook = 0;
        if (joyNew & BUTTON_A) { player.vy = min(player.vy, 0) + (d->jump >> 1) + (d->jump >> 2); play_sound(g_cfg.sndJump); player.wave = 1; }
        joyNew &= ~(BUTTON_A | BUTTON_C);
        airJumps = 1;
        return 0;
    }
    if (air.reel) { air.reel--; if (air.len > 28) air.len -= 3; }
    if ((joy & BUTTON_UP) && air.len > 24) air.len -= 2;
    if ((joy & BUTTON_DOWN) && air.len < 130 && !player.ground) air.len += 2;
    if (joy & BUTTON_LEFT) { player.vx -= 20; player.left = 1; }
    if (joy & BUTTON_RIGHT) { player.vx += 20; player.left = 0; }
    player.vx -= player.vx / (player.ground ? 8 : 100);
    player.vy += gravP;
    dx = (player.x + player.vx + FX(ox) - FX(air.x)) >> 4;         /* sixteenths of a pixel */
    dy = (player.y + player.vy + FX(oy) - FX(air.y)) >> 4;
    dist = root((s32)dx * dx + (s32)dy * dy);
    far = air.len << 4;
    if (dist > far) {
        s32 out = ((s32)player.vx * dx + (s32)player.vy * dy) / dist;
        if (out > 0) { player.vx -= out * dx / dist; player.vy -= out * dy / dist; }
        dx = (s32)dx * far / dist; dy = (s32)dy * far / dist;
    }
    player.vx = clamp(player.vx, -1500, 1500); player.vy = clamp(player.vy, -1500, 1500);
    dx = clamp((s32)(FX(air.x - ox) + ((s32)dx << 4) - player.x), -2000, 2000);
    dy = clamp((s32)(FX(air.y - oy) + ((s32)dy << 4) - player.y), -2000, 2000);
    if (moveX(&player, dx)) player.vx = -(player.vx >> 2);
    player.ground = 0; player.ride = NONE8;
    if (moveY(&player, dy)) { player.ground = dy > 0; player.vy = 0; }
    playerShoot(d, BUTTON_B);
    setAnim(&player, s->len[AN_HANG] ? AN_HANG : AN_JUMP);
    animate(&player);
    if (PX(player.y) > (s16)(lv->h << 4)) fellOut();
    return 1;
}

/* ------------------------------------------------------------ drawn over everything */
#define EXTRA_TILE (TILE_USER_INDEX + 6)        /* rope, hook, two for the weather */

static u16 drawRope(u16 n, const Actor *a, const Air *r)
{
    s16 x, y, dx, dy, i, steps;
    if (!r->hook || !a->on || a->hidden) return n;
    x = midX(a); y = PX(a->y) + (SPR(a)->h >> 1);
    dx = r->x - x; dy = r->y - y;
    steps = divs(max(abs(dx), abs(dy)), 9) + 1;
    x += 124 - camX; y += 124 - camY + HUD_H;
    for (i = steps; i > 0 && n < 80; i--, n++) {
        VDPSprite *q = &vdpSpriteCache[n];
        q->x = x + divs(dx * i, steps); q->y = y + divs(dy * i, steps);
        q->size_link = SPRITE_SIZE(1, 1) << 8 | (n + 1);
        q->attribut = TILE_ATTR_FULL(PAL0, 1, 0, dx < 0, EXTRA_TILE + (i == steps));
    }
    return n;
}

#define DROPS 26
static struct { s16 x, y; } drops[DROPS];
static s16 rainX, rainY;
static u16 rainT;

static void weatherInit(void)
{
    u16 i;
    for (i = 0; i < DROPS; i++) { drops[i].x = random() % 336; drops[i].y = random() % 216; }
    rainX = camX; rainY = camY; rainT = 0;
}

static u16 drawWeather(u16 n)
{
    static const u8 many[5] = { 0, 20, 22, 9, DROPS };
    u8 kind = lv->weather, i, size = kind == 1 || kind == 4 ? SPRITE_SIZE(1, 2) : SPRITE_SIZE(1, 1);
    s16 mx = camX - rainX, my = camY - rainY;
    if (!kind) return n;
    rainX = camX; rainY = camY;
    rainT++;
    if (kind == 4) {                            /* lightning */
        u16 t = rainT % 420;
        if (t == 300 || t == 308) PAL_setColor(0, 0xEEE);
        else if (t == 303 || t == 313) PAL_setColor(0, palBuf[0]);
    }
    for (i = 0; i < many[kind] && n < 80; i++) {
        s16 x = drops[i].x - mx, y = drops[i].y - my;
        u16 attr = TILE_ATTR_FULL(PAL0, 1, 0, 0, EXTRA_TILE + 2);
        if (kind == 1) { x -= 2; y += 9 + (i & 1); }
        else if (kind == 4) { x -= 5; y += 11 + (i & 1); }
        else if (kind == 2) {
            y += 1 + ((i & 1) && (rainT & 1));
            if ((u8)(rainT + i * 7) & 32) x += rainT & 1; else x -= rainT & 1;
            attr += i & 1;
        } else {
            y += 1; x -= ((u8)(rainT + i * 11) & 32) ? 2 : 0;
            attr += ((rainT >> 3) + i) & 1;
            if (((rainT >> 4) + i) & 1) attr |= TILE_ATTR_HFLIP_MASK;
        }
        while (x < -8) x += 336;
        while (x >= 328) x -= 336;
        while (y < -8) y += 216;
        while (y >= 208) y -= 216;
        drops[i].x = x; drops[i].y = y;
        vdpSpriteCache[n].x = x + 128; vdpSpriteCache[n].y = y + 128 + HUD_H;
        vdpSpriteCache[n].size_link = size << 8 | (n + 1);
        vdpSpriteCache[n].attribut = attr;
        n++;
    }
    return n;
}
