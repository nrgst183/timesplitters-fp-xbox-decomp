/* a static: its address stands under FILE:NAME. The original has 0.1 there */
static float third = 0.3f;
float *where(void) { return &third; }
