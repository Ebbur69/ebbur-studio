/* Keeping the right speed in busy places.
   A step of the game and its picture should be ready before the next screen frame. When they are not, the console would wait
   for the one after that, and everything would move at half the speed. Then the game takes two steps for each picture instead,
   so it only gets a little less smooth. Nothing is different where there is time for everything. */
#define LINES 262                               /* a whole screen frame, with those that are not seen */
#define ENOUGH 250                              /* a step and its picture have to fit in this many */

static u8 paired;                               /* 0 a step and a picture, 1 the first step of two, 2 the second */
static u32 paceFrom, paceVb;                    /* when the work began, and the start of that screen frame */
static u16 paceFirst;                           /* what the first step of two took */

static u32 lineClock(void)
{
    u32 t;
    u16 v;
    do { t = vtimer; v = GET_VCOUNTER; } while (t != vtimer);
    return mulw(t, LINES) + (v >= 224 ? v - 224 : v + LINES - 224);
}

/* the start of a step: waits for the screen, unless this is the second step of two */
static void paceStart(void)
{
    if (paired == 1) {
        paceFirst = lineClock() - paceFrom;
        game.frames++; joyNew = joy2New = 0;
        paired = 2;
        return;
    }
    if (road) { paired = 0; frame(); return; }
    {
        u16 took = lineClock() - paceVb;        /* the last step and its picture */
        u8 slow = (paired == 2 ? (s16)(took - paceFirst) : (s16)took) > ENOUGH;
        if (took > 5 * LINES) slow = 0;         /* something was loaded, or a menu was up */
        frame();
        paceFrom = lineClock(); paceVb = mulw(vtimer, LINES);
        paired = slow;
    }
}
#define NOPICTURE (paired == 1)
