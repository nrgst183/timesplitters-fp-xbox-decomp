/* Frame profiling with the CPU's cycle counter (733333333 Hz), in frames. */
#include "cpu.h"
#include "game.h"

extern float dword_7A58C0[5];

float sub_153890(void)
{
    return (float)((float)asmCycles() / (double)(733333333 / dword_4E8CEC));
}

void sub_153B00(void)
{
    dword_7A58C0[4] = (float)((float)asmCycles() / (double)(733333333 / dword_4E8CEC));
}
