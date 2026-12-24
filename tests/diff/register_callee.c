/* EXPECT: INCOMPLETE sub_371FD0
   a function that calls a private function of its file, which takes its argument in another register than the original does: it was DIFFERENT, because the call went to
   the original's. With our own the pair behaves the same, but it is never SAME. From src/h/screenSaver.c */
#include <math.h>
#include "actors.h"
#include "../../src/h/widget.h"
#include "menu.h"
#include "maths.h"
#include "system.h"
#include "game.h"

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
static int sub_371ED0(ScreenState *screen, float *pos, float speed)
{
    float dx = pos[0] - screen->x;
    float dy = pos[1] - screen->y;
    float distance = (float)sqrt(dx * dx + dy * dy);

    speed /= dword_4E8CEC;
    speed *= dword_4E794C;
    speed *= 100.0f;
    if (distance > 0.0001f)
        dx /= distance;
    dy /= distance;
    speed = MIN(speed, distance * 0.2f);
    screen->x += speed * dx;
    screen->y += speed * dy;
    if (absf(pos[0] - screen->x) < 2.0f && absf(pos[1] - screen->y) < 2.0f)
        return 1;
    return 0;
}

int sub_371FD0(Prop *prop, int *pressed)
{
    ScreenState *screen = prop->screen;
    ScreenStep *step = screen->step;

    if (!step)
        return 0;
    screen->stepTime += dword_4E794C / dword_4E8CEC;
    switch (step->type) {
    case 2:
        *pressed = 1;
        if (screen->stepTime >= step->time) {
            screen->step++;
            screen->stepTime = 0.0f;
        }
        break;
    case 0:
        if (screen->stepTime >= step->time) {
            screen->step++;
            screen->stepTime = 0.0f;
        }
        break;
    case 1:
        if (sub_371ED0(screen, &step->pos.x, screen->stepTime)) {
            screen->step++;
            screen->stepTime = 0.0f;
        }
        break;
    case 3:
        screen->step = 0;
        break;
    default:
        screen->step = 0;
        break;
    }
    return 1;
}
