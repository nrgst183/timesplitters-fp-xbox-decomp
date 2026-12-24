/* 0x251800 - 0x2561B0 */
#include "walker53.h"
#include "surface.h"
#include "effects.h"
#include "game.h"

extern Surface unk_51C160[26];


float sub_251800(void)
{
    float t, length;
    if (dword_78B560.state == 9) {
        t = dword_78B560.stateTime;
        length = dword_4E8CEC * 12.0f;
        if (length > t)
            return 1.0f - t / length;
    }
    return -1.0f;
}

int sub_2533E0(void)
{
    return dword_78B560.state == 10;
}

void sub_253430(void)
{
    Vec3 pos, dir;
    pos.x = -23.8f;
    pos.y = 1.5f;
    pos.z = 20.2f;
    dir.x = 0.71f;
    dir.y = 0;
    dir.z = -0.71f;
    sub_EFBD0(28, 0, &pos, &dir, 0, 0, 0, 1);
}

Surface *sub_2561B0(unsigned char i)
{
    unsigned int n = i;
    if (n < 26)
        return &unk_51C160[n];
    return 0;
}
