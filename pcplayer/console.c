#include "core.h"
#include "console.h"

void consoleLoad(const unsigned char *r, unsigned size) { rom = (u8*)r; romSize = size; strict = 0; soundAt = 0; consoleStart(); }
int consoleRun(int one, int two)
{
    int was = sramDirty; pads[0] = (u16)one; pads[1] = (u16)two; consoleFrame();
    return was && !sramDirty;
}
const short (*consoleSound(int *n))[2] { *n = pcmN; return (const short (*)[2])pcm; }
const void *consolePicture(void) { return screen; }
unsigned char *consoleSave(void) { return sram; }
int consoleUnsaved(void) { return sramDirty != 0; }
void consoleAgain(void) { consoleStart(); }
