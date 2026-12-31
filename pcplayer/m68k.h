/* The main processor of the console (68000), written for the PC player of Ebbur Studio. */
static u32 R[16], pc, otherSp;              /* R[0..7] = D0-D7, R[8..15] = A0-A7 */
static int fX, fN, fZ, fV, fC, super_, mask_, trace_, stopped, cyc;
#define AR (R + 8)

static u32 rd8(u32 a), rd16(u32 a);
static void wr8(u32 a, u32 v), wr16(u32 a, u32 v);
static u32 rd32(u32 a) { u32 h = rd16(a); return h << 16 | rd16(a + 2); }
static void wr32(u32 a, u32 v) { wr16(a, v >> 16); wr16(a + 2, v & 0xFFFF); }
static u32 rdS(u32 a, int s) { return s == 1 ? rd8(a) : s == 2 ? rd16(a) : rd32(a); }
static void wrS(u32 a, int s, u32 v) { if (s == 1) wr8(a, v & 0xFF); else if (s == 2) wr16(a, v & 0xFFFF); else wr32(a, v); }
static u32 fetch(void) { u32 v = rd16(pc); pc += 2; return v; }
static u32 fetch32(void) { u32 v = rd32(pc); pc += 4; return v; }
#define SX8(v) ((u32)(s32)(s8)(v))
#define SX16(v) ((u32)(s32)(s16)(v))
static u32 ext(u32 v, int s) { return s == 1 ? SX8(v) : s == 2 ? SX16(v) : v; }
static u32 maskOf(int s) { return s == 1 ? 0xFF : s == 2 ? 0xFFFF : 0xFFFFFFFF; }
static u32 topOf(int s) { return s == 1 ? 0x80 : s == 2 ? 0x8000 : 0x80000000; }
static void setR(int r, int s, u32 v) { u32 m = maskOf(s); R[r] = (R[r] & ~m) | (v & m); }

static u32 getSR(void) { return trace_ << 15 | super_ << 13 | mask_ << 8 | fX << 4 | fN << 3 | fZ << 2 | fV << 1 | fC; }
static void setCCR(u32 v) { fX = v >> 4 & 1; fN = v >> 3 & 1; fZ = v >> 2 & 1; fV = v >> 1 & 1; fC = v & 1; }
static void setSR(u32 v)
{
    int s = v >> 13 & 1;
    if (s != super_) { u32 t = AR[7]; AR[7] = otherSp; otherSp = t; super_ = s; }
    trace_ = v >> 15 & 1; mask_ = v >> 8 & 7; setCCR(v);
}
static void trap(int vector)
{
    u32 sr = getSR();
    setSR(sr | 0x2000); trace_ = 0;
    AR[7] -= 4; wr32(AR[7], pc);
    AR[7] -= 2; wr16(AR[7], sr);
    pc = rd32(vector * 4); cyc += 34;
}
static void illegal(int vector) { pc -= 2; trap(vector); }

static u32 indexed(u32 base)
{
    u32 e = fetch(), x = R[e >> 12];
    cyc += 2;
    return base + SX8(e) + (e & 0x800 ? x : SX16(x));
}
static u32 ea(int m, int r, int s)
{
    u32 a;
    int st = s == 1 && r == 7 ? 2 : s;
    switch (m)
    {
    case 2: return AR[r];
    case 3: a = AR[r]; AR[r] += st; return a;
    case 4: cyc += 2; return AR[r] -= st;
    case 5: a = AR[r]; return a + SX16(fetch());
    case 6: return indexed(AR[r]);
    }
    switch (r)
    {
    case 0: return SX16(fetch());
    case 1: return fetch32();
    case 2: a = pc; return a + SX16(fetch());
    case 3: a = pc; return indexed(a);
    }
    return 0;
}
static u32 get(int m, int r, int s)
{
    if (m == 0) return R[r] & maskOf(s);
    if (m == 1) return AR[r] & maskOf(s);
    if (m == 7 && r == 4) return s == 4 ? fetch32() : fetch() & maskOf(s);
    return rdS(ea(m, r, s), s);
}
/* A place that is read and then written: the address is worked out once. */
static int atReg; static u32 atAddr;
static u32 load(int m, int r, int s)
{
    if (m < 2) { atReg = m * 8 + r; return R[atReg] & maskOf(s); }
    atReg = -1; atAddr = ea(m, r, s); return rdS(atAddr, s);
}
static void store(int s, u32 v) { if (atReg >= 0) setR(atReg, s, v); else wrS(atAddr, s, v); }
static void place(int m, int r, int s) { if (m < 2) atReg = m * 8 + r; else { atReg = -1; atAddr = ea(m, r, s); } }

