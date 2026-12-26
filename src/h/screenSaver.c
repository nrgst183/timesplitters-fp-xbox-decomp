/* what a screen shows when nobody touches it, and a pointer that moves by itself */
#include "widget.h"
#include "draw.h"
#include "menu.h"
#include "maths.h"
#include "system.h"
#include "game.h"
#include "random.h"
#include <string.h>
#include <math.h>

/* the memory of the one that is shown; which of them a stage uses is in its ScreenStyle.unk48 */
typedef struct SaverShape {         /* 1060 bytes: four corners that bounce between the edges, and the 31 shapes before */
    int   newest;                   /* 0x000 */
    struct { float x, y; } points[32][4];   /* 0x004 */
    float dx[4], dy[4];             /* 0x404 */
} SaverShape;
typedef struct SaverLine {          /* 261 bytes: the same with a line */
    struct { short x[2], y[2]; } lines[32]; /* 0x000 */
    char  dx[2], dy[2];             /* 0x100 */
    unsigned char newest;           /* 0x104 */
} SaverLine;
typedef struct SaverBall {          /* a ball with a picture, sub_2BBC40 */
    int   picture;                  /* 0x00 0 to 5 */
    float time;                     /* 0x04 seconds left */
} SaverBall;
typedef union Saver { SaverShape shape; SaverLine line; SaverBall ball; } Saver;
ASSERT_SIZE(SaverShape, 1060);

extern int dword_76C8AC;
extern int   dword_5479E4, dword_5479E8, dword_5479EC, dword_5479F0;
extern const char byte_4A1318[2], byte_4A131C[2];
extern Saver dword_76C488;
void sub_2BBC40(int, int);
void sub_2BC170(int picture);

void sub_371820(void)
{
    dword_76C8AC = 0;
    sub_2BC150(160, 160);
}

extern WidgetClass unk_547978;

/* does a camera screen show this one now; for sub_36CCD0 */
int sub_3717E0(ScreenState *screen, int unit)
{
    if (screen->type == &unk_547978 && screen->view.views[screen->view.index].unk14 == 31)
        return unit == (int)propFindByName(screen->view.views[screen->view.index].name);
    return 0;
}

/* memory for one of them */
void sub_371840(int a, int b)
{
    if (!dword_76C8AC) {
        dword_76C8AC = (int)memAllocAligned(4, 1060, 1);
        memset((void *)dword_76C8AC, 0, 1060);
        dword_5479EC = a;
        dword_5479F0 = b;
    }
}

/* the shape moves on by one step */
void sub_371890(void)
{
    int old = dword_76C488.shape.newest;
    int i;

    dword_76C488.shape.newest = (old - 1) & 31;
    for (i = 0; i < 4; i++) {
        dword_76C488.shape.points[dword_76C488.shape.newest][i].x = dword_76C488.shape.points[old][i].x + dword_76C488.shape.dx[i];
        dword_76C488.shape.points[dword_76C488.shape.newest][i].y = dword_76C488.shape.points[old][i].y + dword_76C488.shape.dy[i];
        if (dword_76C488.shape.points[dword_76C488.shape.newest][i].x < 0.0f) {
            dword_76C488.shape.points[dword_76C488.shape.newest][i].x = 0.0f;
            dword_76C488.shape.dx[i] = randomFloat() * 2.0f + 0.5f;
        }
        if (dword_76C488.shape.points[dword_76C488.shape.newest][i].y < 0.0f) {
            dword_76C488.shape.points[dword_76C488.shape.newest][i].y = 0.0f;
            dword_76C488.shape.dy[i] = randomFloat() * 2.0f + 0.5f;
        }
        if (dword_76C488.shape.points[dword_76C488.shape.newest][i].x >= dword_5479E4) {
            dword_76C488.shape.points[dword_76C488.shape.newest][i].x = (float)(dword_5479E4 - 1);
            dword_76C488.shape.dx[i] = randomFloat() * -2.0f - 0.5f;
        }
        if (dword_76C488.shape.points[dword_76C488.shape.newest][i].y >= dword_5479E8) {
            dword_76C488.shape.points[dword_76C488.shape.newest][i].y = (float)(dword_5479E8 - 1);
            dword_76C488.shape.dy[i] = randomFloat() * -2.0f - 0.5f;
        }
    }
}

/* the shapes, the older the fainter; the colour is taken from the places of the corners */
void sub_371A50(void)
{
    int i, fade, j;

    sub_1EFB0(0, 0, dword_5479E4, dword_5479E8, 128);
    i = 0;
    for (fade = 0; fade < 128; fade += 4) {
        int n = (dword_76C488.shape.newest + i) & 31;
        unsigned int colour = ((((((unsigned int)dword_76C488.shape.points[n][0].x << 8) | ((unsigned int)dword_76C488.shape.points[n][0].y & 0xFF)) << 8)
            | ((unsigned int)dword_76C488.shape.points[n][1].x & 0xFF)) << 8) | ((128 - fade) & 0xFF);

        for (j = 0; j < 3; j++)
            sub_1B090((int)dword_76C488.shape.points[n][j].x, (int)dword_76C488.shape.points[n][j].y,
                (int)dword_76C488.shape.points[n][j + 1].x, (int)dword_76C488.shape.points[n][j + 1].y, colour);
        sub_1B090((int)dword_76C488.shape.points[n][j].x, (int)dword_76C488.shape.points[n][j].y,
            (int)dword_76C488.shape.points[n][0].x, (int)dword_76C488.shape.points[n][0].y, colour);
        i++;
    }
}

