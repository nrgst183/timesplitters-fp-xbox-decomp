/* EXPECT: DIFFERENT pakResetCache -- one store too few */
extern int g_pakLast, g_pakPrev; extern void *g_pakLastEntry;
void pakResetCache(void) { g_pakLastEntry = 0; g_pakLast = -1; }
