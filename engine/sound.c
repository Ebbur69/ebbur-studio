/* Ebbur Studio sound: FM music and PSG effects, driven by the 68000 once per frame.
   Recorded sounds and drum kits are played by the Z80 on the sixth FM channel. */
#include "engine.h"

static const u16 fnum[12] = { 644, 681, 722, 765, 810, 858, 910, 964, 1021, 1081, 1146, 1214 };
static const u8 kickPatch[25] = { 0x3C | 0, /* two pairs */
    0x01,0x00,0x01,0x00, 0x10,0x20,0x02,0x08, 0x1F,0x1F,0x1F,0x1F,
    0x12,0x14,0x0F,0x10, 0x0A,0x0A,0x0C,0x0C, 0x1F,0x1F,0x1F,0x1F };

static const Song *volatile song;
static const u8 *pat;
static u16 stepAcc;
static u8 step, orderPos, kickT, snareT, hatT, songWanted, songDirty;
static const SfxStep *sfxP[2];
static u16 sfxLeft[2];
static u8 sfxCh, tomT, crashT;
static volatile u8 sampleWanted;
static bool bus;                        /* the Z80 is held while the 68000 writes to the FM chip */
static u8 echoNote[4];
static const Sfx *volatile fmWanted;    /* effects on the FM chip borrow the echo's channel */
static const Sfx *fmNow;
static const FmStep *fmP;
static u16 fmLeft;
static u8 fmCut, fmSide, fmLift;
static const u8 carriers[8] = { 8, 8, 8, 8, 12, 14, 14, 15 };

static void hold(void)
{
    if (bus) return;
    bus = TRUE;
    Z80_requestBus(TRUE);
}

static void release(void)
{
    if (!bus || !g_sampleCount) return;
    YM2612_writeReg(0, 0x2A, 0x80);     /* leaves the address where the Z80 expects it */
    Z80_releaseBus();
    bus = FALSE;
}

static void sample(u8 n, SoundPCMChannel ch)
{
    release();                          /* the call takes and gives back the Z80 by itself */
    SND_PCM4_startPlay(g_samples[n].data, g_samples[n].len, ch, FALSE);
}

static void patch(u8 ch, const u8 *p)
{
    u16 r, part = ch > 2;
    u8 c = ch > 2 ? ch - 3 : ch;
    hold();
    YM2612_writeReg(part, 0xB0 + c, *p++);
    YM2612_writeReg(part, 0xB4 + c, 0xC0);
    for (r = 0x30; r < 0x90; r += 4) YM2612_writeReg(part, r + c, *p++);
}

static void key(u8 ch, u8 on)
{
    hold();
    YM2612_writeReg(0, 0x28, (on ? 0xF0 : 0) | (ch > 2 ? ch + 1 : ch));
}

static void pitch(u8 ch, u8 block, u16 f)
{
    u16 part = ch > 2;
    u8 c = ch > 2 ? ch - 3 : ch;
    hold();
    YM2612_writeReg(part, 0xA4 + c, (block << 3) | (f >> 8));
    YM2612_writeReg(part, 0xA0 + c, f & 0xFF);
}

static void silence(void)
{
    u8 i;
    for (i = 0; i < 4; i++) key(i, 0);
    if (!fmLeft) key(4, 0);
    for (i = 0; i < 4; i++) echoNote[i] = 0;
    snareT = hatT = kickT = tomT = crashT = 0;
    PSG_setEnvelope(3, 15);
}

void snd_init(void)
{
    if (g_sampleCount) Z80_loadDriver(Z80_DRIVER_PCM4, TRUE);
    bus = FALSE;
    hold();
    YM2612_reset();
    if (g_sampleCount) YM2612_enableDAC();
    else YM2612_disableDAC();
    PSG_reset();
    patch(3, kickPatch);
    song = NULL;
    songWanted = sampleWanted = NONE8;
    release();
}

void play_music(u8 n)
{
    if (n >= g_songCount) n = NONE8;
    if (n == songWanted) return;
    songWanted = n;
    songDirty = 1;
}

void play_sound(u8 n)
{
    if (n >= g_sfxCount) return;
    if (g_sfx[n].sample != NONE8) { sampleWanted = g_sfx[n].sample; return; }
    if (g_sfx[n].fm) { fmLift = 0; fmWanted = &g_sfx[n]; }
    if (!g_sfx[n].len) return;
    SYS_disableInts();
    sfxCh ^= 1;
    sfxP[sfxCh] = g_sfx[n].steps;
    sfxLeft[sfxCh] = g_sfx[n].len;
    SYS_enableInts();
}

void play_lifted(u8 n, u8 lift)         /* the same sound a little higher, for something that winds up */
{
    play_sound(n);
    fmLift = lift;
}

