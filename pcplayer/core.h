/* The console as a whole: memory, picture chip, controllers and the order things happen in.
   Written for the PC player of Ebbur Studio. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;
#define W 320
#define H 224
static u8 *rom, wram[0x10000], zram[0x2000], sram[0x10000], sramOn, sramDirty; static u32 romSize;
static u8 vram[0x10000], vreg[32]; static u16 cram[64], vsram[64];
static u32 screen[W * H], shade[3][64]; static int strict;               /* strict: keep the sprite limits of the console */
static u16 vAddr, vHalf; static u8 vCode, vSecond, vFill, vint, hint, overflow; static int line, hCount;
static u8 zbus, zreset_ = 1; static u32 zbank;
static u16 pads[2]; static u8 th[2], thN[2], ctl[2]; static int thLine[2], lines;
static int SPEED = 900;                                                  /* work for the main processor in one line when not strict; 488 = the console */
static u32 vFrom = 0xFFFFFFFFu;                                          /* where in the ROM the word being copied comes from */
static u32 dotA[W], dotB[W], dotS[W];                                    /* the pattern << 6 | which dot in it, for full colours */
static int lineMask;                                                     /* how far into the line, 0..3419 */
#include "sound.h"
#include "m68k.h"
#include "z80.h"

/* ---- controllers: bits of pads are up down left right B C A start Z Y X mode ---- */
static u8 padRead(int p)
{
    u16 k = pads[p]; u8 v = 0;
    if (lines - thLine[p] > 25) thN[p] = 0;
    if (th[p])
    {
        if (thN[p] == 3) v = (k >> 8 & 15) | (k & 0x30);
        else v = k & 0x3F;
        return (~v & 0x3F) | 0x40;
    }
    v = (k >> 6 & 3) << 4;
    if (thN[p] == 3) return (~v & 0x30);
    if (thN[p] == 4) return (~v & 0x30) | 15;
    return ~(v | (k & 3) | 0x0C) & 0x3F & ~0x0C;
}
static void padWrite(int p, u8 v)
{
    int t = ctl[p] & 0x40 ? v >> 6 & 1 : 1;
    if (lines - thLine[p] > 25) thN[p] = 0;
    if (th[p] && !t) { thN[p]++; }
    if (t != th[p]) thLine[p] = lines;
    th[p] = t;
}

