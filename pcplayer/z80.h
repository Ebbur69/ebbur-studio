/* The sound processor of the console (Z80), written for the PC player of Ebbur Studio. */
static u8 zr[8], zi, zim, zff1, zff2, zhalt;       /* B C D E H L F A */
static u16 zs2[4], zix, ziy, zsp, zpc; static u8 zrr; static int zcyc;
enum { B_, C_, D_, E_, H_, L_, F_, A_ };
#define FS 0x80
#define FZ 0x40
#define FH 0x10
#define FP 0x04
#define FN 0x02
#define FC 0x01
static u8 zrd(u16 a); static void zwr(u16 a, u8 v);
static u8 parity[256];
#define PAIR(i) (zr[i] << 8 | zr[(i) + 1])
static void setPair(int i, int v) { zr[i] = v >> 8; zr[i + 1] = v; }
static u8 zf(void) { return zrd(zpc++); }
static u16 zf16(void) { u8 l = zf(); return l | zf() << 8; }
static void zpush(u16 v) { zwr(--zsp, v >> 8); zwr(--zsp, (u8)v); }
static u16 zpop(void) { u8 l = zrd(zsp++); return l | zrd(zsp++) << 8; }
static u16 zrd16(u16 a) { return zrd(a) | zrd(a + 1) << 8; }
static void zwr16(u16 a, u16 v) { zwr(a, (u8)v); zwr(a + 1, v >> 8); }

static const u8 zbase[256] = {
 4,10,7,6,4,4,7,4,4,11,7,6,4,4,7,4, 8,10,7,6,4,4,7,4,12,11,7,6,4,4,7,4,
 7,10,16,6,4,4,7,4,7,11,16,6,4,4,7,4, 7,10,13,6,11,11,10,4,7,11,13,6,4,4,7,4,
 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4, 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4,
 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4, 7,7,7,7,7,7,4,7,4,4,4,4,4,4,7,4,
 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4, 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4,
 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4, 4,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4,
 5,10,10,10,10,11,7,11,5,10,10,0,10,17,7,11, 5,10,10,11,10,11,7,11,5,4,10,11,10,0,7,11,
 5,10,10,19,10,11,7,11,5,4,10,4,10,0,7,11, 5,10,10,4,10,11,7,11,5,6,10,4,10,0,7,11};

