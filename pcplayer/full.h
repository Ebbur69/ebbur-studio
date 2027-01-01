/* Full colours: shows patterns the way they were drawn, before their colours were fitted into the console's 64.
   The list comes from app/fullcolor.py. Every pattern in video memory remembers which one in the ROM it is a copy of. */
#define PICTURE 0x80000000u                         /* a pattern of g_spriteTiles, not of g_tiles */
#define NONE 0xFFFFFFFFu
typedef struct { u32 lv, wet, levels, levelSize, tiles, tileCount, figures, figureCount, palCount, patCount, levelCount; } FullHead;
typedef struct { u32 key, hw, pal, pat; } FullEntry;
static struct {
    FullHead h; const u32 (*pals)[16]; const u8 (*pats)[32];
    const u8 *level[256]; u16 *find[2][4];         /* for the level that is on: pattern and palette to entry + 1 */
    const FullEntry *seen; const u8 *base; int now, on, ready;
    u32 tag[2048], row[4][16][3]; u16 mul[64][3]; short add[64][3]; u32 sky;
} full;

static void fullOff(void) { full.on = 0; full.now = -1; memset(full.tag, 0xFF, sizeof full.tag); }

/* 1 = the list is whole and fits the ROM */
static int fullLoad(const u8 *d, u32 size)
{
    u32 at = sizeof(FullHead), i, k; FullHead *h = &full.h;
    full.ready = 0; fullOff();
    if (size < at) return 0;
    memcpy(h, d, at);
    if (h->levelCount > 256 || h->tileCount > 0x20000 || h->figureCount > 0x20000 || h->palCount > 0x10000 || h->patCount > 0x40000) return 0;
    if (h->tiles + h->tileCount * 32 > romSize || h->figures + h->figureCount * 32 > romSize || !h->levelSize) return 0;
    if (at + (u32)h->palCount * 64 + h->patCount * 32 > size) return 0;
    full.pals = (const void *)(d + at); at += h->palCount * 64;
    full.pats = (const void *)(d + at); at += h->patCount * 32;
    for (i = 0; i < h->levelCount; i++)
    {
        u32 n; const FullEntry *e;
        if (at + 136 > size) return 0;
        full.level[i] = d + at; memcpy(&n, d + at + 4, 4); at += 136;
        if (n > (size - at) / sizeof(FullEntry)) return 0;
        for (e = (const void *)(d + at), k = 0; k < n; k++, e++)
            if ((e->key & ~PICTURE) >= (e->key & PICTURE ? h->figureCount : h->tileCount) || e->hw > 3 || e->pal >= h->palCount || e->pat >= h->patCount || n > 0xFFFE) return 0;
        at += n * sizeof(FullEntry);
    }
    for (i = 0; i < 4; i++)
    {
        free(full.find[0][i]); free(full.find[1][i]);
        full.find[0][i] = calloc(h->tileCount + 1, 2); full.find[1][i] = calloc(h->figureCount + 1, 2);
        if (!full.find[0][i] || !full.find[1][i]) return 0;
    }
    return full.ready = 1;
}

/* a word of video memory was written; from: where in the ROM it was copied from, or NONE */
static void fullTag(u32 to, u32 from)
{
    u32 t = to >> 5 & 2047, id = NONE;
    if (from != NONE)
    {
        if (from - full.h.tiles < full.h.tileCount * 32) id = (from - full.h.tiles) >> 5, from -= full.h.tiles;
        else if (from - full.h.figures < full.h.figureCount * 32) id = (from - full.h.figures) >> 5 | PICTURE, from -= full.h.figures;
        if (id != NONE && ((from ^ to) & 31)) id = NONE;
    }
    if (!(to & 30) || full.tag[t] != id) full.tag[t] = (to & 30) ? NONE : id;
}

