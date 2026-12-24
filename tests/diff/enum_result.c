/* EXPECT: DIFFERENT gameFlag20 -- wrong value, returned as an enumeration */
typedef enum { OFF, ON } Switch;
extern int g_gameFlags;
Switch gameFlag20(int a, int b) { return (g_gameFlags >> 20) & 1 ? OFF : ON; }