static void zalu(int k, u8 v)
{
    int a = zr[A_], r, c = zr[F_] & FC;
    switch (k)
    {
    case 0: case 1: if (!k) c = 0; r = a + v + c;
        zr[F_] = (r & 0xA8) | ((u8)r ? 0 : FZ) | ((a ^ v ^ r) & FH) | (((a ^ r) & (v ^ r) & 0x80) >> 5) | (r >> 8 & 1); zr[A_] = r; return;
    case 2: case 3: case 7: if (k != 3) c = 0; r = a - v - c;
        zr[F_] = (r & 0x80) | ((k == 7 ? v : r) & 0x28) | ((u8)r ? 0 : FZ) | ((a ^ v ^ r) & FH) | (((a ^ v) & (a ^ r) & 0x80) >> 5) | FN | (r >> 8 & 1);
        if (k != 7) zr[A_] = r; return;
    case 4: a &= v; zr[F_] = FH; break;
    case 5: a ^= v; zr[F_] = 0; break;
    default: a |= v; zr[F_] = 0;
    }
    zr[A_] = a; zr[F_] |= (a & 0xA8) | (a ? 0 : FZ) | parity[a];
}
static u8 zinc(u8 v) { v++; zr[F_] = (zr[F_] & FC) | (v & 0xA8) | (v ? 0 : FZ) | (v & 15 ? 0 : FH) | (v == 0x80 ? FP : 0); return v; }
static u8 zdec(u8 v) { v--; zr[F_] = (zr[F_] & FC) | (v & 0xA8) | (v ? 0 : FZ) | ((v & 15) == 15 ? FH : 0) | (v == 0x7F ? FP : 0) | FN; return v; }
static int zcond(int c) { static const u8 bit[4] = {FZ, FC, FP, FS}; return ((zr[F_] & bit[c >> 1]) != 0) == (c & 1); }
static u8 zrot(int k, u8 v)
{
    int c;
    switch (k)
    {
    case 0: c = v >> 7; v = v << 1 | c; break;
    case 1: c = v & 1; v = v >> 1 | c << 7; break;
    case 2: c = v >> 7; v = v << 1 | (zr[F_] & 1); break;
    case 3: c = v & 1; v = v >> 1 | (zr[F_] & 1) << 7; break;
    case 4: c = v >> 7; v <<= 1; break;
    case 5: c = v & 1; v = v >> 1 | (v & 0x80); break;
    case 6: c = v >> 7; v = v << 1 | 1; break;
    default: c = v & 1; v >>= 1;
    }
    zr[F_] = (v & 0xA8) | (v ? 0 : FZ) | parity[v] | c; return v;
}
static void zcb(u16 *ix)
{
    int a = PAIR(H_), op, y, z; u8 v;
    if (ix) { a = (u16)(*ix + (s8)zf()); op = zf(); zcyc += 19; } else { op = zf(); zrr++; zcyc += (op & 7) == 6 ? ((op >> 6) == 1 ? 12 : 15) : 8; }
    y = op >> 3 & 7; z = op & 7;
    v = ix || z == 6 ? zrd(a) : zr[z];
    if (op >> 6 == 1) { v &= 1 << y; zr[F_] = (zr[F_] & FC) | FH | (v & FS) | (v ? 0 : FZ | FP); return; }
    v = op < 0x40 ? zrot(y, v) : op < 0xC0 ? v & ~(1 << y) : v | 1 << y;
    if (ix || z == 6) zwr(a, v);
    if (z != 6) zr[z] = v;
}
static void zed(void)
{
    int op = zf(), y = op >> 3 & 7, z = op & 7, p = y >> 1, v, hl = PAIR(H_), r, c = zr[F_] & 1; u8 t;
    zrr++;
    if (op >= 0xA0 && op < 0xC0 && z < 4 && y >= 4)
    {
        int step = y & 1 ? -1 : 1, bc = PAIR(B_), again = 0; zcyc += 16;
        if (z == 0)
        {
            t = zrd(hl); zwr(PAIR(D_), t); setPair(H_, hl + step); setPair(D_, PAIR(D_) + step); setPair(B_, --bc);
            zr[F_] = (zr[F_] & (FS | FZ | FC)) | ((bc & 0xFFFF) ? FP : 0); again = (bc & 0xFFFF) != 0;
        }
        else if (z == 1)
        {
            t = zrd(hl); r = (u8)(zr[A_] - t); setPair(H_, hl + step); setPair(B_, --bc);
            zr[F_] = c | FN | (r & FS) | (r ? 0 : FZ) | ((zr[A_] ^ t ^ r) & FH) | ((bc & 0xFFFF) ? FP : 0); again = (bc & 0xFFFF) && r;
        }
        else { if (z == 2) zwr(hl, 0xFF); setPair(H_, hl + step); zr[B_] = zdec(zr[B_]); again = zr[B_]; }
        if (y >= 6 && again) { zpc -= 2; zcyc += 5; }
        return;
    }
    if (op < 0x40 || op >= 0x80) { zcyc += 8; return; }
    switch (z)
    {
    case 0: if (y != 6) zr[y] = 0xFF; zr[F_] = c | 0xA8 | FP; zcyc += 12; return;
    case 1: zcyc += 12; return;
    case 2: v = p == 3 ? zsp : PAIR(p * 2); zcyc += 15;
        if (y & 1) { r = hl + v + c; zr[F_] = ((hl ^ v ^ r) >> 8 & FH) | (((hl ^ r) & (v ^ r) & 0x8000) >> 13); }
        else { r = hl - v - c; zr[F_] = ((hl ^ v ^ r) >> 8 & FH) | (((hl ^ v) & (hl ^ r) & 0x8000) >> 13) | FN; }
        zr[F_] |= (r >> 16 & 1) | (r >> 8 & 0xA8) | (r & 0xFFFF ? 0 : FZ); setPair(H_, r); return;
    case 3: v = zf16(); zcyc += 20;
        if (y & 1) { r = zrd16(v); if (p == 3) zsp = r; else setPair(p * 2, r); } else zwr16(v, p == 3 ? zsp : PAIR(p * 2));
        return;
    case 4: t = zr[A_]; zr[A_] = 0; zalu(2, t); zcyc += 8; return;
    case 5: zpc = zpop(); zff1 = zff2; zcyc += 14; return;
    case 6: zim = (y & 3) < 2 ? 0 : (y & 3) - 1; zcyc += 8; return;
    }
    switch (y)
    {
    case 0: zi = zr[A_]; zcyc += 9; return;
    case 1: zrr = zr[A_]; zcyc += 9; return;
    case 2: case 3: zr[A_] = y == 2 ? zi : zrr; zr[F_] = c | (zr[A_] & 0xA8) | (zr[A_] ? 0 : FZ) | (zff2 ? FP : 0); zcyc += 9; return;
    case 4: t = zrd(hl); zwr(hl, t >> 4 | zr[A_] << 4); zr[A_] = (zr[A_] & 0xF0) | (t & 15); break;
    case 5: t = zrd(hl); zwr(hl, t << 4 | (zr[A_] & 15)); zr[A_] = (zr[A_] & 0xF0) | t >> 4; break;
    default: zcyc += 8; return;
    }
    zcyc += 18; zr[F_] = c | (zr[A_] & 0xA8) | (zr[A_] ? 0 : FZ) | parity[zr[A_]];
}
static u8 zget(int i, u16 *ix, int mem)
{
    if (i == 6) return zrd(mem);
    if (ix && i == H_) return *ix >> 8;
    if (ix && i == L_) return (u8)*ix;
    return zr[i];
}
static void zset(int i, u16 *ix, int mem, u8 v)
{
    if (i == 6) zwr(mem, v);
    else if (ix && i == H_) *ix = (*ix & 0xFF) | v << 8;
    else if (ix && i == L_) *ix = (*ix & 0xFF00) | v;
    else zr[i] = v;
}
static void zstep(void)
{
    u16 *ix = NULL; int op, x, y, z, p, mem = 0, v, hl, c; u8 t;
    if (zhalt) { zcyc += 4; return; }
    op = zf(); zrr++;
    while (op == 0xDD || op == 0xFD) { ix = op == 0xDD ? &zix : &ziy; op = zf(); zcyc += 4; zrr++; }
    if (op == 0xCB) { zcb(ix); return; }
    if (op == 0xED) { zed(); return; }
    zcyc += zbase[op];
    x = op >> 6; y = op >> 3 & 7; z = op & 7; p = y >> 1;
    hl = ix ? *ix : PAIR(H_);
    if ((x == 1 && op != 0x76 && (y == 6 || z == 6)) || (x == 2 && z == 6) || (x == 0 && y == 6 && z >= 4 && z <= 6))
    { mem = hl; if (ix) { mem = (u16)(hl + (s8)zf()); zcyc += op == 0x36 ? 5 : 8; } if (x == 1) { u16 *k = ix; if (y == 6) zwr(mem, zr[z]); else zr[y] = zrd(mem); (void)k; return; } }
    if (x == 1) { if (op == 0x76) zhalt = 1; else zset(y, ix, 0, zget(z, ix, 0)); return; }
    if (x == 2) { zalu(y, zget(z, ix, mem)); return; }
#define SETHL(v) do { if (ix) *ix = (v); else setPair(H_, v); } while (0)
#define GP(p) ((p) == 3 ? zsp : (p) == 2 ? hl : PAIR((p) * 2))
#define SP_(p, v) do { int w_ = (v); if ((p) == 3) zsp = w_; else if ((p) == 2) SETHL(w_); else setPair((p) * 2, w_); } while (0)
    if (x == 0) switch (z)
    {
    case 0:
        if (y == 0) return;
        if (y == 1) { v = zr[A_] << 8 | zr[F_]; zr[A_] = zs2[3] >> 8; zr[F_] = (u8)zs2[3]; zs2[3] = v; return; }
        t = zf();
        if (y == 2) { if (--zr[B_]) { zpc += (s8)t; zcyc += 5; } }
        else if (y == 3) zpc += (s8)t;
        else if (zcond(y - 4)) { zpc += (s8)t; zcyc += 5; }
        return;
    case 1:
        if (y & 1) { v = GP(p); c = hl + v; zr[F_] = (zr[F_] & (FS | FZ | FP)) | ((hl ^ v ^ c) >> 8 & FH) | (c >> 16 & 1) | (c >> 8 & 0x28); SETHL(c & 0xFFFF); }
        else { v = zf16(); SP_(p, v); }
        return;
    case 2:
        switch (y)
        {
        case 0: zwr(PAIR(B_), zr[A_]); return;
        case 1: zr[A_] = zrd(PAIR(B_)); return;
        case 2: zwr(PAIR(D_), zr[A_]); return;
        case 3: zr[A_] = zrd(PAIR(D_)); return;
        case 4: zwr16(zf16(), hl); return;
        case 5: v = zrd16(zf16()); SETHL(v); return;
        case 6: zwr(zf16(), zr[A_]); return;
        default: zr[A_] = zrd(zf16()); return;
        }
    case 3: v = GP(p); SP_(p, (y & 1 ? v - 1 : v + 1) & 0xFFFF); return;
    case 4: zset(y, ix, mem, zinc(zget(y, ix, mem))); return;
    case 5: zset(y, ix, mem, zdec(zget(y, ix, mem))); return;
    case 6: zset(y, ix, mem, zf()); return;
    default:
        c = zr[F_] & 1;
        if (y < 4) { t = zr[F_] & (FS | FZ | FP); zr[A_] = zrot(y, zr[A_]); zr[F_] = t | (zr[F_] & FC) | (zr[A_] & 0x28); return; }
        if (y == 4)
        {
            int a = zr[A_], f = zr[F_], d = 0, nc = c;
            if ((f & FH) || (a & 15) > 9) d = 6;
            if (c || a > 0x99) { d |= 0x60; nc = 1; }
            v = (u8)(f & FN ? a - d : a + d); zr[A_] = v;
            zr[F_] = (f & FN) | nc | ((a ^ v) & FH) | (v & 0xA8) | (v ? 0 : FZ) | parity[v]; return;
        }
        if (y == 5) { zr[A_] ^= 0xFF; zr[F_] |= FH | FN; return; }
        zr[F_] = (zr[F_] & (FS | FZ | FP)) | (zr[A_] & 0x28) | (y == 6 ? FC : c ? FH : FC); return;
    }
    switch (z)
    {
    case 0: if (zcond(y)) { zpc = zpop(); zcyc += 6; } return;
    case 1:
        if (!(y & 1)) { v = zpop(); if (p == 3) { zr[A_] = v >> 8; zr[F_] = (u8)v; } else SP_(p, v); return; }
        if (p == 0) zpc = zpop();
        else if (p == 1) { int i; for (i = 0; i < 3; i++) { v = PAIR(i * 2); setPair(i * 2, zs2[i]); zs2[i] = v; } }
        else if (p == 2) zpc = hl;
        else zsp = hl;
        return;
    case 2: v = zf16(); if (zcond(y)) zpc = v; return;
    case 3:
        switch (y)
        {
        case 0: zpc = zf16(); return;
        case 2: zf(); return;
        case 3: zf(); zr[A_] = 0xFF; return;
        case 4: v = zrd16(zsp); zwr16(zsp, hl); SETHL(v); return;
        case 5: v = PAIR(D_); setPair(D_, PAIR(H_)); setPair(H_, v); return;
        case 6: zff1 = zff2 = 0; return;
        case 7: zff1 = zff2 = 1; return;
        }
        return;
    case 4: v = zf16(); if (zcond(y)) { zpush(zpc); zpc = v; zcyc += 7; } return;
    case 5:
        if (!(y & 1)) { zpush(p == 3 ? zr[A_] << 8 | zr[F_] : GP(p)); return; }
        v = zf16(); zpush(zpc); zpc = v; return;
    case 6: zalu(y, zf()); return;
    default: zpush(zpc); zpc = y * 8;
    }
}
static void zirq(void)
{
    if (!zff1) return;
    zhalt = 0; zff1 = zff2 = 0; zpush(zpc); zcyc += 13;
    zpc = zim == 2 ? zrd16(zi << 8 | 0xFF) : 0x38;
}
static void zreset(void)
{
    int i, b, n;
    for (i = 0; i < 256; i++) { for (b = n = 0; b < 8; b++) n += i >> b & 1; parity[i] = n & 1 ? 0 : FP; }
    zpc = 0; zff1 = zff2 = zhalt = zim = zi = zrr = 0; zsp = 0xFFFF;
}