static void fmTick(void)
{
    const FmStep *s;
    u16 f;
    u8 i;
    if (fmWanted) {
        fmNow = fmWanted; fmWanted = NULL;
        key(4, 0);
        patch(4, fmNow->fm);
        fmP = fmNow->notes; fmLeft = fmNow->fmLen; fmCut = 0;
    }
    if (!fmLeft) return;
    s = fmP++;
    if (s->ctl & 3) key(4, 0);
    if (s->ctl & 4) { fmSide ^= 0xC0; if (fmSide == 0) fmSide = 0x40; hold(); YM2612_writeReg(1, 0xB5, fmSide); }
    if (s->cut != fmCut) {
        fmCut = s->cut;
        hold();
        for (i = 0; i < 4; i++) if (carriers[fmNow->fm[0] & 7] & (1 << i)) YM2612_writeReg(1, 0x41 + (i << 2), min(127, fmNow->fm[5 + i] + fmCut));
    }
    f = s->pitch & 2047;
    if (fmLift) f = min(2047, f + (mulu(f, fmLift) >> 5));
    pitch(4, s->pitch >> 11, f);
    if (s->ctl & 1) key(4, 1);
    if (!--fmLeft) { key(4, 0); if (song && song->echo) patch(4, song->echo); }
}

static void newStep(void)
{
    u8 ch;
    const u8 *s;
    if (!step) pat = song->patterns + ((u16)song->order[orderPos] << 7);
    s = pat + (step << 2);
    for (ch = 0; ch < 3; ch++) {
        u8 n = s[ch];
        if (!n) continue;
        key(ch, 0);
        if (n != 255) {
            n--;
            pitch(ch, n / 12, fnum[n % 12]);
            key(ch, 1);
        }
    }
    if (song->echo) {                   /* the melody comes back three steps later */
        u8 n = echoNote[(step + 1) & 3];
        echoNote[step & 3] = s[0];
        if (n && !fmLeft) key(4, 0);
        if (n && !fmLeft && n != 255) { n--; pitch(4, n / 12, fnum[n % 12] + 2); key(4, 1); }
    }
    if (song->kit != NONE8) {
        u8 k = song->kit;
        if (s[3] & 1) sample(k, SOUND_PCM_CH1);
        if (s[3] & 8) sample(k + 3, SOUND_PCM_CH2);
        if (s[3] & 2) sample(k + 1, SOUND_PCM_CH2);
        if (s[3] & 16) sample(k + 4, SOUND_PCM_CH3);
        else if (s[3] & 4) sample(k + 2, SOUND_PCM_CH3);
    } else {
        if (s[3] & 9) { key(3, 0); kickT = tomT = 0; if (s[3] & 1) kickT = 8; else tomT = 10; pitch(3, 3, 900); key(3, 1); }
        if (s[3] & 2) snareT = 10;
        if (s[3] & 4) hatT = 4;
        if (s[3] & 16) crashT = 42;
    }
    if (++step == 32) {
        step = 0;
        if (++orderPos >= song->orderLen) {
            orderPos = 0;
            if (!song->loop) { song = NULL; }
        }
    }
}

void snd_tick(void)
{
    u8 i, noise = 0;
    if (songDirty) {
        songDirty = 0;
        silence();
        song = NULL;
        if (songWanted != NONE8) {
            song = &g_songs[songWanted];
            for (i = 0; i < 3; i++) patch(i, song->inst[i]);
            if (song->echo && !fmLeft) patch(4, song->echo);
            step = orderPos = 0;
            stepAcc = 256;
        }
    }
    if (song) {
        stepAcc += song->speed;
        while (stepAcc >= 256 && song) { stepAcc -= 256; newStep(); }
    }
    if (kickT) { kickT--; pitch(3, 2, 500 + ((u16)kickT << 6)); if (!kickT) key(3, 0); }
    if (tomT) { tomT--; pitch(3, 3, 480 + ((u16)tomT << 5)); if (!tomT) key(3, 0); }
    fmTick();
    if (sampleWanted != NONE8) { sample(sampleWanted, SOUND_PCM_CH4); sampleWanted = NONE8; }
    release();
    for (i = 0; i < 2; i++) {
        if (sfxLeft[i]) {
            const SfxStep *s = sfxP[i]++;
            if (s->tone) PSG_setTone(i, s->tone);
            PSG_setEnvelope(i, s->vol);
            if ((s->noise & 15) != 15) {
                PSG_setNoise(1, s->noise >> 4);
                PSG_setEnvelope(3, s->noise & 15);
                noise = 1;
            }
            if (!--sfxLeft[i]) PSG_setEnvelope(i, 15);
        }
    }
    if (!noise) {
        if (snareT) { if (snareT == 10) PSG_setNoise(1, 1); PSG_setEnvelope(3, 13 - snareT); snareT--; }
        else if (crashT) { if (crashT == 42) PSG_setNoise(1, 0); PSG_setEnvelope(3, 13 - (crashT >> 2)); crashT--; }
        else if (hatT) { if (hatT == 4) PSG_setNoise(1, 0); PSG_setEnvelope(3, 13 - hatT); hatT--; }
        else PSG_setEnvelope(3, 15);
    }
}
