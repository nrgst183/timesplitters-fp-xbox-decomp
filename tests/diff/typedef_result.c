/* EXPECT: DIFFERENT gameFlag20 -- wrong bit, returned through a typedef (such results were once not compared) */
typedef unsigned int u32;
extern int g_gameFlags;
u32 gameFlag20(int a, int b) { return ((u32)g_gameFlags >> 21) & 1; }
