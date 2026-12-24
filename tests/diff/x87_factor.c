/* EXPECT: DIFFERENT sub_15A2D0
   a float result twice as large as the original was not seen: its exponent was missing, as in x87_sign.c. The original gives back 0.5 */
float sub_15A2D0(void) { return 1.0f; }