void sub_371B80(void)
{
    int i;

    dword_76C488.shape.newest = 0;
    for (i = 0; i < 4; i++) {
        dword_76C488.shape.points[0][i].x = (float)(syncRand() & 0xFF);
        dword_76C488.shape.points[0][i].y = (float)(syncRand() & 0xFF);
        dword_76C488.shape.dx[i] = randomFloat() * 2.0f + 0.5f;
        dword_76C488.shape.dy[i] = randomFloat() * 2.0f + 0.5f;
    }
    for (i = 0; i < 31; i++)
        sub_371890();
}

void sub_371C50(void)
{
    int i;

    memset(&dword_76C488, 0, sizeof(SaverLine));
    for (i = 0; i < 2; i++) {
        dword_76C488.line.dx[i] = byte_4A1318[i];
        dword_76C488.line.dy[i] = byte_4A131C[i];
    }
    dword_76C488.line.newest = 0;
    dword_76C488.line.lines[0].x[0] = 10;
    dword_76C488.line.lines[0].y[0] = 10;
    dword_76C488.line.lines[0].x[1] = 64;
    dword_76C488.line.lines[0].y[1] = 32;
}

void sub_371CB0(void)
{
    SaverLine *line = &dword_76C488.line;
    int next = (line->newest + 1) % 32;
    int i;

    for (i = 0; i < 2; i++) {
        line->lines[next].x[i] = line->lines[line->newest].x[i] + line->dx[i];
        line->lines[next].y[i] = line->lines[line->newest].y[i] + line->dy[i];
        if (line->lines[next].x[i] >= 256) {
            line->lines[next].x[i] = 255;
            line->dx[i] = -byte_4A1318[i];
        } else if (line->lines[next].x[i] <= 0) {
            line->lines[next].x[i] = 0;
            line->dx[i] = byte_4A1318[i];
        }
        if (line->lines[next].y[i] >= 256) {
            line->lines[next].y[i] = 255;
            line->dy[i] = -byte_4A131C[i];
        } else if (line->lines[next].y[i] <= 0) {
            line->lines[next].y[i] = 0;
            line->dy[i] = byte_4A131C[i];
        }
    }
    line->newest = next;
}

void sub_371D90(void)
{
    unsigned char alpha = 8;
    int i;

    sub_1EFB0(0, 0, 256, 256, 128);
    for (i = 0; i < 32; i++) {
        sub_1B090(dword_76C488.line.lines[i].x[0], dword_76C488.line.lines[i].y[0], dword_76C488.line.lines[i].x[1], dword_76C488.line.lines[i].y[1], alpha | 0x4040D200);
        alpha += 8;
    }
}

void sub_371DF0(void)
{
    memset(&dword_76C488.ball, 0, sizeof(SaverBall));
    dword_76C488.ball.time = 8.0f;
    dword_76C488.ball.picture = 0;
    sub_2BBC40(160, 160);
    sub_2BC170(dword_76C488.ball.picture);
}

void sub_371E30(void)
{
    dword_76C488.ball.time -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (dword_76C488.ball.time < 0.0f) {
        dword_76C488.ball.picture++;
        if (dword_76C488.ball.picture == 6)
            dword_76C488.ball.picture = 0;
        sub_2BC170(dword_76C488.ball.picture);
        dword_76C488.ball.time = 8.0f;
    }
    sub_2BC170(-1);
}

void sub_371EB0(void)
{
    sub_2BD1F0(128, 128);
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

#define LENGTH(x, y) ((float)sqrt((x) * (x) + (y) * (y)))

/* the pointer goes to a place, slower near it; 1 when it is there. Speed in 100 units a second(?)
   Only the x is kept from a division by 0 */
static int sub_371ED0(ScreenState *screen, float *pos, float speed)
{
    float dx = pos[0] - screen->x;
    float dy = pos[1] - screen->y;
    float step;
    float distance = LENGTH(dx, dy);

    speed /= dword_4E8CEC;
    speed *= dword_4E794C;
    speed *= 100.0f;
    if (distance > 0.0001f)
        dx /= distance;
    dy /= distance;
    step = MIN(speed, distance * 0.2f);
    screen->x += step * dx;
    screen->y += step * dy;
    if (absf(pos[0] - screen->x) < 2.0f && absf(pos[1] - screen->y) < 2.0f)
        return 1;
    return 0;
}

/* a screen whose pointer moves by itself: 1 while it does */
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
