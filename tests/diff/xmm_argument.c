/* EXPECT: DIFFERENT sub_371ED0
   a static function that takes a float in a register: the registers were always 0, and at speed 0 the wrong factor (50, not 100) does not show */
#include <math.h>
typedef struct ScreenState { char pad00[0x38]; float x, y; } ScreenState;
extern int dword_4E8CEC;
extern float dword_4E794C;
static __inline float absf(float x) { int bits = *(int *)&x & 0x7FFFFFFF; return *(float *)&bits; }

static int sub_371ED0(ScreenState *screen, float *pos, float speed)
{
    float dx = pos[0] - screen->x;
    float dy = pos[1] - screen->y;
    float distance = (float)sqrt(dx * dx + dy * dy);

    speed /= dword_4E8CEC;
    speed *= dword_4E794C;
    speed *= 50.0f;
    if (distance > 0.0001f)
        dx /= distance;
    dy /= distance;
    speed = speed < distance * 0.2f ? speed : distance * 0.2f;
    screen->x += speed * dx;
    screen->y += speed * dy;
    if (absf(pos[0] - screen->x) < 2.0f && absf(pos[1] - screen->y) < 2.0f)
        return 1;
    return 0;
}

int testOne(ScreenState *s, float *p) { return sub_371ED0(s, p, s->x); }
int testTwo(ScreenState *s, float *p) { return sub_371ED0(s, p + 2, s->y) + 1; }