static u32 logic(u32 v, int s) { v &= maskOf(s); fN = (v & topOf(s)) != 0; fZ = v == 0; fV = fC = 0; return v; }
static u32 add(u32 d, u32 a, int s, int x)
{
    u32 m = maskOf(s), t = topOf(s), r = (d + a + x) & m;
    fC = (((d & a) | (~r & (d | a))) & t) != 0; fV = (((d ^ r) & (a ^ r)) & t) != 0; fN = (r & t) != 0;
    return r;
}
static u32 sub(u32 d, u32 a, int s, int x)
{
    u32 m = maskOf(s), t = topOf(s), r = (d - a - x) & m;
    fC = (((a & ~d) | (r & (a | ~d))) & t) != 0; fV = (((d ^ a) & (d ^ r)) & t) != 0; fN = (r & t) != 0;
    return r;
}
static int cond(int c)
{
    switch (c)
    {
    case 0: return 1;            case 1: return 0;
    case 2: return !fC && !fZ;   case 3: return fC || fZ;
    case 4: return !fC;          case 5: return fC;
    case 6: return !fZ;          case 7: return fZ;
    case 8: return !fV;          case 9: return fV;
    case 10: return !fN;         case 11: return fN;
    case 12: return fN == fV;    case 13: return fN != fV;
    case 14: return fN == fV && !fZ;
    }
    return fZ || fN != fV;
}
static u32 bcdAdd(u32 d, u32 a)
{
    u32 lo = (d & 15) + (a & 15) + fX, r = (d & 0xF0) + (a & 0xF0) + lo, n = r;
    if (lo > 9) r += 6;
    fC = fX = r > 0x9F; if (fC) r += 0x60;
    fV = (~n & r & 0x80) != 0; r &= 0xFF; if (r) fZ = 0; fN = r >> 7; return r;
}
static u32 bcdSub(u32 d, u32 a)
{
    int lo = (int)(d & 15) - (int)(a & 15) - fX, r = (int)(d & 0xF0) - (int)(a & 0xF0) + lo, n = r;
    if (lo < 0) r -= 6;
    fC = fX = r < 0; if (n < 0) r -= 0x60; 
    fV = (n & ~r & 0x80) != 0; r &= 0xFF; if (r) fZ = 0; fN = r >> 7; return r;
}
static u32 shift(int kind, int left, u32 v, int n, int s)
{
    u32 m = maskOf(s), t = topOf(s); int bits = s * 8, i, over = 0, c = 0;
    v &= m; cyc += n * 2;
    if (kind == 3 || kind == 2)
    {
        for (i = 0; i < n; i++)
        {
            if (left) { c = (v & t) != 0; v = ((v << 1) | (kind == 3 ? c : fX)) & m; }
            else { c = v & 1; v = (v >> 1) | ((u32)(kind == 3 ? c : fX) << (bits - 1)); }
            if (kind == 2) fX = c;
        }
        fC = n ? c : kind == 2 ? fX : 0;
        fV = 0;
    }
    else
    {
        for (i = 0; i < n; i++)
        {
            if (left) { c = (v & t) != 0; v = (v << 1) & m; if (((v & t) != 0) != c) over = 1; }
            else { c = v & 1; v = kind == 0 ? (v >> 1) | (v & t) : v >> 1; }
        }
        if (n) fX = c;
        fC = n ? c : 0; fV = kind == 0 && left ? over : 0;
    }
    fN = (v & t) != 0; fZ = v == 0;
    return v;
}
static void movem(int op, int m, int r)
{
    u32 list = fetch(), a; int s = op & 0x40 ? 4 : 2, i;
    if (op & 0x400)
    {
        a = m == 3 ? AR[r] : ea(m, r, s);
        for (i = 0; i < 16; i++) if (list >> i & 1) { R[i] = s == 4 ? rd32(a) : SX16(rd16(a)); a += s; }
        if (m == 3) AR[r] = a;
    }
    else if (m == 4)
    {
        a = AR[r];
        for (i = 0; i < 16; i++) if (list >> i & 1) { a -= s; wrS(a, s, R[15 - i]); }
        AR[r] = a;
    }
    else
    {
        a = ea(m, r, s);
        for (i = 0; i < 16; i++) if (list >> i & 1) { wrS(a, s, R[i]); a += s; }
    }
}
static void line4(int op, int m, int r)
{
    int s = op >> 6 & 3, n = op >> 9 & 7; u32 v, a;
    static const int size[4] = {1, 2, 4, 0};
    if ((op & 0x1C0) == 0x1C0) { AR[n] = ea(m, r, 4); return; }                       /* LEA */
    if ((op & 0x1C0) == 0x180)                                                        /* CHK */
    {
        s32 top = (s16)get(m, r, 2), d = (s16)R[n];
        if (d < 0 || d > top) { fN = d < 0; trap(6); } return;
    }
    switch (op >> 8 & 15)
    {
    case 0: if (s == 3) { place(m, r, 2); store(2, getSR()); return; }                /* NEGX */
        v = load(m, r, size[s]); a = sub(0, v, size[s], fX); fX = fC; if (a) fZ = 0; store(size[s], a); return;
    case 2: if (s == 3) break;
        place(m, r, size[s]); store(size[s], 0); fN = fV = fC = 0; fZ = 1; return;    /* CLR */
    case 4: if (s == 3) { setCCR(get(m, r, 2)); return; }                             /* NEG */
        v = load(m, r, size[s]); a = sub(0, v, size[s], 0); fX = fC; fZ = a == 0; store(size[s], a); return;
    case 6: if (s == 3) { v = get(m, r, 2); if (!super_) { illegal(8); return; } setSR(v); return; }
        v = load(m, r, size[s]); store(size[s], logic(~v, size[s])); return;          /* NOT */
    case 8:
        if (s == 0) { v = load(m, r, 1); store(1, bcdSub(0, v)); return; }            /* NBCD */
        if (s == 1 && m == 0) { R[r] = logic(R[r] >> 16 | R[r] << 16, 4); return; }   /* SWAP */
        if (s == 1) { a = ea(m, r, 4); AR[7] -= 4; wr32(AR[7], a); return; }          /* PEA */
        if (m == 0) { if (s == 2) setR(r, 2, logic(SX8(R[r]), 2)); else R[r] = logic(SX16(R[r]), 4); return; }
        movem(op, m, r); return;
    case 10: if (s == 3) { if (op == 0x4AFC) { illegal(4); return; } v = load(m, r, 1); logic(v, 1); store(1, v | 0x80); return; }
        logic(get(m, r, size[s]), size[s]); return;                                   /* TST */
    case 12: movem(op, m, r); return;
    case 14:
        if (s == 2) { a = ea(m, r, 4); AR[7] -= 4; wr32(AR[7], pc); pc = a; cyc += 4; return; }  /* JSR */
        if (s == 3) { pc = ea(m, r, 4); cyc += 4; return; }                                      /* JMP */
        if (s == 1) switch (op >> 3 & 7)
        {
        case 0: case 1: trap(32 + (op & 15)); return;
        case 2: AR[7] -= 4; wr32(AR[7], AR[r]); AR[r] = AR[7]; AR[7] += SX16(fetch()); return;   /* LINK */
        case 3: AR[7] = AR[r]; v = rd32(AR[7]); AR[7] += 4; AR[r] = v; return;                   /* UNLK */
        case 4: otherSp = AR[r]; return;
        case 5: AR[r] = otherSp; return;
        case 6: switch (r)
            {
            case 0: return;                                                                       /* RESET */
            case 1: return;                                                                       /* NOP */
            case 2: v = fetch(); setSR(v); stopped = 1; return;                                   /* STOP */
            case 3: v = rd16(AR[7]); a = rd32(AR[7] + 2); AR[7] += 6; setSR(v); pc = a; cyc += 8; return;
            case 5: pc = rd32(AR[7]); AR[7] += 4; cyc += 4; return;                               /* RTS */
            case 6: if (fV) trap(7); return;
            case 7: setCCR(rd16(AR[7])); pc = rd32(AR[7] + 2); AR[7] += 6; return;                /* RTR */
            }
        }
    }
    illegal(4);
}
static void line0(int op, int m, int r)
{
    int s = op >> 6 & 3, n = op >> 9 & 7, bit; u32 v, i;
    static const int size[4] = {1, 2, 4, 0};
    if ((op & 0x138) == 0x108)                                                        /* MOVEP */
    {
        u32 a = AR[r] + SX16(fetch()); int k, c = s & 1 ? 4 : 2;
        if (s & 2) for (k = 0; k < c; k++) wr8(a + k * 2, R[n] >> ((c - 1 - k) * 8) & 0xFF);
        else { v = 0; for (k = 0; k < c; k++) v = v << 8 | rd8(a + k * 2); setR(n, c, v); }
        return;
    }
    if ((op & 0x100) || n == 4)                                                       /* BTST BCHG BCLR BSET */
    {
        bit = op & 0x100 ? R[n] : fetch();
        if (m == 0) { bit &= 31; v = R[r]; } else { bit &= 7; v = s == 0 ? get(m, r, 1) : load(m, r, 1); }
        fZ = !(v >> bit & 1);
        if (s == 0) return;
        v = s == 1 ? v ^ 1u << bit : s == 2 ? v & ~(1u << bit) : v | 1u << bit;
        if (m == 0) R[r] = v; else store(1, v);
        cyc += 2; return;
    }
    if (s == 3) { illegal(4); return; }
    s = size[s]; i = s == 4 ? fetch32() : fetch() & maskOf(s);
    if (m == 7 && r == 4)                                                             /* to CCR / SR */
    {
        v = getSR(); v = n == 0 ? v | i : n == 1 ? v & (s == 1 ? i | 0xFF00 : i) : v ^ i;
        if (s == 1) setCCR(v); else if (super_) setSR(v); else illegal(8);
        return;
    }
    if (n == 6) { v = get(m, r, s); fZ = sub(v, i, s, 0) == 0; return; }              /* CMPI */
    v = load(m, r, s);
    switch (n)
    {
    case 0: v = logic(v | i, s); break;
    case 1: v = logic(v & i, s); break;
    case 2: v = sub(v, i, s, 0); fX = fC; fZ = v == 0; break;
    case 3: v = add(v, i, s, 0); fX = fC; fZ = v == 0; break;
    case 5: v = logic(v ^ i, s); break;
    }
    store(s, v);
}
static void m68kStep(void)
{
    static const int size[4] = {1, 2, 4, 0};
    int op = fetch(), m = op >> 3 & 7, r = op & 7, n = op >> 9 & 7, s = op >> 6 & 3, k = op >> 12; u32 v, a;
    cyc += 4;
    switch (k)
    {
    case 0: line0(op, m, r); return;
    case 1: case 2: case 3:                                                           /* MOVE */
        s = k == 1 ? 1 : k == 3 ? 2 : 4; v = get(m, r, s); m = op >> 6 & 7;
        if (m == 1) { AR[n] = ext(v, s); return; }
        logic(v, s);
        if (m == 0) setR(n, s, v); else wrS(ea(m, n, s), s, v);
        return;
    case 4: line4(op, m, r); return;
    case 5:
        if (s == 3)
        {
            int c = cond(op >> 8 & 15);
            if (m == 1)                                                               /* DBcc */
            {
                a = pc; v = fetch();
                if (!c) { setR(r, 2, R[r] - 1); if ((R[r] & 0xFFFF) != 0xFFFF) pc = a + SX16(v); }
                cyc += 2; return;
            }
            place(m, r, 1); store(1, c ? 0xFF : 0); return;
        }
        s = size[s]; if (!n) n = 8;
        if (m == 1) { if (op & 0x100) AR[r] -= n; else AR[r] += n; return; }
        v = load(m, r, s); v = op & 0x100 ? sub(v, n, s, 0) : add(v, n, s, 0); fX = fC; fZ = v == 0; store(s, v);
        return;
    case 6:                                                                           /* Bcc BSR */
        a = pc; v = op & 0xFF; v = v ? SX8(v) : SX16(fetch());
        k = op >> 8 & 15;
        if (k == 1) { AR[7] -= 4; wr32(AR[7], pc); pc = a + v; cyc += 4; }
        else if (cond(k)) { pc = a + v; cyc += 4; }
        return;
    case 7: R[n] = logic(SX8(op), 4); return;
    case 8: case 12:
        if (s == 3)                                                                   /* MUL DIV */
        {
            v = get(m, r, 2); a = R[n];
            if (k == 12) { cyc += 50; R[n] = logic(op & 0x100 ? (u32)((s32)(s16)v * (s16)a) : v * (a & 0xFFFF), 4); return; }
            if (!v) { trap(5); return; }
            cyc += 120; fC = 0;
            if (op & 0x100)
            {
                int64_t q = (int64_t)(s32)a / (s16)v; s32 rest = (s32)((int64_t)(s32)a % (s16)v);
                if (q > 32767 || q < -32768) { fV = 1; fN = 1; fZ = 0; return; }
                R[n] = (u32)rest << 16 | (q & 0xFFFF); logic((u32)q, 2);
            }
            else
            {
                u32 q = a / v;
                if (q > 0xFFFF) { fV = 1; fN = 1; fZ = 0; return; }
                R[n] = (a % v) << 16 | q; logic(q, 2);
            }
            return;
        }
        if ((op & 0x100) && m < 2)
        {
            if (s == 0)                                                               /* ABCD SBCD */
            {
                if (m == 0) { v = k == 12 ? bcdAdd(R[n] & 0xFF, R[r] & 0xFF) : bcdSub(R[n] & 0xFF, R[r] & 0xFF); setR(n, 1, v); return; }
                v = rd8(ea(4, r, 1)); a = ea(4, n, 1); wr8(a, k == 12 ? bcdAdd(rd8(a), v) : bcdSub(rd8(a), v)); return;
            }
            if (k == 12)                                                              /* EXG */
            {
                int x = n, y = r;
                if (s == 1 && m == 1) { x += 8; y += 8; } else if (s == 2) y += 8;
                v = R[x]; R[x] = R[y]; R[y] = v; return;
            }
            illegal(4); return;
        }
        s = size[s];
        if (op & 0x100) { v = load(m, r, s); store(s, logic(k == 12 ? v & R[n] : v | R[n], s)); }
        else { v = get(m, r, s); setR(n, s, logic(k == 12 ? v & R[n] : v | R[n], s)); }
        return;
    case 9: case 13:
        if (s == 3) { s = op & 0x100 ? 4 : 2; v = ext(get(m, r, s), s); if (k == 9) AR[n] -= v; else AR[n] += v; cyc += 4; return; }
        s = size[s];
        if ((op & 0x100) && m < 2)                                                    /* ADDX SUBX */
        {
            if (m == 0) { a = R[n] & maskOf(s); v = R[r] & maskOf(s); atReg = n; }
            else { v = rdS(ea(4, r, s), s); a = load(4, n, s); }
            v = k == 9 ? sub(a, v, s, fX) : add(a, v, s, fX); fX = fC; if (v) fZ = 0; store(s, v); return;
        }
        if (op & 0x100) { a = load(m, r, s); v = R[n] & maskOf(s); v = k == 9 ? sub(a, v, s, 0) : add(a, v, s, 0); store(s, v); }
        else { v = get(m, r, s); a = R[n] & maskOf(s); v = k == 9 ? sub(a, v, s, 0) : add(a, v, s, 0); setR(n, s, v); }
        fX = fC; fZ = v == 0; return;
    case 11:
        if (s == 3) { s = op & 0x100 ? 4 : 2; v = ext(get(m, r, s), s); fZ = sub(AR[n], v, 4, 0) == 0; return; }
        s = size[s];
        if (!(op & 0x100)) { v = get(m, r, s); fZ = sub(R[n] & maskOf(s), v, s, 0) == 0; return; }
        if (m == 1) { v = rdS(ea(3, r, s), s); a = rdS(ea(3, n, s), s); fZ = sub(a, v, s, 0) == 0; return; }
        v = load(m, r, s); store(s, logic(v ^ R[n], s)); return;
    case 14:
        if (s == 3) { v = load(m, r, 2); store(2, shift(n & 3, op >> 8 & 1, v, 1, 2)); return; }
        s = size[s]; k = op & 0x20 ? (int)(R[n] & 63) : n ? n : 8;
        setR(r, s, shift(op >> 3 & 3, op >> 8 & 1, R[r], k, s)); return;
    }
    illegal(k == 10 ? 10 : 11);
}
