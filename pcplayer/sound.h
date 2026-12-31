/* The two sound chips of the console (six FM voices with a sample channel, and four simple tones),
   written for the PC player of Ebbur Studio. */
#include <math.h>
#define PI 3.14159265358979
typedef struct { u8 dt, mul, tl, ks, ar, am, dr, sr, sl, rr, ssg, on, st, up; int env; u32 ph; } Op;
typedef struct { Op op[4]; u16 f; u8 block, kc, algo, fb, pan, ams, pms; int old1, old2; } Voice;
static Voice voice[6];
static u8 fmReg[2][256], fmAt[2], latchF, dacOn, lfoOn, lfoRate, lfoPos, tFlags, tCtl;
static int dac, lfoWait, egWait, tA, tB, tAleft, tBleft; static u32 egCount;
static u16 logSin[256], expo[256];
static double bend[8];
static int psgTone[4], psgVol[4], psgWait[4], psgOut[4], psgLatch, psgNoise, psgShift = 0x8000, psgLevel[16]; static double psgRest;
static s16 pcm[8192][2]; static int pcmN; static double soundAt;       /* time inside the frame, in master clocks */

static void soundReset(void)
{
    static const double cents[8] = {0, 3.4, 6.7, 10, 14, 20, 40, 80};
    int i, k;
    for (i = 0; i < 256; i++)
    {
        logSin[i] = (u16)(-log(sin((i + .5) * PI / 512)) / log(2.) * 256 + .5);
        expo[i] = (u16)(pow(2, 1 - (i + 1) / 256.) * 1024 + .5);
    }
    for (i = 0; i < 8; i++) bend[i] = pow(2, cents[i] / 1200) - 1;
    for (i = 0; i < 16; i++) psgLevel[i] = i == 15 ? 0 : (int)(2600 * pow(10, -i * .1));
    memset(voice, 0, sizeof voice);
    for (i = 0; i < 6; i++) { voice[i].pan = 0xC0; for (k = 0; k < 4; k++) { voice[i].op[k].env = 1023; voice[i].op[k].st = 3; voice[i].op[k].mul = 0; } }
    for (i = 0; i < 4; i++) { psgVol[i] = 15; psgOut[i] = 1; psgTone[i] = 0; }
    dacOn = lfoOn = tFlags = tCtl = 0; dac = 0; pcmN = 0;
}
static int rateOf(const Voice *v, const Op *o, int r) { if (!r) return 0; r = r * 2 + (v->kc >> (3 - o->ks)); return r > 63 ? 63 : r; }
static void keyOn(Voice *v, Op *o)
{
    if (o->on) return;
    o->on = 1; o->ph = 0; o->st = 0; o->up = o->ssg >> 2 & 1;
    if (rateOf(v, o, o->ar) >= 62) { o->env = 0; o->st = 1; }
}
static void keyOff(Op *o)
{
    if (!o->on) return;
    o->on = 0; o->st = 3;
    if (o->ssg & 8 && o->up) { o->env = (0x200 - o->env) & 0x3FF; }
}
static void fmWrite(int port, int r, int d)
{
    int c = r & 3, i; Voice *v; Op *o;
    static const u8 slot[4] = {0, 2, 1, 3};
    fmReg[port][r] = d;
    if (r < 0x30)
    {
        if (port) return;
        switch (r)
        {
        case 0x22: lfoOn = d >> 3 & 1; lfoRate = d & 7; if (!lfoOn) lfoPos = 0; return;
        case 0x24: tA = (tA & 3) | d << 2; return;
        case 0x25: tA = (tA & 0x3FC) | (d & 3); return;
        case 0x26: tB = d; return;
        case 0x27:
            if ((d & 1) && !(tCtl & 1)) tAleft = 1024 - tA;
            if ((d & 2) && !(tCtl & 2)) tBleft = (256 - tB) * 16;
            tCtl = d; tFlags &= ~(d >> 4 & 3); return;
        case 0x28:
            if (c == 3) return;
            v = &voice[c + (d & 4 ? 3 : 0)]; if ((d & 3) == 3) return;
            v = &voice[(d & 3) + (d & 4 ? 3 : 0)];
            for (i = 0; i < 4; i++) if (d >> (4 + i) & 1) keyOn(v, &v->op[i]); else keyOff(&v->op[i]);
            return;
        case 0x2A: dac = (d - 128) * 64; return;
        case 0x2B: dacOn = d >> 7; return;
        }
        return;
    }
    if (c == 3) return;
    v = &voice[c + port * 3]; o = &v->op[slot[r >> 2 & 3]];
    switch (r >> 4)
    {
    case 3: o->dt = d >> 4 & 7; o->mul = d & 15; return;
    case 4: o->tl = d & 127; return;
    case 5: o->ks = d >> 6; o->ar = d & 31; return;
    case 6: o->am = d >> 7; o->dr = d & 31; return;
    case 7: o->sr = d & 31; return;
    case 8: o->sl = d >> 4; o->rr = d & 15; return;
    case 9: o->ssg = d & 15; return;
    case 10:
        if ((r & 0xC) == 4) latchF = d;
        else if ((r & 0xC) == 0)
        {
            int f = (latchF & 7) << 8 | d, hi = f >> 10 & 1, n = f >> 7 & 7;
            v->f = f; v->block = latchF >> 3 & 7;
            v->kc = v->block << 2 | hi << 1 | (hi ? n != 0 : n == 7);
        }
        return;
    case 11:
        if ((r & 0xC) == 0) { v->algo = d & 7; v->fb = d >> 3 & 7; }
        else if ((r & 0xC) == 4) { v->pan = d & 0xC0; v->ams = d >> 4 & 3; v->pms = d & 7; }
    }
}
static void envStep(const Voice *v, Op *o)
{
    static const u8 low[4] = {0xAA, 0xBA, 0xEE, 0xFE};            /* which of eight steps move */
    int r = rateOf(v, o, o->st == 0 ? o->ar : o->st == 1 ? o->dr : o->st == 2 ? o->sr : o->rr * 2 + 1), sh, k, n;
    if (o->st == 1 && o->env >= (o->sl == 15 ? 992 : o->sl * 32)) { o->st = 2; r = rateOf(v, o, o->sr); }
    if (r < 2) return;
    sh = r < 48 ? 11 - (r >> 2) : 0;
    if (egCount & ((1u << sh) - 1)) return;
    k = egCount >> sh & 7;
    if (r < 48) n = low[r & 3] >> k & 1;
    else if (r >= 60) n = 8;
    else n = (1 << ((r >> 2) - 12)) << (low[r & 3] >> k & 1 && (r & 3));
    if (r >= 48 && r < 60 && (r & 3)) { static const u8 more[4] = {0, 0x88, 0xAA, 0xEE}; n = (1 << ((r >> 2) - 12)) << (more[r & 3] >> k & 1); }
    if (!n) return;
    if (o->st == 0) { if (r >= 62) o->env = 0; else o->env += (~o->env * n) >> 4; if (o->env <= 0) { o->env = 0; o->st = 1; } return; }
    if (o->ssg & 8) { if (o->env < 0x200) o->env += n * 4; } else o->env += n;
    if (o->env > 1023) o->env = 1023;
}
static void ssgStep(const Voice *v, Op *o)                    /* the repeating envelopes: saw, triangle, and those that stop */
{
    int start = o->ssg >> 2 & 1, swap = o->ssg >> 1 & 1;
    if (o->env < 0x200) return;
    if (o->ssg & 1) { o->up = start ^ swap; if (o->st && !o->up) o->env = 1023; return; }
    if (swap) o->up ^= 1; else o->ph = 0;
    if (o->on) { o->st = 0; if (rateOf(v, o, o->ar) >= 62) { o->env = 0; o->st = 1; } }
}
static int opOut(const Voice *v, Op *o, int mod, int tremolo)
{
    int p = (int)(o->ph >> 10) + mod, e = o->env, a, y;
    if (o->ssg & 8 && o->up && o->on) e = (0x200 - e) & 0x3FF;
    e += o->tl << 3; if (o->am) e += tremolo;
    if (e > 1023) e = 1023;
    a = logSin[(p & 0x100 ? ~p : p) & 255] + (e << 2);
    if (a >> 8 > 12) return 0;
    y = expo[a & 255] << 2 >> (a >> 8);
    return p & 0x200 ? -y : y;
}
static int voiceOut(Voice *v)
{
    static const double detune[4] = {0, .053, .106, .16};        /* about how far, in units of the phase step */
    static const u8 trem[4] = {15, 3, 1, 0};
    Op *o = v->op; int i, s1, s2, s3, s4, t, w = lfoPos < 64 ? lfoPos * 2 : 126 - (lfoPos & 63) * 2;
    double f = v->f * 2;
    if (lfoOn && v->pms) { int k = lfoPos & 63; double s = (k < 32 ? k : 63 - k) / 32.; f += f * bend[v->pms] * (lfoPos & 64 ? -s : s); }
    t = lfoOn ? w >> trem[v->ams] : 0;
    i = v->fb ? (v->old1 + v->old2) >> (10 - v->fb) : 0;
    s1 = opOut(v, &o[0], i, t); v->old2 = v->old1; v->old1 = s1;
#define M(x) ((x) >> 1)
    switch (v->algo)
    {
    case 0: s2 = opOut(v, &o[1], M(s1), t); s3 = opOut(v, &o[2], M(s2), t); s4 = opOut(v, &o[3], M(s3), t); break;
    case 1: s2 = opOut(v, &o[1], 0, t); s3 = opOut(v, &o[2], M(s1 + s2), t); s4 = opOut(v, &o[3], M(s3), t); break;
    case 2: s2 = opOut(v, &o[1], 0, t); s3 = opOut(v, &o[2], M(s2), t); s4 = opOut(v, &o[3], M(s1 + s3), t); break;
    case 3: s2 = opOut(v, &o[1], M(s1), t); s3 = opOut(v, &o[2], 0, t); s4 = opOut(v, &o[3], M(s2 + s3), t); break;
    case 4: s2 = opOut(v, &o[1], M(s1), t); s3 = opOut(v, &o[2], 0, t); s4 = s2 + opOut(v, &o[3], M(s3), t); break;
    case 5: s4 = opOut(v, &o[1], M(s1), t) + opOut(v, &o[2], M(s1), t) + opOut(v, &o[3], M(s1), t); break;
    case 6: s4 = opOut(v, &o[1], M(s1), t) + opOut(v, &o[2], 0, t) + opOut(v, &o[3], 0, t); break;
    default: s4 = s1 + opOut(v, &o[1], 0, t) + opOut(v, &o[2], 0, t) + opOut(v, &o[3], 0, t);
    }
    for (i = 0; i < 4; i++)
    {
        /* the detuning grows with the note, 1 to 22 steps at the top */
        int step = (int)(f * (1 << v->block)) >> 2, d = 0;
        if (o[i].dt & 3) { d = (int)(pow(2, v->kc / 5.6) * detune[o[i].dt & 3] * 2.2 + .6); if (d > 22) d = 22; if (o[i].dt & 4) d = -d; }
        step += d; step = o[i].mul ? step * o[i].mul : step >> 1;
        o[i].ph = (o[i].ph + step) & 0xFFFFF;
    }
    return s4 > 8191 ? 8191 : s4 < -8192 ? -8192 : s4;
}
static void psgWrite(int d)
{
    if (d & 0x80) psgLatch = d >> 4 & 7;
    {
        int c = psgLatch >> 1;
        if (psgLatch & 1) psgVol[c] = d & 15;
        else if (c == 3) { psgNoise = d & 7; psgShift = 0x8000; }
        else psgTone[c] = d & 0x80 ? (psgTone[c] & 0x3F0) | (d & 15) : (psgTone[c] & 15) | (d & 63) << 4;
    }
}
static int psgTick(void)
{
    int c, s = 0;
    for (c = 0; c < 4; c++)
    {
        if (--psgWait[c] <= 0)
        {
            if (c < 3) { psgWait[c] = psgTone[c] ? psgTone[c] : 1; psgOut[c] = psgTone[c] > 1 ? !psgOut[c] : 1; }
            else
            {
                psgWait[3] = (psgNoise & 3) == 3 ? (psgTone[2] ? psgTone[2] : 1) * 2 : 32 << (psgNoise & 3);
                psgShift = psgShift >> 1 | (psgNoise & 4 ? (psgShift ^ psgShift >> 3) & 1 : psgShift & 1) << 15; psgOut[3] = psgShift & 1;
            }
        }
        s += psgOut[c] ? psgLevel[psgVol[c]] : -psgLevel[psgVol[c]];
    }
    return s >> 1;
}
static double softL, softR;
static void sample(void)
{
    static const u8 lfoLen[8] = {108, 77, 71, 67, 62, 44, 8, 5};
    int i, k, l = 0, r = 0, p = 0, n = 0;
    if (lfoOn && ++lfoWait >= lfoLen[lfoRate]) { lfoWait = 0; lfoPos = (lfoPos + 1) & 127; }
    if (++egWait >= 3) { egWait = 0; egCount++; for (i = 0; i < 6; i++) for (k = 0; k < 4; k++) envStep(&voice[i], &voice[i].op[k]); }
    if ((tCtl & 1) && --tAleft <= 0) { tAleft = 1024 - tA; if (tCtl & 4) tFlags |= 1; }
    if ((tCtl & 2) && --tBleft <= 0) { tBleft = (256 - tB) * 16; if (tCtl & 8) tFlags |= 2; }
    for (i = 0; i < 6; i++)
    {
        Voice *v = &voice[i]; int o;
        for (k = 0; k < 4; k++) if (v->op[k].ssg & 8) ssgStep(v, &v->op[k]);
        if (i == 5 && dacOn) o = dac;
        else { if ((v->op[0].env & v->op[1].env & v->op[2].env & v->op[3].env) == 1023) continue; o = voiceOut(v); }
        if (v->pan & 0x80) l += o;
        if (v->pan & 0x40) r += o;
    }
    for (psgRest += 4.2; psgRest >= 1; psgRest -= 1, n++) p += psgTick();
    p /= n;
    softL += ((l + p) * 1.06 - softL) * .72; softR += ((r + p) * 1.06 - softR) * .72; l = (int)softL; r = (int)softR;    /* the console's output is a little soft at the top */
    if (pcmN < 8192) { pcm[pcmN][0] = l > 32767 ? 32767 : l < -32768 ? -32768 : l; pcm[pcmN++][1] = r > 32767 ? 32767 : r < -32768 ? -32768 : r; }
}
static void soundTo(double clock) { while (soundAt + 1008 <= clock) { sample(); soundAt += 1008; } }
