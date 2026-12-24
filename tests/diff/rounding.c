/* EXPECT: DIFFERENT sub_28A80 -- double constant: only the rounding differs */
extern float dword_64BD90;
void sub_28A80(float percent) { dword_64BD90 = (float)((double)percent * 0.01); }