static u32 rd16(u32 a);
/* ---- picture chip ---- */
static void setColor(int i, u16 v)
{
    int c[3], k, s; cram[i] = v & 0xEEE;
    c[0] = v >> 1 & 7; c[1] = v >> 5 & 7; c[2] = v >> 9 & 7;
    for (s = 0; s < 3; s++)
    {
        u32 out = 0;
        for (k = 0; k < 3; k++) { int x = s == 0 ? c[k] * 2 : s == 1 ? c[k] : c[k] + 7; out = out << 8 | (u32)(x * 255 / 14); }
        shade[s][i] = out;
    }
}
#include "full.h"
static void vdpPut(u16 v)
{
    switch (vCode & 15)
    {
    case 1: vram[vAddr & ~1] = vAddr & 1 ? (u8)v : v >> 8; vram[vAddr | 1] = vAddr & 1 ? v >> 8 : (u8)v; if (full.ready) fullTag(vAddr, vFrom); break;
    case 3: setColor(vAddr >> 1 & 63, v); break;
    case 5: vsram[vAddr >> 1 & 63] = v & 0x7FF;
    }
    vAddr += vreg[15];
}
static void vdpData(u16 v)
{
    vSecond = 0;
    if (vFill)
    {
        u32 n = vreg[19] | vreg[20] << 8; if (!n) n = 0x10000;
        vFill = 0; vdpPut(v);
        if ((vCode & 15) == 1) while (n--) { vram[vAddr ^ 1] = v >> 8; if (full.ready) full.tag[vAddr >> 5] = NONE; vAddr += vreg[15]; }
        else while (n--) vdpPut(v);
        vreg[19] = vreg[20] = 0; return;
    }
    vdpPut(v);
}
static void vdpControl(u16 v)
{
    u32 n, a;
    if (!vSecond)
    {
        if ((v & 0xC000) == 0x8000) { int r = v >> 8 & 31; if (r < 24) vreg[r] = (u8)v; vCode = 0; return; }
        vHalf = v; vSecond = 1; vAddr = (vAddr & 0xC000) | (v & 0x3FFF); vCode = (vCode & 0x3C) | v >> 14; return;
    }
    vSecond = 0; vAddr = (vHalf & 0x3FFF) | v << 14; vCode = vHalf >> 14 | (v >> 2 & 0x3C);
    if (!(vCode & 0x20) || !(vreg[1] & 0x10)) return;
    vCode &= 0x1F; n = vreg[19] | vreg[20] << 8; if (!n) n = 0x10000;
    if (vreg[23] >> 6 == 2) { vFill = 1; return; }
    if (vreg[23] >> 6 == 3)
    {
        a = vreg[21] | vreg[22] << 8;
        while (n--) { vram[vAddr] = vram[a++ & 0xFFFF]; if (full.ready) full.tag[vAddr >> 5] = NONE; vAddr += vreg[15]; }
    }
    else
    {
        a = (u32)(vreg[21] | vreg[22] << 8 | (vreg[23] & 127) << 16) << 1;
        while (n--) { vFrom = a < romSize ? a : NONE; vdpPut(rd16(a)); a = (a & 0xFE0000) | ((a + 2) & 0x1FFFF); }
        vFrom = NONE; a >>= 1; vreg[21] = (u8)a; vreg[22] = a >> 8 & 0xFF;
    }
    vreg[19] = vreg[20] = 0;
}
static u16 vdpRead(void)
{
    u16 v = 0; vSecond = 0;
    switch (vCode & 15) { case 0: v = vram[vAddr & ~1] << 8 | vram[vAddr | 1]; break; case 8: v = cram[vAddr >> 1 & 63]; break; case 4: v = vsram[vAddr >> 1 & 63]; }
    vAddr += vreg[15]; return v;
}
static u16 vdpStatus(void)
{
    u16 v = 0x3600 | vint << 7 | overflow << 6;
    vSecond = 0; overflow = 0;
    if (line >= H || !(vreg[1] & 0x40)) v |= 8;
    if (lineMask > 2800) v |= 4;
    return v;
}
#define PIC(t, x, y) (vram[((t) & 0x7FF) * 32 + ((t) & 0x1000 ? 7 - (y) : (y)) * 4 + (((t) & 0x800 ? 7 - (x) : (x)) >> 1)] >> ((((t) & 0x800 ? 7 - (x) : (x)) & 1) ? 0 : 4) & 15)
static u16 word(u32 a) { a &= 0xFFFE; return vram[a] << 8 | vram[a + 1]; }
/* a pixel: 0..63 colour, 0x80 in front, colour number 0 = nothing */
static u32 dotOf(int t, int x, int y) { return ((t & 0x7FF) << 6 | (t & 0x1000 ? 7 - y : y) << 3 | (t & 0x800 ? 7 - x : x)); }
static void drawPlane(u8 *out, int b, int y)
{
    static const int size[4] = {32, 64, 64, 128};
    int w = size[vreg[16] & 3], h = size[vreg[16] >> 4 & 3], x, base = b ? (vreg[4] & 7) << 13 : (vreg[2] & 0x38) << 10, m = vreg[11] & 3;
    int hs = word((vreg[13] << 10) + (m == 0 ? 0 : m == 3 ? y * 4 : m == 2 ? (y & ~7) * 4 : (y & 7) * 4) + b * 2) & 0x3FF, last = -1, t = 0, py = 0;
    for (x = 0; x < W; x++)
    {
        int px = (x - hs) & (w * 8 - 1), c;
        if ((px >> 3) != last || !(x & 15))
        {
            py = (y + vsram[(vreg[11] & 4 ? x >> 4 : 0) * 2 + b]) & (h * 8 - 1);
            last = px >> 3; t = word(base + ((py >> 3) * w + last) * 2);
        }
        c = PIC(t, px & 7, py & 7);
        if (full.on) (b ? dotB : dotA)[x] = dotOf(t, px & 7, py & 7);
        out[x] = c ? c | (t >> 9 & 0x30) | (t >> 8 & 0x80) : 0;
    }
}
static void drawWindow(u8 *out, int y)
{
    int v = (vreg[18] & 31) * 8, hh = (vreg[17] & 31) * 16, a = 0, b = 0, x, base = (vreg[3] & 0x3C) << 10;
    if (vreg[18] & 0x80 ? y >= v : y < v) b = W;
    else if (vreg[17] & 0x80) { a = hh; b = W; } else b = hh;
    if (b > W) b = W;
    for (x = a; x < b; x++)
    {
        int t = word(base + ((y >> 3) * 64 + (x >> 3)) * 2), c = PIC(t, x & 7, y & 7);
        if (full.on) dotA[x] = dotOf(t, x & 7, y & 7);
        out[x] = c ? c | (t >> 9 & 0x30) | (t >> 8 & 0x80) : 0;
    }
}
static void drawSprites_(u8 *out, int y)
{
    int base = (vreg[5] & 0x7E) << 9, i = 0, n = 0, count = 0, dots = 0, seen = 0;
    do
    {
        u8 *s = &vram[(base + i * 8) & 0xFFFF]; int sy = ((s[0] & 3) << 8 | s[1]) - 128, w = (s[2] >> 2 & 3) + 1, h = (s[2] & 3) + 1, t, sx, x, r;
        i = s[3] & 127;
        if (y < sy || y >= sy + h * 8) continue;
        if (strict && ++count > 20) { overflow = 1; break; }
        t = s[4] << 8 | s[5]; sx = (s[6] & 1) << 8 | s[7];
        if (!sx) { if (seen) break; } else seen = 1;
        sx -= 128; r = y - sy; if (t & 0x1000) r = h * 8 - 1 - r;
        for (x = 0; x < w * 8; x++)
        {
            int px = t & 0x800 ? w * 8 - 1 - x : x, k, c;
            if (strict && ++dots > 320) return;
            if (sx + x < 0 || sx + x >= W || (out[sx + x] & 15)) continue;
            k = (t & 0x7FF) + (px >> 3) * h + (r >> 3);
            c = vram[((k & 0x7FF) * 32 + (r & 7) * 4 + ((px & 7) >> 1))] >> (px & 1 ? 0 : 4) & 15;
            if (c) { out[sx + x] = c | (t >> 9 & 0x30) | (t >> 8 & 0x80); if (full.on) dotS[sx + x] = (k & 0x7FF) << 6 | (r & 7) << 3 | (px & 7); }
        }
    } while (i && ++n < 80);
}
static void drawLine(int y)
{
    u8 a[W], b[W], s[W]; int x, bg = vreg[7] & 63, st = vreg[12] & 8; u32 *out = &screen[y * W];
    fullLine();
    if (!(vreg[1] & 0x40)) { for (x = 0; x < W; x++) out[x] = shade[0][bg]; return; }
    memset(s, 0, W); drawPlane(b, 1, y); drawPlane(a, 0, y); drawWindow(a, y); drawSprites_(s, y);
    for (x = 0; x < W; x++)
    {
        int sp = s[x], pa = a[x], pb = b[x], c, m = 0, own = 0, effect = 0;
        if (st && (sp & 0x3F) >= 0x3E) { effect = (sp & 0x3F) == 0x3E ? 1 : 2; if (!(sp & 0x80) && ((pa | pb) & 0x80)) effect = 0; sp = 0; }
        if (sp & 0x80) { c = sp; own = 1; }
        else if (pa & 0x80) c = pa;
        else if (pb & 0x80) c = pb;
        else if (sp) { c = sp; own = 1; }
        else c = pa ? pa : pb ? pb : bg;
        if (st)
        {
            m = (pa | pb) & 0x80 ? 0 : 1;
            if (own && ((sp & 0x80) || (sp & 15) == 14)) m = 0;
            if (effect == 1) m = m ? 0 : 2; else if (effect == 2) m = 1;
        }
        if (!full.on) out[x] = shade[m][c & 63];
        else if (own) out[x] = fullDot(dotS[x] >> 6, dotS[x] & 63, c, m);
        else if (pa && c == pa) out[x] = fullDot(dotA[x] >> 6, dotA[x] & 63, c, m);
        else if (pb && c == pb) out[x] = fullDot(dotB[x] >> 6, dotB[x] & 63, c, m);
        else out[x] = fullSky(bg, m);
    }
}

