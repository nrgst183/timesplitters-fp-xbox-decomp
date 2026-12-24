/* EXPECT: DIFFERENT sub_15A2D0
   the sign of a float result on the x87 stack was not seen: the emulator gave only the 64 bits of the mantissa. The original gives back 0.5 */
float sub_15A2D0(void) { return -0.5f; }
