/* EXPECT: DIFFERENT gameFlag20 -- wrong bit of a flag word */
extern int g_gameFlags;
int gameFlag20(int a, int b) { return ((unsigned int)g_gameFlags >> 21) & 1; }
