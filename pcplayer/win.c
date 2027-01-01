/* The Windows side of a game saved as a PC program: window, sound, keys, controllers, menu and saved games.
   The game itself is stuck on the end of the .exe: ROM, title (128 bytes, UTF-8), flags, size of the ROM, "GMPC0001". */
#define UNICODE
#define _UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>
#include <shlobj.h>
#include <stdio.h>
#include "console.h"

static HWND win;
static wchar_t title[130] = L"Game", base[MAX_PATH * 2], other[MAX_PATH * 2];
static WINDOWPLACEMENT place = {sizeof place};
static HDC back; static HBITMAP backMap; static int backW, backH;
static int menuOn, page, at, waitKey, quit, focus = 1, padSeen;

/* ---- settings, in the order they are kept in the file ---- */
enum { UP, DOWN, LEFT, RIGHT, BB, BC, BA, START, BZ, BY, BX, KEYS };
static struct { int picture, full, volume, padTwo, key[KEYS]; } set =
    {1, 0, 8, 0, {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'X', 'C', 'Z', VK_RETURN, 'D', 'S', 'A'}};
static const wchar_t *const keyName[KEYS] = {L"Up", L"Down", L"Left", L"Right", L"B", L"C", L"A", L"Start", L"Z", L"Y", L"X"};
static const int keyOrder[KEYS] = {UP, DOWN, LEFT, RIGHT, BA, BB, BC, START, BX, BY, BZ};

/* ---- files: beside the program, or in the user's own folder where that can't be written ---- */
static FILE *file(const wchar_t *end, const wchar_t *how)
{
    wchar_t p[MAX_PATH * 2 + 8]; FILE *f;
    swprintf(p, MAX_PATH * 2 + 8, L"%ls%ls", base, end); f = _wfopen(p, how);
    if (!f && other[0])
    {
        if (how[0] == 'w') CreateDirectoryW(other, 0);
        swprintf(p, MAX_PATH * 2 + 8, L"%ls\\game%ls", other, end); f = _wfopen(p, how);
    }
    return f;
}
static void keepSettings(void)
{
    FILE *f = file(L".cfg", L"w"); int i, *v = (int*)&set;
    if (!f) return;
    for (i = 0; i < sizeof set / sizeof(int); i++) fprintf(f, "%d ", v[i]);
    fclose(f);
}
static void readSettings(void)
{
    FILE *f = file(L".cfg", L"r"); int i, *v = (int*)&set, x;
    if (!f) return;
    for (i = 0; i < sizeof set / sizeof(int) && fscanf(f, "%d", &x) == 1; i++) if (x >= 0 && x < 256) v[i] = x;
    fclose(f); if (set.picture > 2) set.picture = 1; if (set.volume > 10) set.volume = 10;
}
static void keepGame(void) { FILE *f = file(L".sav", L"wb"); if (f) { fwrite(consoleSave(), 1, SAVE_SIZE, f); fclose(f); } }

/* ---- sound ---- */
#define RATE 48000
#define BUFS 12
static HWAVEOUT wave; static WAVEHDR head[BUFS]; static short tone[BUFS][1200][2]; static int nextBuf;
static void openSound(void)
{
    WAVEFORMATEX f = {WAVE_FORMAT_PCM, 2, RATE, RATE * 4, 4, 16, 0}; int i;
    if (waveOutOpen(&wave, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL)) { wave = 0; return; }
    for (i = 0; i < BUFS; i++) { head[i].lpData = (char*)tone[i]; head[i].dwBufferLength = sizeof tone[i]; waveOutPrepareHeader(wave, &head[i], sizeof head[i]); head[i].dwFlags |= WHDR_DONE; }
}
static int waiting(void) { int i, n = 0; for (i = 0; i < BUFS; i++) n += !(head[i].dwFlags & WHDR_DONE); return n; }
static void playFrame(void)
{
    static double pos; static short last[2]; int n, k = 0, c, q; const short (*in)[2] = consoleSound(&n); double step; WAVEHDR *h = &head[nextBuf];
    if (!wave) return;
    q = waiting();
    if (!(h->dwFlags & WHDR_DONE)) return;
    if (q == 0) for (c = 0; c < 2; c++)                         /* nothing left to play: put two silent pieces in front */
    {
        h = &head[nextBuf]; memset(h->lpData, 0, 3200); h->dwBufferLength = 3200; h->dwFlags &= ~WHDR_DONE; waveOutWrite(wave, h, sizeof *h); nextBuf = (nextBuf + 1) % BUFS; h = &head[nextBuf];
    }
    step = n / (RATE / 59.9227) * (q > 4 ? 1.006 : q < 2 ? .994 : 1);    /* keep about three pieces waiting */
    for (; pos < n && k < 1200; pos += step, k++)
    {
        int i = (int)pos; double t = pos - i;
        for (c = 0; c < 2; c++) ((short(*)[2])h->lpData)[k][c] = (short)(((i ? in[i - 1][c] : last[c]) * (1 - t) + in[i][c] * t) * set.volume / 8. * .8);
    }
    pos -= n; if (pos < 0 || pos > 4) pos = 0;
    last[0] = in[n - 1][0]; last[1] = in[n - 1][1];
    h->dwBufferLength = k * 4; h->dwFlags &= ~WHDR_DONE; waveOutWrite(wave, h, sizeof *h); nextBuf = (nextBuf + 1) % BUFS;
}

