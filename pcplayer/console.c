#include "core.h"
#include "console.h"

void consoleLoad(const unsigned char *r, unsigned size, unsigned flags, const unsigned char *colors, unsigned colorSize)
{
    rom = (u8*)r; romSize = size; soundAt = 0;
    strict = flags & PC_STRICT ? 1 : 0; SPEED = strict ? 488 : flags & PC_FREE ? 4000 : 900;
    if (flags & PC_COLORS) fullLoad(colors, colorSize);
    consoleStart();
}
int consoleRun(int one, int two)
{
    int was = sramDirty; pads[0] = (u16)one; pads[1] = (u16)two; consoleFrame();
    return was && !sramDirty;
}
const short (*consoleSound(int *n))[2] { *n = pcmN; return (const short (*)[2])pcm; }
const void *consolePicture(void) { return screen; }
unsigned char *consoleSave(void) { return sram; }
int consoleUnsaved(void) { return sramDirty != 0; }
void consoleAgain(void) { fullOff(); consoleStart(); }