/* ---- memory ---- */
static double now(void) { return line * 3420. + lineMask; }
static u8 zspaceRead(u16 a)
{
    if (a < 0x4000) return zram[a & 0x1FFF];
    if (a < 0x6000) { soundTo(now()); return tFlags; }
    if (a >= 0x8000) return rd8(zbank | (a & 0x7FFF));
    return 0xFF;
}
static void zspaceWrite(u16 a, u8 v)
{
    if (a < 0x4000) zram[a & 0x1FFF] = v;
    else if (a < 0x6000) { if (a & 1) { soundTo(now()); fmWrite(a >> 1 & 1, fmAt[a >> 1 & 1], v); } else fmAt[a >> 1 & 1] = v; }
    else if (a < 0x6100) zbank = (zbank >> 1 | (u32)(v & 1) << 23) & 0xFF8000;
    else if (a >= 0x7F00 && a < 0x7F20) { if ((a & 0x19) == 0x11) { soundTo(now()); psgWrite(v); } }
    else if (a >= 0x8000) wr8(zbank | (a & 0x7FFF), v);
}
static u8 zrd(u16 a) { return zspaceRead(a); }
static void zwr(u16 a, u8 v) { zspaceWrite(a, v); }
static u32 rd16(u32 a)
{
    a &= 0xFFFFFE;
    if (a >= 0xE00000) return wram[a & 0xFFFF] << 8 | wram[(a & 0xFFFF) + 1];
    if (a < 0x400000)
    {
        if (sramOn && a >= 0x200000 && a < 0x210000) return sram[a & 0xFFFF] << 8 | sram[(a & 0xFFFF) + 1];
        return a + 1 < romSize ? rom[a] << 8 | rom[a + 1] : 0;
    }
    if (a >= 0xC00000 && a < 0xC00020)
    {
        if (a < 0xC00004) return vdpRead();
        if (a < 0xC00008) return vdpStatus();
        if (a < 0xC00010) return (line > 0xEA ? line - 6 : line) << 8 | lineMask * 210 / 3420;
        return 0;
    }
    { u32 v = rd8(a | 1); return a >= 0xA11100 && a < 0xA11200 ? rd8(a) << 8 : v << 8 | v; }
}
static u32 rd8(u32 a)
{
    a &= 0xFFFFFF;
    if (a >= 0xE00000) return wram[a & 0xFFFF];
    if (a < 0x400000 || a >= 0xC00000) { u32 v = rd16(a); return a & 1 ? v & 0xFF : v >> 8; }
    if (a >= 0xA00000 && a < 0xA10000) return zspaceRead((u16)a);
    if (a >= 0xA11100 && a < 0xA11200) return zbus ? 0 : 1;
    switch (a) { case 0xA10001: return 0xA0; case 0xA10003: return padRead(0); case 0xA10005: return padRead(1); case 0xA10007: return 0x7F;
        case 0xA10009: return ctl[0]; case 0xA1000B: return ctl[1]; }
    return 0;
}
static void wr16(u32 a, u32 v)
{
    a &= 0xFFFFFE;
    if (a >= 0xE00000) { wram[a & 0xFFFF] = v >> 8; wram[(a & 0xFFFF) + 1] = (u8)v; return; }
    if (a >= 0xC00000) { if (a < 0xC00004) vdpData(v); else if (a < 0xC00008) vdpControl(v); else if (a == 0xC00010) { soundTo(now()); psgWrite(v & 0xFF); } return; }
    if (a >= 0xA00000 && a < 0xA10000) { zspaceWrite((u16)a, v >> 8); return; }
    if (a >= 0xA11100 && a < 0xA11300) { wr8(a, v >> 8); return; }
    wr8(a, v >> 8); wr8(a | 1, v & 0xFF);
}
static void wr8(u32 a, u32 v)
{
    a &= 0xFFFFFF; v &= 0xFF;
    if (a >= 0xE00000) { wram[a & 0xFFFF] = v; return; }
    if (a >= 0xC00000) { if (a >= 0xC00010) { if (a & 1) { soundTo(now()); psgWrite(v); } } else wr16(a, v << 8 | v); return; }
    if (a < 0x400000) { if (sramOn && a >= 0x200000 && a < 0x210000) { if (sram[a & 0xFFFF] != v) sramDirty = 60; sram[a & 0xFFFF] = v; } return; }
    if (a >= 0xA00000 && a < 0xA10000) { zspaceWrite((u16)a, v); return; }
    if (a >= 0xA11100 && a < 0xA11200) { if (!(a & 1)) zbus = v & 1; return; }
    if (a >= 0xA11200 && a < 0xA11300) { if (!(a & 1)) { if (!(v & 1)) { zreset_ = 1; zreset(); } else zreset_ = 0; } return; }
    switch (a) { case 0xA10003: padWrite(0, v); break; case 0xA10005: padWrite(1, v); break;
        case 0xA10009: ctl[0] = v; break; case 0xA1000B: ctl[1] = v; break; case 0xA130F1: sramOn = v & 1; }
}