/* ---- controllers ---- */
typedef DWORD (WINAPI *PadFn)(DWORD, XINPUT_STATE*);
static PadFn padGet;
static int readPad(int n, int *menu)
{
    static int again_[4]; XINPUT_STATE s; WORD b; int k = 0;
    if (!padGet || again_[n] > 0 && again_[n]--) return 0;
    if (padGet(n, &s)) { again_[n] = 120; return 0; }                    /* asking for a missing one is slow, so ask seldom */
    padSeen |= 1 << n; b = s.Gamepad.wButtons;
    if (b & XINPUT_GAMEPAD_DPAD_UP || s.Gamepad.sThumbLY > 14000) k |= 1 << UP;
    if (b & XINPUT_GAMEPAD_DPAD_DOWN || s.Gamepad.sThumbLY < -14000) k |= 1 << DOWN;
    if (b & XINPUT_GAMEPAD_DPAD_LEFT || s.Gamepad.sThumbLX < -14000) k |= 1 << LEFT;
    if (b & XINPUT_GAMEPAD_DPAD_RIGHT || s.Gamepad.sThumbLX > 14000) k |= 1 << RIGHT;
    if (b & XINPUT_GAMEPAD_X) k |= 1 << BA; if (b & XINPUT_GAMEPAD_A) k |= 1 << BB; if (b & XINPUT_GAMEPAD_B) k |= 1 << BC;
    if (b & XINPUT_GAMEPAD_LEFT_SHOULDER) k |= 1 << BX; if (b & XINPUT_GAMEPAD_Y) k |= 1 << BY; if (b & XINPUT_GAMEPAD_RIGHT_SHOULDER) k |= 1 << BZ;
    if (b & XINPUT_GAMEPAD_START) k |= 1 << START; if (b & XINPUT_GAMEPAD_BACK) *menu = 1;
    return k;
}
static unsigned char down[256];                               /* 1 = held, 2 = pressed since the last frame */
static void readAll(int *one, int *two, int *menu)
{
    int i, a, b; *menu = 0; a = readPad(0, menu); b = readPad(1, menu);
    *one = *two = 0;
    for (i = 0; i < KEYS; i++) if (down[set.key[i] & 255]) *one |= 1 << i;
    for (i = 0; i < 256; i++) down[i] &= 1;
    if (set.padTwo) *two = a | b; else { *one |= a; *two = b; }
    for (i = 0; i < 2; i++) { int *k = i ? two : one; if ((*k & 3) == 3) *k &= ~3; if ((*k & 12) == 12) *k &= ~12; }
}

