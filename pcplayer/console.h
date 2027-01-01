/* The console as the Windows side sees it (windows.h and core.h use the same short names, so they never meet). */
#define SAVE_SIZE 0x10000
enum { PC_FREE = 1, PC_COLORS = 2, PC_STRICT = 4 };         /* what the maker chose (app/fullcolor.py); 0 = games from before the choice */
/* rom lies in a 4 MB buffer that stays, and so does the list of full colours */
void consoleLoad(const unsigned char *rom, unsigned size, unsigned flags, const unsigned char *colors, unsigned colorSize);
int consoleRun(int pad1, int pad2);                          /* one frame; 1 = the saved game should be written to disk now */
const short (*consoleSound(int *n))[2];                      /* the sound of that frame, left and right, 48 kHz */
const void *consolePicture(void);                            /* 320 x 224, 0x00RRGGBB */
unsigned char *consoleSave(void);
int consoleUnsaved(void);
void consoleAgain(void);
