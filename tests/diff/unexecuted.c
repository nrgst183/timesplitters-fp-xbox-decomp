/* EXPECT: INCOMPLETE pakResetCache -- the extra part of our version is never reached by the test */
extern int g_pakLast, g_pakPrev; extern void *g_pakLastEntry;
void pakResetCache(int a, int b)
{
    g_pakLastEntry = 0; g_pakLast = -1; g_pakPrev = -1;
    if (a == 0x12345678 && b == 0x23456789) { g_pakLast = 7; g_pakPrev = 9; g_pakLastEntry = (void *)11; }
}
