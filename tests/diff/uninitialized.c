/* EXPECT: DIFFERENT sub_35DE70 -- the original returns 0; this returns a local that is only 0 when the stack is clean */
int sub_35DE70(void) { volatile int x[16]; return x[3]; }
