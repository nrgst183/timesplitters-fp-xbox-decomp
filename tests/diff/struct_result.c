/* EXPECT: DIFFERENT gameFlag20 -- wrong value in a small structure returned in a register */
typedef struct { unsigned int bit; } Flag;
extern int g_gameFlags;
Flag gameFlag20(int a, int b) { Flag f; f.bit = ((unsigned int)g_gameFlags >> 21) & 1; return f; }