/* ---- window and picture ---- */
static void fullScreen(int on)
{
    LONG style = GetWindowLongW(win, GWL_STYLE);
    if (on && style & WS_OVERLAPPEDWINDOW)
    {
        MONITORINFO m = {sizeof m}; GetWindowPlacement(win, &place); GetMonitorInfoW(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &m);
        SetWindowLongW(win, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(win, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED);
    }
    else if (!on && !(style & WS_OVERLAPPEDWINDOW))
    {
        SetWindowLongW(win, GWL_STYLE, style | WS_OVERLAPPEDWINDOW); SetWindowPlacement(win, &place);
        SetWindowPos(win, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    set.full = on;
}
static void words(const wchar_t *s, int x, int y, int size, COLORREF c, int middle)
{
    HFONT f = CreateFontW(-size, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); HGDIOBJ old = SelectObject(back, f);
    SetBkMode(back, TRANSPARENT); SetTextAlign(back, middle ? TA_CENTER : TA_LEFT);
    SetTextColor(back, 0); TextOutW(back, x + size / 12 + 1, y + size / 12 + 1, s, (int)wcslen(s));
    SetTextColor(back, c); TextOutW(back, x, y, s, (int)wcslen(s)); SelectObject(back, old); DeleteObject(f);
}
static const wchar_t *keyText(int k)
{
    static wchar_t t[40]; UINT s = MapVirtualKeyW(k, MAPVK_VK_TO_VSC); LONG l = s << 16;
    if (!k) return L"-";
    if (k >= VK_PRIOR && k <= VK_DOWN || k == VK_INSERT || k == VK_DELETE || k == VK_DIVIDE || k == VK_NUMLOCK || k == VK_RCONTROL || k == VK_RMENU) l |= 1 << 24;
    if (!GetKeyNameTextW(l, t, 40)) swprintf(t, 40, L"Key %d", k);
    return t;
}
enum { M_ON, M_PICTURE, M_FULL, M_VOLUME, M_PADS, M_KEYS, M_AGAIN, M_QUIT, M_COUNT };
static void drawMenu(void)
{
    static const wchar_t *const pic[3] = {L"Whole pixels", L"Like a TV", L"Fill the window"};
    int n = page ? KEYS + 1 : M_COUNT, i, u = min(backW * 3 / 4, backH) / 16, x = backW / 2 - u * 6, y = backH / 2 - (n + 2) * u * 5 / 8;
    BLENDFUNCTION b = {AC_SRC_OVER, 0, 170, 0}; HDC d = CreateCompatibleDC(back); HBITMAP m = CreateCompatibleBitmap(back, 1, 1); HGDIOBJ old = SelectObject(d, m); wchar_t t[90];
    AlphaBlend(back, 0, 0, backW, backH, d, 0, 0, 1, 1, b); SelectObject(d, old); DeleteObject(m); DeleteDC(d);
    words(page ? L"Keys" : title, backW / 2, y, u * 5 / 4, RGB(255, 210, 80), 1); y += u * 2;
    for (i = 0; i < n; i++, y += u * 9 / 8)
    {
        COLORREF c = i == at ? RGB(255, 255, 255) : RGB(150, 160, 185); const wchar_t *l = L"", *r = L"";
        if (page) { if (i < KEYS) { l = keyName[keyOrder[i]]; r = i == at && waitKey ? L"press a key..." : keyText(set.key[keyOrder[i]]); } else l = L"Back"; }
        else switch (i)
        {
            case M_ON: l = L"Continue"; break;
            case M_PICTURE: l = L"Picture"; r = pic[set.picture]; break;
            case M_FULL: l = L"Full screen"; r = set.full ? L"On" : L"Off"; break;
            case M_VOLUME: l = L"Sound"; swprintf(t, 90, set.volume ? L"%d" : L"Off", set.volume); r = t; break;
            case M_PADS: l = L"First controller"; r = set.padTwo ? L"Player 2" : L"Player 1"; break;
            case M_KEYS: l = L"Keys..."; break;
            case M_AGAIN: l = L"Start the game again"; break;
            case M_QUIT: l = L"Quit"; break;
        }
        if (i == at) words(L"\x25B6", x - u * 5 / 4, y, u * 3 / 4, RGB(255, 210, 80), 0);
        words(l, x, y, u * 7 / 8, c, 0); words(r, x + u * 7, y, u * 7 / 8, c, 0);
    }
}
static void show(void)
{
    static BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 320, -224, 1, 32, BI_RGB}};
    RECT r; HDC dc = GetDC(win); int w, h, x, y; GetClientRect(win, &r);
    if (r.right && r.bottom)
    {
        if (!back || backW != r.right || backH != r.bottom)
        {
            if (!back) back = CreateCompatibleDC(dc);
            backW = r.right; backH = r.bottom; { HBITMAP m = CreateCompatibleBitmap(dc, backW, backH); SelectObject(back, m); if (backMap) DeleteObject(backMap); backMap = m; }
        }
        w = backW; h = backH;
        if (set.picture == 0) { int k = min(w / 320, h / 224); if (k < 1) k = 1; w = 320 * k; h = 224 * k; }
        else if (set.picture == 1) { if (w * 3 > h * 4) w = h * 4 / 3; else h = w * 3 / 4; }
        x = (backW - w) / 2; y = (backH - h) / 2;
        PatBlt(back, 0, 0, backW, backH, BLACKNESS); SetStretchBltMode(back, COLORONCOLOR);
        StretchDIBits(back, x, y, w, h, 0, 0, 320, 224, consolePicture(), &bi, DIB_RGB_COLORS, SRCCOPY);
        if (menuOn) drawMenu();
        BitBlt(dc, 0, 0, backW, backH, back, 0, 0, SRCCOPY);
    }
    ReleaseDC(win, dc);
}

/* ---- the menu ---- */
static void openMenu(int on) { menuOn = on; page = at = waitKey = 0; if (!on) keepSettings(); }
static void menuKey(int up, int down, int left, int right, int ok, int cancel)
{
    int n = page ? KEYS + 1 : M_COUNT, d = right - left;
    if (up) at = (at + n - 1) % n;
    if (down) at = (at + 1) % n;
    if (cancel) { if (page) { page = 0; at = M_KEYS; } else openMenu(0); return; }
    if (page) { if (ok) { if (at < KEYS) waitKey = 1; else { page = 0; at = M_KEYS; } } return; }
    switch (at)
    {
        case M_ON: if (ok) openMenu(0); break;
        case M_PICTURE: if (ok || d) set.picture = (set.picture + (d < 0 ? 2 : 1)) % 3; break;
        case M_FULL: if (ok || d) fullScreen(!set.full); break;
        case M_VOLUME: if (ok) d = 1; set.volume = d ? min(10, max(0, set.volume + d)) : set.volume; break;
        case M_PADS: if (ok || d) set.padTwo ^= 1; break;
        case M_KEYS: if (ok) { page = 1; at = 0; } break;
        case M_AGAIN: if (ok) { openMenu(0); consoleAgain(); } break;
        case M_QUIT: if (ok) quit = 1; break;
    }
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
        case WM_CLOSE: case WM_DESTROY: quit = 1; return 0;
        case WM_ACTIVATE: focus = LOWORD(w) != WA_INACTIVE; memset(down, 0, sizeof down); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && set.full) { SetCursor(0); return 1; } break;
        case WM_SYSCHAR: return 0;                                                   /* no beep for Alt+Enter */
        case WM_SYSKEYDOWN: if (w == VK_RETURN && !(l & 1 << 30)) { fullScreen(!set.full); keepSettings(); return 0; } break;
        case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU || (w & 0xFFF0) == SC_SCREENSAVE || (w & 0xFFF0) == SC_MONITORPOWER) return 0; break;
        case WM_KEYUP: case WM_SYSKEYUP: down[w & 255] &= 2; return DefWindowProcW(h, m, w, l);
        case WM_KEYDOWN:
            if (waitKey) { if (w != VK_ESCAPE) { int i; for (i = 0; i < KEYS; i++) if (set.key[i] == (int)w) set.key[i] = set.key[keyOrder[at]]; set.key[keyOrder[at]] = (int)w; } waitKey = 0; return 0; }
            if (w == VK_F11 && !(l & 1 << 30)) { fullScreen(!set.full); keepSettings(); }
            else if (w == VK_ESCAPE && !menuOn) { openMenu(1); memset(down, 0, sizeof down); }
            else if (menuOn) menuKey(w == VK_UP, w == VK_DOWN, w == VK_LEFT, w == VK_RIGHT, (w == VK_RETURN || w == VK_SPACE) && !(l & 1 << 30), w == VK_ESCAPE);
            else if (!(l & 1 << 30)) down[w & 255] = 3;
            return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ---- start ---- */