/* ---- running ---- */
static void consoleStart(void)
{
    int i;
    memset(wram, 0, sizeof wram); memset(zram, 0, sizeof zram); memset(vram, 0, sizeof vram); memset(vreg, 0, sizeof vreg);
    for (i = 0; i < 64; i++) { setColor(i, 0); vsram[i] = 0; }
    memset(R, 0, sizeof R); super_ = 1; mask_ = 7; trace_ = stopped = vint = hint = vSecond = vFill = sramOn = 0; zbus = 0; zreset_ = 1; zbank = 0;
    th[0] = th[1] = 1; thN[0] = thN[1] = 0;
    AR[7] = rd32(0); pc = rd32(4); zreset(); soundReset();
}
static void interrupt(int level)
{
    u32 a = rd32(96 + level * 4), sr = getSR();
    stopped = 0; setSR((sr & 0xF8FF) | 0x2000 | level << 8);
    AR[7] -= 4; wr32(AR[7], pc); AR[7] -= 2; wr16(AR[7], sr); pc = a; cyc += 44;
}
#define PARTS 12
static void consoleFrame(void)
{
    static int zdebt; int part;
    pcmN = 0; soundAt -= 262 * 3420.; if (soundAt < -1100 || soundAt > 0) soundAt = 0;
    for (line = 0; line < 262; line++, lines++)
    {
        lineMask = 0;
        if (line < H) drawLine(line);
        if (line <= H) { if (--hCount < 0) { hCount = vreg[10]; hint = 1; } } else hCount = vreg[10];
        if (line == H) { vint = 1; if (!zbus && !zreset_) zirq(); }
        for (part = 0; part < PARTS; part++)
        {
            lineMask = part * 3420 / PARTS;
            for (cyc = 0; cyc < (strict ? 488 : SPEED) / PARTS;)
            {
                if (vint && (vreg[1] & 0x20) && mask_ < 6) { vint = 0; interrupt(6); }
                else if (hint && (vreg[0] & 0x10) && mask_ < 4) { hint = 0; interrupt(4); }
                if (stopped) break;
                m68kStep();
            }
            if (!zbus && !zreset_)
            {
                int from = part * 3420 / PARTS;
                for (zcyc = zdebt; zcyc < 228 / PARTS;) { lineMask = from + zcyc * 15; zstep(); }
                zdebt = zcyc - 228 / PARTS;
            }
        }
    }
    line = 261; lineMask = 3420; soundTo(262 * 3420.);
    if (sramDirty) sramDirty--;
}
#ifdef TESTDLL
#define API __declspec(dllexport)
API void strict_(int n) { strict = n; }
API void speed_(int n) { SPEED = n; }
API int full_(const u8 *d, int n) { u8 *q = malloc(n); memcpy(q, d, n); return fullLoad(q, n); }
API void load_(const u8 *d, int n) { rom = malloc(n); memcpy(rom, d, n); romSize = n; strict = 1; soundAt = 0; consoleStart(); }
API int run(int p1, int p2) { pads[0] = p1; pads[1] = p2; consoleFrame(); return pcmN; }
API void *picture_(void) { return screen; }
API void *audio(void) { return pcm; }
API void *memory(void) { return wram; }
API void again(void) { consoleStart(); }
API u32 where_(void) { return pc; }
#endif