/* once for every line: which level is on, and how the console has changed its colours (night, fading, flashes) */
static void fullLine(void)
{
    u32 a, n = 0, i, k; int at = -1;
    if (!full.ready) return;
    a = (u32)wram[full.h.lv] << 24 | wram[full.h.lv + 1] << 16 | wram[full.h.lv + 2] << 8 | wram[(full.h.lv + 3) & 0xFFFF];
    if (a >= full.h.levels && (a - full.h.levels) % full.h.levelSize == 0 && (a - full.h.levels) / full.h.levelSize < full.h.levelCount) at = (a - full.h.levels) / full.h.levelSize;
    full.on = at >= 0 && !wram[full.h.wet];
    if (!full.on) return;
    if (at != full.now)
    {
        if (full.now >= 0) for (i = 0; i < 4; i++) { memset(full.find[0][i], 0, full.h.tileCount * 2); memset(full.find[1][i], 0, full.h.figureCount * 2); }
        full.now = at; full.base = full.level[at] + 8; memcpy(&n, full.level[at] + 4, 4); memcpy(&full.sky, full.level[at], 4);
        full.seen = (const void *)(full.level[at] + 136);
        for (i = 0; i < n; i++) full.find[full.seen[i].key >> 31][full.seen[i].hw][full.seen[i].key & ~PICTURE] = (u16)(i + 1);
    }
    for (k = 0; k < 4; k++)                         /* each palette: how much of every colour is left, and what was added */
    {
        int c, s; long was[3] = {0}, is[3] = {0};
        for (i = 1; i < 16; i++)
        {
            int b = full.base[(k * 16 + i) * 2] | full.base[(k * 16 + i) * 2 + 1] << 8, v = cram[k * 16 + i];
            for (c = 0; c < 3; c++) { was[c] += b >> (c * 4 + 1) & 7; is[c] += v >> (c * 4 + 1) & 7; }
        }
        for (i = 0; i < 16; i++)
        {
            int b = full.base[(k * 16 + i) * 2] | full.base[(k * 16 + i) * 2 + 1] << 8, v = cram[k * 16 + i];
            for (c = 0; c < 3; c++)
            {
                int x = b >> (c * 4 + 1) & 7, y = v >> (c * 4 + 1) & 7; long p = x, q = y; s = k * 16 + i;
                if (!x) { p = was[c]; q = is[c]; if (q > p) p = q = 1; if (y) { p = 7; q = 7 - y; } }
                if (x && y > x) { full.mul[s][c] = (u16)(256 * (7 - y) / (7 - x)); full.add[s][c] = (short)(255 * (y - x) / (7 - x)); }
                else { full.mul[s][c] = p ? (u16)(256 * q / p) : 256; full.add[s][c] = !x && y ? (short)(255 * y / 7) : 0; }
            }
        }
    }
}

static u32 fullMix(u32 rgb, int c, int light)
{
    u32 out = 0; int k;
    for (k = 0; k < 3; k++)
    {
        int v = (rgb >> (16 - k * 8) & 255) * full.mul[c][k] / 256 + full.add[c][k];
        if (v > 255) v = 255;
        out = out << 8 | (u32)(light == 0 ? v : light == 1 ? v / 2 : 127 + v / 2);
    }
    return out;
}

/* behind everything: the colour of the sky, as long as the level uses it there */
static u32 fullSky(int bg, int light)
{
    int k, b = full.base[bg * 2] | full.base[bg * 2 + 1] << 8;
    for (k = 0; k < 3; k++) if (abs((b >> (k * 4 + 1) & 7) * 255 / 7 - (int)(full.sky >> (16 - k * 8) & 255)) > 20) return shade[light][bg];
    return fullMix(full.sky, bg, light);
}

/* the colour of a dot. t: the pattern in video memory, n: which of its 64 dots, c: the colour the console would use */
static u32 fullDot(int t, int n, int c, int light)
{
    u32 id = full.tag[t & 2047]; int e, dot; const FullEntry *q;
    if (id == NONE || !(e = full.find[id >> 31][c >> 4 & 3][id & ~PICTURE])) return shade[light][c & 63];
    q = &full.seen[e - 1]; dot = full.pats[q->pat][n >> 1] >> (n & 1 ? 0 : 4) & 15;
    return dot ? fullMix(full.pals[q->pal][dot], c & 63, light) : shade[light][c & 63];
}
