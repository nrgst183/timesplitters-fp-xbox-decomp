/* EXPECT: INCOMPLETE pakResetCache -- touches more memory than the test allows */
void pakResetCache(void) { volatile char *p = (volatile char *)0x20000000; int i; for (i = 0; i < 100000; i++) p[i * 4096] = 1; }