static int findGame(void)
{
    wchar_t p[MAX_PATH * 2], *dot; FILE *f; unsigned char t[144], *rom, *colors = 0; unsigned size, flags, more = 0; wchar_t *c;
    GetModuleFileNameW(0, p, MAX_PATH * 2); wcscpy(base, p); dot = wcsrchr(base, '.'); if (dot) *dot = 0;
    f = _wfopen(p, L"rb"); if (!f) return 0;
    fseek(f, -144, SEEK_END); fread(t, 1, 144, f);
    if (memcmp(t + 136, "GMPC0001", 8)) { fclose(f); return 0; }
    t[127] = 0; MultiByteToWideChar(CP_UTF8, 0, (char*)t, -1, title, 129);
    memcpy(&size, t + 132, 4); if (size < 512 || size > 0x400000) { fclose(f); return 0; }
    rom = calloc(1, 0x400000); fseek(f, -(long)(144 + size), SEEK_END); fread(rom, 1, size, f);
    memcpy(&flags, t + 128, 4);
    if (flags & PC_COLORS)                          /* before the game lies the list of colours, with its size last */
    {
        fseek(f, -(long)(148 + size), SEEK_END); fread(&more, 1, 4, f);
        if (more > 0x8000000 || !(colors = malloc(more + 1)) || fseek(f, -(long)(148 + size + more), SEEK_END) || fread(colors, 1, more, f) != more) flags &= ~PC_COLORS;
    }
    fclose(f);
    if (SUCCEEDED(SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, other)))                   /* the second place for saved games */
    {
        size_t n = wcslen(other); swprintf(other + n, MAX_PATH, L"\\%ls", title);
        for (c = other + n + 1; *c; c++) if (wcschr(L"<>:\"/\\|?*", *c) || *c < 32) *c = '_';
        while (c > other + n + 1 && (c[-1] == '.' || c[-1] == ' ')) *--c = 0;
    }
    else other[0] = 0;
    consoleLoad(rom, size, flags, colors, more);
    if ((f = file(L".sav", L"rb")) != 0) { fread(consoleSave(), 1, SAVE_SIZE, f); fclose(f); }
    return 1;
}
int WINAPI wWinMain(HINSTANCE me, HINSTANCE x_, PWSTR line, int how)
{
    WNDCLASSW c = {0}; RECT r = {0}, area; LARGE_INTEGER hz, now; double next, step; int k, held = 0; HMODULE dll; MSG m;
    if (!findGame()) { MessageBoxW(0, L"There is no game in this program. Make one with \"Save as PC game\" in Ebbur Studio.", L"Ebbur Studio", MB_ICONINFORMATION); return 1; }
    SetProcessDPIAware(); readSettings();
    c.lpfnWndProc = proc; c.hInstance = me; c.hCursor = LoadCursorW(0, IDC_ARROW); c.lpszClassName = L"EbburStudioGame"; c.hIcon = LoadIconW(me, MAKEINTRESOURCEW(1)); if (!c.hIcon) c.hIcon = LoadIconW(0, IDI_APPLICATION);
    RegisterClassW(&c);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0); k = max(1, min((area.right - area.left) * 85 / 100 / 299, (area.bottom - area.top) * 85 / 100 / 224));
    r.right = 224 * k * 4 / 3; r.bottom = 224 * k; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    win = CreateWindowW(c.lpszClassName, title, WS_OVERLAPPEDWINDOW, area.left + (area.right - area.left - (r.right - r.left)) / 2, area.top + (area.bottom - area.top - (r.bottom - r.top)) / 2, r.right - r.left, r.bottom - r.top, 0, 0, me, 0);
    if (set.full) { set.full = 0; fullScreen(1); }
    ShowWindow(win, how); timeBeginPeriod(1); openSound();
    dll = LoadLibraryW(L"xinput1_4.dll"); if (!dll) dll = LoadLibraryW(L"xinput9_1_0.dll"); if (dll) padGet = (PadFn)GetProcAddress(dll, "XInputGetState");
    QueryPerformanceFrequency(&hz); QueryPerformanceCounter(&now); step = hz.QuadPart / 59.9227; next = (double)now.QuadPart;
    while (!quit)
    {
        int one, two, menu, new_;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        readAll(&one, &two, &menu);
        { int p = readPad(0, &menu) | readPad(1, &menu) | menu << 12; new_ = p & ~held; held = p; }
        if (new_ >> 12) openMenu(!menuOn);
        else if (menuOn && !waitKey && new_) menuKey(new_ >> UP & 1, new_ >> DOWN & 1, new_ >> LEFT & 1, new_ >> RIGHT & 1, new_ >> BB & 1 | new_ >> START & 1, new_ >> BC & 1);
        if (focus && !menuOn) { if (consoleRun(one, two)) keepGame(); playFrame(); }
        if (!IsIconic(win)) show();
        next += step; QueryPerformanceCounter(&now);
        if (now.QuadPart > next + step * 4) next = (double)now.QuadPart;              /* far behind: don't try to catch up */
        while (now.QuadPart < next) { if (next - now.QuadPart > hz.QuadPart / 500.) Sleep(1); QueryPerformanceCounter(&now); }
    }
    if (consoleUnsaved()) keepGame();
    keepSettings(); if (wave) waveOutReset(wave); timeEndPeriod(1);
    return 0;
}
