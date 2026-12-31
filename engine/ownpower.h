/* Part of engine.c. Power-ups of the game's own: other speed, jump and weight, abilities, shots, protection and another
   look for the hero, for a time, until the player is hurt or as long as the level lasts. */

static u8 ownShot(void)                         /* the thing whose shots the hero fires, NONE8 = the hero's own */
{
    return air.own && (g_objs[air.own - 1].flags & F_SHOOTS) ? air.own - 1 : NONE8;
}

static u8 ownLook(u8 sprite)                    /* 0 = there is no room for it here */
{
    if (air.ball || air.mount || player.sprite == sprite) return 1;     /* it shows when the hero stands up or gets off */
    return changeShape(sprite);
}

static u8 ownOver(u8 force)                     /* the power ends; 0 = not yet, the hero is where only the other look fits */
{
    u8 was = air.own, look;
    if (!was) return 1;
    look = OWNP(was)->look;
    air.own = 0;
    if (look != NONE8 && player.sprite == look && !ownLook(DEF(&player)->sprite)) {
        if (!force) { air.own = was; return 0; }
        player.y += FX(SPR(&player)->by + SPR(&player)->bh);      /* the feet stay where they are */
        player.sprite = DEF(&player)->sprite;
        player.y -= FX(SPR(&player)->by + SPR(&player)->bh);
        player.anim = player.frame = player.tick = 0;
    }
    return 1;
}

static u8 ownHit(void)                          /* the player is hurt; 1 = the power takes it */
{
    const OwnPower *p = OWNP(air.own);
    u8 shield = p->flags & OP_SHIELD;
    if (!shield && p->ends != END_HIT) return 0;
    effect(bodyX(), bodyY());
    ownOver(1);
    if (!shield) return 0;
    player.inv = g_cfg.safe;
    play_sound(g_cfg.sndHurt);
    pocketDrop();
    return 1;
}

static void ownTake(const ObjDef *d)
{
    const OwnPower *p = &g_powers[d->plan];
    u8 n = d - g_objs + 1;
    if (p->heal) heal_player(p->heal);
    if (p->ends == END_NOW) return;
    if (air.own && air.own != n) ownOver(1);
    air.own = n;
    air.ownT = d->rate * 60;
}

/* the figure as the power makes it */
static const ObjDef *ownPower(const ObjDef *d)
{
    static ObjDef own;
    const OwnPower *p = OWNP(air.own);
    const ObjDef *o = &g_objs[air.own - 1];
    if (player.dying) return d;
    if (p->ends == END_TIME) {
        if (air.ownT) air.ownT--;
        if (!air.ownT && ownOver(0)) return d;
        if (air.ownT == 120 || air.ownT == 60) play_sound(g_cfg.sndSelect);
    }
    if (p->look != NONE8 && player.sprite != p->look && !road && lv->mode != MODE_RACE && spriteAttr[p->look]
        && !air.ball && !air.mount && ((game.frames & 15) == 0 || air.ownT == o->rate * 60 - 1)) {
        if (ownLook(p->look)) effect(bodyX(), bodyY());
    }
    own = *d;
    own.speed = mulsw(d->speed, p->speed) >> 8;
    own.jump = mulsw(d->jump, p->jump) >> 8;
    if (d->flags & F_MOMENTUM) own.pickUp = min(max(mulsw(d->pickUp, p->speed) >> 8, 1), 255);
    own.flags |= o->flags;
    if (o->flags & F_SHOOTS) {
        own.flags &= ~F_NEEDSWEAPON;
        own.rate = p->rate;
        own.trick &= ~1;                        /* the shots take the place of the blade */
    }
    gravP = max(mulsw(gravP, p->grav) >> 8, 1);
    return &own;
}
