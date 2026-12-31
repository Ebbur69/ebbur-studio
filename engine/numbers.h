/* The maker's own numbers: up to eight, with names in the editor (project "numbers"). Rules set, add to and look at them,
   the status bar can show them (hudown.h, P_NUMBER), and they are saved with the game. */
#define NUMS 8
#define NUM_TOP 60000
#define NUMS_AT 2112                            /* in the cartridge memory, after MORE_AT (explore.h) */
static u16 nums[NUMS], everySecond;
static u8 everyTick;                            /* frames, for rules that happen every so many seconds */

static void numbersNew(void) { memcpy(nums, g_numStart, sizeof(nums)); }

static void numbersLevel(u8 same)               /* same: still the same place, only through a door */
{
    u8 i;
    everyTick = 0; everySecond = 0;
    if (!same) for (i = 0; i < NUMS; i++) if (g_numLevel >> i & 1) nums[i] = g_numStart[i];
}

static void numberAct(u8 act, u8 i, u16 n)
{
    u16 *p = &nums[i & (NUMS - 1)];
    if (act == A_NSET) *p = n;
    else if (act == A_NADD) *p = n > NUM_TOP - *p ? NUM_TOP : *p + n;
    else *p -= min(*p, n);
    hudDirty = 1;
}

/* the extra condition of a rule */
static u8 numberFits(const Rule *q)
{
    u16 v = nums[q->num & (NUMS - 1)];
    return !q->test || (q->test == 1 ? v >= q->than : q->test == 2 ? v < q->than : v == q->than);
}

static u8 everyStep(void)                       /* 1 in the frame where a new second begins */
{
    if (++everyTick < 60) return 0;
    everyTick = 0; everySecond++;
    return 1;
}

typedef struct { u32 magic; u16 game; u16 v[NUMS]; u16 sum; } NumSave;
static u16 numSum(const NumSave *s)
{
    u16 i, t = 0x3C5A;
    for (i = 0; i < NUMS; i++) t = (t << 1 | t >> 15) ^ s->v[i];
    return t;
}
static void saveNumbers(void)
{
    NumSave s;
    const u8 *p = (const u8*)&s;
    u16 i;
    s.magic = 0x4E554D53; s.game = g_cfg.id; memcpy(s.v, nums, sizeof(nums)); s.sum = numSum(&s);
    SRAM_enable();
    for (i = 0; i < sizeof(s); i++) SRAM_writeByte(NUMS_AT + i, p[i]);
    SRAM_disable();
}
static void loadNumbers(void)                   /* a game saved before there were numbers keeps the first values */
{
    NumSave s;
    u8 *p = (u8*)&s;
    u16 i;
    SRAM_enableRO();
    for (i = 0; i < sizeof(s); i++) p[i] = SRAM_readByte(NUMS_AT + i);
    SRAM_disable();
    if (s.magic == 0x4E554D53 && s.game == g_cfg.id && s.sum == numSum(&s)) memcpy(nums, s.v, sizeof(nums));
}
