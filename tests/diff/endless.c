/* EXPECT: INCOMPLETE gameFlag20 -- never returns: a limit is not a pass and not a difference */
extern int g_gameFlags;
int gameFlag20(void) { volatile int i = 1; while (i) { i = 1; } return 0; }
